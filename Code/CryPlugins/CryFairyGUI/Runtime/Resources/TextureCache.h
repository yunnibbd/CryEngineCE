#pragma once

#include "ResourceHandle.h"
#include "../Foundation/PlatformServices.h"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Cry::FairyGUI
{
class CTextureCache
{
public:
	explicit CTextureCache(ITextureProvider* pProvider = nullptr) : m_pProvider(pProvider) {}
	~CTextureCache() { Shutdown(); }

	FTextureResourceHandle Acquire(const char* logicalPath, bool premultipliedAlpha,
		FTextureHandle& outTexture);
	void Release(FTextureResourceHandle& handle);
	FTextureHandle Resolve(FTextureResourceHandle handle) const;
	void Shutdown();
	size_t EntryCount() const { return m_byKey.size(); }

private:
	struct FEntry
	{
		std::string key;
		FTextureHandle texture = 0;
		uint32_t generation = 1;
		uint32_t references = 0;
		uint32_t nextFree = UINT32_MAX;
		bool active = false;
	};
	FEntry* ResolveEntry(FTextureResourceHandle handle);
	const FEntry* ResolveEntry(FTextureResourceHandle handle) const;

	ITextureProvider* m_pProvider = nullptr;
	std::vector<FEntry> m_entries;
	std::unordered_map<std::string, uint32_t> m_byKey;
	uint32_t m_firstFree = UINT32_MAX;
};
}
