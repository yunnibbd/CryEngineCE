#pragma once
#include <CryRenderer/IPathTracer.h>
#include <CryRenderer/PathTracingPreset.h>
#include <array>
#include <chrono>
#if defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN
#include <CryRenderer/IRealtimePathTracer.h>
#endif
#if (CRY_PLATFORM_WINDOWS || CRY_PLATFORM_LINUX) && defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN >= 11
#include <future>
#endif

class CRenderView;
class CTexture;
class CCamera;
struct SRendItem;
struct SLivePathState;
struct SLivePathBuild;
struct SRetiredPathProducer;

// Owned by one standard graphics pipeline. All stage methods except the
// registration and invalidation hooks run on the render thread.
class CPathTracingStage
{
public:
    ~CPathTracingStage();
    static void RegisterCVars();
    static void InvalidateLevel();
    static void InvalidateMaterials();
    static CryPathTracing::PreviewStatus QueryPreview();
    CTexture* Execute(CRenderView& view, bool submitOnly = false);
    bool CanSubmitShared() const;
    bool WantsHybrid(const CRenderView& view) const;
    bool BeginHybrid(CRenderView& view);
    CTexture* ResolveHybrid(CRenderView& view);
    static bool TraceWorldItem(const SRendItem& item, bool transparent);
    bool NeedsRasterDepth() const;
    void SubmitBeforeCompile(CRenderView& view);
    bool SubmitShared(CRenderView& view);
    CTexture* ResolveShared();

private:
    void Report(CryPathTracing::PreviewPhase phase, uint32 completed = 0, int32 deviceError = 0);
    bool Retire();
    bool UploadFilm(uint32 width, uint32 height, const uint8* pixels, bool hdr=false);
    CTexture* ExecuteLive(CRenderView&, const CCamera&, uint32 width, uint32 height, bool submitOnly);
#if defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN
    CryPathTracing::LivePathFactory m_liveFactory;
#endif
#if (CRY_PLATFORM_WINDOWS || CRY_PLATFORM_LINUX) && defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN >= 11
    bool CollectRetiredProducer(bool wait);
    std::shared_ptr<SRetiredPathProducer> m_retiredProducer;
    std::future<double> m_retirementTask;
#endif
    std::shared_ptr<SLivePathBuild> m_build;
    std::shared_ptr<SLivePathState> m_live;
    std::unique_ptr<CryPathTracing::IPathTracer> m_tracer;
    CryPathTracing::Image m_image;
    _smart_ptr<CTexture> m_texture;
    CryPathTracing::Device m_device = CryPathTracing::Device::Pending;
    Matrix34 m_camera = Matrix34(IDENTITY);
    float m_fov = 0.f;
    uint32 m_width = 0, m_height = 0, m_samples = 0, m_bounces = 0;
    int m_mode = 0, m_refresh = 0, m_exposure = 0, m_characterMaterials = 0;
    int m_liveTextureLimit = 128;
    uint32 m_level = 0, m_stationary = 0, m_materialRevision = 0;
    std::array<float, 9> m_stillControls{};
    CryPathTracing::PreviewStatus m_status;
    uint32 m_firstSample = 0;
    std::chrono::steady_clock::time_point m_firstSampleTime;
    bool m_failed = false, m_retiring = false, m_reported = false, m_beforeCompile = false, m_hybridSubmitting = false;
};
