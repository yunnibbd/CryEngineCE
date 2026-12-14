// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"

#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110

#include "StaticDDGI.h"
#include "StaticDDGIFilter.h"
#include <D3DCompiler.h>
#include "D3D_SVO.h"
#include "Common/RenderView.h"
#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/IStatObj.h>
#include <Cry3DEngine/ITimeOfDay.h>
#include <CryMath/CryHalf.inl>
#include <CryPhysics/physinterface.h>
#include <CryRenderer/IRenderAuxGeom.h>
#include <CryString/StringUtils.h>
#include <CrySystem/File/CryFile.h>
#include <CrySystem/XML/IXml.h>

#include "StaticDDGIFilter.inl"

namespace
{
using namespace StaticDDGI;
constexpr int kOctSize = 8;
constexpr int kTileSize = TileSize;
constexpr int kCaptureSize = 32;
constexpr int kCubePixels = 6 * kCaptureSize * kCaptureSize;

static_assert(sizeof(SFileHeader) == 8 && sizeof(SBakeStamp) == 12 && sizeof(SSceneStamp) == 24 && sizeof(SProbeGridDimensions) == 28 && sizeof(Quat) == 16
    && sizeof(CryHalf4) == TexelSize, "Unexpected static DDGI file layout");

struct SCubeRay
{
	Vec3 direction;
	float solidAngle;
	float distanceScale;
};

std::vector<SCubeRay> MakeCubeRays()
{
	std::vector<SCubeRay> rays;
	rays.reserve(kCubePixels);
	for (int side = 0; side < 6; ++side)
	{
		const Matrix33 rotation = CTexture::GetEnvironmentCubeFaceRotation(side);
		for (int y = 0; y < kCaptureSize; ++y)
		{
			const float v = (2.f * y + 1.f) / kCaptureSize - 1.f;
			for (int x = 0; x < kCaptureSize; ++x)
			{
				const float u = (2.f * x + 1.f) / kCaptureSize - 1.f;
				const Vec3 direction = rotation * Vec3(u, 1.f, v);
				const float length = direction.GetLength();
				rays.push_back({ direction / length, 1.f / (length * length * length), length * 0.25f });
			}
		}
	}
	return rays;
}

Vec3 UnpackOctahedron(int x, int y, int size = kOctSize)
{
	Vec3 direction((2.f * x + 1.f) / size - 1.f, (2.f * y + 1.f) / size - 1.f, 0.f);
	direction.z = 1.f - fabsf(direction.x) - fabsf(direction.y);
	const float fold = max(0.f, -direction.z);
	direction.x += direction.x >= 0.f ? -fold : fold;
	direction.y += direction.y >= 0.f ? -fold : fold;
	return direction.GetNormalized();
}

void CopyOctahedronBorders(CryHalf4* tile, uint32 stride, int size = kOctSize)
{
	const int extent = size + 2;
	for (int i = 1; i <= size; ++i)
	{
		tile[i] = tile[stride + extent - 1 - i];
		tile[(extent - 1) * stride + i] = tile[size * stride + extent - 1 - i];
		tile[i * stride] = tile[(extent - 1 - i) * stride + 1];
		tile[i * stride + extent - 1] = tile[(extent - 1 - i) * stride + size];
	}
	tile[0] = tile[size * stride + size];
	tile[extent - 1] = tile[size * stride + 1];
	tile[(extent - 1) * stride] = tile[stride + size];
	tile[(extent - 1) * stride + extent - 1] = tile[stride + 1];
}

std::vector<Vec4> FilterDirections(bool fine)
{
	std::vector<Vec4> directions;
	for (int size : { kOctSize, fine ? 16 : kOctSize })
		for (int y = 0; y < size; ++y)
			for (int x = 0; x < size; ++x)
				directions.emplace_back(UnpackOctahedron(x, y, size), size == 16 ? 1.f : 0.f);
	return directions;
}

std::vector<float> MakeFilters(const std::vector<SCubeRay>& rays, const std::vector<Vec4>& directions)
{
	std::vector<float> weights;
	weights.reserve(rays.size() * directions.size());
	for (size_t i = 0; i < directions.size(); ++i)
	{
		const Vec3 direction(directions[i].x, directions[i].y, directions[i].z);
		float sum = 0.f;
		const size_t first = weights.size();
		for (const auto& ray : rays)
		{
			const float c = clamp_tpl(direction.Dot(ray.direction), 0.f, 1.f);
			const float w = ray.solidAngle * (i < 64 ? c : powf(c, directions[i].w > 0.f ? 96.f : 48.f));
			weights.push_back(w);
			sum += w;
		}
		for (size_t j = first; j < weights.size(); ++j)
			weights[j] /= sum;
	}
	return weights;
}

bool FilterProbe(const std::vector<SCubeRay>& rays, const std::vector<float>& filters, const DynArray<uint16_t>& radiance,
                 const DynArray<float>& depth, float invSpacing, Vec4* result)
{
	if (radiance.size() != kCubePixels * 4 || depth.size() != kCubePixels)
		return false;

	std::vector<Vec3> colors(kCubePixels);
	std::vector<Vec2> distances(kCubePixels);
	for (int i = 0; i < kCubePixels; ++i)
	{
		const uint16_t* pixel = radiance.data() + 4 * i;
		if ((pixel[0] & 0x7c00) == 0x7c00 || (pixel[1] & 0x7c00) == 0x7c00 || (pixel[2] & 0x7c00) == 0x7c00)
			return false;
		colors[i] = Vec3(CryConvertHalfToFloat(pixel[0]), CryConvertHalfToFloat(pixel[1]), CryConvertHalfToFloat(pixel[2]));
		if (!std::isfinite(depth[i]))
			return false;
		const float distance = clamp_tpl(depth[i] * rays[i].distanceScale * invSpacing, 0.f, 1.f);
		distances[i] = Vec2(distance, distance * distance);
	}

	for (size_t j = 0; j < filters.size() / kCubePixels; ++j)
	{
		const float* weights = filters.data() + j * kCubePixels;
		if (j < 64)
		{
			Vec3 diffuse(ZERO);
			for (int i = 0; i < kCubePixels; ++i)
				diffuse += colors[i] * weights[i];
			result[j] = Vec4(diffuse, 1.f);
		}
		else
		{
			Vec2 moments(ZERO);
			for (int i = 0; i < kCubePixels; ++i)
				moments += distances[i] * weights[i];
			result[j] = Vec4(moments.x, moments.y, 0.f, 1.f);
		}
	}
	return true;
}

bool StoreProbe(const Vec4* result, CryHalf4* tile, const SLayout& layout, float scale, const Vec2& relocation)
{
	const uint32 stride = layout.Width();
	const int size = layout.TileHeight() - 2;
	for (int i = 0; i < 64; ++i)
	{
		const Vec4& c = result[i];
		if (!c.IsValid() || c.w < 0.99f)
			return false;
		tile[(1 + i / 8) * stride + 1 + i % 8] = CryHalf4(clamp_tpl(c.x * scale, 0.f, 65504.f),
			clamp_tpl(c.y * scale, 0.f, 65504.f), clamp_tpl(c.z * scale, 0.f, 65504.f), 1.f);
	}
	CryHalf4* vis = tile + kTileSize;
	for (int i = 0; i < size * size; ++i)
	{
		const Vec4& m = result[64 + i];
		if (!m.IsValid() || m.w < 0.99f)
			return false;
		vis[(1 + i / size) * stride + 1 + i % size] = CryHalf4(m.x, m.y, relocation.x, relocation.y);
	}
	CopyOctahedronBorders(tile, stride);
	CopyOctahedronBorders(vis, stride, size);
	return true;
}

template<typename F>
bool WriteLevelFile(const char* path, const F& write)
{
	CryPathString destination;
	gEnv->pCryPak->AdjustFileName(path, destination, ICryPak::FLAGS_FOR_WRITING);
	const wstring name = CryStringUtils::UTF8ToWStr(destination.c_str());
	const wstring temporary = name + L".tmp";
	FILE* file = _wfopen(temporary.c_str(), L"wb");
	if (!file)
		return false;
	const bool wrote = write(file);
	const bool closed = fclose(file) == 0;
	if (wrote && closed && MoveFileExW(temporary.c_str(), name.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
		return true;
	DeleteFileW(temporary.c_str());
	return false;
}

bool SaveBakedAtlas(const char* path, const SAtlasInfo& info, const std::vector<CryHalf4>& texels)
{
	return WriteLevelFile(path, [&](FILE* file)
	{
		const uint32 count = info.grids.size();
		const uint32 version = info.layout.fineVisibility ? FineVisibilityVersion : info.hasSceneStamp ? SceneStampVersion : info.HasCustomProbePlacement() ? ProbePlacementVersion
		    : info.hasStamp ? BakeInfoVersion : (count == 1 ? SingleVolumeVersion : MultivolumeVersion);
		const SFileHeader header{ FileMagic, version };
		if (fwrite(&header, sizeof(header), 1, file) != 1
		    || (version >= MultivolumeVersion && fwrite(&count, sizeof(count), 1, file) != 1)
		    || (version >= BakeInfoVersion && (fwrite(&info.stamp, sizeof(info.stamp), 1, file) != 1
		        || fwrite(info.preset.data(), 1, info.preset.size(), file) != info.preset.size())))
			return false;
		for (const SProbeGrid& grid : info.grids)
			if (fwrite(static_cast<const SProbeGridDimensions*>(&grid), sizeof(SProbeGridDimensions), 1, file) != 1)
				return false;
		if (version >= ProbePlacementVersion)
		{
			if (fwrite(&info.relocatedVolumes, sizeof(info.relocatedVolumes), 1, file) != 1)
				return false;
			for (const SProbeGrid& grid : info.grids)
				if (fwrite(&grid.rotation, sizeof(grid.rotation), 1, file) != 1)
					return false;
		}
		if (info.hasSceneStamp && fwrite(&info.scene, sizeof(info.scene), 1, file) != 1)
			return false;
		return fwrite(texels.data(), sizeof(CryHalf4), texels.size(), file) == texels.size();
	});
}

void SetAtlasSampling(CStaticDDGI::SProbeAtlas& atlas, const SLighting& lighting)
{
	atlas.sampling = Vec4(lighting.intensity, lighting.normalBias, 1.f / lighting.blendWidth, 0.f);
	for (uint32 i = 0; i < atlas.volumeCount; ++i)
	{
		auto& volume = atlas.volumes[i];
		const Vec4& originAndInvSpacing = volume.originAndInvSpacing;
		const Vec3 origin(originAndInvSpacing.x, originAndInvSpacing.y, originAndInvSpacing.z);
		const Vec4& size = volume.gridSizeAndOffset;
		const float spacing = 1.f / originAndInvSpacing.w;
		const Vec3 span = spacing * Vec3(size.x - 1.f, size.y - 1.f, size.z - 1.f);
		const Vec3 padding(spacing * lighting.blendWidth + 1.f);
		const OBB box = OBB::CreateOBBfromAABB(volume.rotation, AABB(-padding, span + padding));
		volume.bounds = AABB::CreateAABBfromOBB(origin, box);
	}
}

// Prepare only the GPU copy. The saved atlas and its CRC always describe the original captures.
void PrepareProbeSamples(const SAtlasInfo& info, std::vector<CryHalf4>& texels, bool finalBounce)
{
	// An octahedral texel represents a solid angle proportional to 1/|unfolded|^3.
	// Weight sky visibility by projected solid angle over the upper hemisphere.
	float weights[kOctSize][kOctSize];
	float skyWeights[kOctSize][kOctSize];
	float sum = 0.f, skySum = 0.f;
	for (int y = 0; y < kOctSize; ++y)
		for (int x = 0; x < kOctSize; ++x)
		{
			const Vec3 d = UnpackOctahedron(x, y);
			const float invLength = fabsf(d.x) + fabsf(d.y) + fabsf(d.z);
			weights[y][x] = invLength * invLength * invLength;
			skyWeights[y][x] = weights[y][x] * max(d.z, 0.f);
			sum += weights[y][x];
			skySum += skyWeights[y][x];
		}

	const uint32 stride = info.layout.Width();
	for (uint32 probe = 0; probe < info.layout.probeCount; ++probe)
	{
		CryHalf4* tile = texels.data() + info.layout.Tile(probe);
		if (tile[stride + 1].w == 0)
			continue;

		// The displacement is constant across the tile. Read it with irradiance so that
		// even a relocated probe only needs a single, correctly directed visibility fetch.
		const CryHalf4& metadata = tile[stride + 1 + kTileSize];
		const float delta = info.relocatedVolumes ? CryConvertHalfToFloat(metadata.z) : 0.f;
		const float axis = CryConvertHalfToFloat(metadata.w);
		const float tag = delta != 0.f ? 1.f + axis + delta : 1.f;

		Vec3 mean(ZERO);
		float openSky = 0.f;
		if (finalBounce)
		{
			for (int y = 0; y < kOctSize; ++y)
				for (int x = 0; x < kOctSize; ++x)
				{
					const CryHalf4* t = tile + (y + 1) * stride + x + 1;
					mean += Vec3(CryConvertHalfToFloat(t->x), CryConvertHalfToFloat(t->y), CryConvertHalfToFloat(t->z)) * weights[y][x];
					const uint32 step = info.layout.fineVisibility ? 2 : 1;
					const CryHalf4* vis = tile + kTileSize + (step * y + 1) * stride + step * x + 1;
					float distance = CryConvertHalfToFloat(vis->x);
					if (step == 2)
						distance = 0.25f * (distance + CryConvertHalfToFloat(vis[1].x) + CryConvertHalfToFloat(vis[stride].x) + CryConvertHalfToFloat(vis[stride + 1].x));
					// Captured depths saturate at four cells. Fade the last cell to avoid a hard classification.
					openSky += skyWeights[y][x] * clamp_tpl(4.f * distance - 3.f, 0.f, 1.f);
				}
		}
		// Approximate residual diffuse bounces in enclosed spaces from this probe alone.
		// Bound the returned energy by its measured mean. Never borrow energy across a wall.
		const float enclosed = max(0.f, 1.f - 2.f * openSky / skySum);
		const Vec3 bounce = mean * (enclosed * enclosed / sum);
		for (int y = 1; y <= kOctSize; ++y)
			for (int x = 1; x <= kOctSize; ++x)
			{
				CryHalf4& t = tile[y * stride + x];
				t = CryHalf4(min(65504.f, CryConvertHalfToFloat(t.x) + bounce.x),
				             min(65504.f, CryConvertHalfToFloat(t.y) + bounce.y),
				             min(65504.f, CryConvertHalfToFloat(t.z) + bounce.z), tag);
			}
		CopyOctahedronBorders(tile, stride);
	}
}

bool UploadProbeAtlas(CStaticDDGI::SProbeAtlas& destination, const SAtlasInfo& info,
                      std::vector<CryHalf4> texels, uint32& version, const SLighting& lighting, bool enteringStaticDDGI = false, bool finalBounce = true)
{
	const SLayout& layout = info.layout;
	PrepareProbeSamples(info, texels, finalBounce);
	bool uploaded = false;
	gcpRendD3D->ExecuteRenderThreadCommand([&]
	{
		CryFixedStringT<64> name;
		name.Format("$StaticDDGI_%u", ++version);
		_smart_ptr<CTexture> texture;
		texture.Assign_NoAddRef(CTexture::GetOrCreate2DTexture(name.c_str(), layout.Width(), layout.Height(), 1,
			FT_DONT_STREAM | FT_NOMIPS, reinterpret_cast<const byte*>(texels.data()), eTF_R16G16B16A16F));
		if (texture && texture->GetDevTexture())
		{
			uint32 offset = 0;
			for (uint32 i = 0; i < info.grids.size(); ++i)
			{
				const SProbeGrid& grid = info.grids[i];
				auto& volume = destination.volumes[i];
				volume.originAndInvSpacing = Vec4(grid.origin, 1.f / grid.spacing);
				volume.gridSizeAndOffset = Vec4(float(grid.nx), float(grid.ny), float(grid.nz), float(offset));
				volume.rotation = grid.rotation;
				volume.hasRelocatedProbes = (info.relocatedVolumes & (1u << i)) != 0;
				if (volume.hasRelocatedProbes)
				{
					AABB moved(AABB::RESET);
					for (uint32 j = 0; j < grid.ProbeCount(); ++j)
					{
						const CryHalf4& meta = texels[layout.Tile(offset + j) + layout.Width() + 1 + kTileSize];
						if (meta.z & 0x7fff)
							moved.Add(Vec3(float(j % grid.nx), float(j / grid.nx % grid.ny), float(j / (grid.nx * grid.ny))));
					}
					volume.hasRelocatedProbes = !moved.IsReset();
					volume.relocationMin = moved.min;
					volume.relocationMax = moved.max;
				}
				offset += grid.ProbeCount();
			}
			// Runtime priority is independent of the order of probe tiles in the texture.
			std::stable_sort(destination.volumes, destination.volumes + info.grids.size(),
				[](const CStaticDDGI::SProbeVolume& a, const CStaticDDGI::SProbeVolume& b)
				{
					return a.originAndInvSpacing.w > b.originAndInvSpacing.w;
				});
			destination.texture = std::move(texture);
			destination.volumeCount = info.grids.size();
			destination.inverseTextureSize = Vec4(1.f / layout.Width(), 1.f / layout.Height(), layout.fineVisibility ? 1.f : 0.f, 0.f);
			SetAtlasSampling(destination, lighting);
			uploaded = true;
#if defined(FEATURE_SVO_GI)
			if (enteringStaticDDGI)
			{
				if (auto* pSvoRenderer = CSvoRenderer::GetInstance())
					pSvoRenderer->ScheduleSunRsmRelease();
			}
#endif
		}
	}, ERenderCommandFlags::FlushAndWait);
	return uploaded;
}

bool SupportsTiledShading()
{
	return CRenderer::CV_r_DeferredShadingTiled >= 2 && CRenderer::CV_r_DeferredShadingTiled <= 3
	    && !CRenderer::CV_r_GraphicsPipelineMobile;
}

bool ReadFloat(const char* text, float& value)
{
	char* end = nullptr;
	value = strtof(text, &end);
	return end != text && *end == '\0' && std::isfinite(value);
}

bool ReadCount(const char* text, uint32& value)
{
	char* end = nullptr;
	const unsigned long parsed = strtoul(text, &end, 10);
	if (end == text || *end != '\0' || parsed < 2 || parsed > MaxAxis)
		return false;
	value = uint32(parsed);
	return true;
}

bool ReadBakeVolume(IConsoleCmdArgs* args, int first, SVolume& volume)
{
	const int count = args->GetArgCount() - first;
	SProbeGrid& grid = volume.grid;
	return (count == 7 || count == 8)
		&& ReadFloat(args->GetArg(first), grid.origin.x) && ReadFloat(args->GetArg(first + 1), grid.origin.y)
		&& ReadFloat(args->GetArg(first + 2), grid.origin.z) && ReadFloat(args->GetArg(first + 3), grid.spacing)
		&& ReadCount(args->GetArg(first + 4), grid.nx) && ReadCount(args->GetArg(first + 5), grid.ny)
		&& ReadCount(args->GetArg(first + 6), grid.nz) && grid.IsValid()
		&& (count == 7 || (ReadFloat(args->GetArg(first + 7), volume.irradianceScale)
		                   && volume.irradianceScale > 0.f && volume.irradianceScale <= 4.f));
}

template<typename T>
void AddBakeValue(CCrc32& crc, const T& value)
{
	crc.Add(&value, sizeof(value));
}

void AddBakeMaterial(CCrc32& crc, IMaterial* material)
{
	if (!material)
		return;
	crc.AddLowercase(material->GetName());
	const auto& item = material->GetShaderItem();
	if (item.m_pShader)
		crc.AddLowercase(item.m_pShader->GetName());
	if (auto* resources = item.m_pShaderResources)
	{
		for (const auto slot : { EFTT_DIFFUSE, EFTT_EMITTANCE, EFTT_SPECULAR })
		{
			AddBakeValue(crc, resources->GetColorValue(slot));
			AddBakeValue(crc, resources->GetStrengthValue(slot));
			if (const auto* texture = resources->GetTexture(slot))
				crc.AddLowercase(texture->m_Name.c_str());
		}
		AddBakeValue(crc, resources->GetAlphaRef());
	}
	for (int i = 0; i < material->GetSubMtlCount(); ++i)
		AddBakeMaterial(crc, material->GetSubMtl(i));
}

// The octree can return the same objects in a different order after a move or a reload.
uint32 SortedBakeHash(std::vector<uint32>& values)
{
	std::sort(values.begin(), values.end());
	return values.empty() ? 0 : CCrc32::Compute(values.data(), values.size() * sizeof(uint32));
}

SSceneStamp GetBakeScene(const std::vector<SProbeGrid>& grids, std::vector<std::pair<uint32, AABB>>* entries = nullptr)
{
	I3DEngine& engine = *gEnv->p3DEngine;
	SSceneStamp stamp;
	std::vector<uint32> geometry, materials, lights;
	std::vector<IRenderNode*> nodes;
	CCrc32 terrain;
	for (const SProbeGrid& grid : grids)
	{
		// Cover the grid and nearby occluders, including geometry just outside the volume.
		const auto box = OBB::CreateOBBfromAABB(grid.rotation, AABB(Vec3(ZERO), grid.Size()));
		AABB bounds = AABB::CreateAABBfromOBB(grid.origin, box);
		bounds.Expand(Vec3(max(16.f, 4.f * grid.spacing)));
		for (const auto type : { eERType_Brush, eERType_Vegetation, eERType_Road, eERType_Light })
		{
			nodes.resize(engine.GetObjectsByTypeInBox(type, bounds));
			if (nodes.empty())
				continue;
			engine.GetObjectsByTypeInBox(type, bounds, nodes.data());
			for (IRenderNode* node : nodes)
			{
				if (node->IsHidden())
					continue;
				CCrc32 crc;
				if (type == eERType_Light)
				{
					const auto* source = static_cast<ILightSource*>(node);
					const SRenderLight& light = source->GetLightProperties();
					if (light.m_Flags & DLF_SUN)
						continue;
					AddBakeValue(crc, source->GetMatrix());
					AddBakeValue(crc, light.m_BaseColor);
					AddBakeValue(crc, light.m_fClipRadius);
					AddBakeValue(crc, light.m_fLightFrustumAngle);
					AddBakeValue(crc, light.m_Flags & (DLF_LIGHTTYPE_MASK | DLF_CASTSHADOW_MAPS));
					lights.push_back(crc.Get());
					continue;
				}
				AddBakeValue(crc, type);
				if (type == eERType_Brush)
					AddBakeValue(crc, static_cast<IBrush*>(node)->GetMatrix());
				else
					AddBakeValue(crc, node->GetBBox());
				IStatObj* model = node->GetEntityStatObj();
				if (model)
					crc.AddLowercase(model->GetFilePath());
				geometry.push_back(crc.Get());
				IMaterial* material = node->GetMaterial();
				AddBakeMaterial(crc, material ? material : (model ? model->GetMaterial() : nullptr));
				materials.push_back(crc.Get());
				if (entries)
					entries->emplace_back(crc.Get(), node->GetBBox());
			}
		}
		if (engine.GetITerrain())
		{
			const float size = float(engine.GetTerrainSize());
			const float step = max(engine.GetHeightMapUnitSize(), max(bounds.GetSize().x, bounds.GetSize().y) / 256.f);
			for (float y = max(0.f, bounds.min.y); y < min(size, bounds.max.y); y += step)
				for (float x = max(0.f, bounds.min.x); x < min(size, bounds.max.x); x += step)
				{
					AddBakeValue(terrain, engine.GetTerrainElevation(x, y));
					AddBakeValue(terrain, engine.GetTerrainHole(x, y));
				}
		}
	}
	stamp.geometry = SortedBakeHash(geometry);
	stamp.materials = SortedBakeHash(materials);
	stamp.lights = SortedBakeHash(lights);
	stamp.terrain = terrain.Get();
	ITimeOfDay& tod = *engine.GetTimeOfDay();
	CCrc32 environment;
	const auto& sun = tod.GetSunParams();
	AddBakeValue(environment, sun.latitude);
	AddBakeValue(environment, sun.longitude);
	AddBakeValue(environment, sun.sunLinkedToTOD);
	environment.AddLowercase(tod.GetSkyParams().materialDefSpec.c_str());
	for (int i = 0; i < tod.GetVariableCount(); ++i)
	{
		ITimeOfDay::SVariableInfo variable = {};
		if (tod.GetVariableInfo(i, variable))
			AddBakeValue(environment, variable.fValue);
	}
	stamp.environment = environment.Get();
	return stamp;
}

bool IsBlockedProbe(const Vec3& position)
{
	I3DEngine* engine = gEnv->p3DEngine;
	const float terrainSize = float(engine->GetTerrainSize());
	if (engine->GetITerrain() && position.x >= 0.f && position.y >= 0.f && position.x < terrainSize && position.y < terrainSize
	    && position.z < engine->GetTerrainElevation(position.x, position.y)
	    && !engine->GetTerrainHole(position.x, position.y))
		return true;

	if (!gEnv->pPhysicalWorld)
		return false;
	IPhysicalEntity** entities = nullptr;
	const Vec3 padding(0.01f);
	const int count = gEnv->pPhysicalWorld->GetEntitiesInBox(position - padding, position + padding, entities, ent_static | ent_ignore_noncolliding);
	pe_status_contains_point status;
	status.pt = position;
	for (int i = 0; i < count; ++i)
	{
		if (entities[i]->GetStatus(&status))
			return true;
	}
	return false;
}

bool FindProbePosition(const SVolume& volume, Vec3& position, Vec2& relocation, bool allowDiagonal)
{
	relocation = Vec2(ZERO);
	if (!IsBlockedProbe(position))
		return true;
	if (!volume.relocateBlockedProbes)
		return false;

	// Try the shortest displacement first. Keep it inside the probe's original cell.
	constexpr float distances[] = { 0.125f, 0.25f, 0.4375f };
	constexpr int axes[] = { 2, 0, 1 };
	for (float distance : distances)
	{
		for (int axis : axes)
		{
			for (float sign : { 1.f, -1.f })
			{
				const float displacement = sign * distance;
				Vec3 candidate = position;
				candidate[axis] += displacement * volume.grid.spacing;
				if (!IsBlockedProbe(candidate))
				{
					position = candidate;
					relocation = Vec2(displacement, float(axis));
					return true;
				}
			}
		}
	}
	// Legacy v5 readers only support axial offsets.
	if (!allowDiagonal)
		return false;
	// For narrow diagonal gaps, try a displacement along two world axes.
	for (float extent : { 0.125f, 0.25f })
		for (int code = 0; code < 27; ++code)
		{
			const Vec3 direction(float(code % 3 - 1), float((code / 3) % 3 - 1), float(code / 9 - 1));
			if (direction.GetLengthSquared() != 2.f)
				continue;
			const Vec3 candidate = position + direction * (extent * volume.grid.spacing);
			if (!IsBlockedProbe(candidate))
			{
				position = candidate;
				relocation = Vec2(extent, float(3 + code));
				return true;
			}
		}
	return false;
}
}

void CStaticDDGI::RegisterConsole()
{
	m_mode = REGISTER_INT_CB("r_StaticDDGI", 0, VF_NULL,
		"0: use the level's SVOGI settings. 1: use baked static DDGI volumes when available (D3D11 tiled deferred).",
		[](ICVar*) { gcpRendD3D->GetStaticDDGI().OnModeChanged(); });
	m_projectMode = m_mode->GetIVal();
	if (gEnv->IsEditor())
	{
		m_gpuFilter = REGISTER_INT("r_StaticDDGIBakeGPU", 1, VF_NULL, "Filter probe captures on the D3D11 GPU. Set to 0 for the CPU reference.");
		REGISTER_COMMAND("r_StaticDDGIBake", [](IConsoleCmdArgs* args) { gcpRendD3D->GetStaticDDGI().Bake(args); }, VF_CHEAT,
			"Bake all grids, use local x y z radius for an area, or x y z spacing nx ny nz [irradianceScale=1] for one grid.");
		REGISTER_COMMAND("r_StaticDDGIVolume", [](IConsoleCmdArgs* args) { gcpRendD3D->GetStaticDDGI().EditVolumes(args); }, VF_CHEAT,
			"List saved volumes, set one with set name x y z spacing nx ny nz [irradianceScale=1], or remove one with remove name.");
		m_preview = REGISTER_INT_CB("r_StaticDDGIPreview", 0, VF_NULL,
			"Draw authored volume bounds and probe locations in Sandbox. Red points are inside static collision or terrain.",
			[](ICVar*) { gcpRendD3D->GetStaticDDGI().UpdateEditorPreview(); });
	}

	if (!m_tiledShading)
	{
		m_tiledShading = iConsole->GetCVar("r_DeferredShadingTiled");
		if (m_tiledShading)
		{
			m_tiledShadingCallback = m_tiledShading->AddOnChange([this]
			{
				if (m_active != SupportsTiledShading())
					UpdateSelection();
			});
		}
	}
}

void CStaticDDGI::UnregisterConsole()
{
	if (m_tiledShading)
	{
		m_tiledShading->RemoveOnChangeFunctor(m_tiledShadingCallback);
		m_tiledShading = nullptr;
	}
	OnLevelUnloading();
	if (!m_mode)
		return;

	if (m_preview)
	{
		iConsole->UnregisterVariable("r_StaticDDGIBakeGPU");
		m_gpuFilter = nullptr;
		iConsole->RemoveCommand("r_StaticDDGIBake");
		iConsole->RemoveCommand("r_StaticDDGIVolume");
		iConsole->UnregisterVariable("r_StaticDDGIPreview");
		m_preview = nullptr;
	}
	iConsole->UnregisterVariable("r_StaticDDGI");
	m_mode = nullptr;
}

// Per-level authoring data. Keep the intermediate bounces out of the game package.
// A new bake only replaces the last usable cache after the atlas is saved.
struct CStaticDDGI::SBakeCache
{
	SBakeStamp stamp;
	string preset;
	SSceneStamp scene;
	uint32 placement = 0;
	std::vector<std::pair<uint32, AABB>> nodes;
	std::vector<std::vector<CryHalf4>> images;

	bool CanReuse(const SBakeCache& next, const AABB& region) const
	{
		if (stamp.volumes != next.stamp.volumes || stamp.timeOfDay != next.stamp.timeOfDay
		    || preset != next.preset || scene.environment != next.scene.environment
		    || scene.terrain != next.scene.terrain || scene.lights != next.scene.lights
		    || placement != next.placement || images.size() != next.images.size())
			return false;

		// Reject a selection that misses an old or new object extent. This also
		// handles deleted objects and moves across the selected region's boundary.
		auto outside = [&](const SBakeCache& data)
		{
			std::vector<uint32> signatures;
			for (const auto& node : data.nodes)
				if (!region.IsContainPoint(node.second.min) || !region.IsContainPoint(node.second.max))
					signatures.push_back(node.first);
			std::sort(signatures.begin(), signatures.end());
			return signatures;
		};
		return outside(*this) == outside(next);
	}
};

struct CStaticDDGI::SBakeTask
{
	struct SProbe
	{
		size_t tile;
		float invSpacing;
		float irradianceScale;
		Vec2 relocation;
	};

	string levelFile;
	SAtlasInfo info;
	std::vector<Vec3> positions;
	std::vector<SProbe> probes;
	struct SStep
	{
		std::vector<size_t> indices;
		std::vector<Vec3> positions;
		std::vector<float> invSpacing;
	};
	std::vector<SStep> steps;
	std::shared_ptr<SBakeCache> cache = std::make_shared<SBakeCache>();
	std::unique_ptr<CStaticDDGIFilter> gpu;
	std::vector<SCubeRay> rays;
	std::vector<float> filters;
	size_t total = 0;
	size_t pass = 0;
	size_t next = 0;
	size_t completed = 0;
	uint32 relocatedProbes = 0;
	bool capturing = false;
};

void CStaticDDGI::SetLevelLighting(const SLighting& lighting)
{
	m_levelLighting = lighting;
}

void CStaticDDGI::OnLevelLoaded()
{
	const char* folder = gEnv->p3DEngine->GetLevelFilePath("");
	m_levelFile = folder && *folder ? gEnv->p3DEngine->GetLevelFilePath(AtlasName) : "";
	if (gEnv->IsEditor())
	{
		RestoreSettings();
		RefreshAtlasInfo();
	}
	else
	{
		ApplyLighting(m_levelLighting);
	}
}

void CStaticDDGI::OnLevelUnloading()
{
	CancelBake();
	m_cache.reset();
	m_levelFile.clear();
	m_previewGrids.clear();
	m_previewPoints.clear();
	m_previewRelocatedPoints.clear();
	m_previewBlockedPoints.clear();
	m_atlasInfo = SAtlasInfo();
	m_atlasStatus = EAtlasStatus::Missing;
	m_editorSignature = 0;
	m_sceneChanges = {};
	m_bakeMessage.clear();
	m_levelLighting = SLighting();
	ApplyLighting(m_levelLighting);
}

void CStaticDDGI::OnModeChanged()
{
	if (m_applyingMode || !m_mode)
		return;
	// A console switch during a Sandbox level only applies to that level.
	const bool editorLevelIsOpen = gEnv->IsEditor() && !m_levelFile.empty();
	if (!editorLevelIsOpen && m_lighting.mode == EMode::Project)
		m_projectMode = m_mode->GetIVal();
	UpdateSelection();
}

void CStaticDDGI::ApplyLighting(const SLighting& lighting)
{
	const bool updateSampling = m_lighting.intensity != lighting.intensity || m_lighting.normalBias != lighting.normalBias
	    || m_lighting.blendWidth != lighting.blendWidth;
	m_lighting = lighting;
	if (m_mode)
	{
		m_applyingMode = true;
		m_mode->Set(lighting.mode == EMode::Project ? m_projectMode : static_cast<int>(lighting.mode));
		m_applyingMode = false;
	}
	if (updateSampling && m_active)
	{
		gcpRendD3D->ExecuteRenderThreadCommand([this, lighting] { SetAtlasSampling(m_atlas, lighting); }, ERenderCommandFlags::FlushAndWait);
	}
	UpdateSelection();
}

void CStaticDDGI::ClearAtlas()
{
#if defined(FEATURE_SVO_GI)
	m_svogiRequest = 0;
#endif
	if (!m_active)
		return;

	gcpRendD3D->ExecuteRenderThreadCommand([this] { m_atlas.texture.reset(); }, ERenderCommandFlags::FlushAndWait);
	m_active = false;
	iSystem->GetISystemEventDispatcher()->OnSystemEvent(
		ESYSTEM_EVENT_STATIC_DDGI_CHANGED, static_cast<UINT_PTR>(EStaticDDGIEvent::SvogiActive), 0);
}

#if defined(FEATURE_SVO_GI)
void CStaticDDGI::OnSvogiReady(UINT_PTR request)
{
	if (m_svogiRequest && request == m_svogiRequest && m_mode && m_mode->GetIVal() != 1)
		ClearAtlas();
}
#endif

void CStaticDDGI::UpdateSelection(bool forceReload)
{
#if defined(FEATURE_SVO_GI)
	if (m_active && !m_levelFile.empty() && m_mode && SupportsTiledShading())
	{
		if (m_mode->GetIVal() != 1)
		{
			if (!m_svogiRequest)
			{
				m_svogiRequest = ++m_svogiRequestSequence;
				iSystem->GetISystemEventDispatcher()->OnSystemEvent(
					ESYSTEM_EVENT_STATIC_DDGI_CHANGED, static_cast<UINT_PTR>(EStaticDDGIEvent::PrepareSvogi), m_svogiRequest);
			}
			return;
		}

		if (m_svogiRequest)
		{
			m_svogiRequest = 0;
			iSystem->GetISystemEventDispatcher()->OnSystemEvent(
				ESYSTEM_EVENT_STATIC_DDGI_CHANGED, static_cast<UINT_PTR>(EStaticDDGIEvent::DdgiActive), 0);
			if (!forceReload)
				return;
		}
	}
#endif
	if (m_levelFile.empty() || !m_mode || m_mode->GetIVal() != 1)
	{
		ClearAtlas();
		return;
	}
	if (m_active && SupportsTiledShading() && !forceReload)
		return;

	CCryFile file;
	const int flags = ICryPak::FOPEN_HINT_QUIET | (gEnv->IsEditor() ? ICryPak::FOPEN_ONDISK : 0);
	if (!SupportsTiledShading() || !file.Open(m_levelFile.c_str(), "rb", flags))
	{
		ClearAtlas();
		iLog->Log("Static DDGI unavailable for %s. Using the level's SVOGI settings.", m_levelFile.c_str());
		return;
	}

	SAtlasInfo info;
	if (!ReadAtlasInfo(file, info))
	{
		ClearAtlas();
		CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_WARNING, "Invalid static DDGI data in %s", m_levelFile.c_str());
		return;
	}

	const SLayout& layout = info.layout;
	std::vector<CryHalf4> texels(layout.TexelCount());
	if (file.ReadTypeRaw(texels.data(), texels.size()) != texels.size() * sizeof(CryHalf4)
	    || !InspectAtlasTexels(info, texels.data(), texels.size() * sizeof(CryHalf4)) || !info.usableProbes
	    || !UploadProbeAtlas(m_atlas, info, std::move(texels), m_atlasVersion, m_lighting, !m_active))
	{
		ClearAtlas();
		CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_WARNING, "Could not validate or upload static DDGI atlas from %s", m_levelFile.c_str());
		return;
	}
	NotifyAtlasActive();
	iLog->Log("Static DDGI active for %s (%u probes, %ux%u atlas, %zu bytes)",
		m_levelFile.c_str(), layout.probeCount, layout.Width(), layout.Height(), layout.TexelCount() * sizeof(CryHalf4));
	if (info.grids.size() > 1)
		iLog->Log("Static DDGI loaded %zu volumes.", info.grids.size());
}

