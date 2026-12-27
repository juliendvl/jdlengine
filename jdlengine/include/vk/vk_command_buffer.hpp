#pragma once

#include "utils/non_copyable.hpp"

#include "vk_command_pool.hpp"
#include "vk_common.hpp"
#include "vk_device.hpp"


namespace jdl
{
namespace vk
{

/**
 * @brief Describes an image layout transition, along with the synchronization scopes it must wait for and block.
 */
struct ImageLayoutTransition
{
	VkImageLayout old_layout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkImageLayout new_layout = VK_IMAGE_LAYOUT_UNDEFINED;

	// Stages and accesses that must complete before the transition.
	VkPipelineStageFlags2 src_stage = VK_PIPELINE_STAGE_2_NONE;
	VkAccessFlags2 src_access = VK_ACCESS_2_NONE;

	// Stages and accesses that must wait for the transition.
	VkPipelineStageFlags2 dst_stage = VK_PIPELINE_STAGE_2_NONE;
	VkAccessFlags2 dst_access = VK_ACCESS_2_NONE;

	VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;
};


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

	/**
	 * @brief Records a pipeline barrier transitioning all the mip levels and array layers of an image to a new
	 * layout. The command buffer must be recording.
	 * @param image The image to transition.
	 * @param transition The layouts and synchronization scopes of the transition.
	 */
	void transition_image_layout(VkImage image, const ImageLayoutTransition& transition);

	/**
	 * @brief Begins a dynamic rendering pass. The command buffer must be recording.
	 * @param rendering_info The render area and attachments of the rendering pass.
	 */
	void begin_rendering(const VkRenderingInfo& rendering_info);

	/**
	 * @brief Ends the current dynamic rendering pass.
	 */
	void end_rendering();

	/**
	 * @brief Binds a graphics pipeline for the subsequent draw commands.
	 * @param pipeline The graphics pipeline handle.
	 */
	void bind_graphics_pipeline(VkPipeline pipeline);

	/**
	 * @brief Binds a vertex buffer for the subsequent draw commands.
	 * @param buffer The vertex buffer handle.
	 * @param binding The vertex input binding to update.
	 * @param offset The offset in bytes of the first vertex in the buffer.
	 */
	void bind_vertex_buffer(VkBuffer buffer, uint32_t binding = 0, VkDeviceSize offset = 0);

	/**
	 * @brief Binds an index buffer for the subsequent indexed draw commands.
	 * @param buffer The index buffer handle.
	 * @param index_type The type of the indices.
	 * @param offset The offset in bytes of the first index in the buffer.
	 */
	void bind_index_buffer(VkBuffer buffer, VkIndexType index_type, VkDeviceSize offset = 0);

	/**
	 * @brief Sets the dynamic viewport.
	 * @param viewport The viewport.
	 */
	void set_viewport(VkViewport viewport);

	/**
	 * @brief Sets the dynamic scissor rectangle.
	 * @param scissor The scissor rectangle.
	 */
	void set_scissor(VkRect2D scissor);

	/**
	 * @brief Records a non-indexed draw. A graphics pipeline must be bound, inside a rendering pass.
	 * @param nb_vertices The number of vertices to draw.
	 * @param nb_instances The number of instances to draw.
	 * @param first_vertex The index of the first vertex to draw.
	 * @param first_instance The index of the first instance to draw.
	 */
	void draw(
		uint32_t nb_vertices,
		uint32_t nb_instances = 1,
		uint32_t first_vertex = 0,
		uint32_t first_instance = 0
	);

	/**
	 * @brief Records an indexed draw. A graphics pipeline and an index buffer must be bound, inside
	 * a rendering pass.
	 * @param nb_indices The number of indices to draw.
	 * @param nb_instances The number of instances to draw.
	 * @param first_index The position of the first index to read in the index buffer.
	 * @param vertex_offset The value added to each index before reading the vertex buffers.
	 * @param first_instance The index of the first instance to draw.
	 */
	void draw_indexed(
		uint32_t nb_indices,
		uint32_t nb_instances = 1,
		uint32_t first_index = 0,
		int32_t vertex_offset = 0,
		uint32_t first_instance = 0
	);

private:
	VK_ATTR(VkDevice, m_device);
	VK_ATTR(VkCommandPool, m_commandPool);
	VK_ATTR(VkCommandBuffer, m_commandBuffer);
};

} // namespace vk
} // namespace jdl
