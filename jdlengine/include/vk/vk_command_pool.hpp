#pragma once

#include "utils/non_copyable.hpp"

#include "vk_common.hpp"
#include "vk_device.hpp"


namespace jdl
{
namespace vk
{

class CommandPool : private utils::NonCopyable<CommandPool>
{
public:
	/**
	 * @brief Creates a command pool for the given queue family.
	 * @param device The device the command pool is created for.
	 * @param queue_family_index The queue family the allocated command buffers are submitted to.
	 * @param flags The command pool creation flags.
	 */
	CommandPool(const Device& device, uint32_t queue_family_index, VkCommandPoolCreateFlags flags = 0);

	/**
	 * @brief Destroys the command pool. The CommandBuffer objects allocated from it must have
	 * been destroyed first.
	 */
	~CommandPool();

	/**
	 * @brief Returns the command pool handle.
	 */
	VkCommandPool handle() const { return m_commandPool; }

private:
	VK_ATTR(VkDevice, m_device);
	VK_ATTR(VkCommandPool, m_commandPool);
};

} // namespace vk
} // namespace jdl