void CStaticDDGI::NotifyAtlasActive()
{
	if (m_active)
		return;
	m_active = true;
	iSystem->GetISystemEventDispatcher()->OnSystemEvent(
		ESYSTEM_EVENT_STATIC_DDGI_CHANGED, static_cast<UINT_PTR>(EStaticDDGIEvent::DdgiActive), 0);
}

bool CStaticDDGI::CanEdit() const
{
	return gEnv->IsEditor() && !gEnv->IsEditorGameMode() && !gEnv->IsEditorSimulationMode() && !m_levelFile.empty();
}

SEditorStatus CStaticDDGI::GetEditorStatus() const
{
	SEditorStatus status;
	status.levelFile.Set(m_levelFile.c_str());
	status.message.Set(m_bakeMessage.c_str());
	status.bakedPreset.Set(m_atlasInfo.preset.c_str());
	status.bakedTime = m_atlasInfo.stamp.timeOfDay;
	status.bakedProbes = m_atlasInfo.layout.probeCount;
	status.usableProbes = m_atlasInfo.usableProbes;
	status.relocatedProbes = m_atlasInfo.relocatedProbes;
	status.bottomProbes = m_atlasInfo.bottomProbes;
	status.usableBottomProbes = m_atlasInfo.usableBottomProbes;
	status.atlas = m_atlasStatus;
	status.outdatedReason = m_sceneChanges;
	if (status.atlas == EAtlasStatus::Current && m_atlasInfo.stamp.volumes != m_editorSignature)
		status.outdatedReason.Set("Probe settings have changed.");
	if (status.atlas == EAtlasStatus::Current && !status.outdatedReason.empty())
		status.atlas = EAtlasStatus::Outdated;
	status.canEdit = CanEdit();
	status.canBake = status.canEdit && SupportsTiledShading();
	status.active = m_active;
#if defined(FEATURE_SVO_GI)
	status.preparingSvogi = m_svogiRequest != 0;
#endif
	status.baking = m_bake != nullptr;
	if (m_bake)
	{
		status.totalCaptures = uint32(m_bake->total);
		status.completedCaptures = uint32(m_bake->completed);
	}
	return status;
}

