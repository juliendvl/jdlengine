#include "vk/vk_context.hpp"


namespace jdl
{
namespace vk
{

Context::Context(const core::Window& window)
	: m_window(window)
{
	m_instance = std::make_unique<Instance>(window);
	m_device = std::make_unique<Device>(*m_instance);
	m_graphicsCommandPool = std::make_unique<CommandPool>(
		*m_device, m_device->queue_family_indices().graphics, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
	m_swapchain = std::make_unique<Swapchain>(*m_instance, *m_device, window);
	m_pipeline = std::make_unique<Pipeline>(*m_device, *m_swapchain);
}

// Members are destroyed in reverse declaration order: pipeline, swapchain, command pool, device,
// instance.
Context::~Context() = default;

bool Context::recreate_swapchain()
{
	// No swapchain can be created for an empty surface.
	VkSurfaceCapabilitiesKHR capabilities;
	VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
		m_device->physical_device(), m_instance->surface(), &capabilities
	));
	if (capabilities.currentExtent.width == 0 || capabilities.currentExtent.height == 0) {
		return false;
	}

	vkDeviceWaitIdle(m_device->device());

	VkFormat old_format = m_swapchain->image_format();

	// The old swapchain is passed to the new one, then destroyed by the assignment.
	m_swapchain = std::make_unique<Swapchain>(*m_instance, *m_device, m_window, m_swapchain.get());

	// The pipeline only depends on the image format: the viewport and scissor are dynamic.
	if (m_swapchain->image_format() != old_format) {
		m_pipeline = std::make_unique<Pipeline>(*m_device, *m_swapchain);
	}
	return true;
}

} // namespace vk
} // namespace jdl
