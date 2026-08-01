#include "TestHarness.h"

#include "Tools/ScreenshotComparator/ScreenshotComparison.h"

namespace Cry::FairyGUI::Tests
{
FGUI_TEST(ScreenshotComparisonReportsMaximumErrorRatioAndSsim)
{
	Visual::FImage reference{ 2, 1, { 10, 20, 30, 255, 100, 110, 120, 255 } };
	Visual::FImage candidate = reference;
	candidate.rgba[4] = 105;
	const Visual::FComparisonResult result = Visual::Compare(reference, candidate, 2);
	FGUI_CHECK(result.dimensionsMatch);
	FGUI_CHECK(result.maximumChannelError == 5);
	FGUI_CHECK(result.differentPixelCount == 1);
	FGUI_CHECK(result.differentPixelRatio == 0.5);
	FGUI_CHECK(result.ssim < 1.0);
	FGUI_CHECK(result.ssim > 0.99);

	Visual::FComparisonThresholds strict;
	strict.maximumChannelError = 4;
	strict.maximumDifferentPixelRatio = 0.5;
	strict.minimumSsim = 0.99;
	strict.differentPixelThreshold = 2;
	FGUI_CHECK(!result.Passes(strict));
	strict.maximumChannelError = 5;
	FGUI_CHECK(result.Passes(strict));
}

FGUI_TEST(ScreenshotComparisonRejectsDimensionOrStorageMismatch)
{
	Visual::FImage reference{ 1, 1, { 0, 0, 0, 255 } };
	Visual::FImage differentSize{ 2, 1, { 0, 0, 0, 255, 0, 0, 0, 255 } };
	auto result = Visual::Compare(reference, differentSize);
	FGUI_CHECK(!result.dimensionsMatch);
	FGUI_CHECK(result.maximumChannelError == 255);
	FGUI_CHECK(result.differentPixelRatio == 1.0);
	FGUI_CHECK(result.ssim == 0.0);

	Visual::FImage truncated{ 1, 1, { 0, 0, 0 } };
	result = Visual::Compare(reference, truncated);
	FGUI_CHECK(!result.dimensionsMatch);
}
}