bool CStaticDDGI::GetSettings(SSettings& settings, string& error) const
{
	if (!CanEdit())
	{
		error = "Open a saved level in Sandbox edit mode.";
		return false;
	}
	return ReadSettings(gEnv->p3DEngine->GetLevelFilePath(SettingsName), settings, error);
}

bool CStaticDDGI::SaveSettings(const SSettings& settings, SEditorText& result)
{
	string error;
	const bool saved = StoreSettings(settings, error);
	result.Set(error.c_str());
	return saved;
}

bool CStaticDDGI::StoreSettings(const SSettings& settings, string& error)
{
	if (!CanEdit() || m_bake)
	{
		error = "Static DDGI settings are unavailable during baking or outside Sandbox edit mode.";
		return false;
	}
	if (!settings.Validate(error))
		return false;

	const XmlNodeRef root = iSystem->CreateXmlNode("StaticDDGI");
	WriteLighting(root, settings.lighting);
	WriteBakeOptions(root, settings);
	for (const SVolume& volume : settings.volumes)
		WriteGrid(root->newChild("Volume"), volume);
	const XmlString xml = root->getXML();
	const string path = gEnv->p3DEngine->GetLevelFilePath(SettingsName);
	if (!WriteLevelFile(path, [&](FILE* file) { return fwrite(xml.data(), 1, xml.size(), file) == xml.size(); }))
	{
		error.Format("Could not save static DDGI settings to %s.", path.c_str());
		return false;
	}
	m_editorSignature = VolumeSignature(settings);
	ApplyLighting(settings.lighting);
	UpdateEditorPreview(settings);
	return true;
}

