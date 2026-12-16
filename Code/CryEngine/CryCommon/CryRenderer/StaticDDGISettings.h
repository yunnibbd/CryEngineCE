// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include <CrySystem/ISystem.h>
#include <CrySystem/File/CryFile.h>
#include <CrySystem/XML/IXml.h>
#include <CryCore/CryCrc32.h>

#include <vector>

namespace StaticDDGI
{
constexpr char SettingsName[] = "staticddgi.xml";
constexpr char AtlasName[] = "staticddgi.bin";
constexpr uint32 MaxVolumes = 8;
constexpr uint32 MaxProbes = 4096;
constexpr uint32 MaxAxis = 64;
constexpr uint32 FileMagic = 0x49474444;
constexpr uint32 SingleVolumeVersion = 1;
constexpr uint32 MultivolumeVersion = 2;
constexpr uint32 BakeInfoVersion = 3;
constexpr uint32 ProbePlacementVersion = 4;
constexpr uint32 SceneStampVersion = 5;
constexpr uint32 FineVisibilityVersion = 6; // 8x8 irradiance paired with 16x16 distance moments.
constexpr uint32 TileSize = 10;
constexpr uint32 ProbesPerRow = 32;
constexpr uint32 TexelSize = 8; // RGBA16F

// All atlas versions store these fields in this order.
struct SProbeGridDimensions
{
	Vec3 origin = Vec3(ZERO);
	float spacing = 4.f;
	uint32 nx = 3;
	uint32 ny = 3;
	uint32 nz = 2;
};

struct SProbeGrid : SProbeGridDimensions
{
	Quat rotation = Quat(IDENTITY);

	bool IsValid() const
	{
		return origin.IsValid() && rotation.IsValid() && rotation.IsUnit() && spacing >= 0.25f && spacing <= 1024.f
		    && nx >= 2 && ny >= 2 && nz >= 2 && nx <= MaxAxis && ny <= MaxAxis && nz <= MaxAxis
		    && ProbeCount() <= MaxProbes;
	}

	uint32 ProbeCount() const { return nx * ny * nz; }
	bool IsRotated() const { return rotation.v.GetLengthSquared() > 0.f; }
	Vec3 Size() const { return spacing * Vec3(float(nx - 1), float(ny - 1), float(nz - 1)); }
	Vec3 Center() const { return origin + rotation * (Size() * 0.5f); }
	Vec3 Position(uint32 index) const
	{
		return origin + rotation * (spacing * Vec3(float(index % nx), float(index / nx % ny), float(index / (nx * ny))));
	}
};

struct SLayout
{
	uint32 probeCount = 0;
	bool fineVisibility = false;
	uint32 TileWidth() const { return fineVisibility ? 28 : 2 * TileSize; }
	uint32 TileHeight() const { return fineVisibility ? 18 : TileSize; }
	uint32 Columns() const { return probeCount < ProbesPerRow ? probeCount : ProbesPerRow; }
	uint32 Width() const { return Columns() * TileWidth(); }
	uint32 Height() const { return ((probeCount + ProbesPerRow - 1) / ProbesPerRow) * TileHeight(); }
	size_t TexelCount() const { return size_t(Width()) * Height(); }
	size_t Tile(uint32 index) const
	{
		return (index / Columns()) * TileHeight() * Width() + (index % Columns()) * TileWidth();
	}

	bool Add(const SProbeGrid& grid)
	{
		if (!grid.IsValid() || grid.ProbeCount() > MaxProbes - probeCount)
			return false;
		probeCount += grid.ProbeCount();
		return true;
	}
};

enum class EMode : int { Project = -1, Svogi = 0, StaticDDGI = 1 };

struct SLighting
{
	EMode mode = EMode::Project;
	float intensity = 1.f;
	float normalBias = 0.08f;
	float blendWidth = 0.5f; // Probe cells outside the grid bounds.

	bool IsValid() const
	{
		return (mode == EMode::Project || mode == EMode::Svogi || mode == EMode::StaticDDGI)
		    && intensity >= 0.f && intensity <= 4.f && normalBias >= 0.f && normalBias <= 0.5f
		    && blendWidth >= 0.05f && blendWidth <= 2.f;
	}
};

struct SVolume
{
	string name;
	SProbeGrid grid;
	float irradianceScale = 1.f;
	bool relocateBlockedProbes = false;
};

struct SSettings
{
	SLighting lighting;
	std::vector<SVolume> volumes;
	uint32 bounces = 2;
	bool fineVisibility = true;

