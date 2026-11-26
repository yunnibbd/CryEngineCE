#pragma once

#include "FairyGuiHandles.h"

#include <cstddef>
#include <cstdint>

namespace Cry::FairyGUI
{
// Business event and schema identifiers are deliberately numeric and strongly
// typed. Consumers define stable constants in their own API instead of passing
// method names and loosely typed argument arrays through the UI runtime.
struct SFairyGuiBusinessEventType
{
	uint64_t value = 0;
	bool IsValid() const { return value != 0; }
	bool operator==(const SFairyGuiBusinessEventType& other) const { return value == other.value; }
	bool operator!=(const SFairyGuiBusinessEventType& other) const { return !(*this == other); }
};

struct SFairyGuiBusinessEventSchema
{
	uint64_t value = 0;
	bool IsValid() const { return value != 0; }
	bool operator==(const SFairyGuiBusinessEventSchema& other) const { return value == other.value; }
	bool operator!=(const SFairyGuiBusinessEventSchema& other) const { return !(*this == other); }
};

enum class EFairyGuiBusinessValueType : uint8_t
{
	Null,
	Boolean,
	SignedInteger,
	UnsignedInteger,
	Number,
	Utf8,
	Object,
	Vector2,
	Vector3,
	ColorRgba
};

struct SFairyGuiBusinessValue
{
	EFairyGuiBusinessValueType type = EFairyGuiBusinessValueType::Null;
	bool booleanValue = false;
	int64_t signedIntegerValue = 0;
	uint64_t unsignedIntegerValue = 0;
	double numberValue = 0.0;
	float components[4] = {};
	SFairyGuiObjectHandle objectValue;
	const char* pUtf8Value = nullptr;
	uint32_t utf8Length = 0;

	static SFairyGuiBusinessValue Boolean(bool value)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::Boolean;
		result.booleanValue = value;
		return result;
	}

	static SFairyGuiBusinessValue SignedInteger(int64_t value)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::SignedInteger;
		result.signedIntegerValue = value;
		return result;
	}

	static SFairyGuiBusinessValue UnsignedInteger(uint64_t value)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::UnsignedInteger;
		result.unsignedIntegerValue = value;
		return result;
	}

	static SFairyGuiBusinessValue Number(double value)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::Number;
		result.numberValue = value;
		return result;
	}

	static SFairyGuiBusinessValue Utf8(const char* pValue, uint32_t length)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::Utf8;
		result.pUtf8Value = pValue;
		result.utf8Length = length;
		return result;
	}

	template<size_t N>
	static SFairyGuiBusinessValue Utf8Literal(const char (&value)[N])
	{
		return Utf8(value, static_cast<uint32_t>(N > 0 ? N - 1 : 0));
	}

	static SFairyGuiBusinessValue Object(SFairyGuiObjectHandle value)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::Object;
		result.objectValue = value;
		return result;
	}

	static SFairyGuiBusinessValue Vector2(float x, float y)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::Vector2;
		result.components[0] = x;
		result.components[1] = y;
		return result;
	}

	static SFairyGuiBusinessValue Vector3(float x, float y, float z)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::Vector3;
		result.components[0] = x;
		result.components[1] = y;
		result.components[2] = z;
		return result;
	}

	static SFairyGuiBusinessValue ColorRgba(float red, float green, float blue, float alpha)
	{
		SFairyGuiBusinessValue result;
		result.type = EFairyGuiBusinessValueType::ColorRgba;
		result.components[0] = red;
		result.components[1] = green;
		result.components[2] = blue;
		result.components[3] = alpha;
		return result;
	}
};

struct SFairyGuiBusinessEventField
{
	uint64_t id = 0;
	SFairyGuiBusinessValue value;
};

struct SFairyGuiBusinessEvent
{
	SFairyGuiBusinessEventType type;
	SFairyGuiBusinessEventSchema schema;
	SFairyGuiObjectHandle source;
	const SFairyGuiBusinessEventField* pFields = nullptr;
	uint32_t fieldCount = 0;
};

using FairyGuiBusinessEventCallback = void (*)(const SFairyGuiBusinessEvent& event,
	void* pUserData);
}