bool CStaticDDGI::PreviewSettings(const SSettings& settings, bool showProbes, SEditorText& result)
{
	if (!CanEdit() || m_bake)
		return false;
	string error;
	if (!settings.Validate(error))
	{
		result.Set(error.c_str());
		return false;
	}
	m_editorSignature = VolumeSignature(settings);
	ApplyLighting(settings.lighting);
	if (m_preview)
		m_preview->Set(showProbes ? 1 : 0);
	UpdateEditorPreview(settings);
	return true;
}

void CStaticDDGI::RestoreSettings()
{
	SSettings settings;
	string error;
	if (CanEdit() && !GetSettings(settings, error))
	{
		CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_WARNING, "%s", error.c_str());
		settings = SSettings();
	}
	m_editorSignature = VolumeSignature(settings);
	ApplyLighting(settings.lighting);
	UpdateEditorPreview(settings);
}

void CStaticDDGI::RefreshAtlasInfo()
{
	m_atlasInfo = SAtlasInfo();
	m_sceneChanges = {};
	m_atlasStatus = EAtlasStatus::Missing;
	CCryFile file;
	if (m_levelFile.empty() || !file.Open(m_levelFile, "rb", ICryPak::FOPEN_ONDISK | ICryPak::FOPEN_HINT_QUIET))
		return;
	m_atlasStatus = EAtlasStatus::Invalid;
	SAtlasInfo info;
	if (!ReadAtlasInfo(file, info))
		return;
	std::vector<CryHalf4> texels(info.layout.TexelCount());
	const size_t size = texels.size() * sizeof(CryHalf4);
	if (file.ReadRaw(texels.data(), size) != size || !InspectAtlasTexels(info, texels.data(), size))
		return;
	m_atlasInfo = std::move(info);
	if (m_atlasInfo.usableProbes)
		m_atlasStatus = m_atlasInfo.hasStamp ? EAtlasStatus::Current : EAtlasStatus::Legacy;
}

