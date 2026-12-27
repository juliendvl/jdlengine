#include "vk/vk_buffers.hpp"

#include <cassert>
#include <cstddef>
#include <cstring>
#include <optional>

#include "utils/logger.hpp"

#include "vk/vk_command_buffer.hpp"
#include "vk/vk_command_pool.hpp"


namespace jdl
{
namespace vk
{

namespace
{

VkDeviceSize GetIndexSize(VkIndexType index_type)
{
	return index_type == VK_INDEX_TYPE_UINT16 ? sizeof(uint16_t) : sizeof(uint32_t);
}

} // namespace


// --- Buffer CLASS ---

Buffer::Buffer(
	const Device& device,
	VkDeviceSize size,
	VkBufferUsageFlags usage,
	VkMemoryPropertyFlags memory_properties
)
	: m_device(device)
{
	assert(size > 0 && "Buffer size must be > 0");
	m_size = size;

	create_buffer(usage);
	allocate_memory(memory_properties);
}

Buffer::~Buffer()
{
	VkDevice device = m_device.device();

	vkDestroyBuffer(device, m_buffer, nullptr);
	vkFreeMemory(device, m_deviceMemory, nullptr);
}

bool Buffer::set_data(const void* data, VkDeviceSize size, VkDeviceSize offset)
{
	VkDevice device = m_device.device();

	if ((m_memoryProperties & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) == 0)
	{
		JDL_ERROR("Cannot write to the buffer: its memory is not host visible");
		return false;
	}

	if (size == 0 && offset < m_size) {
		size = m_size - offset;
	}
	// Written this way so that offset + size cannot overflow.
	if (offset > m_size || size > m_size - offset)
	{
		JDL_ERROR(
			"Cannot write {} bytes at offset {}: the buffer size is {} bytes",
			size, offset, m_size
		);
		return false;
	}

	// Nothing to copy (offset at the end of the buffer).
	if (size == 0) {
		return true;
	}

	// The whole allocation is mapped, so that the flushed range always satisfies the
	// nonCoherentAtomSize alignment rules.
	void* ptr = nullptr;
	VK_CHECK(vkMapMemory(device, m_deviceMemory, 0, VK_WHOLE_SIZE, 0, &ptr));

	std::memcpy(static_cast<std::byte*>(ptr) + offset, data, size);

	if ((m_memoryProperties & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) == 0)
	{
		VkMappedMemoryRange range {
			.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
			.memory = m_deviceMemory,
			.offset = 0,
			.size = VK_WHOLE_SIZE
		};
		VK_CHECK(vkFlushMappedMemoryRanges(device, 1, &range));
	}
	vkUnmapMemory(device, m_deviceMemory);

	return true;
}

void Buffer::create_buffer(VkBufferUsageFlags usage)
{
	VkBufferCreateInfo create_info {
		.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
		.size = m_size,
		.usage = usage,
		.sharingMode = VK_SHARING_MODE_EXCLUSIVE
	};
	VK_CHECK(vkCreateBuffer(m_device.device(), &create_info, nullptr, &m_buffer));
}

void Buffer::allocate_memory(VkMemoryPropertyFlags memory_properties)
{
	VkDevice device = m_device.device();

	VkMemoryRequirements requirements;
	vkGetBufferMemoryRequirements(device, m_buffer, &requirements);

	VkPhysicalDeviceMemoryProperties properties;
	vkGetPhysicalDeviceMemoryProperties(m_device.physical_device(), &properties);

	std::optional<uint32_t> index;
	for (uint32_t i = 0; i < properties.memoryTypeCount; ++i)
	{
		bool compatible = (requirements.memoryTypeBits & (1u << i)) != 0;
		bool matches_properties = (
			(properties.memoryTypes[i].propertyFlags & memory_properties) == memory_properties
		);

		if (compatible && matches_properties)
		{
			index = i;
			break;
		}
	}
	if (!index.has_value()) {
		JDL_FATAL("Cannot find a suitable memory type for the buffer");
	}
	m_memoryProperties = properties.memoryTypes[*index].propertyFlags;

	VkMemoryAllocateInfo alloc_info {
		.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
		.allocationSize = requirements.size,
		.memoryTypeIndex = *index
	};
	VK_CHECK(vkAllocateMemory(device, &alloc_info, nullptr, &m_deviceMemory));
	VK_CHECK(vkBindBufferMemory(device, m_buffer, m_deviceMemory, 0));
}


// --- StagedBuffer CLASS ---

StagedBuffer::StagedBuffer(const Device& device, VkDeviceSize size, VkBufferUsageFlags usage)
	: m_device(device)
	, m_stagingBuffer(
		device, size,
		VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
	)
	, m_deviceBuffer(
		device, size,
		VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage,
		VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
	)
{}

StagedBuffer::~StagedBuffer() = default;

bool StagedBuffer::set_data(const void* data, VkDeviceSize size, VkDeviceSize offset)
{
	// Also validates the range to write.
	if (!m_stagingBuffer.set_data(data, size, offset)) {
		return false;
	}

	if (size == 0) {
		size = m_deviceBuffer.size() - offset;
	}
	if (size > 0) {
		copy_to_device(size, offset);
	}
	return true;
}

void StagedBuffer::copy_to_device(VkDeviceSize size, VkDeviceSize offset)
{
	VkDevice device = m_device.device();

	CommandPool command_pool(
		m_device, m_device.queue_family_indices().graphics, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT
	);
	CommandBuffer command_buffer(m_device, command_pool);

	// Record the copy
	command_buffer.begin(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

	VkMemoryBarrier2 barrier {
		.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
		.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
		.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
		.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT,
		.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT
	};
	VkDependencyInfo dependency_info {
		.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
		.memoryBarrierCount = 1,
		.pMemoryBarriers = &barrier
	};
	// The frames in flight may still be using the device buffer.
	vkCmdPipelineBarrier2(command_buffer.handle(), &dependency_info);

	VkBufferCopy region {
		.srcOffset = offset,
		.dstOffset = offset,
		.size = size
	};
	vkCmdCopyBuffer(
		command_buffer.handle(), m_stagingBuffer.handle(), m_deviceBuffer.handle(), 1, &region
	);

	// Make the new content visible to the next submissions, whatever the buffer usage.
	barrier.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
	barrier.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
	barrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
	barrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
	vkCmdPipelineBarrier2(command_buffer.handle(), &dependency_info);

	command_buffer.end();

	// Submit the copy, then wait for its completion
	VkFenceCreateInfo fence_info {
		.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO
	};
	VkFence fence = VK_NULL_HANDLE;
	VK_CHECK(vkCreateFence(device, &fence_info, nullptr, &fence));

	VkCommandBufferSubmitInfo command_buffer_info {
		.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
		.commandBuffer = command_buffer.handle()
	};
	VkSubmitInfo2 submit_info {
		.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
		.commandBufferInfoCount = 1,
		.pCommandBufferInfos = &command_buffer_info
	};
	VK_CHECK(vkQueueSubmit2(m_device.graphics_queue(), 1, &submit_info, fence));
	VK_CHECK(vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX));

	vkDestroyFence(device, fence, nullptr);
}


// --- VertexBuffer CLASS ---

VertexBuffer::VertexBuffer(const Device& device, VkDeviceSize size)
	: StagedBuffer(device, size, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
{}


// --- IndexBuffer CLASS ---

IndexBuffer::IndexBuffer(const Device& device, uint32_t index_count, VkIndexType index_type)
	: StagedBuffer(device, index_count * GetIndexSize(index_type), VK_BUFFER_USAGE_INDEX_BUFFER_BIT)
	, m_indexCount(index_count)
	, m_indexType(index_type)
{
	assert(
		(index_type == VK_INDEX_TYPE_UINT16 || index_type == VK_INDEX_TYPE_UINT32)
		&& "Index type must be UINT16 or UINT32"
	);
}

} // namespace vk
} // namespace jdl
