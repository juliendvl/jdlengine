#pragma once

#include "utils/non_copyable.hpp"

#include "vk_common.hpp"
#include "vk_device.hpp"


namespace jdl
{
namespace vk
{

class Buffer : private utils::NonCopyable<Buffer>
{
public:
	/**
	 * @brief Creates a buffer and allocates its memory.
	 * @param device The device the buffer is created for.
	 * @param size The buffer size in bytes.
	 * @param usage The buffer usage flags.
	 * @param memory_properties The required memory properties.
	 */
	Buffer(
		const Device& device,
		VkDeviceSize size,
		VkBufferUsageFlags usage,
		VkMemoryPropertyFlags memory_properties
	);

	/**
	 * @brief Destroys the buffer and frees its memory.
	 */
	~Buffer();

	/**
	 * @brief Returns the buffer size in bytes.
	 */
	VkDeviceSize size() const { return m_size; }

	/**
	 * @brief Returns the buffer handle.
	 */
	VkBuffer handle() const { return m_buffer; }

	/**
	 * @brief Copies data to the buffer, whose memory must be host visible.
	 * @param data The data to copy.
	 * @param size The number of bytes to copy (0: up to the end of the buffer).
	 * @param offset The destination offset in bytes.
	 * @return false if the data cannot be written.
	 */
	bool set_data(const void* data, VkDeviceSize size = 0, VkDeviceSize offset = 0);

private:
	const Device& m_device;

	// Buffer size in bytes
	VkDeviceSize m_size = 0;

	// Properties of the memory type actually backing the buffer
	VkMemoryPropertyFlags m_memoryProperties = 0;

	// Vulkan objects
	VK_ATTR(VkBuffer, m_buffer);
	VK_ATTR(VkDeviceMemory, m_deviceMemory);

	void create_buffer(VkBufferUsageFlags usage);
	void allocate_memory(VkMemoryPropertyFlags memory_properties);
};


class StagedBuffer : private utils::NonCopyable<StagedBuffer>
{
public:
	/**
	 * @brief Creates a device local buffer, along with the staging buffer used to fill it.
	 * @param device The device the buffers are created for.
	 * @param size The buffer size in bytes.
	 * @param usage The device buffer usage flags.
	 */
	StagedBuffer(const Device& device, VkDeviceSize size, VkBufferUsageFlags usage);

	/**
	 * @brief Destroys both buffers.
	 */
	virtual ~StagedBuffer();

	/**
	 * @brief Returns the buffer size in bytes.
	 */
	VkDeviceSize size() const { return m_deviceBuffer.size(); }

	/**
	 * @brief Returns the device buffer handle.
	 */
	VkBuffer handle() const { return m_deviceBuffer.handle(); }

	/**
	 * @brief Copies data to the device buffer, and waits for the transfer to complete.
	 * @param data The data to copy.
	 * @param size The number of bytes to copy (0: up to the end of the buffer).
	 * @param offset The destination offset in bytes.
	 * @return false if the data cannot be written.
	 */
	bool set_data(const void* data, VkDeviceSize size = 0, VkDeviceSize offset = 0);

private:
	const Device& m_device;

	Buffer m_stagingBuffer;
	Buffer m_deviceBuffer;

	void copy_to_device(VkDeviceSize size, VkDeviceSize offset);
};


class VertexBuffer : public StagedBuffer
{
public:
	/**
	 * @brief Creates a vertex buffer.
	 * @param device The device the buffer is created for.
	 * @param size The buffer size in bytes.
	 */
	VertexBuffer(const Device& device, VkDeviceSize size);
};


class IndexBuffer : public StagedBuffer
{
public:
	/**
	 * @brief Creates an index buffer.
	 * @param device The device the buffer is created for.
	 * @param index_count The number of indices (not bytes) the buffer can hold.
	 * @param index_type The type of the indices (16 or 32 bits).
	 */
	IndexBuffer(
		const Device& device, uint32_t index_count, VkIndexType index_type = VK_INDEX_TYPE_UINT32
	);

	/**
	 * @brief Returns the type of the indices.
	 */
	VkIndexType index_type() const { return m_indexType; }

	/**
	 * @brief Returns the number of indices the buffer can hold.
	 */
	uint32_t index_count() const { return m_indexCount; }

private:
	uint32_t m_indexCount;
	VkIndexType m_indexType;
};

} // namespace vk
} // namespace jdl