	bool Validate(string& error) const
	{
		if (bounces < 1 || bounces > 4)
		{
			error = "Select one to four static DDGI bounces.";
			return false;
		}
		if (!lighting.IsValid())
		{
			error = "Invalid static DDGI lighting settings.";
			return false;
		}
		if (volumes.size() > MaxVolumes)
		{
			error.Format("A level can have at most %u static DDGI volumes.", MaxVolumes);
			return false;
		}
		SLayout layout;
		for (size_t i = 0; i < volumes.size(); ++i)
		{
			const SVolume& volume = volumes[i];
			if (volume.name.empty() || !(volume.irradianceScale > 0.f && volume.irradianceScale <= 4.f) || !layout.Add(volume.grid))
			{
				error.Format("Invalid volume '%s', or the level exceeds %u probes.", volume.name.c_str(), MaxProbes);
				return false;
			}
			for (size_t previous = 0; previous < i; ++previous)
			{
				if (volumes[previous].name == volume.name)
				{
					error.Format("The volume name '%s' is already used.", volume.name.c_str());
					return false;
				}
			}
		}
		return true;
	}
};

template<typename T>
inline bool ReadOptional(const XmlNodeRef& node, const char* key, T& value)
{
	return !node->haveAttr(key) || node->getAttr(key, value);
}

inline bool ReadLighting(const XmlNodeRef& node, SLighting& lighting)
{
	int mode = static_cast<int>(lighting.mode);
	if (!ReadOptional(node, "mode", mode) || !ReadOptional(node, "intensity", lighting.intensity)
	    || !ReadOptional(node, "normalBias", lighting.normalBias) || !ReadOptional(node, "blendWidth", lighting.blendWidth))
		return false;
	lighting.mode = static_cast<EMode>(mode);
	return lighting.IsValid();
}

inline void WriteLighting(const XmlNodeRef& node, const SLighting& lighting)
{
	node->setAttr("mode", static_cast<int>(lighting.mode));
	node->setAttr("intensity", lighting.intensity);
	node->setAttr("normalBias", lighting.normalBias);
	node->setAttr("blendWidth", lighting.blendWidth);
}

inline void WriteGrid(const XmlNodeRef& node, const SVolume& volume)
{
	node->setAttr("name", volume.name.c_str());
	node->setAttr("origin", volume.grid.origin);
	node->setAttr("spacing", volume.grid.spacing);
	node->setAttr("nx", volume.grid.nx);
	node->setAttr("ny", volume.grid.ny);
	node->setAttr("nz", volume.grid.nz);
	node->setAttr("irradianceScale", volume.irradianceScale);
	if (volume.grid.IsRotated())
		node->setAttr("rotation", volume.grid.rotation);
	if (volume.relocateBlockedProbes)
		node->setAttr("relocateBlockedProbes", true);
}

inline void WriteBakeOptions(const XmlNodeRef& node, const SSettings& settings)
{
	node->setAttr("bounces", settings.bounces);
	node->setAttr("fineVisibility", settings.fineVisibility);
}

inline bool ReadSettings(const char* path, SSettings& settings, string& error)
{
	settings = SSettings();
	if (!gEnv->pCryPak->IsFileExist(path))
		return true;
	const XmlNodeRef root = gEnv->pSystem->LoadXmlFromFile(path);
	settings.fineVisibility = false; // Existing projects keep the original layout until explicitly upgraded.
	if (!root || !root->isTag("StaticDDGI") || root->getChildCount() > MaxVolumes || !ReadLighting(root, settings.lighting)
	    || !ReadOptional(root, "bounces", settings.bounces) || !ReadOptional(root, "fineVisibility", settings.fineVisibility))
	{
		error.Format("Invalid static DDGI settings in %s.", path);
		return false;
	}
	for (int i = 0; i < root->getChildCount(); ++i)
	{
		const XmlNodeRef node = root->getChild(i);
		SVolume volume;
		volume.name = node->getAttr("name");
		SProbeGrid& grid = volume.grid;
		if (!node->isTag("Volume") || !node->getAttr("origin", grid.origin) || !node->getAttr("spacing", grid.spacing)
		    || !node->getAttr("nx", grid.nx) || !node->getAttr("ny", grid.ny) || !node->getAttr("nz", grid.nz)
		    || !ReadOptional(node, "irradianceScale", volume.irradianceScale) || !ReadOptional(node, "rotation", grid.rotation)
		    || !ReadOptional(node, "relocateBlockedProbes", volume.relocateBlockedProbes))
		{
			error.Format("Invalid static DDGI volume in %s.", path);
			return false;
		}
		settings.volumes.push_back(volume);
	}
	return settings.Validate(error);
}

// Hash the serialized authoring values so the signature survives XML round trips.
inline uint32 VolumeSignature(const SSettings& settings)
{
	const XmlNodeRef root = gEnv->pSystem->CreateXmlNode("StaticDDGI");
	// Preserve the legacy signature for existing two-bounce, 8x8 bakes.
	if (settings.bounces != 2 || settings.fineVisibility)
		WriteBakeOptions(root, settings);
	for (const SVolume& volume : settings.volumes)
		WriteGrid(root->newChild("Volume"), volume);
	const XmlString xml = root->getXML();
	uint32 hash = 2166136261u;
	for (size_t i = 0; i < xml.size(); ++i)
		hash = (hash ^ static_cast<uint8>(xml[i])) * 16777619u;
	return hash;
}

struct SFileHeader
{
	uint32 magic = FileMagic;
	uint32 version = BakeInfoVersion;
};

struct SBakeStamp
{
	uint32 volumes = 0;
	uint32 presetBytes = 0;
	float timeOfDay = 0.f;
};

struct SSceneStamp
{
	uint32 geometry = 0;
	uint32 terrain = 0;
	uint32 materials = 0;
	uint32 lights = 0;
	uint32 environment = 0;
	uint32 texelCrc = 0;
};

struct SAtlasInfo
{
	std::vector<SProbeGrid> grids;
	SLayout layout;
	SBakeStamp stamp;
	string preset;
	uint32 relocatedVolumes = 0;
	bool hasStamp = false;
	SSceneStamp scene;
	bool hasSceneStamp = false;
	uint32 usableProbes = 0;
	uint32 relocatedProbes = 0;
	uint32 bottomProbes = 0;
	uint32 usableBottomProbes = 0;

