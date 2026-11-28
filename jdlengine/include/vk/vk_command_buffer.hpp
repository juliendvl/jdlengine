#pragma once

#include "utils/non_copyable.hpp"

#include "vk_command_pool.hpp"
#include "vk_common.hpp"
#include "vk_device.hpp"


namespace jdl
{
namespace vk
{

class CommandBuffer : private utils::NonCopyable<CommandBuffer>
{
public:
	/**
	 * @brief Allocates a command buffer from the given pool.
	 * @param device The device the command pool was created for.
	 * @param pool The pool to allocate from. It must outlive the command buffer.
	 * @param level The command buffer level.
	 */
	CommandBuffer(
		const Device& device,
		const CommandPool& pool,
		VkCommandBufferLevel level = VK_COMMAND_BUFFER_LEVEL_PRIMARY
	);

	/**
	 * @brief Frees the command buffer. It must not be pending execution on the GPU.
	 */
	~CommandBuffer();

	/**
	 * @brief Returns the command buffer handle.
	 */
	VkCommandBuffer handle() const { return m_commandBuffer; }

	/**
	 * @brief Starts recording commands.
	 * @param flags The command buffer usage flags.
	 */
	void begin(VkCommandBufferUsageFlags flags = 0);

	/**
	 * @brief Stops recording commands.
	 */
	void end();

	/**
	 * @brief Resets the command buffer to its initial state. The pool must have been created
	 * with VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT.
	 * @param flags The command buffer reset flags.
	 */
	void reset(VkCommandBufferResetFlags flags = 0);

private:
	VK_ATTR(VkDevice, m_device);
	VK_ATTR(VkCommandPool, m_commandPool);
	VK_ATTR(VkCommandBuffer, m_commandBuffer);
};

} // namespace vk
} // namespace jdl
