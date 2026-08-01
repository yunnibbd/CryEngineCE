#pragma once

#include <cstdint>

namespace Cry::FairyGUI
{
struct FResourceOwnerHandle
{
	uint32_t index = 0;
	uint32_t generation = 0;

	bool IsValid() const { return index != 0 && generation != 0; }
	bool operator==(const FResourceOwnerHandle& other) const
	{
		return index == other.index && generation == other.generation;
	}
};

struct FResourceRequestHandle
{
	uint32_t index = 0;
	uint32_t generation = 0;

	bool IsValid() const { return index != 0 && generation != 0; }
	bool operator==(const FResourceRequestHandle& other) const
	{
		return index == other.index && generation == other.generation;
	}
};

struct FPackageLifetimeHandle
{
	uint32_t index = 0;
	uint32_t generation = 0;

	bool IsValid() const { return index != 0 && generation != 0; }
};

struct FTextureResourceHandle
{
	uint32_t index = 0;
	uint32_t generation = 0;

	bool IsValid() const { return generation != 0; }
	void Reset() { index = 0; generation = 0; }
};
}
