#include "ScreenshotComparison.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>

namespace Cry::FairyGUI::Visual
{
namespace
{
bool ReadToken(FILE* input, std::string& token)
{
	token.clear();
	int character = 0;
	while ((character = std::fgetc(input)) != EOF)
	{
		if (character == '#')
		{
			while ((character = std::fgetc(input)) != EOF && character != '\n') {}
			continue;
		}
		if (!std::isspace(static_cast<unsigned char>(character)))
		{
			token.push_back(static_cast<char>(character));
			break;
		}
	}
	while ((character = std::fgetc(input)) != EOF)
	{
		if (std::isspace(static_cast<unsigned char>(character))) return !token.empty();
		token.push_back(static_cast<char>(character));
	}
	return !token.empty();
}

bool ParsePositiveUint(const std::string& token, uint32_t& value)
{
	if (token.empty()) return false;
	uint64_t parsed = 0;
	for (char character : token)
	{
		if (character < '0' || character > '9') return false;
		parsed = parsed * 10u + static_cast<uint32_t>(character - '0');
		if (parsed > std::numeric_limits<uint32_t>::max()) return false;
	}
	value = static_cast<uint32_t>(parsed);
	return value != 0;
}

double Luminance(const uint8_t* pixel)
{
	return 0.2126 * pixel[0] + 0.7152 * pixel[1] + 0.0722 * pixel[2];
}

FILE* OpenBinaryFile(const char* path)
{
#if defined(_WIN32)
	FILE* file = nullptr;
	return fopen_s(&file, path, "rb") == 0 ? file : nullptr;
#else
	return std::fopen(path, "rb");
#endif
}
}

bool FComparisonResult::Passes(const FComparisonThresholds& thresholds) const
{
	return dimensionsMatch
		&& maximumChannelError <= thresholds.maximumChannelError
		&& differentPixelRatio <= thresholds.maximumDifferentPixelRatio
		&& ssim >= thresholds.minimumSsim;
}

bool LoadPpm(const char* path, FImage& outImage, std::string& outError)
{
	outImage = {};
	outError.clear();
	if (path == nullptr || *path == '\0')
	{
		outError = "image path is empty";
		return false;
	}
	std::unique_ptr<FILE, int (*)(FILE*)> input(OpenBinaryFile(path), &std::fclose);
	if (!input)
	{
		outError = "image could not be opened";
		return false;
	}
	std::string token;
	if (!ReadToken(input.get(), token) || token != "P6")
	{
		outError = "only binary PPM (P6) images are supported";
		return false;
	}
	uint32_t width = 0;
	uint32_t height = 0;
	uint32_t maximumValue = 0;
	if (!ReadToken(input.get(), token) || !ParsePositiveUint(token, width)
		|| !ReadToken(input.get(), token) || !ParsePositiveUint(token, height)
		|| !ReadToken(input.get(), token) || !ParsePositiveUint(token, maximumValue)
		|| maximumValue != 255u)
	{
		outError = "PPM header must contain positive dimensions and max value 255";
		return false;
	}
	constexpr uint64_t kMaximumPixels = 16384ull * 16384ull;
	const uint64_t pixelCount = static_cast<uint64_t>(width) * height;
	if (pixelCount == 0 || pixelCount > kMaximumPixels)
	{
		outError = "PPM dimensions exceed the safety limit";
		return false;
	}
	std::vector<uint8_t> rgb(static_cast<size_t>(pixelCount * 3u));
	if (std::fread(rgb.data(), 1u, rgb.size(), input.get()) != rgb.size())
	{
		outError = "PPM pixel data is truncated";
		return false;
	}
	outImage.width = width;
	outImage.height = height;
	outImage.rgba.resize(static_cast<size_t>(pixelCount * 4u));
	for (size_t pixel = 0; pixel < static_cast<size_t>(pixelCount); ++pixel)
	{
		outImage.rgba[pixel * 4u + 0u] = rgb[pixel * 3u + 0u];
		outImage.rgba[pixel * 4u + 1u] = rgb[pixel * 3u + 1u];
		outImage.rgba[pixel * 4u + 2u] = rgb[pixel * 3u + 2u];
		outImage.rgba[pixel * 4u + 3u] = 255u;
	}
	return true;
}

FComparisonResult Compare(const FImage& reference, const FImage& candidate,
	uint8_t differentPixelThreshold)
{
	FComparisonResult result;
	const uint64_t referencePixels = static_cast<uint64_t>(reference.width) * reference.height;
	const uint64_t candidatePixels = static_cast<uint64_t>(candidate.width) * candidate.height;
	result.dimensionsMatch = reference.width == candidate.width
		&& reference.height == candidate.height
		&& reference.rgba.size() == referencePixels * 4u
		&& candidate.rgba.size() == candidatePixels * 4u;
	if (!result.dimensionsMatch || referencePixels == 0)
	{
		result.maximumChannelError = 255u;
		result.differentPixelRatio = 1.0;
		result.ssim = 0.0;
		return result;
	}

	double referenceMean = 0.0;
	double candidateMean = 0.0;
	for (uint64_t pixel = 0; pixel < referencePixels; ++pixel)
	{
		const uint8_t* lhs = &reference.rgba[static_cast<size_t>(pixel * 4u)];
		const uint8_t* rhs = &candidate.rgba[static_cast<size_t>(pixel * 4u)];
		uint8_t pixelError = 0;
		for (uint32_t channel = 0; channel < 4u; ++channel)
		{
			const uint8_t error = static_cast<uint8_t>(std::abs(static_cast<int>(lhs[channel])
				- static_cast<int>(rhs[channel])));
			pixelError = std::max(pixelError, error);
			result.maximumChannelError = std::max(result.maximumChannelError, error);
		}
		if (pixelError > differentPixelThreshold) ++result.differentPixelCount;
		referenceMean += Luminance(lhs);
		candidateMean += Luminance(rhs);
	}
	result.differentPixelRatio = static_cast<double>(result.differentPixelCount)
		/ static_cast<double>(referencePixels);
	referenceMean /= static_cast<double>(referencePixels);
	candidateMean /= static_cast<double>(referencePixels);
	double referenceVariance = 0.0;
	double candidateVariance = 0.0;
	double covariance = 0.0;
	for (uint64_t pixel = 0; pixel < referencePixels; ++pixel)
	{
		const double lhs = Luminance(&reference.rgba[static_cast<size_t>(pixel * 4u)]) - referenceMean;
		const double rhs = Luminance(&candidate.rgba[static_cast<size_t>(pixel * 4u)]) - candidateMean;
		referenceVariance += lhs * lhs;
		candidateVariance += rhs * rhs;
		covariance += lhs * rhs;
	}
	const double divisor = static_cast<double>(referencePixels);
	referenceVariance /= divisor;
	candidateVariance /= divisor;
	covariance /= divisor;
	const double c1 = 6.5025;
	const double c2 = 58.5225;
	const double numerator = (2.0 * referenceMean * candidateMean + c1) * (2.0 * covariance + c2);
	const double denominator = (referenceMean * referenceMean + candidateMean * candidateMean + c1)
		* (referenceVariance + candidateVariance + c2);
	result.ssim = denominator > 0.0 ? std::clamp(numerator / denominator, -1.0, 1.0) : 1.0;
	return result;
}
}