void CStaticDDGI::ReloadAtlas()
{
	if (!CanEdit() || m_bake)
		return;
	m_bakeMessage.clear();
	m_previewGrids.clear();
	RefreshAtlasInfo();
	if (m_mode && m_mode->GetIVal() == 1)
		UpdateSelection(true);
	CheckScene();
}

void CStaticDDGI::DescribeSceneChanges(const SAtlasInfo& info, SEditorText& reason) const
{
	reason = {};
	if (!info.hasStamp)
		return;
	ITimeOfDay* tod = gEnv->p3DEngine->GetTimeOfDay();
	if (stricmp(info.preset.c_str(), tod->GetCurrentPresetName()) != 0)
		reason.Set("Environment preset has changed.");
	else if (fabsf(info.stamp.timeOfDay - tod->GetTime()) > 0.001f)
		reason.Set("Time of day has changed.");
	else if (info.hasSceneStamp)
	{
		const SSceneStamp scene = GetBakeScene(info.grids);
		if (scene.geometry != info.scene.geometry)
			reason.Set("Static geometry has changed.");
		else if (scene.terrain != info.scene.terrain)
			reason.Set("Terrain has changed.");
		else if (scene.materials != info.scene.materials)
			reason.Set("Materials have changed.");
		else if (scene.lights != info.scene.lights)
			reason.Set("Scene lights have changed.");
		else if (scene.environment != info.scene.environment)
			reason.Set("Environment lighting has changed.");
	}
}

