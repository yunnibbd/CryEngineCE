#include "Ease.h"

#include <algorithm>
#include <cmath>

namespace Cry::FairyGUI
{
namespace
{
constexpr float Pi = 3.14159265358979323846f;

float BounceOut(float time)
{
	if (time < 1.0f / 2.75f) return 7.5625f * time * time;
	if (time < 2.0f / 2.75f)
	{
		time -= 1.5f / 2.75f;
		return 7.5625f * time * time + 0.75f;
	}
	if (time < 2.5f / 2.75f)
	{
		time -= 2.25f / 2.75f;
		return 7.5625f * time * time + 0.9375f;
	}
	time -= 2.625f / 2.75f;
	return 7.5625f * time * time + 0.984375f;
}

float BounceIn(float time)
{
	return 1.0f - BounceOut(1.0f - time);
}
}

float EvaluateEase(EEaseType type, float time, float amplitude, float period)
{
	time = std::max(0.0f, std::min(time, 1.0f));
	switch (type)
	{
	case EEaseType::Linear: return time;
	case EEaseType::SineIn: return 1.0f - std::cos(time * Pi * 0.5f);
	case EEaseType::SineOut: return std::sin(time * Pi * 0.5f);
	case EEaseType::SineInOut: return -0.5f * (std::cos(Pi * time) - 1.0f);
	case EEaseType::QuadIn: return time * time;
	case EEaseType::QuadOut: return -time * (time - 2.0f);
	case EEaseType::QuadInOut:
		time *= 2.0f;
		if (time < 1.0f) return 0.5f * time * time;
		time -= 1.0f;
		return -0.5f * (time * (time - 2.0f) - 1.0f);
	case EEaseType::CubicIn: return time * time * time;
	case EEaseType::CubicOut:
		time -= 1.0f;
		return time * time * time + 1.0f;
	case EEaseType::CubicInOut:
		time *= 2.0f;
		if (time < 1.0f) return 0.5f * time * time * time;
		time -= 2.0f;
		return 0.5f * (time * time * time + 2.0f);
	case EEaseType::QuartIn: return time * time * time * time;
	case EEaseType::QuartOut:
		time -= 1.0f;
		return 1.0f - time * time * time * time;
	case EEaseType::QuartInOut:
		time *= 2.0f;
		if (time < 1.0f) return 0.5f * time * time * time * time;
		time -= 2.0f;
		return -0.5f * (time * time * time * time - 2.0f);
	case EEaseType::QuintIn: return time * time * time * time * time;
	case EEaseType::QuintOut:
		time -= 1.0f;
		return time * time * time * time * time + 1.0f;
	case EEaseType::QuintInOut:
		time *= 2.0f;
		if (time < 1.0f) return 0.5f * time * time * time * time * time;
		time -= 2.0f;
		return 0.5f * (time * time * time * time * time + 2.0f);
	case EEaseType::ExpoIn: return time == 0.0f ? 0.0f : std::pow(2.0f, 10.0f * (time - 1.0f));
	case EEaseType::ExpoOut: return time == 1.0f ? 1.0f : 1.0f - std::pow(2.0f, -10.0f * time);
	case EEaseType::ExpoInOut:
		if (time == 0.0f || time == 1.0f) return time;
		time *= 2.0f;
		if (time < 1.0f) return 0.5f * std::pow(2.0f, 10.0f * (time - 1.0f));
		return 0.5f * (2.0f - std::pow(2.0f, -10.0f * (time - 1.0f)));
	case EEaseType::CircIn: return 1.0f - std::sqrt(std::max(0.0f, 1.0f - time * time));
	case EEaseType::CircOut:
		time -= 1.0f;
		return std::sqrt(std::max(0.0f, 1.0f - time * time));
	case EEaseType::CircInOut:
		time *= 2.0f;
		if (time < 1.0f) return -0.5f * (std::sqrt(std::max(0.0f, 1.0f - time * time)) - 1.0f);
		time -= 2.0f;
		return 0.5f * (std::sqrt(std::max(0.0f, 1.0f - time * time)) + 1.0f);
	case EEaseType::ElasticIn:
	case EEaseType::ElasticOut:
	case EEaseType::ElasticInOut:
	{
		if (time == 0.0f || time == 1.0f) return time;
		const bool inOut = type == EEaseType::ElasticInOut;
		const float durationScale = inOut ? 1.5f : 1.0f;
		if (period <= 0.0f) period = 0.3f * durationScale;
		float shift;
		if (amplitude < 1.0f)
		{
			amplitude = 1.0f;
			shift = period * 0.25f;
		}
		else shift = period / (2.0f * Pi) * std::asin(1.0f / amplitude);
		if (type == EEaseType::ElasticIn)
		{
			time -= 1.0f;
			return -amplitude * std::pow(2.0f, 10.0f * time)
				* std::sin((time - shift) * 2.0f * Pi / period);
		}
		if (type == EEaseType::ElasticOut)
		{
			return amplitude * std::pow(2.0f, -10.0f * time)
				* std::sin((time - shift) * 2.0f * Pi / period) + 1.0f;
		}
		time *= 2.0f;
		if (time < 1.0f)
		{
			time -= 1.0f;
			return -0.5f * amplitude * std::pow(2.0f, 10.0f * time)
				* std::sin((time - shift) * 2.0f * Pi / period);
		}
		time -= 1.0f;
		return 0.5f * amplitude * std::pow(2.0f, -10.0f * time)
			* std::sin((time - shift) * 2.0f * Pi / period) + 1.0f;
	}
	case EEaseType::BackIn: return time * time * ((amplitude + 1.0f) * time - amplitude);
	case EEaseType::BackOut:
		time -= 1.0f;
		return time * time * ((amplitude + 1.0f) * time + amplitude) + 1.0f;
	case EEaseType::BackInOut:
		amplitude *= 1.525f;
		time *= 2.0f;
		if (time < 1.0f) return 0.5f * time * time * ((amplitude + 1.0f) * time - amplitude);
		time -= 2.0f;
		return 0.5f * (time * time * ((amplitude + 1.0f) * time + amplitude) + 2.0f);
	case EEaseType::BounceIn: return BounceIn(time);
	case EEaseType::BounceOut: return BounceOut(time);
	case EEaseType::BounceInOut:
		return time < 0.5f ? BounceIn(time * 2.0f) * 0.5f
			: BounceOut(time * 2.0f - 1.0f) * 0.5f + 0.5f;
	default: return -time * (time - 2.0f);
	}
}
}
