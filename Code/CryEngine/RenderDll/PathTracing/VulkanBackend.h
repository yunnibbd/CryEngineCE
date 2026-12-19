#pragma once
#include <CryRenderer/IPathTracer.h>
#include <atomic>
#include <functional>

namespace CryPathTracing
{
bool SupportsRayQuery(bool& nrd);
bool SupportsVulkanCompute();
bool RenderVulkan(const Scene&, const Settings&, const std::atomic<bool>& stop,
                  std::atomic<Device>& device, const std::function<void(Image&&)>& publish,
                  const uint8_t* uuid, VulkanStats& stats);
}
