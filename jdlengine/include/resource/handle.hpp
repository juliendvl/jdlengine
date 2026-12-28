#pragma once

#include <cstdint>
#include <limits>


namespace jdl
{
namespace resource
{

/**
 * @brief Lightweight reference to a resource of type T owned by a ResourcePool.
 *
 * A default constructed handle never refers to any resource.
 */
template <class T>
struct Handle
{
	// Slot index in the pool
	uint32_t index = std::numeric_limits<uint32_t>::max();
	// Slot generation, to detect the handles whose resource has been destroyed
	uint32_t generation = 0;

	bool operator==(const Handle&) const = default;
};

} // namespace resource
} // namespace jdl