void CStaticDDGI::CheckScene()
{
	if (!CanEdit() || m_bake || m_atlasStatus != EAtlasStatus::Current)
		return;
	DescribeSceneChanges(m_atlasInfo, m_sceneChanges);
}

void CStaticDDGI::EditVolumes(IConsoleCmdArgs* args)
{
	SSettings settings;
	string error;
	if (!GetSettings(settings, error))
	{
		iLog->Log("%s", error.c_str());
		return;
	}

	const int argCount = args->GetArgCount();
	if (argCount == 1)
	{
		uint32 probeCount = 0;
		for (const SVolume& volume : settings.volumes)
		{
			const SProbeGrid& grid = volume.grid;
			iLog->Log("Static DDGI volume %s: origin (%.3f, %.3f, %.3f), spacing %.3f, grid %ux%ux%u, scale %.3f",
				volume.name.c_str(), grid.origin.x, grid.origin.y, grid.origin.z, grid.spacing, grid.nx, grid.ny, grid.nz,
				volume.irradianceScale);
			probeCount += grid.ProbeCount();
		}
		iLog->Log("%zu static DDGI volumes, %u/%u probes", settings.volumes.size(), probeCount, MaxProbes);
		return;
	}

	SVolume volume;
	const bool set = argCount >= 3 && strcmp(args->GetArg(1), "set") == 0 && ReadBakeVolume(args, 3, volume);
	const bool remove = argCount == 3 && strcmp(args->GetArg(1), "remove") == 0;
	if ((!set && !remove) || !*args->GetArg(2))
	{
		iLog->Log("Usage: r_StaticDDGIVolume set name x y z spacing nx ny nz [irradianceScale=1] or r_StaticDDGIVolume remove name");
		return;
	}

	volume.name = args->GetArg(2);
	auto it = std::find_if(settings.volumes.begin(), settings.volumes.end(), [&](const SVolume& item) { return item.name == volume.name; });
	if (set && it == settings.volumes.end())
		settings.volumes.push_back(volume);
	else if (set)
		*it = volume;
	else if (it != settings.volumes.end())
		settings.volumes.erase(it);
	else
	{
		iLog->Log("No static DDGI volume named %s.", volume.name.c_str());
		return;
	}
	if (!StoreSettings(settings, error))
		iLog->Log("%s", error.c_str());
	else
		iLog->Log("Saved static DDGI volume settings. Run r_StaticDDGIBake to update the atlas.");
}

void CStaticDDGI::UpdateEditorPreview()
{
	SSettings settings;
	string error;
	GetSettings(settings, error);
	UpdateEditorPreview(settings);
}

void CStaticDDGI::UpdateEditorPreview(const SSettings& settings)
{
	const bool show = m_preview && m_preview->GetIVal() != 0 && CanEdit();
	const uint32 signature = show ? VolumeSignature(settings) : 0;
	if (show && !m_previewGrids.empty() && m_previewSignature == signature)
		return;
	m_previewSignature = signature;
	m_previewGrids.clear();
	m_previewPoints.clear();
	m_previewRelocatedPoints.clear();
	m_previewBlockedPoints.clear();
	if (!show)
		return;
	for (const SVolume& volume : settings.volumes)
	{
		const SProbeGrid& grid = volume.grid;
		m_previewGrids.push_back(grid);
		for (uint32 i = 0; i < grid.ProbeCount(); ++i)
		{
			Vec3 position = grid.Position(i);
			Vec2 relocation(ZERO);
			if (!FindProbePosition(volume, position, relocation, settings.fineVisibility))
				m_previewBlockedPoints.push_back(position);
			else if (relocation.x != 0.f)
				m_previewRelocatedPoints.push_back(position);
			else
				m_previewPoints.push_back(position);
		}
	}
}

void CStaticDDGI::DrawEditorPreview(const SRenderingPassInfo& passInfo) const
{
	if (m_previewGrids.empty() || m_bake || gEnv->IsEditorGameMode())
		return;
	const CCamera& camera = passInfo.GetRenderView()->GetCamera(CCamera::eEye_Left);
	if (camera.m_bOmniCamera)
		return;
	if (auto* aux = gcpRendD3D->GetOrCreateIRenderAuxGeom(&camera))
	{
		// Keep this preview bound to the camera and output of the level view.
		aux->SetCurrentDisplayContext(passInfo.GetDisplayContextKey());
		SAuxGeomRenderFlags previewFlags(e_Def3DPublicRenderflags);
		previewFlags.SetDepthTestFlag(e_DepthTestOn);
		previewFlags.SetDepthWriteFlag(e_DepthWriteOff);
		aux->SetRenderFlags(previewFlags);
		for (const SProbeGrid& grid : m_previewGrids)
		{
			const OBB bounds = OBB::CreateOBBfromAABB(grid.rotation, AABB(Vec3(ZERO), grid.Size()));
			aux->DrawOBB(bounds, grid.origin, false, ColorB(0, 180, 255, 255), eBBD_Faceted);
		}
		if (!m_previewPoints.empty())
			aux->DrawPoints(m_previewPoints.data(), m_previewPoints.size(), ColorB(0, 255, 180, 255), 4);
		if (!m_previewRelocatedPoints.empty())
			aux->DrawPoints(m_previewRelocatedPoints.data(), m_previewRelocatedPoints.size(), ColorB(255, 192, 64, 255), 5);
		if (!m_previewBlockedPoints.empty())
		{
			previewFlags.SetDepthTestFlag(e_DepthTestOff);
			aux->SetRenderFlags(previewFlags);
			aux->DrawPoints(m_previewBlockedPoints.data(), m_previewBlockedPoints.size(), ColorB(255, 40, 0, 255), 5);
		}
		gcpRendD3D->SubmitAuxGeom(aux, false);
	}
}

