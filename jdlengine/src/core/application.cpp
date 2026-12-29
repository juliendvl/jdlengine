#include "core/application.hpp"

#include "utils/logger.hpp"


namespace jdl
{
namespace core
{

Application* Application::s_Application = nullptr;

Application::Application(std::string name, int width, int height)
    : m_name(std::move(name))
{
    if (s_Application != nullptr) {
        JDL_FATAL("The application has already been created");
    }
    s_Application = this;

    m_window = std::make_unique<Window>(m_name.c_str(), width, height);
    JDL_INFO("Created application window");

    m_renderer = std::make_unique<vk::Renderer>(*m_window);
    JDL_INFO("Created Vulkan renderer");

    m_window->set_event_callback([this](const Event& event) { on_event(event); });
}

Application::~Application()
{
    // The renderer uses the window surface: destroy it first.
    m_renderer.reset();
    m_window.reset();
    s_Application = nullptr;
}

void Application::run()
{
    while (m_window->is_running())
    {
        // No swapchain can be created for an empty framebuffer: wait until the window is restored.
        if (m_minimized)
        {
            m_window->wait_events();
            continue;
        }

        m_window->poll_events();
        on_update();
        m_renderer->draw_frame();
    }
}

void Application::on_event(const Event& event)
{
    switch (event.type())
    {
        case EventType::eResize:
            on_resize(static_cast<const ResizeEvent&>(event));
            break;
    }
}

void Application::on_resize(const ResizeEvent& event)
{
    Size size = event.size();
    JDL_DEBUG("Framebuffer resized to {}x{}", size.width, size.height);

    m_minimized = size.width == 0 || size.height == 0;
    if (!m_minimized) {
        m_renderer->on_resize(event);
    }
}

} // namespace core
} // namespace jdl
