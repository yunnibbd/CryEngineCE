#pragma once

#include <memory>
#include <vector>
#include <string>
#include <functional>
#include <algorithm>
#include <stdint.h>

namespace CryUI
{

struct FVector2f
{
	float x = 0.0f;
	float y = 0.0f;

	FVector2f() = default;
	FVector2f(float inX, float inY) : x(inX), y(inY) {}
};

struct FColor
{
	float r = 1.0f;
	float g = 1.0f;
	float b = 1.0f;
	float a = 1.0f;

	FColor() = default;
	FColor(float inR, float inG, float inB, float inA = 1.0f)
		: r(inR), g(inG), b(inB), a(inA) {
	}
};

struct FMargin
{
	float left = 0.0f;
	float top = 0.0f;
	float right = 0.0f;
	float bottom = 0.0f;

	FMargin() = default;
	FMargin(float all)
		: left(all), top(all), right(all), bottom(all) {
	}
	FMargin(float inLeft, float inTop, float inRight, float inBottom)
		: left(inLeft), top(inTop), right(inRight), bottom(inBottom) {
	}
};

template<typename T>
using TSharedRef = std::shared_ptr<T>;

template<typename T>
using TSharedPtr = std::shared_ptr<T>;

template<typename T, typename... Args>
TSharedRef<T> MakeShared(Args&&... args)
{
	return std::make_shared<T>(std::forward<Args>(args)...);
}

}
