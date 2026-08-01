#pragma once

#include "OwnedBuffer.h"

#include <cstdint>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Format
{
struct FChildBlueprint
{
	uint8_t objectType = 0;
	std::string sourceId;
	std::string packageId;
	std::string elementId;
	FBufferView setupData;
};

struct FComponentBlueprint
{
	std::string packageItemId;
	int32_t sourceWidth = 0;
	int32_t sourceHeight = 0;
	bool hasSizeLimits = false;
	int32_t minimumWidth = 0;
	int32_t maximumWidth = 0;
	int32_t minimumHeight = 0;
	int32_t maximumHeight = 0;
	bool hasPivot = false;
	float pivotX = 0.0f;
	float pivotY = 0.0f;
	bool pivotAsAnchor = false;
	bool hasMargin = false;
	int32_t marginTop = 0;
	int32_t marginBottom = 0;
	int32_t marginLeft = 0;
	int32_t marginRight = 0;
	uint8_t overflow = 0;
	bool hasClipSoftness = false;
	float clipSoftnessX = 0.0f;
	float clipSoftnessY = 0.0f;
	bool opaque = false;
	int16_t maskChildIndex = -1;
	bool maskInverted = false;
	std::string pixelHitTestId;
	int32_t pixelHitTestOffsetX = 0;
	int32_t pixelHitTestOffsetY = 0;
	int32_t shapeHitTestChildIndex = -1;
	std::vector<FBufferView> controllers;
	std::vector<FChildBlueprint> children;
	FBufferView controllerData;
	FBufferView relationData;
	FBufferView componentData;
	FBufferView extensionData;
	std::vector<FBufferView> transitions;
	FBufferView transitionData;
	FBufferView scrollData;
};
}
