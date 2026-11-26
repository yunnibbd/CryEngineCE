#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
template<typename TTag>
struct TGenerationHandle
{
	uint32_t index = 0;
	uint32_t generation = 0;

	bool IsValid() const { return generation != 0; }
	void Reset()
	{
		index = 0;
		generation = 0;
	}

	bool operator==(const TGenerationHandle& other) const
	{
		return index == other.index && generation == other.generation;
	}

	bool operator!=(const TGenerationHandle& other) const
	{
		return !(*this == other);
	}
};

struct SFairyGuiPackageTag;
struct SFairyGuiObjectTag;
struct SFairyGuiTransitionTag;
struct SFairyGuiListenerTag;
struct SFairyGuiEventSubscriptionTag;
struct SFairyGuiRenderSurfaceTag;
struct SFairyGuiRequestTag;

using SFairyGuiPackageHandle = TGenerationHandle<SFairyGuiPackageTag>;
using SFairyGuiObjectHandle = TGenerationHandle<SFairyGuiObjectTag>;
using SFairyGuiTransitionHandle = TGenerationHandle<SFairyGuiTransitionTag>;
using SFairyGuiListenerHandle = TGenerationHandle<SFairyGuiListenerTag>;
using SFairyGuiEventSubscriptionHandle = TGenerationHandle<SFairyGuiEventSubscriptionTag>;
using SFairyGuiRenderSurfaceHandle = TGenerationHandle<SFairyGuiRenderSurfaceTag>;
using SFairyGuiRequestHandle = TGenerationHandle<SFairyGuiRequestTag>;
}
