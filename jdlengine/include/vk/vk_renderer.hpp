#pragma once

#include <memory>
#include <vector>

#include "core/events.hpp"

#include "resource/resource_manager.hpp"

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
	 * @brief Returns the resource manager.
	 */
	resource::ResourceManager& resources() const { return *m_resources; }

	/**
	 * @brief Adds a mesh to the ones drawn by the next draw_frame() call only.
	 * @param mesh The mesh handle. The mesh is skipped if it is destroyed before being drawn.
	 */
	void submit(resource::Handle<resource::RenderMesh> mesh) { m_drawList.push_back(mesh); }

	/**
	 * @brief Draws a single frame with the submitted meshes, then clears them.
	 */
	void draw_frame();

	/**
	 * @brief Handles a window framebuffer resize.
	 *
	 * The swapchain is updated by the next draw_frame() call.
	 * @param event The resize event.
	 */
	void on_resize(const core::ResizeEvent& event);

private:
	std::unique_ptr<Context> m_context;

	// Resources, created for the context device
	std::unique_ptr<resource::ResourceManager> m_resources;

	// Meshes to draw in the next frame
	std::vector<resource::Handle<resource::RenderMesh>> m_drawList;

	// Command buffers
	std::vector<std::unique_ptr<CommandBuffer>> m_commandBuffers;

	// Synchronization objects
	std::vector<VkSemaphore> m_imageAvailable;
	std::vector<VkSemaphore> m_renderFinished;
	std::vector<VkFence> m_inFlight;

	// Current frame index
	uint32_t m_currentFrame = 0;

	// Set when the swapchain must be recreated, at the beginning of the next frame
	bool m_swapchainOutdated = false;

	void create_command_buffers();
	void create_synchronization_objects();
	// Depends on the swapchain image count: must be recreated along with the swapchain.
	void create_render_finished_semaphores();

	// Recreates the swapchain and its dependent objects. Returns false if the surface is empty.
	bool recreate_swapchain();

	void record_command_buffer(CommandBuffer& command_buffer, uint32_t image_index);
	void record_draw_list(CommandBuffer& command_buffer);
};

} // namespace vk
} // namespace jdl
