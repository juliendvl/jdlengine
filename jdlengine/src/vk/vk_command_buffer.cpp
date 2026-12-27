#include "vk/vk_command_buffer.hpp"


namespace jdl
{
namespace vk
{

CommandBuffer::CommandBuffer(const Device& device, const CommandPool& pool, VkCommandBufferLevel level)
	: m_device(device.device())
	, m_commandPool(pool.handle())
{
	VkCommandBufferAllocateInfo allocate_info {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
		.commandPool = m_commandPool,
		.level = level,
		.commandBufferCount = 1
	};
	VK_CHECK(vkAllocateCommandBuffers(m_device, &allocate_info, &m_commandBuffer));
}

CommandBuffer::~CommandBuffer()
{
	vkFreeCommandBuffers(m_device, m_commandPool, 1, &m_commandBuffer);
}

void CommandBuffer::begin(VkCommandBufferUsageFlags flags)
{
	VkCommandBufferBeginInfo begin_info {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
		.flags = flags
	};
	VK_CHECK(vkBeginCommandBuffer(m_commandBuffer, &begin_info));
}

void CommandBuffer::end()
{
	VK_CHECK(vkEndCommandBuffer(m_commandBuffer));
}

void CommandBuffer::reset(VkCommandBufferResetFlags flags)
{
	VK_CHECK(vkResetCommandBuffer(m_commandBuffer, flags));
}

void CommandBuffer::transition_image_layout(VkImage image, const ImageLayoutTransition& transition)
{
	VkImageMemoryBarrier2 barrier {
		.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
		.srcStageMask = transition.src_stage,
		.srcAccessMask = transition.src_access,
		.dstStageMask = transition.dst_stage,
		.dstAccessMask = transition.dst_access,
		.oldLayout = transition.old_layout,
		.newLayout = transition.new_layout,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = image,
		.subresourceRange = {
			.aspectMask = transition.aspect,
			.baseMipLevel = 0,
			.levelCount = VK_REMAINING_MIP_LEVELS,
			.baseArrayLayer = 0,
			.layerCount = VK_REMAINING_ARRAY_LAYERS
		}
	};
	VkDependencyInfo dependency_info {
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &barrier
	};
	vkCmdPipelineBarrier2(m_commandBuffer, &dependency_info);
}

void CommandBuffer::begin_rendering(const VkRenderingInfo& rendering_info)
{
	vkCmdBeginRendering(m_commandBuffer, &rendering_info);
}

void CommandBuffer::end_rendering()
{
	vkCmdEndRendering(m_commandBuffer);
}

void CommandBuffer::bind_graphics_pipeline(VkPipeline pipeline)
{
	vkCmdBindPipeline(m_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
}

void CommandBuffer::bind_vertex_buffer(VkBuffer buffer, uint32_t binding, VkDeviceSize offset)
{
	vkCmdBindVertexBuffers(m_commandBuffer, binding, 1, &buffer, &offset);
}

void CommandBuffer::bind_index_buffer(VkBuffer buffer, VkIndexType index_type, VkDeviceSize offset)
{
	vkCmdBindIndexBuffer(m_commandBuffer, buffer, offset, index_type);
}

void CommandBuffer::set_viewport(VkViewport viewport)
{
	vkCmdSetViewport(m_commandBuffer, 0, 1, &viewport);
}

void CommandBuffer::set_scissor(VkRect2D scissor)
{
	vkCmdSetScissor(m_commandBuffer, 0, 1, &scissor);
}

void CommandBuffer::draw(
	uint32_t nb_vertices,
	uint32_t nb_instances,
	uint32_t first_vertex,
	uint32_t first_instance
)
{
	vkCmdDraw(m_commandBuffer, nb_vertices, nb_instances, first_vertex, first_instance);
}

void CommandBuffer::draw_indexed(
	uint32_t nb_indices,
	uint32_t nb_instances,
	uint32_t first_index,
	int32_t vertex_offset,
	uint32_t first_instance
)
{
	vkCmdDrawIndexed(
		m_commandBuffer, nb_indices, nb_instances, first_index, vertex_offset, first_instance
	);
}

} // namespace vk
} // namespace jdl
