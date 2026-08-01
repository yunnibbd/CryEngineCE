#pragma once

#include "../../Format/ByteBuffer.h"
#include "../../Format/PackageData.h"
#include "../../Format/Result.h"
#include "../Animation/TweenManager.h"

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI
{
class CController;
class CGObject;

class CGear
{
public:
	CGear(CGObject& owner, uint8_t type);
	~CGear();

	Format::TResult<void> Setup(Format::CByteBuffer& buffer,
		const Format::FPackageData& packageData);
	void Apply();
	bool UsesController(const CController& controller) const { return m_pController == &controller; }
	uint8_t Type() const { return m_type; }

private:
	struct FState
	{
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 0.0f;
		uint32_t color = 0xffffffffu;
		uint32_t outlineColor = 0;
		int32_t integer = 0;
		bool first = false;
		bool second = false;
		std::string text;
	};

	void InitializeDefault();
	Format::TResult<void> ReadState(Format::CByteBuffer& buffer, FState& state);
	const FState& CurrentState() const;
	void ApplyVisibility();
	void KillTweens();
	void AddTween(ETweenProperty property, const FTweenValue& from,
		const FTweenValue& to);
	void OnTweenComplete(STweenHandle handle);

	CGObject& m_owner;
	CController* m_pController = nullptr;
	uint8_t m_type = 0;
	FState m_default;
	std::unordered_map<std::string, FState> m_states;
	std::vector<std::string> m_pages;
	bool m_positionsInPercent = false;
	bool m_tweenEnabled = false;
	uint8_t m_easeType = 5;
	float m_tweenDuration = 0.3f;
	float m_tweenDelay = 0.0f;
	uint8_t m_displayCondition = 0;
	std::vector<STweenHandle> m_activeTweens;
	uint32_t m_displayLockToken = 0;
};
}
