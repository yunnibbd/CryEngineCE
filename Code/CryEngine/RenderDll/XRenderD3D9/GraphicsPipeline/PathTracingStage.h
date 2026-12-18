#pragma once
#include <CryRenderer/IPathTracer.h>
#if defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN
#include <CryRenderer/IRealtimePathTracer.h>
#endif

class CRenderView;
class CTexture;
class CCamera;
struct SLivePathState;
struct SLivePathBuild;

// Owned by one standard graphics pipeline. All stage methods except the
// registration and invalidation hooks run on the render thread.
class CPathTracingStage
{
public:
    static void RegisterCVars();
    static void InvalidateLevel();
    CTexture* Execute(CRenderView& view, bool submitOnly = false);
    bool CanSubmitShared() const;
    bool SubmitShared(CRenderView& view, bool depthRecorded);
    CTexture* ResolveShared();

private:
    bool Retire();
    bool UploadFilm(uint32 width, uint32 height, const uint8* pixels);
    CTexture* ExecuteLive(CRenderView&, const CCamera&, uint32 width, uint32 height, bool submitOnly);
#if defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN
    CryPathTracing::LivePathFactory m_liveFactory;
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
    int m_mode = 0, m_refresh = 0, m_exposure = 0;
    uint32 m_level = 0, m_stationary = 0;
    bool m_failed = false, m_retiring = false, m_reported = false;
};
