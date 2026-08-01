#pragma once

#include "MotionPath.h"
#include "TweenManager.h"
#include "../../Format/ByteBuffer.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI
{
class CGComponent;
class CGObject;
class CTransitionManager;

enum class ETransitionActionType : uint8_t
{
	XY,
	Size,
	Scale,
	Pivot,
	Alpha,
	Rotation,
	Color,
	Animation,
	Visible,
	Sound,
	Transition,
	Shake,
	ColorFilter,
	Skew,
	Text,
	Icon
};

class CTransition
{
public:
	explicit CTransition(CGComponent& owner);
	~CTransition();

	Format::TResult<void> Setup(const Format::FBufferView& data,
		const Format::FPackageData& packageData);
	const std::string& Name() const { return m_name; }
	SFairyGuiTransitionHandle Play(uint32_t repeatCount = 1, float delay = 0.0f);
	void Stop(SFairyGuiTransitionHandle handle);
	void StopAll();
	void StartAutoPlay();
	float Duration() const { return m_totalDuration; }

private:
	friend class CTransitionManager;
	struct FValue
	{
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 0.0f;
		int32_t integer = 0;
		bool first = false;
		bool second = false;
		bool percent = false;
		uint32_t color = 0xffffffffu;
		std::string text;
	};
	struct FTweenConfig
	{
		float duration = 0.0f;
		EEaseType ease = EEaseType::QuadOut;
		int32_t repeat = 0;
		bool yoyo = false;
		std::string endLabel;
		FValue start;
		FValue end;
		CMotionPath path;
		bool hasPath = false;
	};
	struct FItem
	{
		ETransitionActionType type = ETransitionActionType::XY;
		float time = 0.0f;
		SFairyGuiObjectHandle target;
		std::string label;
		bool hasTween = false;
		FTweenConfig tween;
		FValue value;
	};

	Format::TResult<void> DecodeValue(Format::CByteBuffer& buffer,
		ETransitionActionType type, FValue& value, int32_t packageVersion);
	CGObject* ResolveTarget(const FItem& item) const;
	bool BuildTweenSpec(const FItem& item, FTweenSpec& outSpec) const;
	void ApplyValue(CGObject& target, ETransitionActionType type, const FValue& value);
	void ScheduleCycle(SFairyGuiTransitionHandle handle, float delay = 0.0f);
	void ApplyItem(SFairyGuiTransitionHandle handle, size_t itemIndex);
	void ApplyCustomTween(SFairyGuiTransitionHandle handle, size_t itemIndex,
		const FTweenValue& value);
	void CancelTweens(SFairyGuiTransitionHandle handle);
	void OnPlayEnded(SFairyGuiTransitionHandle handle);
	static uint64_t HandleKey(SFairyGuiTransitionHandle handle);

	CGComponent& m_owner;
	std::string m_name;
	int32_t m_options = 0;
	bool m_autoPlay = false;
	int32_t m_autoPlayTimes = 1;
	float m_autoPlayDelay = 0.0f;
	float m_totalDuration = 0.0f;
	bool m_hasInfiniteTween = false;
	FVec2 m_ownerBase;
	std::vector<FItem> m_items;
	std::unordered_map<uint64_t, std::vector<STweenHandle>> m_playTweens;
};
}
