#include "ScreenshotComparison.h"

#include <cstdio>
#include <cstdlib>

int main(int argc, char** argv)
{
	using namespace Cry::FairyGUI::Visual;
	if (argc < 3 || argc > 7)
	{
		std::fprintf(stderr, "Usage: FairyGUIScreenshotComparator <reference.ppm> <candidate.ppm> "
			"[max-channel-error=2] [max-different-pixel-ratio=0.001] "
			"[min-ssim=0.995] [different-pixel-threshold=0]\n");
		return 2;
	}
	FComparisonThresholds thresholds;
	if (argc > 3) thresholds.maximumChannelError = static_cast<uint8_t>(std::strtoul(argv[3], nullptr, 10));
	if (argc > 4) thresholds.maximumDifferentPixelRatio = std::strtod(argv[4], nullptr);
	if (argc > 5) thresholds.minimumSsim = std::strtod(argv[5], nullptr);
	if (argc > 6) thresholds.differentPixelThreshold = static_cast<uint8_t>(std::strtoul(argv[6], nullptr, 10));
	FImage reference;
	FImage candidate;
	std::string error;
	if (!LoadPpm(argv[1], reference, error))
	{
		std::fprintf(stderr, "%s: %s\n", argv[1], error.c_str());
		return 2;
	}
	if (!LoadPpm(argv[2], candidate, error))
	{
		std::fprintf(stderr, "%s: %s\n", argv[2], error.c_str());
		return 2;
	}
	const FComparisonResult result = Compare(reference, candidate, thresholds.differentPixelThreshold);
	std::printf("{\"dimensionsMatch\":%s,\"maximumChannelError\":%u,"
		"\"differentPixelCount\":%llu,\"differentPixelRatio\":%.8f,\"ssim\":%.8f,\"passed\":%s}\n",
		result.dimensionsMatch ? "true" : "false",
		static_cast<unsigned>(result.maximumChannelError),
		static_cast<unsigned long long>(result.differentPixelCount),
		result.differentPixelRatio, result.ssim,
		result.Passes(thresholds) ? "true" : "false");
	return result.Passes(thresholds) ? 0 : 1;
}
