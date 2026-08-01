#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace Cry::FairyGUI::Visual
{
struct FImage
{
	uint32_t width = 0;
	uint32_t height = 0;
	std::vector<uint8_t> rgba;
};

struct FComparisonThresholds
{
	uint8_t maximumChannelError = 2;
	uint8_t differentPixelThreshold = 0;
	double maximumDifferentPixelRatio = 0.001;
	double minimumSsim = 0.995;
};

struct FComparisonResult
{
	uint8_t maximumChannelError = 0;
	uint64_t differentPixelCount = 0;
	double differentPixelRatio = 0.0;
	double ssim = 1.0;
	bool dimensionsMatch = true;

	bool Passes(const FComparisonThresholds& thresholds) const;
};

bool LoadPpm(const char* path, FImage& outImage, std::string& outError);
FComparisonResult Compare(const FImage& reference, const FImage& candidate,
	uint8_t differentPixelThreshold = 0);
}