bool CStaticDDGI::SuggestDetailGrid(const SSettings& settings, uint32 parent, SProbeGrid& result, SEditorText& error) const
{
	string reason;
	if (!CanEdit() || !gEnv->pPhysicalWorld || !settings.Validate(reason) || parent >= settings.volumes.size())
	{
		error.Set("Select a probe volume in a loaded level.");
		return false;
	}
	const SProbeGrid& grid = settings.volumes[parent].grid;
	uint32 available = MaxProbes;
	for (const auto& item : settings.volumes)
		available -= item.grid.ProbeCount();
	if (settings.volumes.size() >= MaxVolumes || grid.spacing < 0.5f || available < 27)
	{
		error.Set("Refinement needs a free volume, at least 27 free probes and a parent spacing of 0.5 m or more.");
		return false;
	}
	// Look for cells with nearby walls, opposing occluders or a ceiling.
	// Flat terrain alone must not pull a refinement away from a building.
	float best = 0.f;
	const Vec3 half(0.5f * grid.spacing);
	for (uint32 z = 0; z + 1 < grid.nz; ++z)
		for (uint32 y = 0; y + 1 < grid.ny; ++y)
			for (uint32 x = 0; x + 1 < grid.nx; ++x)
			{
				const Vec3 center = grid.Position(x + grid.nx * (y + grid.ny * z)) + grid.rotation * half;
				if (IsBlockedProbe(center))
					continue;
				float score = 0.f;
				const float reach = 1.25f * grid.spacing;
				for (int axis = 0; axis < 3; ++axis)
				{
					for (float sign : { -1.f, 1.f })
					{
						Vec3 dir(ZERO);
						dir[axis] = sign;
						dir = grid.rotation * dir;
						if (dir.z < -0.8f)
							continue;
						ray_hit hit;
						if (gEnv->pPhysicalWorld->RayWorldIntersection(center, dir * reach, ent_static, rwi_stop_at_pierceable, &hit, 1))
							score += 1.f - clamp_tpl(hit.dist / reach, 0.f, 1.f);
					}
				}
				if (score <= best)
					continue;
				SProbeGrid candidate;
				candidate.rotation = grid.rotation;
				candidate.spacing = grid.spacing * 0.5f;
				const uint32 side = available >= 75 ? 2 : 1;
				const uint32 w = min(side, grid.nx - 1), h = min(side, grid.ny - 1);
				const uint32 ix = min(x, grid.nx - 1 - w), iy = min(y, grid.ny - 1 - h);
				candidate.origin = grid.Position(ix + grid.nx * (iy + grid.ny * z));
				candidate.nx = 2 * w + 1;
				candidate.ny = 2 * h + 1;
				candidate.nz = 3;
				const auto duplicate = std::find_if(settings.volumes.begin(), settings.volumes.end(), [&](const SVolume& other)
				{
					return other.grid.spacing <= candidate.spacing &&
					       (other.grid.Center() - candidate.Center()).GetLengthSquared() < sqr(candidate.spacing);
				});
				if (duplicate != settings.volumes.end())
					continue;
				best = score;
				result = candidate;
			}
	if (best == 0.f)
		error.Set("No unrefined cell near static walls or ceilings was found.");
	return best > 0.f;
}

bool CStaticDDGI::StartLocalBake(const AABB& region, SEditorText& result)
{
	SSettings settings;
	string error;
	const bool ok = GetSettings(settings, error) && StartBake(settings, true, error, &region);
	result.Set(error.c_str());
	return ok;
}

void CStaticDDGI::Bake(IConsoleCmdArgs* args)
{
	SSettings settings;
	string error;
	const bool local = args->GetArgCount() > 1 && !stricmp(args->GetArg(1), "local");
	AABB region(AABB::RESET);
	if (local)
	{
		Vec3 center;
		float radius;
		if (args->GetArgCount() != 6 || !ReadFloat(args->GetArg(2), center.x) || !ReadFloat(args->GetArg(3), center.y)
		    || !ReadFloat(args->GetArg(4), center.z) || !ReadFloat(args->GetArg(5), radius) || !(radius > 0.f))
		{
			iLog->Log("Usage: r_StaticDDGIBake local x y z radius");
			return;
		}
		region = AABB(center - Vec3(radius), center + Vec3(radius));
	}
	const bool saved = local || args->GetArgCount() == 1;
	if (saved)
	{
		if (!GetSettings(settings, error))
		{
			iLog->Log("%s", error.c_str());
			return;
		}
	}
	else
	{
		SVolume volume;
		volume.name = "Volume";
		if (!ReadBakeVolume(args, 1, volume))
		{
			iLog->Log("Usage: r_StaticDDGIBake or r_StaticDDGIBake x y z spacing nx ny nz [irradianceScale=1]");
			return;
		}
		settings.volumes.push_back(volume);
	}
	if (!StartBake(settings, saved, error, local ? &region : nullptr))
	{
		iLog->Log("%s", error.c_str());
		return;
	}
	while (m_bake)
		AdvanceBake(MaxProbes);
}

bool CStaticDDGI::StartBake(SEditorText& result)
{
	SSettings settings;
	string error;
	const bool started = GetSettings(settings, error) && StartBake(settings, true, error);
	result.Set(error.c_str());
	return started;
}

