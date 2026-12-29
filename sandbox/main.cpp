#include <cstdlib>
#include <iostream>
#include <vector>

#include "core/application.hpp"
#include "core/vertex.hpp"

#include "resource/render_mesh.hpp"

#include "utils/logger.hpp"

using namespace jdl;


class Sandbox : public core::Application
{
    public:
        Sandbox(const char* name, int width, int height)
            : core::Application(name, width, height)
        {
            const glm::vec3 normal(0.0f, 0.0f, 1.0f);
            const std::vector<core::Vertex> vertices {
                { { 0.0f, -0.5f, 0.0f }, normal, { 0.5f, 0.0f } },
                { { 0.5f, 0.5f, 0.0f }, normal, { 1.0f, 1.0f } },
                { { -0.5f, 0.5f, 0.0f }, normal, { 0.0f, 1.0f } }
            };
            const std::vector<uint32_t> indices { 0, 1, 2 };

            m_triangle = GetRenderer().resources().create<resource::RenderMesh>(vertices, indices);
        }

    protected:
        void on_update() override { GetRenderer().submit(m_triangle); }

    private:
        resource::Handle<resource::RenderMesh> m_triangle;
};


int main()
{
    try
    {
        utils::Logger::Init();

        Sandbox application("JDLEngine", 800, 600);
        application.run();

        return EXIT_SUCCESS;
    }
    catch(const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
}
