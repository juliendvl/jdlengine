#include "vk/vk_renderer.hpp"

#include "resource/render_mesh.hpp"


namespace jdl
{
namespace vk
{

// Maximum number of frames in flight.
static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;


Renderer::Renderer(const core::Window& window)
{
	m_context = std::make_unique<Context>(window);
	m_resources = std::make_unique<resource::ResourceManager>(
		m_context->device(), MAX_FRAMES_IN_FLIGHT
	);

	create_command_buffers();
	create_synchronization_objects();
	create_render_finished_semaphores();
}

Renderer::~Renderer()
{
	VkDevice device = m_context->device().device();
	vkDeviceWaitIdle(device);

	m_commandBuffers.clear();

	for (VkSemaphore semaphore : m_imageAvailable) {
		vkDestroySemaphore(device, semaphore, nullptr);
	}
	for (VkSemaphore semaphore : m_renderFinished) {
		vkDestroySemaphore(device, semaphore, nullptr);
	}
	for (VkFence fence : m_inFlight) {
		vkDestroyFence(device, fence, nullptr);
	}

	m_resources.reset();
	m_context.reset();
}

void Renderer::draw_frame()
{
	// Skip the frame as long as the swapchain cannot be recreated (minimized window).
	if (m_swapchainOutdated && !recreate_swapchain())
	{
		m_drawList.clear();
		return;
	}

	VkDevice device = m_context->device().device();

	VkSemaphore image_available = m_imageAvailable[m_currentFrame];
	VkFence in_flight = m_inFlight[m_currentFrame];

	VK_CHECK(vkWaitForFences(device, 1, &in_flight, VK_TRUE, UINT64_MAX));
	m_resources->collect();

	// Retrieve the image from the swapchain
	auto image_index = m_context->swapchain().acquire_next_image(image_available);
	if (!image_index)
	{
		// Nothing was submitted for this frame: the fence must stay signaled.
		m_swapchainOutdated = true;
		m_drawList.clear();
		return;
	}
	VK_CHECK(vkResetFences(device, 1, &in_flight));

	VkSemaphore render_finished = m_renderFinished[*image_index];

	// Record the command buffer
	CommandBuffer& command_buffer = *m_commandBuffers[m_currentFrame];

	command_buffer.reset();
	record_command_buffer(command_buffer, *image_index);
	m_drawList.clear();

	// Submit the command buffer
	VkSemaphoreSubmitInfo wait_semaphore_info {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
		.semaphore = image_available,
		.stageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
	};
	VkSemaphoreSubmitInfo render_finished_info {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
		.semaphore = render_finished,
		.stageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
	};
	VkCommandBufferSubmitInfo command_buffer_info {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
		.commandBuffer = command_buffer.handle()
	};
	VkSubmitInfo2 submit_info {
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.waitSemaphoreInfoCount = 1,
		.pWaitSemaphoreInfos = &wait_semaphore_info,
		.commandBufferInfoCount = 1,
		.pCommandBufferInfos = &command_buffer_info,
		.signalSemaphoreInfoCount = 1,
		.pSignalSemaphoreInfos = &render_finished_info
	};

	VkQueue graphics_queue = m_context->device().graphics_queue();
	VK_CHECK(vkQueueSubmit2(graphics_queue, 1, &submit_info, in_flight));
	m_resources->on_frame_submitted();

	// Present the image to the swapchain
	VkSwapchainKHR swapchain = m_context->swapchain().handle();
	VkPresentInfoKHR present_info {
		.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &render_finished,
		.swapchainCount = 1,
		.pSwapchains = &swapchain,
		.pImageIndices = &(*image_index)
	};

	VkQueue present_queue = m_context->device().present_queue();
	VkResult result = vkQueuePresentKHR(present_queue, &present_info);
	// The swapchain is recreated at the beginning of the next frame.
	if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
		m_swapchainOutdated = true;
	}
	else if (result != VK_SUCCESS) {
		JDL_FATAL("Failed to present the image to the swapchain");
	}

