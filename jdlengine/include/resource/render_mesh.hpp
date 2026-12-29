#pragma once

#include <cstdint>
#include <span>

#include "core/vertex.hpp"

#include "utils/non_copyable.hpp"

#include "vk/vk_buffers.hpp"
#include "vk/vk_device.hpp"


namespace jdl
{
namespace resource
{

class RenderMesh : private utils::NonCopyable<RenderMesh>
{
public:
	/**
	 * @brief Creates a mesh and uploads its geometry, which cannot be modified afterwards.
	 * @param device The device the mesh is created for. It must outlive the mesh.
	 * @param vertices The mesh vertices. Must not be empty.
	 * @param indices The mesh indices. Must not be empty.
	 */
	RenderMesh(
		const vk::Device& device,
		std::span<const core::Vertex> vertices,
		std::span<const uint32_t> indices
	);

	/**
	 * @brief Returns the vertex buffer.
	 */
	const vk::VertexBuffer& vertex_buffer() const { return m_vertexBuffer; }

	/**
	 * @brief Returns the index buffer.
	 */
	const vk::IndexBuffer& index_buffer() const { return m_indexBuffer; }

private:
	vk::VertexBuffer m_vertexBuffer;
	vk::IndexBuffer m_indexBuffer;
};

} // namespace resource
} // namespace jdl
