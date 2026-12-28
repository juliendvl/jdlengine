#pragma once

#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "utils/non_copyable.hpp"

#include "handle.hpp"


namespace jdl
{
namespace resource
{

template <class T>
class ResourcePool : private utils::NonCopyable<ResourcePool<T>>
{
public:
	/**
	 * @brief Creates a resource.
	 * @param args The arguments forwarded to the resource constructor.
	 * @return The handle of the resource.
	 */
	template <class... Args>
	Handle<T> create(Args&&... args)
	{
		// Created first: the pool is left unchanged if the constructor throws.
		auto resource = std::make_unique<T>(std::forward<Args>(args)...);

		if (m_freeSlots.empty())
		{
			m_slots.push_back({ .resource = std::move(resource) });
			return { .index = static_cast<uint32_t>(m_slots.size() - 1), .generation = 0 };
		}

		uint32_t index = m_freeSlots.back();
		m_freeSlots.pop_back();

		Slot& slot = m_slots[index];
		slot.resource = std::move(resource);
		return { .index = index, .generation = slot.generation };
	}

	/**
	 * @brief Returns the resource, or nullptr if the handle is invalid.
	 *
	 * The pointer is valid until the resource is destroyed: store the handle instead.
	 */
	T* get(Handle<T> handle) const
	{
		if (handle.index >= m_slots.size()) {
			return nullptr;
		}
		const Slot& slot = m_slots[handle.index];
		return slot.generation == handle.generation ? slot.resource.get() : nullptr;
	}

	/**
	 * @brief Invalidates the handle. The resource is kept alive until collected.
	 * @param handle The handle of the resource.
	 * @param frame The frame being prepared, the last one which may use the resource.
	 * @return false if the handle is invalid.
	 */
	bool destroy(Handle<T> handle, uint64_t frame)
	{
		if (get(handle) == nullptr) {
			return false;
		}
		Slot& slot = m_slots[handle.index];
		m_retired.push_back({ .resource = std::move(slot.resource), .frame = frame });
		++slot.generation;
		m_freeSlots.push_back(handle.index);
		return true;
	}

	/**
	 * @brief Frees the destroyed resources which are no longer used by the GPU.
	 * @param completed_frame The last frame completed by the GPU.
	 */
	void collect(uint64_t completed_frame)
	{
		std::erase_if(m_retired, [completed_frame](const Retired& retired) {
			return retired.frame <= completed_frame;
		});
	}

private:
	struct Slot
	{
		std::unique_ptr<T> resource;
		uint32_t generation = 0;
	};

	// Destroyed resource, which may still be used by the frames in flight
	struct Retired
	{
		std::unique_ptr<T> resource;
		uint64_t frame = 0;
	};

	std::vector<Slot> m_slots;
	std::vector<uint32_t> m_freeSlots;
	std::vector<Retired> m_retired;
};

} // namespace resource
} // namespace jdl
