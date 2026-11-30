#pragma once

#include <memory>
#include <vector>

#include "utils/non_copyable.hpp"

#include "vk_command_buffer.hpp"
#include "vk_common.hpp"
#include "vk_context.hpp"


namespace jdl
{
namespace vk
{

class Renderer : private utils::NonCopyable<Renderer>
{
public:
	/**
	 * @brief Creates the renderer and its Vulkan context.
	 * @param window The window to render to. It must outlive the renderer.
	 */
	explicit Renderer(const core::Window& window);

	/**
	 * @brief Destroys the renderer.
	 */
	~Renderer();

	/**
	 * @brief Returns the Vulkan context.
	 */
	Context& context() const { return *m_context; }

	/**
	 * @brief Draws a single frame.
	 */
	void draw_frame();

private:
	std::unique_ptr<Context> m_context;

	// Command buffers
	std::vector<std::unique_ptr<CommandBuffer>> m_commandBuffers;

	// Synchronization objects
	std::vector<VkSemaphore> m_imageAvailable;
	std::vector<VkSemaphore> m_renderFinished;
	std::vector<VkFence> m_inFlight;

	// Current frame index
	uint32_t m_currentFrame = 0;

	void create_command_buffers();
	void create_synchronization_objects();
	// Depends on the swapchain image count: must be recreated along with the swapchain.
	void create_render_finished_semaphores();

	void record_command_buffer(CommandBuffer& command_buffer, uint32_t image_index);
};

} // namespace vk
} // namespace jdl
