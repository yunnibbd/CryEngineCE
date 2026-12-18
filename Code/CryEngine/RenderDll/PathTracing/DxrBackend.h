#pragma once
#include <CryRenderer/IPathTracer.h>
#include <atomic>
#include <functional>

namespace CryPathTracing
{
bool SupportsDXR();
// A single snapshot and its entire D3D12 queue are owned by the sampling
// thread. No CryRenderer resources are shared between graphics APIs.
bool RenderDXR(const Scene&, const Settings&, const std::atomic<bool>& stop,
               std::atomic<Device>& device, const std::function<void(Image&&)>& publish);
}
