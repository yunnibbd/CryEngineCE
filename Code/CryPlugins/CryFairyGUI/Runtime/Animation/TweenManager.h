#pragma once

#include "Ease.h"
#include "../../Interface/FairyGuiHandles.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace Cry::FairyGUI
{
class CUIContext;

struct STweenTag;
using STweenHandle = TGenerationHandle<STweenTag>;

enum class ETweenProperty : uint8_t
{
	None,
	XY,
	Size,
	Scale,
	Pivot,
	Skew,
	Alpha,
	Rotation,
	Color
};

struct FTweenValue
{
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float w = 0.0f;
};

struct FTweenSpec
{
	SFairyGuiObjectHandle target;
	ETweenProperty property = ETweenProperty::None;
	FTweenValue from;
	FTweenValue to;
	float duration = 0.0f;
	float delay = 0.0f;
	EEaseType ease = EEaseType::QuadOut;
	float easeOvershootOrAmplitude = 1.70158f;
	float easePeriod = 0.0f;
	int32_t repeat = 0;
	bool yoyo = false;
	bool snapping = false;
	std::function<void(STweenHandle)> onStart;
	std::function<void(STweenHandle, const FTweenValue&)> onUpdate;
	std::function<void(STweenHandle)> onComplete;
};

class CTweenManager
{
public:
	explicit CTweenManager(CUIContext& context) : m_context(context) {}
	STweenHandle Add(FTweenSpec spec);
	bool Kill(STweenHandle handle, bool complete = false);
	void KillTarget(SFairyGuiObjectHandle target, ETweenProperty property = ETweenProperty::None,
		bool complete = false);
	bool IsActive(STweenHandle handle) const;
	void Update(float deltaTime);
	void Clear();
	size_t ActiveCount() const;

private:
	struct FSlot
	{
		FTweenSpec spec;
		float elapsed = 0.0f;
		uint32_t generation = 1;
		bool active = false;
		bool started = false;
	};

	bool Resolve(STweenHandle handle, size_t& outIndex) const;
	FTweenValue ValueAt(const FSlot& slot, bool forceComplete = false) const;
	bool Apply(FSlot& slot, STweenHandle handle, const FTweenValue& value);
	void Complete(size_t index, bool invokeCallback);
	static uint32_t NextGeneration(uint32_t generation);

	CUIContext& m_context;
	std::vector<FSlot> m_slots;
	bool m_updating = false;
};
}
