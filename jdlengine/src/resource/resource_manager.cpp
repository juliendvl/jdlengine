#include "resource/resource_manager.hpp"
#include "resource/render_mesh.hpp"


namespace jdl
{
namespace resource
{

ResourceManager::ResourceManager(const vk::Device& device, uint32_t frames_in_flight)
	: m_device(device)
	, m_framesInFlight(frames_in_flight)
{}

ResourceManager::~ResourceManager() = default;

void ResourceManager::collect()
{
	// The frame using the same fence as the current one is the last known to be completed.
	if (m_frame < m_framesInFlight) {
		return;
	}
	uint64_t completed_frame = m_frame - m_framesInFlight;

	std::apply(
		[completed_frame](auto&... pools) { (pools.collect(completed_frame), ...); }, m_pools
	);
}

} // namespace resource
} // namespace jdl
