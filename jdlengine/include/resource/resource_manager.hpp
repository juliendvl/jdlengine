#pragma once

#include <cstdint>
#include <tuple>
#include <utility>

#include "utils/non_copyable.hpp"

#include "vk/vk_device.hpp"

#include "handle.hpp"
#include "resource_pool.hpp"


namespace jdl
{
namespace resource
{

class RenderMesh;

class ResourceManager : private utils::NonCopyable<ResourceManager>
{
public:
	/**
	 * @brief Creates the resource manager.
	 * @param device The device the resources are created for. It must outlive the manager.
	 * @param frames_in_flight The maximum number of frames in flight.
	 */
	ResourceManager(const vk::Device& device, uint32_t frames_in_flight);

	/**
	 * @brief Destroys all the resources. The device must be idle.
	 */
	~ResourceManager();

	/**
	 * @brief Creates a resource of type T.
	 * @param args The arguments forwarded to the T constructor, after the device.
	 * @return The handle of the resource.
	 */
	template <class T, class... Args>
	Handle<T> create(Args&&... args)
	{
		return pool<T>().create(m_device, std::forward<Args>(args)...);
	}

	/**
	 * @brief Returns the resource, or nullptr if the handle is invalid.
	 *
	 * The pointer is valid until the resource is destroyed: store the handle instead.
	 */
	template <class T>
	T* get(Handle<T> handle) const
	{
		return std::get<ResourcePool<T>>(m_pools).get(handle);
	}

	/**
	 * @brief Invalidates the handle. The resource is freed once the GPU no longer uses it.
	 * @return false if the handle is invalid.
	 */
	template <class T>
	bool destroy(Handle<T> handle)
	{
		return pool<T>().destroy(handle, m_frame);
	}

	/**
	 * @brief Frees the destroyed resources which are no longer used by the GPU.
	 *
	 * Must be called after waiting for the fence of the frame to prepare.
	 */
	void collect();

	/**
	 * @brief Notifies the manager that the current frame has been submitted.
	 */
	void on_frame_submitted() { ++m_frame; }

private:
	// One pool for each resource type: add the new types here, e.g. ResourcePool<Mesh>.
	using Pools = std::tuple<ResourcePool<RenderMesh>>;

	const vk::Device& m_device;
	uint32_t m_framesInFlight;

	// Index of the frame being prepared
	uint64_t m_frame = 0;

	Pools m_pools;

	template <class T>
	ResourcePool<T>& pool() { return std::get<ResourcePool<T>>(m_pools); }
};

} // namespace resource
} // namespace jdl
