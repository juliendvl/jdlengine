#include "vk/vk_command_pool.hpp"


namespace jdl
{
namespace vk
{

CommandPool::CommandPool(const Device& device, uint32_t queue_family_index, VkCommandPoolCreateFlags flags)
	: m_device(device.device())
{
	VkCommandPoolCreateInfo create_info {
		.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
		.flags = flags,
		.queueFamilyIndex = queue_family_index
	};
	VK_CHECK(vkCreateCommandPool(m_device, &create_info, nullptr, &m_commandPool));
}

CommandPool::~CommandPool()
{
	vkDestroyCommandPool(m_device, m_commandPool, nullptr);
}

} // namespace vk
} // namespace jdl
