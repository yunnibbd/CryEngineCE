#pragma once

#include <cstddef>
#include <cstdint>

namespace GameUI
{
enum class EBusinessEventType : uint64_t { Invalid = 0 };
enum class EBusinessEventSchema : uint64_t { Invalid = 0 };

enum class EBusinessValueType : uint8_t
{
	Null,
	Boolean,
	SignedInteger,
	UnsignedInteger,
	Number,
	Utf8,
	Vector3
};

struct SBusinessValue
{
	EBusinessValueType type = EBusinessValueType::Null;
	bool booleanValue = false;
	int64_t signedIntegerValue = 0;
	uint64_t unsignedIntegerValue = 0;
	double numberValue = 0.0;
	const char* pUtf8Value = nullptr;
	uint32_t utf8Length = 0;
	float components[3] = {};

	static SBusinessValue Boolean(bool value)
	{
		SBusinessValue result;
		result.type = EBusinessValueType::Boolean;
		result.booleanValue = value;
		return result;
	}

	static SBusinessValue SignedInteger(int64_t value)
	{
		SBusinessValue result;
		result.type = EBusinessValueType::SignedInteger;
		result.signedIntegerValue = value;
		return result;
	}

	static SBusinessValue UnsignedInteger(uint64_t value)
	{
		SBusinessValue result;
		result.type = EBusinessValueType::UnsignedInteger;
		result.unsignedIntegerValue = value;
		return result;
	}

	static SBusinessValue Number(double value)
	{
		SBusinessValue result;
		result.type = EBusinessValueType::Number;
		result.numberValue = value;
		return result;
	}

	static SBusinessValue Utf8(const char* value, uint32_t size)
	{
		SBusinessValue result;
		result.type = EBusinessValueType::Utf8;
		result.pUtf8Value = value;
		result.utf8Length = size;
		return result;
	}

	template<size_t Size>
	static SBusinessValue Utf8Literal(const char (&value)[Size])
	{
		return Utf8(value, static_cast<uint32_t>(Size - 1));
	}

	static SBusinessValue Vector3(float x, float y, float z)
	{
		SBusinessValue result;
		result.type = EBusinessValueType::Vector3;
		result.components[0] = x;
		result.components[1] = y;
		result.components[2] = z;
		return result;
	}
};

struct SBusinessEventField
{
	uint64_t id = 0;
	SBusinessValue value;
};

// The publisher retains ownership of fields and their text for synchronous dispatch.
struct SBusinessEvent
{
	EBusinessEventType type = EBusinessEventType::Invalid;
	EBusinessEventSchema schema = EBusinessEventSchema::Invalid;
	const SBusinessEventField* pFields = nullptr;
	uint32_t fieldCount = 0;

	const SBusinessValue* Find(uint64_t id) const
	{
		for (uint32_t index = 0; index < fieldCount; ++index)
			if (pFields[index].id == id)
				return &pFields[index].value;
		return nullptr;
	}
};

using BusinessEventCallback = void (*)(const SBusinessEvent& event, void* userData);

struct SBusinessEventSubscription
{
	uint64_t value = 0;
	bool IsValid() const { return value != 0; }
	void Reset() { value = 0; }
};
}
