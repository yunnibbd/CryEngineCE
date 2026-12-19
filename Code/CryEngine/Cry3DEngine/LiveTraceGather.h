#pragma once

#if CRY_PLATFORM_WINDOWS
#include <atomic>
namespace LiveTraceGather
{
// Cull jobs can outlive the main-thread setup for a view. Never consult
// the console from a worker or reuse the radius for another primary frame.
extern std::atomic<uint64> region;

inline void Begin(const SRenderingPassInfo& pass)
{
	const ICVar* mode = gEnv->pConsole->GetCVar("r_PathTracing");
	const int tracing = mode ? mode->GetIVal() : 0;
	const bool supported = (tracing == 5 && gEnv->pRenderer->GetRenderType() == ERenderType::Vulkan) ||
		(tracing == 7 && gEnv->pRenderer->GetRenderType() == ERenderType::Direct3D11);
	const ICVar* cvar = supported ? gEnv->pConsole->GetCVar("r_PathTracingNeighborhood") : nullptr;
	const int radius = cvar ? clamp_tpl(cvar->GetIVal(), 0, 128) : 0;
	region.store(radius ? (uint64(uint32(pass.GetMainFrameID())) << 32) | uint32(radius * radius) : 0, std::memory_order_relaxed);
}
}
#endif

namespace LiveTraceGather
{
inline bool Includes(const SRenderingPassInfo& pass, const AABB& bounds)
{
#if CRY_PLATFORM_WINDOWS
	const uint64 state = region.load(std::memory_order_relaxed);
	return state && uint32(state >> 32) == uint32(pass.GetMainFrameID()) && pass.IsGeneralPass() &&
		Distance::Point_AABBSq(pass.GetCamera().GetPosition(), bounds) <= float(uint32(state));
#else
	return false;
#endif
}
}
