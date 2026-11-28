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

} // namespace vk
} // namespace jdl
