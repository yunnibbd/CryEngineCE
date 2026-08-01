#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
enum class EEaseType : uint8_t
{
	Linear,
	SineIn,
	SineOut,
	SineInOut,
	QuadIn,
	QuadOut,
	QuadInOut,
	CubicIn,
	CubicOut,
	CubicInOut,
	QuartIn,
	QuartOut,
	QuartInOut,
	QuintIn,
	QuintOut,
	QuintInOut,
	ExpoIn,
	ExpoOut,
	ExpoInOut,
	CircIn,
	CircOut,
	CircInOut,
	ElasticIn,
	ElasticOut,
	ElasticInOut,
	BackIn,
	BackOut,
	BackInOut,
	BounceIn,
	BounceOut,
	BounceInOut,
	Custom
};

float EvaluateEase(EEaseType type, float normalizedTime,
	float overshootOrAmplitude = 1.70158f, float period = 0.0f);
}
