#include "TextureCache.h"

#include "AssetPath.h"

namespace Cry::FairyGUI
{
CTextureCache::FEntry* CTextureCache::ResolveEntry(FTextureResourceHandle handle)
{
	if (!handle.IsValid() || handle.index >= m_entries.size()) return nullptr;
	FEntry& entry = m_entries[handle.index];
	return entry.active && entry.generation == handle.generation ? &entry : nullptr;
}

const CTextureCache::FEntry* CTextureCache::ResolveEntry(FTextureResourceHandle handle) const
{
	return const_cast<CTextureCache*>(this)->ResolveEntry(handle);
}

FTextureResourceHandle CTextureCache::Acquire(const char* logicalPath,
	bool premultipliedAlpha, FTextureHandle& outTexture)
{
	outTexture = 0;
	if (m_pProvider == nullptr || logicalPath == nullptr) return {};
	std::string normalized;
	if (!CAssetPath::Normalize(logicalPath, normalized)) return {};
	const std::string key = normalized + (premultipliedAlpha ? "\n1" : "\n0");
	const auto cached = m_byKey.find(key);
	if (cached != m_byKey.end())
	{
		FEntry& entry = m_entries[cached->second];
		if (entry.active)
		{
			++entry.references;
			outTexture = entry.texture;
			return { cached->second, entry.generation };
		}
	}
	const FTextureHandle texture = m_pProvider->RequestTexture({ normalized, premultipliedAlpha });
	if (texture == 0) return {};
	uint32_t index = 0;
	if (m_firstFree != UINT32_MAX)
	{
		index = m_firstFree;
		m_firstFree = m_entries[index].nextFree;
	}
	else
	{
		index = static_cast<uint32_t>(m_entries.size());
		m_entries.emplace_back();
	}
	FEntry& entry = m_entries[index];
	entry.key = key;
	entry.texture = texture;
	entry.references = 1;
	entry.nextFree = UINT32_MAX;
	entry.active = true;
	m_byKey[key] = index;
	outTexture = texture;
	return { index, entry.generation };
}

void CTextureCache::Release(FTextureResourceHandle& handle)
{
	FEntry* pEntry = ResolveEntry(handle);
	handle.Reset();
	if (pEntry == nullptr || pEntry->references == 0 || --pEntry->references != 0) return;
	if (m_pProvider != nullptr) m_pProvider->ReleaseTexture(pEntry->texture);
	m_byKey.erase(pEntry->key);
	const uint32_t index = static_cast<uint32_t>(pEntry - m_entries.data());
	pEntry->key.clear();
	pEntry->texture = 0;
	pEntry->active = false;
	if (++pEntry->generation == 0) pEntry->generation = 1;
	pEntry->nextFree = m_firstFree;
	m_firstFree = index;
}

FTextureHandle CTextureCache::Resolve(FTextureResourceHandle handle) const
{
	const FEntry* pEntry = ResolveEntry(handle);
	return pEntry != nullptr ? pEntry->texture : 0;
}

void CTextureCache::Shutdown()
{
	if (m_pProvider != nullptr)
		for (FEntry& entry : m_entries)
			if (entry.active && entry.texture != 0) m_pProvider->ReleaseTexture(entry.texture);
	m_entries.clear();
	m_byKey.clear();
	m_firstFree = UINT32_MAX;
}
}
