#include "resource/render_mesh.hpp"

#include "utils/logger.hpp"


namespace jdl
{
namespace resource
{

RenderMesh::RenderMesh(
	const vk::Device& device,
	std::span<const core::Vertex> vertices,
	std::span<const uint32_t> indices
)
	: m_vertexBuffer(device, vertices.size_bytes())
	, m_indexBuffer(device, static_cast<uint32_t>(indices.size()))
{
	if (!m_vertexBuffer.set_data(vertices.data()) || !m_indexBuffer.set_data(indices.data())) {
		JDL_FATAL("Failed to upload the mesh geometry");
	}
}

} // namespace resource
} // namespace jdl