	bool HasCustomProbePlacement() const
	{
		if (relocatedVolumes)
			return true;
		for (const SProbeGrid& grid : grids)
			if (grid.IsRotated())
				return true;
		return false;
	}
};

inline bool ReadAtlasInfo(CCryFile& file, SAtlasInfo& info)
{
	info = SAtlasInfo();
	SFileHeader header;
	if (file.ReadTypeRaw(&header) != sizeof(header) || header.magic != FileMagic
	    || header.version < SingleVolumeVersion || header.version > FineVisibilityVersion)
		return false;
	info.layout.fineVisibility = header.version >= FineVisibilityVersion;
	size_t headerSize = sizeof(header);
	uint32 count = 1;
	if (header.version >= MultivolumeVersion)
	{
		if (file.ReadTypeRaw(&count) != sizeof(count) || count == 0 || count > MaxVolumes)
			return false;
		headerSize += sizeof(count);
	}
	if (header.version >= BakeInfoVersion)
	{
		if (file.ReadTypeRaw(&info.stamp) != sizeof(info.stamp) || info.stamp.presetBytes > 1024
		    || !(info.stamp.timeOfDay >= 0.f && info.stamp.timeOfDay <= 24.f))
			return false;
		char preset[1025] = {};
		if (info.stamp.presetBytes && file.ReadRaw(preset, info.stamp.presetBytes) != info.stamp.presetBytes)
			return false;
		info.preset = preset;
		info.hasStamp = true;
		headerSize += sizeof(info.stamp) + info.stamp.presetBytes;
	}
	info.grids.resize(count);
	for (SProbeGrid& grid : info.grids)
		if (file.ReadTypeRaw(static_cast<SProbeGridDimensions*>(&grid)) != sizeof(SProbeGridDimensions))
			return false;
	headerSize += count * sizeof(SProbeGridDimensions);
	if (header.version >= ProbePlacementVersion)
	{
		if (file.ReadTypeRaw(&info.relocatedVolumes) != sizeof(info.relocatedVolumes) || info.relocatedVolumes >> count)
			return false;
		for (SProbeGrid& grid : info.grids)
			if (file.ReadTypeRaw(&grid.rotation) != sizeof(grid.rotation))
				return false;
		headerSize += sizeof(info.relocatedVolumes) + count * sizeof(Quat);
	}
	if (header.version >= SceneStampVersion)
	{
		if (file.ReadTypeRaw(&info.scene) != sizeof(info.scene))
			return false;
		info.hasSceneStamp = true;
		headerSize += sizeof(info.scene);
	}
	for (const SProbeGrid& grid : info.grids)
		if (!info.layout.Add(grid))
			return false;
	return file.GetLength() == headerSize + info.layout.TexelCount() * TexelSize;
}

// Irradiance alpha is constant across a probe tile. Blocked probes have zero weight.
inline bool InspectAtlasTexels(SAtlasInfo& info, const void* data, size_t size)
{
	if (size != info.layout.TexelCount() * TexelSize || !data
	    || (info.hasSceneStamp && CCrc32::Compute(data, size) != info.scene.texelCrc))
		return false;

	info.usableProbes = info.relocatedProbes = info.bottomProbes = info.usableBottomProbes = 0;
	const auto* bytes = static_cast<const uint8*>(data);
	uint32 index = 0;
	for (size_t v = 0; v < info.grids.size(); ++v)
	{
		const auto& grid = info.grids[v];
		const uint32 bottom = grid.nx * grid.ny;
		info.bottomProbes += bottom;
		for (uint32 i = 0; i < grid.ProbeCount(); ++i, ++index)
		{
			const uint8* sample = bytes + (info.layout.Tile(index) + info.layout.Width() + 1) * TexelSize;
			uint16 alpha;
			memcpy(&alpha, sample + 6, sizeof(alpha));
			if (alpha == 0)
				continue;
			if (alpha != 0x3c00) // Only 0 and 1 are valid half-float weights.
				return false;
			++info.usableProbes;
			if (i < bottom)
				++info.usableBottomProbes;
			if (info.relocatedVolumes & (1u << v))
			{
				uint16 displacement;
				memcpy(&displacement, sample + TileSize * TexelSize + 4, sizeof(displacement));
				if (displacement & 0x7fff)
					++info.relocatedProbes;
			}
		}
	}
	return true;
}

enum class EAtlasStatus { Missing, Invalid, Legacy, Current, Outdated };

// Keep returned text inline across the Sandbox and renderer allocator boundary.
struct SEditorText
{
	const char* c_str() const { return text; }
	bool empty() const { return text[0] == '\0'; }
	void Set(const char* value) { cry_strcpy(text, value); }
	char text[1025] = {};
};

struct SEditorStatus
{
	SEditorText levelFile;
	SEditorText message;
	SEditorText bakedPreset;
	SEditorText outdatedReason;
	float bakedTime = 0.f;
	uint32 completedCaptures = 0;
	uint32 totalCaptures = 0;
	uint32 bakedProbes = 0;
	uint32 usableProbes = 0;
	uint32 relocatedProbes = 0;
	uint32 bottomProbes = 0;
	uint32 usableBottomProbes = 0;
	EAtlasStatus atlas = EAtlasStatus::Missing;
	bool canEdit = false;
	bool canBake = false;
	bool active = false;
	bool preparingSvogi = false;
	bool baking = false;
};

// Sandbox uses this optional service on the engine's main thread.
struct IEditor
{
	virtual ~IEditor() = default;
	virtual SEditorStatus GetEditorStatus() const = 0;
	// The caller owns the settings container. The renderer only borrows it for these calls.
	virtual bool SaveSettings(const SSettings& settings, SEditorText& error) = 0;
	virtual bool PreviewSettings(const SSettings& settings, bool showProbes, SEditorText& error) = 0;
	virtual void RestoreSettings() = 0;
	virtual void ReloadAtlas() = 0;
	virtual void CheckScene() = 0;
	virtual void DescribeSceneChanges(const SAtlasInfo& info, SEditorText& reason) const = 0;
	virtual bool StartBake(SEditorText& error) = 0;
	virtual void AdvanceBake() = 0;
	virtual void CancelBake() = 0;
	virtual bool SuggestDetailGrid(const SSettings& settings, uint32 parent, SProbeGrid& result, SEditorText& error) const = 0;
	virtual bool StartLocalBake(const AABB& region, SEditorText& error) = 0;
};

inline IEditor* GetEditor()
{
	if (!gEnv || !gEnv->pSystem || !gEnv->IsEditor() || gEnv->mMainThreadId != CryGetCurrentThreadId())
		return nullptr;
	IEditor* result = nullptr;
	gEnv->pSystem->GetISystemEventDispatcher()->OnSystemEvent(ESYSTEM_EVENT_STATIC_DDGI_CHANGED,
		static_cast<UINT_PTR>(EStaticDDGIEvent::QueryEditor), reinterpret_cast<UINT_PTR>(&result));
	return result;
}
}
