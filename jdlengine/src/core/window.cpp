#include "core/window.hpp"

// GLFW_INCLUDE_VULKAN (set by CMake) exposes the GLFW Vulkan helpers.
#include <GLFW/glfw3.h>

#include "utils/logger.hpp"


namespace jdl
{
namespace core
{

Window* Window::s_Window = nullptr;

Window::Window(const char* title, int width, int height)
{
	if (s_Window != nullptr) {
		JDL_FATAL("The window has already been created");
	}
	s_Window = this;

	glfwSetErrorCallback(
		[](int error, const char* description) {
			JDL_ERROR("GLFW {}: {}", error, description);
		}
	);

	int status = glfwInit();
	if (status == GLFW_FALSE) {
		JDL_FATAL("Failed to initialize GLFW");
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

	m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);
	if (m_window == nullptr) {
		JDL_FATAL("Failed to create the GLFW window");
	}

	// Lets the GLFW callbacks retrieve the window.
	glfwSetWindowUserPointer(m_window, this);

	glfwSetFramebufferSizeCallback(m_window,
		[](GLFWwindow* window, int width, int height) {
			auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
			self->emit(ResizeEvent(Size(width, height)));
		}
	);
}

Window::~Window()
{
	glfwDestroyWindow(m_window);
	glfwTerminate();
	s_Window = nullptr;
}

bool Window::is_running() const
{
	return glfwWindowShouldClose(m_window) == GLFW_FALSE;
}

void Window::poll_events() const
{
	glfwPollEvents();
}

void Window::wait_events() const
{
	glfwWaitEvents();
}

Size Window::screen_size() const
{
	Size size;
	glfwGetWindowSize(m_window, &size.width, &size.height);
	return size;
}

Size Window::framebuffer_size() const
{
	Size size;
	glfwGetFramebufferSize(m_window, &size.width, &size.height);
	return size;
}

VkSurfaceKHR Window::create_surface(VkInstance instance) const
{
	VkSurfaceKHR surface = VK_NULL_HANDLE;

	VkResult result = glfwCreateWindowSurface(instance, m_window, nullptr, &surface);
	if (result != VK_SUCCESS) {
		JDL_FATAL("Failed to create the window surface (VkResult {})",
			static_cast<int>(result));
	}
	return surface;
}

void Window::emit(const Event& event) const
{
	if (m_eventCallback) {
		m_eventCallback(event);
	}
}

std::vector<const char*> Window::GetInstanceExtensions()
{
	uint32_t nb_extensions;

	const char** extensions = glfwGetRequiredInstanceExtensions(&nb_extensions);
	return std::vector<const char*>(extensions, extensions + nb_extensions);
}

} // namespace core
} // namespace jdl
