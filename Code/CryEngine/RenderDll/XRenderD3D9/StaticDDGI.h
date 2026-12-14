// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110

#include <CryRenderer/StaticDDGISettings.h>

class CStaticDDGI final : public StaticDDGI::IEditor
{
public:
	void RegisterConsole();
	void UnregisterConsole();
	void OnLevelLoaded();
	void OnLevelUnloading();
	void SetLevelLighting(const StaticDDGI::SLighting& lighting);
#if defined(FEATURE_SVO_GI)
	void OnSvogiReady(UINT_PTR request);
#endif
	void DrawEditorPreview(const SRenderingPassInfo& passInfo) const;

	StaticDDGI::SEditorStatus GetEditorStatus() const override;
	bool SaveSettings(const StaticDDGI::SSettings& settings, StaticDDGI::SEditorText& error) override;
	bool PreviewSettings(const StaticDDGI::SSettings& settings, bool showProbes, StaticDDGI::SEditorText& error) override;
	void RestoreSettings() override;
	void ReloadAtlas() override;
	void CheckScene() override;
	void DescribeSceneChanges(const StaticDDGI::SAtlasInfo& info, StaticDDGI::SEditorText& reason) const override;
	bool StartBake(StaticDDGI::SEditorText& error) override;
	void AdvanceBake() override;
	void CancelBake() override;
	bool SuggestDetailGrid(const StaticDDGI::SSettings& settings, uint32 parent, StaticDDGI::SProbeGrid& result, StaticDDGI::SEditorText& error) const override;
	bool StartLocalBake(const AABB& region, StaticDDGI::SEditorText& error) override;

	static constexpr uint32 MaxVolumes = StaticDDGI::MaxVolumes;

	struct SProbeVolume
	{
		Vec4 originAndInvSpacing = Vec4(ZERO);
		Vec4 gridSizeAndOffset = Vec4(ZERO);
		Quat rotation = Quat(IDENTITY);
		AABB bounds = AABB::RESET;
		bool hasRelocatedProbes = false;
		Vec3 relocationMin = Vec3(0.f);
		Vec3 relocationMax = Vec3(0.f);
	};

	struct SProbeAtlas
	{
		_smart_ptr<CTexture> texture;
		SProbeVolume volumes[MaxVolumes];
		uint32 volumeCount = 0;
		Vec4 inverseTextureSize = Vec4(ZERO);
		Vec4 sampling = Vec4(1.f, 0.08f, 2.f, 0.f);
	};

	// These accessors are only used on the render thread.
	CTexture* GetAtlas() const { return m_atlas.texture.get(); }
	const SProbeAtlas& GetProbeAtlas(bool cubemap) const { return cubemap ? m_bakeAtlas : m_atlas; }

private:
	struct SBakeTask;
	bool CanEdit() const;
	bool GetSettings(StaticDDGI::SSettings& settings, string& error) const;
	bool StoreSettings(const StaticDDGI::SSettings& settings, string& error);
	void OnModeChanged();
	void ApplyLighting(const StaticDDGI::SLighting& lighting);
	void UpdateSelection(bool forceReload = false);
	void NotifyAtlasActive();
	void ClearAtlas();
	void Bake(IConsoleCmdArgs* args);
	bool StartBake(const StaticDDGI::SSettings& settings, bool skipBlocked, string& error, const AABB* region = nullptr);
	void AdvanceBake(size_t maxProbes);
	void FinishBake(const char* message);
	void RefreshAtlasInfo();
	void EditVolumes(IConsoleCmdArgs* args);
	void UpdateEditorPreview();
	void UpdateEditorPreview(const StaticDDGI::SSettings& settings);

	string m_levelFile;
	ICVar* m_mode = nullptr;
	ICVar* m_tiledShading = nullptr;
	uint64 m_tiledShadingCallback = 0;
	int m_projectMode = 0;
	bool m_applyingMode = false;
	StaticDDGI::SLighting m_levelLighting;
	StaticDDGI::SLighting m_lighting;
	bool m_active = false;
#if defined(FEATURE_SVO_GI)
	UINT_PTR m_svogiRequest = 0;
	UINT_PTR m_svogiRequestSequence = 0;
#endif

	SProbeAtlas m_atlas;
	SProbeAtlas m_bakeAtlas;
	uint32 m_atlasVersion = 0;

	ICVar* m_preview = nullptr;
	std::vector<StaticDDGI::SProbeGrid> m_previewGrids;
	std::vector<Vec3> m_previewPoints;
	std::vector<Vec3> m_previewRelocatedPoints;
	std::vector<Vec3> m_previewBlockedPoints;
	uint32 m_previewSignature = 0;
	std::shared_ptr<SBakeTask> m_bake;
	struct SBakeCache;
	std::shared_ptr<SBakeCache> m_cache;
	ICVar* m_gpuFilter = nullptr;
	string m_bakeMessage;
	StaticDDGI::SAtlasInfo m_atlasInfo;
	StaticDDGI::EAtlasStatus m_atlasStatus = StaticDDGI::EAtlasStatus::Missing;
	uint32 m_editorSignature = 0;
	StaticDDGI::SEditorText m_sceneChanges;
};

#endif
