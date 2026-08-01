#include "ObjectProperty.h"

#include "GButton.h"
#include "GComboBox.h"
#include "GComponent.h"
#include "GImage.h"
#include "GLabel.h"
#include "GLoader.h"
#include "GMovieClip.h"
#include "GTextField.h"

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <string>

namespace Cry::FairyGUI
{
namespace
{
Format::TResult<void> PropertyError(size_t offset, Format::EFuiErrorCode code,
	const std::string& message)
{
	return Format::TResult<void>::Failure(Format::MakeFuiError(code, offset, message.c_str()));
}

Format::TResult<void> InvalidValue(size_t offset, int16_t property, const char* expected)
{
	return PropertyError(offset, Format::EFuiErrorCode::MalformedRecord,
		"object property " + std::to_string(property) + " requires " + expected);
}

bool ParseBool(std::string_view value, bool& result)
{
	if (value == "true" || value == "1") { result = true; return true; }
	if (value == "false" || value == "0") { result = false; return true; }
	return false;
}

bool ParseInt32(std::string_view value, int32_t& result)
{
	if (value.empty()) return false;
	const char* const begin = value.data();
	const char* const end = begin + value.size();
	auto parsed = std::from_chars(begin, end, result);
	return parsed.ec == std::errc() && parsed.ptr == end;
}

bool ParseFloat(std::string_view value, float& result)
{
	if (value.empty()) return false;
	std::string text(value);
	char* end = nullptr;
	errno = 0;
	result = std::strtof(text.c_str(), &end);
	return errno != ERANGE && end == text.c_str() + text.size() && std::isfinite(result);
}

bool ParseHexByte(std::string_view value, uint8_t& result)
{
	unsigned parsed = 0;
	auto converted = std::from_chars(value.data(), value.data() + value.size(), parsed, 16);
	if (converted.ec != std::errc() || converted.ptr != value.data() + value.size() || parsed > 255u)
		return false;
	result = static_cast<uint8_t>(parsed);
	return true;
}

bool ParseColor(std::string_view value, FColor& result)
{
	uint8_t r = 255, g = 255, b = 255, a = 255;
	if (!value.empty() && value.front() == '#')
	{
		value.remove_prefix(1);
		if (value.size() == 6)
		{
			if (!ParseHexByte(value.substr(0, 2), r) || !ParseHexByte(value.substr(2, 2), g)
				|| !ParseHexByte(value.substr(4, 2), b)) return false;
		}
		else if (value.size() == 8)
		{
			if (!ParseHexByte(value.substr(0, 2), a) || !ParseHexByte(value.substr(2, 2), r)
				|| !ParseHexByte(value.substr(4, 2), g) || !ParseHexByte(value.substr(6, 2), b)) return false;
		}
		else return false;
	}
	else
	{
		uint32_t packed = 0;
		const char* begin = value.data();
		const char* end = begin + value.size();
		int base = 10;
		if (value.size() > 2 && value[0] == '0' && (value[1] == 'x' || value[1] == 'X'))
		{
			begin += 2;
			base = 16;
		}
		auto converted = std::from_chars(begin, end, packed, base);
		if (converted.ec != std::errc() || converted.ptr != end) return false;
		r = static_cast<uint8_t>((packed >> 24) & 0xffu);
		g = static_cast<uint8_t>((packed >> 16) & 0xffu);
		b = static_cast<uint8_t>((packed >> 8) & 0xffu);
		a = static_cast<uint8_t>(packed & 0xffu);
	}
	constexpr float reciprocal = 1.0f / 255.0f;
	result = { r * reciprocal, g * reciprocal, b * reciprocal, a * reciprocal };
	return true;
}

CGTextField* ResolveTextField(CGObject& object)
{
	if (auto* text = dynamic_cast<CGTextField*>(&object)) return text;
	if (auto* component = dynamic_cast<CGComponent*>(&object))
		return dynamic_cast<CGTextField*>(component->FindChildByName("title"));
	return nullptr;
}

Format::TResult<void> UnsupportedForTarget(CGObject& object, int16_t property, size_t offset)
{
	return PropertyError(offset, Format::EFuiErrorCode::UnsupportedItemType,
		"object property " + std::to_string(property) + " is unsupported for object type "
		+ std::to_string(static_cast<unsigned>(object.Type())));
}
}

Format::TResult<void> ApplyObjectProperty(CGObject& object, int16_t property,
	std::string_view value, size_t errorOffset)
{
	switch (static_cast<EObjectProperty>(property))
	{
	case EObjectProperty::Text:
		object.SetText(std::string(value).c_str());
		return Format::TResult<void>::Success();
	case EObjectProperty::Icon:
		object.SetIcon(std::string(value).c_str());
		return Format::TResult<void>::Success();
	case EObjectProperty::Color:
	{
		FColor color;
		if (!ParseColor(value, color)) return InvalidValue(errorOffset, property, "a #RRGGBB, #AARRGGBB, or packed RGBA color");
		if (CGTextField* text = ResolveTextField(object)) text->SetColor(color);
		else if (auto* image = dynamic_cast<CGImage*>(&object)) image->SetColor(color);
		else if (auto* loader = dynamic_cast<CGLoader*>(&object)) loader->ImageNode()->SetColor(color);
		else if (auto* movieClip = dynamic_cast<CGMovieClip*>(&object)) movieClip->SetColor(color);
		else return UnsupportedForTarget(object, property, errorOffset);
		return Format::TResult<void>::Success();
	}
	case EObjectProperty::OutlineColor:
	{
		FColor color;
		if (!ParseColor(value, color)) return InvalidValue(errorOffset, property, "a #RRGGBB, #AARRGGBB, or packed RGBA color");
		CGTextField* text = ResolveTextField(object);
		if (text == nullptr) return UnsupportedForTarget(object, property, errorOffset);
		text->SetOutlineColor(color);
		return Format::TResult<void>::Success();
	}
	case EObjectProperty::Playing:
	{
		bool playing = false;
		if (!ParseBool(value, playing)) return InvalidValue(errorOffset, property, "true, false, 1, or 0");
		if (auto* movieClip = dynamic_cast<CGMovieClip*>(&object)) movieClip->SetPlaying(playing);
		else if (auto* loader = dynamic_cast<CGLoader*>(&object)) loader->SetPlaying(playing);
		else return UnsupportedForTarget(object, property, errorOffset);
		return Format::TResult<void>::Success();
	}
	case EObjectProperty::Frame:
	{
		int32_t frame = 0;
		if (!ParseInt32(value, frame) || frame < 0) return InvalidValue(errorOffset, property, "a non-negative integer frame");
		if (auto* movieClip = dynamic_cast<CGMovieClip*>(&object)) movieClip->SetFrame(frame);
		else if (auto* loader = dynamic_cast<CGLoader*>(&object)) loader->SetFrame(frame);
		else return UnsupportedForTarget(object, property, errorOffset);
		return Format::TResult<void>::Success();
	}
	case EObjectProperty::DeltaTime:
	{
		float deltaTime = 0.0f;
		if (!ParseFloat(value, deltaTime) || deltaTime < 0.0f) return InvalidValue(errorOffset, property, "non-negative delta time seconds");
		if (auto* movieClip = dynamic_cast<CGMovieClip*>(&object)) movieClip->Advance(deltaTime);
		else return UnsupportedForTarget(object, property, errorOffset);
		return Format::TResult<void>::Success();
	}
	case EObjectProperty::TimeScale:
	{
		float timeScale = 0.0f;
		if (!ParseFloat(value, timeScale) || timeScale < 0.0f) return InvalidValue(errorOffset, property, "a non-negative finite time scale");
		if (auto* movieClip = dynamic_cast<CGMovieClip*>(&object)) movieClip->SetTimeScale(timeScale);
		else if (auto* loader = dynamic_cast<CGLoader*>(&object)) loader->SetTimeScale(timeScale);
		else return UnsupportedForTarget(object, property, errorOffset);
		return Format::TResult<void>::Success();
	}
	case EObjectProperty::FontSize:
	{
		float fontSize = 0.0f;
		if (!ParseFloat(value, fontSize) || fontSize <= 0.0f) return InvalidValue(errorOffset, property, "a positive finite font size");
		CGTextField* text = ResolveTextField(object);
		if (text == nullptr) return UnsupportedForTarget(object, property, errorOffset);
		text->SetFontSize(fontSize);
		return Format::TResult<void>::Success();
	}
	case EObjectProperty::Selected:
	{
		bool selected = false;
		if (!ParseBool(value, selected)) return InvalidValue(errorOffset, property, "true, false, 1, or 0");
		auto* button = dynamic_cast<CGButton*>(&object);
		if (button == nullptr) return UnsupportedForTarget(object, property, errorOffset);
		button->SetSelected(selected);
		return Format::TResult<void>::Success();
	}
	default:
		return PropertyError(errorOffset, Format::EFuiErrorCode::UnsupportedItemType,
			"object property " + std::to_string(property) + " is not supported by this runtime");
	}
}
}