bool CStaticDDGI::StartBake(const SSettings& settings, bool skipBlocked, string& error, const AABB* region)
{
	if (!CanEdit() || m_bake || !SupportsTiledShading())
	{
		error = "Baking requires a saved level in Sandbox edit mode and tiled deferred shading.";
		return false;
	}
	if (!settings.Validate(error))
		return false;
	if (settings.volumes.empty())
	{
		error = "Add a probe volume before baking static DDGI.";
		return false;
	}

	auto task = std::make_shared<SBakeTask>();
	task->levelFile = m_levelFile;
	ITimeOfDay* timeOfDay = gEnv->p3DEngine->GetTimeOfDay();
	task->info.preset = timeOfDay->GetCurrentPresetName();
	task->info.stamp.timeOfDay = timeOfDay->GetTime();
	task->info.hasStamp = skipBlocked;
	task->info.hasSceneStamp = skipBlocked;
	task->info.layout.fineVisibility = skipBlocked && settings.fineVisibility;
	task->info.stamp.volumes = VolumeSignature(settings);
	task->info.stamp.presetBytes = uint32(task->info.preset.size());
	if (task->info.stamp.presetBytes > 1024)
	{
		error = "The environment preset path is too long for the baked atlas.";
		return false;
	}

	auto volumes = settings.volumes;
	// Coarse grids go first so a view of only the outdoor grid can use the existing fast path.
	std::stable_sort(volumes.begin(), volumes.end(), [](const SVolume& a, const SVolume& b) { return a.grid.spacing > b.grid.spacing; });
	for (const SVolume& volume : volumes)
		task->info.layout.Add(volume.grid);
	uint32 atlasIndex = 0;
	for (const SVolume& volume : volumes)
	{
		const SProbeGrid& grid = volume.grid;
		const uint32 volumeIndex = uint32(task->info.grids.size());
		task->info.grids.push_back(grid);
		const size_t first = task->positions.size();
		for (uint32 i = 0; i < grid.ProbeCount(); ++i, ++atlasIndex)
		{
			Vec3 position = grid.Position(i);
			Vec2 relocation(ZERO);
			if (skipBlocked && !FindProbePosition(volume, position, relocation, settings.fineVisibility))
				continue;
			if (relocation.x != 0.f)
			{
				task->info.relocatedVolumes |= 1u << volumeIndex;
				++task->relocatedProbes;
			}
			task->positions.push_back(position);
			task->probes.push_back({ task->info.layout.Tile(atlasIndex), 1.f / grid.spacing, volume.irradianceScale, relocation });
		}
		if (task->positions.size() == first)
		{
			error.Format("The volume '%s' has no usable probe positions.", volume.name.c_str());
			return false;
		}
	}
	auto& cache = *task->cache;
	cache.stamp = task->info.stamp;
	cache.preset = task->info.preset;
	cache.images.resize(settings.bounces);
	CCrc32 placement;
	for (size_t i = 0; i < task->positions.size(); ++i)
	{
		AddBakeValue(placement, task->positions[i]);
		AddBakeValue(placement, task->probes[i].tile);
	}
	cache.placement = placement.Get();
	if (task->info.hasSceneStamp)
	{
		task->info.scene = GetBakeScene(task->info.grids, &cache.nodes);
		cache.scene = task->info.scene;
	}
	if (region && (region->IsReset() || !region->min.IsValid() || !region->max.IsValid()))
	{
		error = "Select a finite region to bake.";
		return false;
	}
	const bool local = region && m_cache && m_cache->CanReuse(cache, *region);
	if (region && !local)
		iLog->Log("Static DDGI: no compatible per-bounce cache or changes outside the selection. Running a full bake.");
	task->steps.resize(settings.bounces);
	for (uint32 pass = 0; pass < settings.bounces; ++pass)
	{
		auto& step = task->steps[pass];
		if (local)
			cache.images[pass] = m_cache->images[pass];
		else
			cache.images[pass].assign(task->info.layout.TexelCount(), CryHalf4(0.f, 0.f, 0.f, 0.f));
		for (size_t i = 0; i < task->positions.size(); ++i)
		{
			// Rebuild the interpolation neighbourhood and one additional ring per bounce.
			// Distances are measured independently for each overlapping grid.
			if (local && region->GetDistanceSqr(task->positions[i]) > sqr(float(pass + 1) / task->probes[i].invSpacing))
				continue;
			step.positions.push_back(task->positions[i]);
			step.invSpacing.push_back(task->probes[i].invSpacing);
			step.indices.push_back(i);
		}
		if (step.indices.empty())
		{
			error = "The selected region has no nearby probes.";
			return false;
		}
		task->total += step.indices.size();
	}

	task->rays = MakeCubeRays();
	const auto directions = FilterDirections(task->info.layout.fineVisibility);
	if (m_gpuFilter && m_gpuFilter->GetIVal())
	{
		std::vector<Vec4> rays;
		for (const auto& ray : task->rays)
			rays.emplace_back(ray.direction, 4.f * ray.distanceScale);
		task->gpu.reset(new CStaticDDGIFilter());
		if (!task->gpu->Init(rays, directions))
		{
			task->gpu.reset();
			CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_WARNING, "Static DDGI compute filter unavailable. Using the CPU filter.");
		}
	}
	if (!task->gpu)
		task->filters = MakeFilters(task->rays, directions);
	iLog->Log("Static DDGI %s bake: %zu captures, %u bounces, %s filter, %ux%u visibility",
		local ? "local" : "full", task->total, settings.bounces, task->gpu ? "GPU" : "CPU",
		task->info.layout.TileHeight() - 2, task->info.layout.TileHeight() - 2);

	iLog->Log("Baking static DDGI for %s (%zu volumes, %zu usable of %u probes)",
		m_levelFile.c_str(), volumes.size(), task->positions.size(), task->info.layout.probeCount);
	if (task->relocatedProbes)
		iLog->Log("Static DDGI relocated %u probes.", task->relocatedProbes);
	m_bakeMessage.Format("%s bake. Capturing bounce 1 of %u.", local ? "Local" : "Full", settings.bounces);
	m_bake = std::move(task);
	return true;
}

void CStaticDDGI::AdvanceBake()
{
	AdvanceBake(4);
}

void CStaticDDGI::AdvanceBake(size_t maxProbes)
{
	const auto task = m_bake;
	if (!task || task->capturing)
		return;

	ITimeOfDay* timeOfDay = gEnv->p3DEngine->GetTimeOfDay();
	if (!CanEdit() || !SupportsTiledShading() || task->levelFile != m_levelFile
	    || task->info.preset != timeOfDay->GetCurrentPresetName()
	    || fabsf(task->info.stamp.timeOfDay - timeOfDay->GetTime()) > 0.001f)
	{
		FinishBake("Static DDGI bake cancelled because the level or lighting changed.");
		return;
	}
	auto& step = task->steps[task->pass];
	const size_t first = task->next;
	const size_t count = min(maxProbes, step.positions.size() - first);
	const bool finalBounce = task->pass + 1 == task->steps.size();
	auto& texels = task->cache->images[task->pass];
	auto store = [&](size_t probe, const Vec4* values)
	{
		const auto& params = task->probes[step.indices[first + probe]];
		return StoreProbe(values, texels.data() + params.tile, task->info.layout, finalBounce ? params.irradianceScale : 1.f, params.relocation);
	};
	if (task->gpu)
		task->gpu->SetBatch(step.invSpacing.data() + first, store);
	task->capturing = true;
	const bool captured = CTexture::CaptureEnvironmentCubesHDR(kCaptureSize, step.positions.data() + first, count, true,
		[&](size_t probe, DynArray<uint16_t>& radiance, const DynArray<float>& depth)
		{
			Vec4 values[320];
			return FilterProbe(task->rays, task->filters, radiance, depth, step.invSpacing[first + probe], values) && store(probe, values);
		}, task->gpu.get());
	task->capturing = false;
	if (m_bake != task)
		return;
	if (!captured)
	{
		FinishBake("Static DDGI bake failed during capture or filtering. The previous atlas was retained.");
		return;
	}

	task->completed += count;
	task->next += count;
	if (task->next < step.positions.size())
		return;
	iLog->Log("Static DDGI bounce %zu complete: %zu captures", task->pass + 1, step.positions.size());
	if (!finalBounce)
	{
		if (!UploadProbeAtlas(m_bakeAtlas, task->info, texels, m_atlasVersion, SLighting(), false, false))
		{
			FinishBake("Could not upload the intermediate probe atlas.");
			return;
		}
		task->next = 0;
		++task->pass;
		m_bakeMessage.Format("Capturing bounce %zu of %zu.", task->pass + 1, task->steps.size());
		return;
	}

	if (task->info.hasSceneStamp)
	{
		SEditorText changed;
		DescribeSceneChanges(task->info, changed);
		if (!changed.empty())
		{
			string message = "Static DDGI bake cancelled. ";
			message += changed.c_str();
			FinishBake(message.c_str());
			return;
		}
		task->info.scene.texelCrc = CCrc32::Compute(texels.data(), texels.size() * sizeof(CryHalf4));
	}
	const bool activate = m_mode && m_mode->GetIVal() == 1;
	if (activate && !UploadProbeAtlas(m_bakeAtlas, task->info, texels, m_atlasVersion, m_lighting))
	{
		FinishBake("Could not upload the completed probe atlas.");
		return;
	}
	if (!SaveBakedAtlas(task->levelFile.c_str(), task->info, texels))
	{
		FinishBake("Could not save the completed probe atlas.");
		return;
	}
	if (activate)
	{
		const bool entering = !m_active;
		gcpRendD3D->ExecuteRenderThreadCommand([this, entering]
		{
			m_atlas = std::move(m_bakeAtlas);
#if defined(FEATURE_SVO_GI)
			if (entering)
				if (auto* pSvoRenderer = CSvoRenderer::GetInstance())
					pSvoRenderer->ScheduleSunRsmRelease();
#endif
		}, ERenderCommandFlags::FlushAndWait);
		NotifyAtlasActive();
	}
	m_cache = task->info.hasSceneStamp ? task->cache : nullptr;
	RefreshAtlasInfo();
	string message;
	message.Format("Saved static DDGI bake. %u relocated, %zu skipped.", task->relocatedProbes,
		task->info.layout.probeCount - task->positions.size());
	FinishBake(message.c_str());
	iLog->Log("Saved static DDGI bake to %s", task->levelFile.c_str());
}

void CStaticDDGI::FinishBake(const char* message)
{
	m_bake.reset();
	gcpRendD3D->ExecuteRenderThreadCommand([this] { m_bakeAtlas.texture.reset(); }, ERenderCommandFlags::FlushAndWait);
	m_bakeMessage = message;
	iLog->Log("%s", message);
}

void CStaticDDGI::CancelBake()
{
	if (m_bake)
		FinishBake("Static DDGI bake cancelled.");
}

#endif