	m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void Renderer::on_resize(const core::ResizeEvent& event)
{
	// Several events may be received for the same size: only a new size outdates the swapchain.
	core::Size size = event.size();
	VkExtent2D extent = m_context->swapchain().extent();

	if (static_cast<uint32_t>(size.width) != extent.width || static_cast<uint32_t>(size.height) != extent.height) {
		m_swapchainOutdated = true;
	}
}

bool Renderer::recreate_swapchain()
{
	if (!m_context->recreate_swapchain()) {
		return false;
	}
	m_swapchainOutdated = false;

	// The swapchain image count may have changed.
	VkDevice device = m_context->device().device();
	for (VkSemaphore semaphore : m_renderFinished) {
		vkDestroySemaphore(device, semaphore, nullptr);
	}
	create_render_finished_semaphores();

	return true;
}

void Renderer::create_command_buffers()
{
	// One for each frame in flight.
	m_commandBuffers.reserve(MAX_FRAMES_IN_FLIGHT);

	CommandPool& command_pool = m_context->graphics_command_pool();
	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
		m_commandBuffers.emplace_back(std::make_unique<CommandBuffer>(m_context->device(), command_pool));
	}
}

void Renderer::create_synchronization_objects()
{
	VkDevice device = m_context->device().device();

	VkSemaphoreCreateInfo semaphore_info {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
	};
	VkFenceCreateInfo fence_info {
		.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
		.flags = VK_FENCE_CREATE_SIGNALED_BIT
	};

	// One for each frame in flight
	m_imageAvailable.resize(MAX_FRAMES_IN_FLIGHT);
	m_inFlight.resize(MAX_FRAMES_IN_FLIGHT);

	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
	{
		VK_CHECK(vkCreateSemaphore(device, &semaphore_info, nullptr, &m_imageAvailable[i]));
		VK_CHECK(vkCreateFence(device, &fence_info, nullptr, &m_inFlight[i]));
	}
}

void Renderer::create_render_finished_semaphores()
{
	VkDevice device = m_context->device().device();

	VkSemaphoreCreateInfo semaphore_info {
		.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO
	};

	// One for each swapchain image
	uint32_t nb_images = m_context->swapchain().image_count();
	m_renderFinished.resize(nb_images);

	for (uint32_t i = 0; i < nb_images; ++i) {
		VK_CHECK(vkCreateSemaphore(device, &semaphore_info, nullptr, &m_renderFinished[i]));
	}
}

void Renderer::record_command_buffer(CommandBuffer& command_buffer, uint32_t image_index)
{
	const Swapchain& swapchain = m_context->swapchain();
	VkImage image = swapchain.image(image_index);
	VkExtent2D extent = swapchain.extent();

	command_buffer.begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

	// The previous content is discarded. Waiting on the color attachment output stage chains the
	// transition with the image_available semaphore wait.
	command_buffer.transition_image_layout(image, {
		.old_layout = VK_IMAGE_LAYOUT_UNDEFINED,
		.new_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.src_stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.src_access = VK_ACCESS_2_NONE,
		.dst_stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.dst_access = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
	});

	// Clear the swapchain image, then store the rendered result for presentation
	VkRenderingAttachmentInfo color_attachment {
		.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
		.imageView = swapchain.image_view(image_index),
		.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
		.storeOp = VK_ATTACHMENT_STORE_OP_STORE,
		.clearValue = { .color = { .float32 = { 0.0f, 0.0f, 0.0f, 1.0f } } }
	};
	VkRenderingInfo rendering_info {
		.sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
		.renderArea = { .offset = { 0, 0 }, .extent = extent },
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &color_attachment
	};
	command_buffer.begin_rendering(rendering_info);

	command_buffer.bind_graphics_pipeline(m_context->pipeline().handle());

	// The viewport and scissor are dynamic states of the pipeline
	command_buffer.set_viewport({
		.x = 0.0f,
		.y = 0.0f,
		.width = static_cast<float>(extent.width),
		.height = static_cast<float>(extent.height),
		.minDepth = 0.0f,
		.maxDepth = 1.0f
	});
	command_buffer.set_scissor({ .offset = { 0, 0 }, .extent = extent });

	record_draw_list(command_buffer);

	command_buffer.end_rendering();

	// Presentation is synchronized by the render_finished semaphore: no destination scope needed.
	command_buffer.transition_image_layout(image, {
		.old_layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
		.new_layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
		.src_stage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
		.src_access = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
		.dst_stage = VK_PIPELINE_STAGE_2_NONE,
		.dst_access = VK_ACCESS_2_NONE
	});

	command_buffer.end();
}

void Renderer::record_draw_list(CommandBuffer& command_buffer)
{
	for (resource::Handle<resource::RenderMesh> handle : m_drawList)
	{
		// The mesh may have been destroyed since its submission.
		const resource::RenderMesh* mesh = m_resources->get(handle);
		if (mesh == nullptr) {
			continue;
		}
		const IndexBuffer& index_buffer = mesh->index_buffer();

		command_buffer.bind_vertex_buffer(mesh->vertex_buffer().handle());
		command_buffer.bind_index_buffer(index_buffer.handle(), index_buffer.index_type());
		command_buffer.draw_indexed(index_buffer.index_count());
	}
}

} // namespace vk
} // namespace jdl
