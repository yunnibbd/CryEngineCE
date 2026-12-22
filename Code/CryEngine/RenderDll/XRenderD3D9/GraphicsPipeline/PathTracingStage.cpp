#include "StdAfx.h"
#include "PathTracingStage.h"
#include "Common/RenderView.h"
#include "Common/RenderMesh.h"
#include "CompiledRenderObject.h"
#include "ComputeSkinning.h"
#include <Cry3DEngine/IIndexedMesh.h>
#include <array>
#include <tuple>
#include <Cry3DEngine/I3DEngine.h>
#include <CryRenderer/IRealtimePathTracer.h>
#include <CryRenderer/CharacterOpticalParams.h>
#include <CryRenderer/IImage.h>
#include <CryCore/CryCrc32.h>
#include <CryRenderer/RenderElements/CREMesh.h>
#include <CryThreading/IJobManager.h>
#include <atomic>
#include <future>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <map>
#if defined(CRY_PATH_TRACING_CAPTURE_TEST)
#include "../../PathTracing/Tests/RuntimeCapture.h"
#endif
#if (CRY_PLATFORM_WINDOWS && (CRY_RENDERER_DIRECT3D == 110 || CRY_RENDERER_DIRECT3D == 120 || CRY_RENDERER_VULKAN >= 11)) || \
    (CRY_PLATFORM_LINUX && CRY_RENDERER_VULKAN >= 11)
#define CRY_LIVE_DESKTOP 1
#endif
#if (CRY_PLATFORM_WINDOWS || CRY_PLATFORM_LINUX) && defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN >= 11
#define CRY_LIVE_SHARED_FILM 1
#include "SharedPathFilm.inl"
#endif

namespace
{
int ptMode, ptWidth, ptSamples, ptBounces, ptRefresh, ptExposure, ptLiveSamples, ptDenoise, ptDenoiser, ptStats;
#ifdef CRY_LIVE_SHARED_FILM
int ptShareFilm, ptLiveComposite, ptReuseDevice;
#endif
int ptRestirGI, ptEnvSamples, ptEnvReuse;
int ptStillFilter, ptSoftwareTextureLimit, ptLiveTextureLimit, ptCharacterMaterials, ptRuntimeStatus;
int ptNeighborhood, ptRasterDepth, ptEarly, ptHybrid;
#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
int ptComputeShare;
#endif
int ptDynamic, ptTargetFPS, ptMinScale, ptMaxScale, ptSpatial, ptRefine;
std::mutex previewMutex;
CryPathTracing::PreviewStatus previewStatus;
const CryPathTracing::DeviceSupport& TracingDevices()
{
    static const auto support = CryPathTracing::ProbePathTracingDevices();
    return support;
}
CryPathTracing::LiveEnvironment ptEnvironment;
std::atomic<uint32> levelRevision{0};
std::atomic<uint32> materialRevision{0};
}

void CPathTracingStage::RegisterCVars()
{
#if CRY_LIVE_DESKTOP
    REGISTER_CVAR3("r_PathTracingNeighborhood", ptNeighborhood, 32, VF_NULL, "Live capture radius in metres. 0 uses primary visibility only.");
    REGISTER_CVAR3("r_PathTracingRasterDepth", ptRasterDepth, 1, VF_NULL, "Preserve raster depth feedback during shared live tracing.");
    REGISTER_CVAR3("r_PathTracingEarly", ptEarly, 1, VF_NULL, "Overlap ready live frames with render object compilation.");
#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
    REGISTER_CVAR3("r_PathTracingComputeShare", ptComputeShare, 1, VF_NULL, "Pass the live D3D11 film between devices without reading pixels back to the CPU.");
#endif
#endif
    REGISTER_CVAR3("r_PathTracing", ptMode, 0, VF_NULL, "Path tracing: 0 raster, 1 hardware / GPU compute / CPU, 2 CPU, 3 require DXR 1.1, 4 require Vulkan still, 5 live Vulkan Ray Query, 6 require GPU software still (SM5), 7 live GPU software traversal, 8 live DXR 1.1.");
    REGISTER_CVAR3("r_PathTracingHybrid", ptHybrid, 1, VF_NULL, "Composite the live HDR film before raster-only forward objects, effects and post processing.");
    REGISTER_CVAR3("r_PathTracingDynamic", ptDynamic, 0, VF_NULL, "Scale live tracing against completed GPU timestamps.");
    REGISTER_CVAR3("r_PathTracingTargetFPS", ptTargetFPS, 60, VF_NULL, "GPU budget in frames per second (15-240).");
    REGISTER_CVAR3("r_PathTracingMinScale", ptMinScale, 50, VF_NULL, "Minimum percentage of live output width (25-100).");
    REGISTER_CVAR3("r_PathTracingMaxScale", ptMaxScale, 100, VF_NULL, "Maximum percentage of live output width (25-100).");
    REGISTER_CVAR3("r_PathTracingSpatialGI", ptSpatial, 1, VF_NULL, "Reuse neighbouring GI reservoirs in addition to temporal reuse.");
    REGISTER_CVAR3("r_PathTracingRefineStill", ptRefine, 1, VF_NULL, "Allow longer history on a stable view.");
    REGISTER_CVAR3("r_PathTracingLiveSamples", ptLiveSamples, 1, VF_NULL, "Fresh samples per live frame (1-4).");
    REGISTER_CVAR3("r_PathTracingEnvSamples", ptEnvSamples, 0, VF_RENDERER_CVAR, "Live samples per pixel from the environment preset. 0 inherits r_PathTracingLiveSamples.");
    REGISTER_CVAR3("r_PathTracingEnvReuse", ptEnvReuse, 1, VF_RENDERER_CVAR, "Allow ReSTIR GI in this environment. r_PathTracingReSTIRGI 0 always disables reuse.");
    REGISTER_CVAR3("r_PathTracingDenoise", ptDenoise, 1, VF_NULL, "Live temporal reprojection and edge-aware spatial filter.");
    REGISTER_CVAR3("r_PathTracingDenoiser", ptDenoiser, 0, VF_NULL, "Live Vulkan only: 0 built-in, 1 NVIDIA NRD REBLUR, 2 NVIDIA NRD RELAX. Requires r_PathTracingDenoise.");
    REGISTER_CVAR3("r_PathTracingReSTIRGI", ptRestirGI, 1, VF_NULL, "Resample indirect paths during live tracing. 0 disables temporal and spatial GI reuse.");
    REGISTER_CVAR3("r_PathTracingLiveStats", ptStats, 0, VF_NULL, "Live frame logging interval (0 off). GPU ms: AS, rays, resolve and copy.");
#ifdef CRY_LIVE_SHARED_FILM
    REGISTER_CVAR3("r_PathTracingReuseDevice", ptReuseDevice, 1, VF_NULL, "Use a reserved Vulkan compute queue if available. Set before capture or refresh to change.");
    REGISTER_CVAR3("r_PathTracingLiveComposite", ptLiveComposite, 1, VF_NULL, "Vulkan live film: 1 replaces redundant scene color passes when ready, 0 renders full raster underneath.");
    REGISTER_CVAR3("r_PathTracingShareFilm", ptShareFilm, 1, VF_NULL, "Share live output on compatible Vulkan adapters. Toggle before capture or change r_PathTracingRefresh.");
#endif
    REGISTER_CVAR3("r_PathTracingWidth", ptWidth, 640, VF_NULL, "Preview width in pixels. Zero uses the viewport width.");
    REGISTER_CVAR3("r_PathTracingSamples", ptSamples, 16, VF_NULL, "Samples per pixel (1-4096).");
    REGISTER_CVAR3("r_PathTracingStillFilter", ptStillFilter, -1, VF_RENDERER_CVAR,
                   "Still environment controls: -1 legacy, 0 unfiltered, 1 compact, 2 edge-aware.");
    REGISTER_CVAR3("r_PathTracingSoftwareTextureLimit", ptSoftwareTextureLimit, 128, VF_RENDERER_CVAR,
                   "Diffuse texture limit for software stills in pixels (128, 256, 512 or 1024).");
    REGISTER_CVAR3("r_PathTracingLiveTextureLimit", ptLiveTextureLimit, 128, VF_RENDERER_CVAR,
                   "Maximum material texture extent captured for live path tracing (128, 256, 512 or 1024).");
    REGISTER_CVAR3("r_PathTracingCharacterMaterials", ptCharacterMaterials, 0, VF_RENDERER_CVAR,
                   "Enable optical skin, eye, hair and textile materials in path tracing and capture their linear PBR maps.");
    REGISTER_CVAR3("r_PathTracingRuntimeStatus", ptRuntimeStatus, 0, VF_NULL,
                   "Publish path tracing progress to runtime scene tools as well as the editor.");
    REGISTER_CVAR3("r_PathTracingBounces", ptBounces, 4, VF_NULL, "Maximum path length (1-24).");
    REGISTER_CVAR3("r_PathTracingExposure", ptExposure, 0, VF_NULL, "Exposure compensation from the captured daylight in tenths of a stop.");
    REGISTER_CVAR3("r_PathTracingRefresh", ptRefresh, 0, VF_NULL, "Change this number to recapture actors, geometry, materials and lighting.");
    ptEnvironment.Visit([](float& value, float, float, const char* name, const char* help)
    {
        REGISTER_CVAR3(name, value, value, VF_RENDERER_CVAR, help);
    });
}

void CPathTracingStage::InvalidateLevel()
{
    ++levelRevision;
    std::lock_guard<std::mutex> lock(previewMutex);
    previewStatus = {};
}

void CPathTracingStage::InvalidateMaterials()
{
    ++materialRevision;
}

CryPathTracing::PreviewStatus CPathTracingStage::QueryPreview()
{
    using namespace CryPathTracing;
    // Probe only on the first editor request. Never probe on a raster frame.
    const auto& support = TracingDevices();
    std::lock_guard<std::mutex> lock(previewMutex);
    PreviewStatus status = previewStatus;
    status.modes = BIT(1) | BIT(2);
    if (support.compute) status.modes |= BIT(6);
#if CRY_LIVE_DESKTOP
    if (support.compute || support.vulkanCompute || support.d3d12Compute) status.modes |= BIT(7);
    if (support.dxr) status.modes |= BIT(8);
#endif
    if (support.dxr) status.modes |= BIT(3);
    if (support.vulkan) status.modes |= BIT(4) | BIT(5);
    status.nrd = support.nrd;
    return status;
}

bool CPathTracingStage::TraceWorldItem(const SRendItem& item, bool transparent)
{
    if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject || !item.pElem ||
        item.pElem->mfGetType()!=eDATA_Mesh) return false;
    const auto* obj=item.pCompiledObject->m_pRO;
    const auto& mesh=*static_cast<const CREMesh*>(item.pElem);
    if (!obj || (obj->m_ObjFlags & (FOB_NEAREST | FOB_SOFT_PARTICLE | FOB_HALF_RES | FOB_VERTEX_PULL_MODEL)) || !mesh.m_pRenderMesh ||
        mesh.m_nNumIndices<3 || mesh.m_pRenderMesh->_GetPrimitiveType()!=eptTriangleList ||
        !mesh.m_pRenderMesh->_HasIBStream() || !mesh.m_pRenderMesh->_GetVertexContainer()->_HasVBStream(VSF_GENERAL))
        return false;
    const auto& shader=item.pCompiledObject->m_shaderItem;
    if (!shader.m_pShader) return false;
    switch (shader.m_pShader->GetShaderType())
    {
    case eST_Particle: case eST_FX: case eST_HUD3D: case eST_Water:
    case eST_PostProcess: case eST_HDR: case eST_Compute: case eST_Shadow:
        return false;
    case eST_Glass:
        return true;
    default:
        if (ptCharacterMaterials && transparent && shader.m_pShaderResources)
        {
            // Explicit optical materials own their world-space transparency.
            // The same classification is used by the hybrid forward pass.
            const auto model=CryPathTracing::OpticalModel(shader.m_pShaderResources->GetParameters());
            if (CryPathTracing::IsCharacterInterface(model) || CryPathTracing::IsCharacterHair(model) ||
                CryPathTracing::IsCharacterTextile(model)) return true;
        }
        // Alpha test is handled during traversal. Additive, refractive and
        // other blended effects require the real HDR scene and raster order,
        // including particle meshes using a general material.
        return !transparent || (!(item.nBatchFlags & FB_REFRACTION) &&
            shader.m_pShaderResources && shader.m_pShaderResources->GetAlphaRef()>0.f);
    }
}

// IDs are never dereferenced after the submitting frame. Both the driver
// buffers and the pose cache are owned by the view, not the level.
struct SLivePathState
{
    using Palette = std::vector<CryPathTracing::Float4>;
    enum class Source { Rigid, Skin, CpuVertices, ComputeVertices };
    struct Binding
    {
        uintptr_t node = 0, instance = 0, mesh = 0, material = 0;
        uint32 first = 0, count = 0, bones = 0, offset = 0, last = 0;
        Source source = Source::Rigid;
        bool linear = false;
        uint32 vertexCount = 0;
        std::vector<uint16> joints;
        std::vector<vtx_idx> indices;
        std::vector<uint32> vertices;
        std::vector<uint32> triangles;
    };
    using DrawKey = std::tuple<uintptr_t,uintptr_t,uintptr_t,uintptr_t,uint32,uint32,uintptr_t>;
    struct DrawKeyHash
    {
        size_t operator()(const DrawKey& key) const
        {
            size_t hash=0;
            std::apply([&hash](auto... value)
            {
                ((hash ^= std::hash<decltype(value)>{}(value)+size_t(0x9e3779b9u)+(hash<<6)+(hash>>2)), ...);
            },key);
            return hash;
        }
    };
    using DrawSet = std::unordered_set<DrawKey,DrawKeyHash>;
    static DrawKey Key(const SRendItem& item)
    {
        const auto* obj=item.pCompiledObject->m_pRO;
        const auto* element=static_cast<const CREMesh*>(item.pElem);
        const auto id=Instance(*obj);
        // An attachment can be submitted in more than one render list
        // using different transient render objects. Count its actual draw once.
        return {uintptr_t(obj->m_pRenderNode),id,uintptr_t(element->m_pRenderMesh),
                uintptr_t(item.pCompiledObject->m_shaderItem.m_pShaderResources),
                uint32(element->m_nFirstIndexId),uint32(element->m_nNumIndices),id ? 0 : uintptr_t(obj)};
    }
    static uintptr_t Instance(const CRenderObject& obj)
    {
        const auto* data = obj.GetObjData();
        if (data->m_uniqueObjectId) return data->m_uniqueObjectId;
        return data->m_pSkinningData ? uintptr_t(data->m_pSkinningData->pCustomTag) : 0;
    }
    static Source Deformation(const CRenderObject& obj, CRenderMesh& mesh)
    {
        const auto* skin = obj.GetObjData()->m_pSkinningData;
        if (obj.m_ObjFlags & FOB_SKINNED)
            return skin && (skin->nHWSkinningFlags & eHWS_DC_deformation_Skinning) ?
                Source::ComputeVertices : Source::Skin;
        if (skin || ((obj.m_ObjFlags & FOB_DYNAMIC_OBJECT) && mesh.GetMeshType() >= eRMT_Dynamic))
            return Source::CpuVertices;
        return Source::Rigid;
    }
    static bool Streamed(Source source) { return source==Source::CpuVertices || source==Source::ComputeVertices; }

    // CPU-visible staging is needed only for the authoritative GPU-deformed
    // stream. Queue all copies, then wait once, after ordinary skinning.
    struct GpuDeformation
    {
        using Vertex = compute_skinning::SComputeShaderSkinVertexOut;
        struct Readback
        {
            CDeviceBuffer* source = nullptr;
            uint32 offset = 0, count = 0;
        };
        std::unordered_map<const void*,Readback> streams;
        std::unique_ptr<CGpuBuffer> staging;
        std::vector<Vertex> vertices;
        uint32 capacity = 0, queued = 0, activeMorphs = 0;
        int64 frame = -1;
        uint64 bytes = 0;
        double waitMs = 0;
        void Begin(int64 next)
        {
            frame = next;
            streams.clear();
            vertices.clear();
            queued = activeMorphs = 0;
            bytes = 0;
            waitMs = 0;
        }
        bool Queue(const CRenderObject& obj, CRenderMesh& mesh)
        {
            const auto* skin = obj.GetObjData()->m_pSkinningData;
            if (!skin || !skin->pCustomTag) return false;
            const uint32 count = mesh.GetVerticesCount();
            if (!count || count>4000000) return false;
            auto* storage = static_cast<compute_skinning::CStorage*>(gcpRendD3D->GetComputeSkinningStorage());
            uint32 morphs = 0;
            auto* source = storage ? storage->GetCurrentOutputVertices(skin->pCustomTag,&mesh,frame,count,morphs) : nullptr;
            if (!source || !source->GetDevBuffer()) return false;
            if ((skin->nHWSkinningFlags & eHWS_DC_Deformation_PreMorphs) && morphs!=skin->nNumActiveMorphs)
                return false;
            const auto known=streams.find(skin->pCustomTag);
            if (known!=streams.end()) return known->second.count==count && known->second.source==source->GetDevBuffer();
            if (count>UINT32_MAX/sizeof(Vertex)-queued) return false;
            streams.emplace(skin->pCustomTag,Readback{source->GetDevBuffer(),queued,count});
            queued += count;
            activeMorphs += morphs;
            return true;
        }
        bool Finish()
        {
            if (!queued) return true;
            if (!staging || capacity<queued)
            {
                staging = std::make_unique<CGpuBuffer>();
                staging->Create(queued,sizeof(Vertex),DXGI_FORMAT_UNKNOWN,CDeviceObjectFactory::USAGE_CPU_READ,nullptr);
                if (!staging->GetDevBuffer())
                {
                    staging.reset();
                    capacity = 0;
                    return false;
                }
                capacity = queued;
            }
            if (!staging->GetDevBuffer()) return false;
            auto* copy=GetDeviceObjectFactory().GetCoreCommandList().GetCopyInterface();
            for (const auto& pair : streams)
            {
                const auto& entry=pair.second;
                const SResourceRegionMapping region{{0,0,0,0},{entry.offset*uint32(sizeof(Vertex)),0,0,0},
                                                     {entry.count*uint32(sizeof(Vertex)),1,1,1}};
                copy->Copy(entry.source,staging->GetDevBuffer(),region);
            }
            const auto start = std::chrono::steady_clock::now();
#if CRY_RENDERER_VULKAN
            auto* scheduler = GetDeviceObjectFactory().GetVKScheduler();
            const auto fence = scheduler->InsertFence();
            scheduler->FlushToFence(fence);
            scheduler->WaitForFence(fence);
#endif
            // One contiguous staging buffer and one Map for every attachment
            // in this frame, including meshes split into many materials.
            const uint32 size=queued*uint32(sizeof(Vertex));
            auto* buffer=staging->GetDevBuffer()->GetBuffer();
            const void* data=CDeviceObjectFactory::Map(buffer,0,0,size,D3D11_MAP_READ);
            if (data)
            {
                vertices.resize(queued);
                memcpy(vertices.data(),data,size);
                CDeviceObjectFactory::Unmap(buffer,0,0,0,D3D11_MAP_READ);
                bytes = size;
            }
            waitMs = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            return data!=nullptr;
        }
        const Vertex* Get(const CRenderObject& obj, uint32 count) const
        {
            const auto* skin = obj.GetObjData()->m_pSkinningData;
            if (!skin) return nullptr;
            const auto it = streams.find(skin->pCustomTag);
            return it!=streams.end() && it->second.count==count && vertices.size()==queued ?
                vertices.data()+it->second.offset : nullptr;
        }
    };
    GpuDeformation deformation;
    bool geometryInvalid = false, hasStreams = false;
#ifdef CRY_LIVE_SHARED_FILM
    std::unique_ptr<CSharedPathFilm> sharedFilm;
    ~SLivePathState()
    {
        // A borrowed film must outlive both the compute submission and the
        // last graphics copy. Drain before destroying the producer session.
        if (sharedFilm) sharedFilm->Drain();
    }
#endif
    std::unique_ptr<CryPathTracing::IRealtimePathTracer> session;
    CryPathTracing::LiveGeometry geometry;
    std::vector<CryPathTracing::AreaLight> lights;
#if defined(CRY_PATH_TRACING_CAPTURE_TEST)
    unsigned captureSession=0;
    int captureFrame=-1;
#endif
    Vec3 origin = Vec3(ZERO), direction = Vec3(ZERO);
    std::unordered_multimap<uintptr_t,Binding> draws;
    Vec3 lastEye = Vec3(ZERO), lastDir = Vec3(ZERO);
    uint32 tick = 0, missingFrames = 0;
    int missing = 0;
    uint32 radius = 0, unknownFrames = 0, retryAt = 0;
    uint32 resumePercent = 100;
    uint64 unknownSignature = 0;
    std::chrono::steady_clock::time_point lastUpdate{};
    std::chrono::steady_clock::time_point nextRecovery{};
    bool waitingForCoverage = false;
    Vec3 velocity = Vec3(ZERO);
    bool Covered(const Vec3& eye, const Vec3& dir) const
    {
        if (radius) return (eye-origin).GetLengthSquared() <= float(radius*radius);
        return (eye-origin).GetLengthSquared() <= 16.f && (dir|direction)>=.85f;
    }
    enum class Phase { Idle, Submitted, Composited };
    Phase phase = Phase::Idle;
    Vec3 submittedEye = Vec3(ZERO);
    int64 submittedFrameId=-1;
    std::chrono::steady_clock::time_point submittedTime{};
    int submittedFilter = 0;
    int requestedDenoiser = -1;
    bool preparingDenoiser = false;

    bool Complete(const uint8*& pixels)
    {
        if (!session->FinishFrame(pixels)) return false;
        phase = Phase::Idle;
        const CryPathTracing::LiveStats& s = session->Stats();
        if (s.frame==1 || (ptStats>0 && s.frame%uint32(ptStats)==0))
            CryLogAlways("[PathTracingLive] Frame %u builds %u refits %u resets %u missing %d filter %d GPU %.5f %.5f %.5f eye %.5f %.5f %.5f dirty %u/%u tris %u upload %u direct %u copy %.5f wait %.5f",
                s.frame,s.builds,s.refits,s.resets,missing,submittedFilter,s.structureMs,s.traceMs,s.filterMs,
                submittedEye.x,submittedEye.y,submittedEye.z,
                s.dirtyParts,s.parts,s.updatedTriangles,s.paletteBytes,unsigned(s.directOutput),s.copyMs,s.waitMs);
        if (ptStats>0 && s.frame%uint32(ptStats)==0)
        {
            CryLogAlways("[PathTracingLive] Scheduling %u early %u spatial %.5f extent %ux%u resizes %u history %u",
                s.frame,unsigned(s.earlyGeometry),s.spatialMs,s.width,s.height,s.resizes,s.history);
            CryLogAlways("[PathTracingLive] Work %u vertices %u BLAS %u opaquePromotions %u reservoirs %u sharedParts %u movedInstances %u lights %u rebuiltBLAS %u rebuiltTriangles %u",
                s.frame,s.skinnedVertices,s.updatedBlas,s.opaquePromotions,unsigned(s.lightReservoirs),s.sharedParts,s.movedInstances,unsigned(lights.size()),s.rebuiltBlas,s.rebuiltTriangles);
        }
        return true;
    }
    uintptr_t lastNode = 0;
    bool lastSkinned = false;

    static const SSkinningData* Pose(const CRenderObject& obj)
    {
        const auto* skin = (obj.m_ObjFlags & FOB_SKINNED) ? obj.GetObjData()->m_pSkinningData : nullptr;
        return skin && skin->pBoneQuatsS && skin->nNumBones && skin->nNumBones <= MAX_JOINT_AMOUNT ? skin : nullptr;
    }

    static bool Dynamic(const CRenderObject& obj, CRenderMesh& mesh)
    {
        // Motion blur also assigns IDs to ordinary static brushes.
        // Their IDs identify a draw but do not make a mesh dynamic.
        // A render node is an opaque identity here. During view submission
        // it can have been retired on the main thread.
        return (obj.m_ObjFlags & (FOB_SKINNED | FOB_DYNAMIC_OBJECT)) != 0 ||
               Deformation(obj,mesh)!=Source::Rigid;
    }

    bool Write(CryPathTracing::Float4* dst, const uint16* joints, uint32 count, const CRenderObject& obj, const SSkinningData* skin)
    {
        const auto& m = obj.GetMatrix();
        dst[0] = {m.m00,m.m01,m.m02,m.m03-origin.x};
        dst[1] = {m.m10,m.m11,m.m12,m.m13-origin.y};
        dst[2] = {m.m20,m.m21,m.m22,m.m23-origin.z};
        dst[3] = {};
        if (!skin) return true;
        const auto& t = skin->vecAdditionalOffset;
        dst[3] = {t.x,t.y,t.z,0};
        bool valid=true;
        for (uint32 i=0; i<count; ++i)
        {
            const uint32 j = joints ? joints[i] : i;
            const uint32 slot = skin->pRemapTable ? skin->pRemapTable[j] : j;
            if (slot >= MAX_JOINT_AMOUNT)
            {
                valid=false;
                continue;
            }
            const DualQuat& q = skin->pBoneQuatsS[slot];
            dst[4+2*i] = {q.nq.v.x,q.nq.v.y,q.nq.v.z,q.nq.w};
            dst[5+2*i] = {q.dq.v.x,q.dq.v.y,q.dq.v.z,q.dq.w};
        }
        return valid;
    }

    void Add(Binding& binding, const Palette& palette, std::vector<CryPathTracing::LiveVertex>& bind, uint32 triangles)
    {
        const uint32 offset = uint32(geometry.palette.size());
        const uint32 bones = binding.bones;
        binding.offset = offset;
        // Bound the number of BLAS even for scenes with thousands of small
        // draws. Never split a draw or allow indices to cross a partition.
        auto& parts = geometry.parts;
        const bool newNode = lastNode!=binding.node;
        const bool deformed = bones!=0 || Streamed(binding.source);
        const bool newType = lastSkinned!=deformed;
        hasStreams |= Streamed(binding.source);
        // Preserve whole character boundaries for pose instancing. Rigid
        // fragments can still share larger groups to bound TLAS fan-out.
        const uint32 target = deformed ? 262144 : 65536;
        if (parts.empty() || (parts.size()<128 && (newType || parts.back().triangles>=2*target ||
            (newNode && (deformed || parts.back().triangles>=target)))))
            parts.push_back({});
        lastNode = binding.node;
        lastSkinned = deformed;
        auto& part = parts.back();
        part.triangles += triangles;
        part.vertices += uint32(bind.size());
        // Store only referenced joints in the live palette. Preserve the
        // original indices for reading each frame's renderer remap table.
        // Never alter the mesh, its CPU skin or another draw's palette.
        if (bones)
        {
            std::vector<uint16> remap(bones,0xffff);
            for (auto& v : bind)
                for (uint32 k=0; k<8; ++k)
                {
                    if (!v.Weight(k)) continue;
                    uint32& pair = k<4 ? ((k&2) ? v.joints23 : v.joints01) :
                                         ((k&2) ? v.extraJoints23 : v.extraJoints01);
                    const uint32 shift = 16*(k&1);
                    const uint16 joint = uint16(v.Joint(k));
                    auto& compact = remap[joint];
                    if (compact==0xffff)
                    {
                        compact = uint16(binding.joints.size());
                        binding.joints.push_back(joint);
                    }
                    pair = (pair & ~(0xffffu<<shift)) | (uint32(compact)<<shift);
                }
        }
        const uint32 vectors = Streamed(binding.source) ? uint32(palette.size()) : 4+2*uint32(binding.joints.size());
        part.vectors += vectors;
        geometry.palette.resize(offset+vectors);
        geometry.bind.insert(geometry.bind.end(),bind.begin(),bind.end());
        auto* out = geometry.palette.data()+offset;
        if (Streamed(binding.source)) std::copy(palette.begin(),palette.end(),out);
        else
        {
            std::copy_n(palette.data(),4,out);
            for (size_t j=0; j<binding.joints.size(); ++j)
                std::copy_n(palette.data()+4+2*binding.joints[j],2,out+4+2*j);
        }
        draws.emplace(binding.node,std::move(binding));
    }

    bool Update(CRenderView& view, DrawSet* unboundDraws = nullptr);

};

void CPathTracingStage::Report(CryPathTracing::PreviewPhase phase, uint32 completed, int32 deviceError)
{
    using namespace CryPathTracing;
    if (!gEnv->IsEditor() && !ptRuntimeStatus) return;
    const uint32 device = (m_mode==5 || m_mode==7 || m_mode==8) ? m_mode : m_device==Device::Compute ? 6 : m_device==Device::CPU ? 2 :
                          m_device==Device::DXR ? 3 : m_device==Device::Vulkan ? 4 : 0;
    if (phase==m_status.phase && device==m_status.device && completed==m_status.completed &&
        m_status.width==m_width && m_status.height==m_height && m_status.target==m_samples &&
        phase!=PreviewPhase::Waiting) return;
    const auto now = std::chrono::steady_clock::now();
    // Exclude capture, BVH construction and first-use shader compilation.
    // Reset the estimate on cancellation, recapture and device fallback.
    if (!completed || m_status.device!=device || m_status.completed>completed || !m_firstSample)
    {
        m_firstSample = completed;
        m_firstSampleTime = now;
    }
    m_status = {};
    m_status.phase = phase;
    m_status.deviceError = deviceError;
    m_status.device = device;
    m_status.width = m_width;
    m_status.height = m_height;
    m_status.target = m_samples;
    m_status.completed = completed;
    if (phase==PreviewPhase::Live && m_live && completed)
    {
        const auto& stats = m_live->session->Stats();
        m_status.internalWidth = stats.width;
        m_status.internalHeight = stats.height;
        m_status.historyFrames = stats.history;
        cry_strcpy(m_status.adapter,stats.device.adapter);
        m_status.hostTransfer = !stats.sharedOutput && (m_mode!=7 || !stats.directOutput);
        const float duration = std::chrono::duration<float>(now-m_firstSampleTime).count();
        if (duration>0) m_status.liveFPS = (completed-m_firstSample)/duration;
    }
    if (phase==PreviewPhase::Sampling && completed>m_firstSample && completed<m_samples)
    {
        const float elapsed = std::chrono::duration<float>(now-m_firstSampleTime).count();
        m_status.remainingSeconds = elapsed * (m_samples-completed)/(completed-m_firstSample);
    }
    std::lock_guard<std::mutex> lock(previewMutex);
    previewStatus = m_status;
}

namespace
{
using namespace CryPathTracing;
Float3 PackVector(const Vec3& v) { return {v.x, v.y, v.z}; }
Vec3 UnpackVector(Float3 v) { return Vec3(v.x, v.y, v.z); }

// Read the same packed streams the draw uses, including half-precision terrain
// XY with a separate full-precision Z. Never retain render item pointers.
bool Decode(InputLayoutHandle format, const byte* data, int stride, Vec3& p, Vec2& uv)
{
    if (format == EDefaultInputLayouts::P3S_C4B_T2S && stride == sizeof(SVF_P3S_C4B_T2S))
    {
        const auto& v = *reinterpret_cast<const SVF_P3S_C4B_T2S*>(data);
        p = v.xyz.ToVec3();
        uv = v.st.ToVec2();
    }
    else if (format == EDefaultInputLayouts::P3S_N4B_C4B_T2S && stride == sizeof(SVF_P3S_N4B_C4B_T2S))
    {
        const auto& v = *reinterpret_cast<const SVF_P3S_N4B_C4B_T2S*>(data);
        p = v.xyz.ToVec3();
        uv = v.st.ToVec2();
    }
    else if (format == EDefaultInputLayouts::P3F_C4B_T2F && stride == sizeof(SVF_P3F_C4B_T2F))
    {
        const auto& v = *reinterpret_cast<const SVF_P3F_C4B_T2F*>(data);
        p = v.xyz;
        uv = v.st;
    }
    else if (format == EDefaultInputLayouts::P3F_C4B_T2S && stride == sizeof(SVF_P3F_C4B_T2S))
    {
        const auto& v = *reinterpret_cast<const SVF_P3F_C4B_T2S*>(data);
        p = v.xyz;
        uv = v.st.ToVec2();
    }
    else if (format == EDefaultInputLayouts::P2S_N4B_C4B_T1F && stride == sizeof(SVF_P2S_N4B_C4B_T1F))
    {
        const auto& v = *reinterpret_cast<const SVF_P2S_N4B_C4B_T1F*>(data);
        p = Vec3(CryConvertHalfToFloat(v.xy.x), CryConvertHalfToFloat(v.xy.y), v.z);
        uv = Vec2(p.x, p.y);
    }
    else if (format == EDefaultInputLayouts::P3F && stride == sizeof(Vec3))
    {
        p = *reinterpret_cast<const Vec3*>(data);
        uv = Vec2(ZERO);
    }
    else return false;
    return p.IsValid() && uv.IsValid();
}

Vec3 SkinPosition(const SSkinningData& pose, const SVF_W4B_I4S& skin, const Vec3& pos)
{
    DualQuat blend(ZERO);
    for (unsigned k = 0; k < 4; ++k)
    {
        uint32 joint = skin.indices[k];
        const float weight = float(skin.weights.bcolor[k]) / 255.f;
        if (!weight || joint >= pose.nNumBones) continue;
        // The remap indexes the master skeleton's transform array, not
        // the smaller per-attachment table.
        if (pose.pRemapTable) joint = pose.pRemapTable[joint];
        if (joint >= MAX_JOINT_AMOUNT) continue;
        const DualQuat& bone = pose.pBoneQuatsS[joint];
        blend += bone * ((blend.nq | bone.nq) < 0.f ? -weight : weight);
    }
    if ((blend.nq | blend.nq) < 1.e-8f) return pos;
    blend.Normalize();
    return blend * (pos + pose.vecAdditionalOffset);
}

// Acquire each stream once. Locked data may be discarded on unlock.
struct MeshRead
{
    CRenderMesh& mesh;
    CRenderMesh& vertices;
    IRenderMesh::ThreadAccessLock meshLock, vertexLock;
    const vtx_idx* indices;
    const byte* points;
    int stride = 0, skinStride = 0;
    const byte* weights = nullptr;

    MeshRead(CRenderMesh& m, bool skin)
        : mesh(m), vertices(*m._GetVertexContainer()), meshLock(&mesh), vertexLock(&vertices)
    {
        indices = mesh.LockIB(FSL_READ);
        points = static_cast<const byte*>(vertices.LockVB(VSF_GENERAL, FSL_READ, 0, 0, &stride));
        if (skin && vertices._HasVBStream(VSF_HWSKIN_INFO))
            weights = vertices.GetHWSkinPtr(skinStride, FSL_READ);
    }
    ~MeshRead()
    {
        if (weights) vertices.UnlockStream(VSF_HWSKIN_INFO);
        if (points) vertices.UnlockStream(VSF_GENERAL);
        if (indices) mesh.UnlockIndexStream();
    }
};

// Acquire and release the mesh streams on the render thread. Material
// subsets of one mesh share these immutable reads until all decoding ends.
struct DeformationRead : MeshRead
{
    const InputLayoutHandle format;
    const int vertexCount, indexCount;
    int tangentStride=0;
    int tangentStream=-1;
    const byte* tangents=nullptr;

    explicit DeformationRead(CRenderMesh& mesh)
        : MeshRead(mesh,false), format(vertices._GetVertexFormat()),
          vertexCount(vertices._GetNumVerts()), indexCount(mesh._GetNumInds()) {}

    void ReadTangents()
    {
        if (tangentStream>=0) return;
        if (vertices._HasVBStream(VSF_QTANGENTS))
        {
            tangentStream=VSF_QTANGENTS;
            tangents=vertices.GetQTangentPtr(tangentStride,FSL_READ);
        }
        else if (vertices._HasVBStream(VSF_TANGENTS))
        {
            tangentStream=VSF_TANGENTS;
            tangents=vertices.GetTangentPtr(tangentStride,FSL_READ);
        }
    }

    ~DeformationRead()
    {
        if (tangents) vertices.UnlockStream(tangentStream);
    }
};

// This function only reads the locked streams and writes a disjoint palette
// range. Recompute a geometric normal if current tangent data is unavailable.
bool WriteDeformation(const SLivePathState::Binding& binding,const DeformationRead& data,
                      const SLivePathState::GpuDeformation::Vertex* computed,const Vec3& offset,Float4* out)
{
    using Source = SLivePathState::Source;
    if (!data.indices || !data.points || data.vertexCount!=int(binding.vertexCount) ||
        binding.first>uint32(data.indexCount) || binding.count>uint32(data.indexCount)-binding.first ||
        !std::equal(binding.indices.begin(),binding.indices.end(),data.indices+binding.first)) return false;
    if (binding.source==Source::ComputeVertices && !computed) return false;
    const int tangentStride=data.tangentStride;
    const bool qtangent=data.tangents && data.tangentStream==VSF_QTANGENTS && tangentStride>=sizeof(SPipQTangents);
    const bool tangent=data.tangents && data.tangentStream==VSF_TANGENTS && tangentStride>=sizeof(SPipTangents);
    bool needsNormals = false;
    std::vector<uint32> fallbackVertices;
    if (!computed && !qtangent && !tangent) fallbackVertices.reserve(binding.vertices.size());
    for (size_t i=0; i<binding.vertices.size(); ++i)
    {
        const uint32 v = binding.vertices[i];
        Vec3 p, n(ZERO);
        Vec2 uv;
        if (computed)
        {
            // ModificatorVT adds the precision offset after reading the
            // compute skinning buffer, before the object transform.
            p = computed[v].pos + offset;
            uv = computed[v].uv;
            // DeformCS always writes a skinned tangent frame. The optional
            // tangent recomputation can refine it after morphs.
            n = computed[v].tangent ^ computed[v].bitangent;
            if (computed[v].qtangent.w<0) n=-n;
            if (!p.IsValid() || !uv.IsValid()) return false;
        }
        else
        {
            if (!Decode(data.format, data.points+size_t(v)*data.stride, data.stride,p,uv))
                return false;
            if (qtangent)
                n = reinterpret_cast<const SPipQTangents*>(data.tangents+size_t(v)*tangentStride)->GetN();
            else if (tangent)
                n = reinterpret_cast<const SPipTangents*>(data.tangents+size_t(v)*tangentStride)->GetN();
        }
        if (!n.IsValid()) n=Vec3(ZERO);
        const float lengthSquared=n.GetLengthSquared();
        needsNormals |= lengthSquared<1.e-12f;
        if (lengthSquared>std::numeric_limits<float>::epsilon())
            n*=crymath::rsqrt(lengthSquared);
        else fallbackVertices.push_back(uint32(i));
        out[4+2*i] = {p.x,p.y,p.z,uv.x};
        out[5+2*i] = {n.x,n.y,n.z,uv.y};
    }
    // Valid tangent normals have already been normalized while the vertex
    // was hot. Only vertices that need the original fallback take another pass.
    if (fallbackVertices.empty()) return true;
    // Even on backends with no generated tangent stream, use the current
    // triangles; never rotate the stale bind normal for a deformed surface.
    std::vector<Vec3> normals(needsNormals ? binding.vertices.size() : 0,Vec3(ZERO));
    auto point = [&](uint32 i) { const auto& v=out[4+2*i];return Vec3(v.x,v.y,v.z); };
    for (size_t i=0;needsNormals && i<binding.triangles.size();i+=3)
    {
        const auto a=binding.triangles[i], b=binding.triangles[i+1], c=binding.triangles[i+2];
        const Vec3 n = (point(b)-point(a)) ^ (point(c)-point(a));
        normals[a]+=n; normals[b]+=n; normals[c]+=n;
    }
    for (uint32 i : fallbackVertices)
    {
        auto& v=out[5+2*i];
        const Vec3 n=needsNormals ? normals[i].GetNormalizedSafe(Vec3(0,0,1)) : Vec3(0,0,1);
        v.x=n.x; v.y=n.y; v.z=n.z;
    }
    return true;
}
}

bool SLivePathState::Update(CRenderView& view, DrawSet* unboundDraws)
{
    const auto begin=std::chrono::steady_clock::now();
    view.WaitForOptimizeTransparentRenderItemsResolvesJob();
    const auto gathered=std::chrono::steady_clock::now();
    ++tick;
    uint32 found=0, unknown=0, replacements=0, topologyDetails=0;
    uint64 signature=0;
    bool valid=true;
    DrawSet seen;
    seen.reserve(draws.size());
    if (unboundDraws) unboundDraws->clear();
    std::unordered_set<uintptr_t> visibleNodes;
    struct StreamUpdate { Binding* binding; const CRenderObject* obj; CRenderMesh* mesh; };
    std::vector<StreamUpdate> streamUpdates;
    if (hasStreams) deformation.Begin(view.GetFrameId());
    for (auto list : {EFSLIST_GENERAL, EFSLIST_FORWARD_OPAQUE, EFSLIST_TRANSP_BW, EFSLIST_TRANSP_AW})
    for (const auto& item : view.GetRenderItems(list))
    {
        if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject || !item.pElem ||
            item.pElem->mfGetType()!=eDATA_Mesh) continue;
        if (geometry.linearFilm && !CPathTracingStage::TraceWorldItem(item,list==EFSLIST_TRANSP_AW || list==EFSLIST_TRANSP_BW)) continue;
        const auto* obj=item.pCompiledObject->m_pRO;
        const auto& el=*static_cast<const CREMesh*>(item.pElem);
        auto* mesh=el.m_pRenderMesh;
        if (!obj || !mesh || (obj->m_ObjFlags & FOB_NEAREST) || !Dynamic(*obj,*mesh) ||
            !seen.insert(Key(item)).second || el.m_nNumIndices<3) continue;
        const auto node=uintptr_t(obj->m_pRenderNode), instance=Instance(*obj);
        const auto material=uintptr_t(item.pCompiledObject->m_shaderItem.m_pShaderResources);
        if (node) visibleNodes.insert(node);
        const auto source=Deformation(*obj,*mesh);
        const auto* skin=source==Source::Skin ? Pose(*obj) : nullptr;
        auto range=draws.equal_range(node);
        Binding* match=nullptr;
        const Binding* previous=nullptr;
        float best=FLT_MAX;
        bool knownInstance=false, matchedMesh=false;
        for (auto it=range.first;it!=range.second;++it)
        {
            auto& b=it->second;
            if (b.instance!=instance) continue;
            knownInstance |= instance!=0;
            if (!previous || (b.material==material && previous->material!=material)) previous=&b;
            if (b.last==tick || b.material!=material || b.source!=source ||
                b.first!=uint32(el.m_nFirstIndexId) || b.count!=uint32(el.m_nNumIndices) ||
                b.bones!=(skin ? skin->nNumBones : 0) ||
                b.linear!=bool(skin && (skin->nHWSkinningFlags & eHWS_SkinnedLinear))) continue;
            // A deformed stream can alternate buffer addresses. Its current
            // vertex count and complete index sequence are checked at decode.
            // Prefer the original mesh if multiple bindings are compatible.
            const bool sameMesh=b.mesh==uintptr_t(mesh);
            if (!sameMesh && !(instance && Streamed(source))) continue;
            const auto* rows=geometry.palette.data()+b.offset;
            const Vec3 delta=obj->GetMatrix().GetTranslation()-origin-Vec3(rows[0].w,rows[1].w,rows[2].w);
            const float cost=delta.GetLengthSquared();
            if (!match || (sameMesh && !matchedMesh) || (sameMesh==matchedMesh && cost<best))
            {
                match=&b;
                matchedMesh=sameMesh;
                best=cost;
            }
        }
        if (!match)
        {
            if (unboundDraws) unboundDraws->insert(Key(item));
            uint64 id=uint64(node) ^ (uint64(instance)<<13) ^ (uint64(material)<<21);
            id^=(uint64(uint32(el.m_nFirstIndexId))<<32)|uint32(el.m_nNumIndices);
            signature+=(id^(id>>31))*0x9e3779b97f4a7c15ull;
            ++unknown;
            // Never display a detached or swapped character attachment.
            // A replacement can be built off-thread while raster remains available.
            const bool actor=obj->GetObjData()->m_pSkinningData || (obj->m_ObjFlags & FOB_SKINNED);
            if ((actor && (knownInstance || instance)) || (knownInstance && Streamed(source)))
            {
                valid=false;
                if (ptStats && !geometryInvalid && topologyDetails++<6)
                    CryLogAlways("[PathTracingLive] Geometry change %s: source %u previous %u, mesh %u, material %u, indices %u/%u (previous %u/%u), bones %u/%u",
                        mesh->GetSourceName(),unsigned(source),previous ? unsigned(previous->source) : 9u,
                        unsigned(previous && previous->mesh==uintptr_t(mesh)),unsigned(previous && previous->material==material),
                        uint32(el.m_nFirstIndexId),uint32(el.m_nNumIndices),previous ? previous->first : 0,
                        previous ? previous->count : 0,skin ? skin->nNumBones : 0,previous ? previous->bones : 0);
            }
            continue;
        }
        match->last=tick;
        auto* out=geometry.palette.data()+match->offset;
        if (source==Source::Skin && !skin) valid=false;
        if (source==Source::ComputeVertices && !deformation.Queue(*obj,*mesh)) valid=false;
        valid &= Write(out,match->joints.data(),uint32(match->joints.size()),*obj,skin);
        if (Streamed(source)) streamUpdates.push_back({match,obj,mesh});
        if (match->mesh!=uintptr_t(mesh)) ++replacements;
        ++found;
    }
    const auto matched=std::chrono::steady_clock::now();
    if (!deformation.Finish()) valid=false;
    const auto copied=std::chrono::steady_clock::now();
#ifdef CRY_LIVE_SHARED_FILM
    {
        struct Task
        {
            const Binding* binding;
            const DeformationRead* data;
            const GpuDeformation::Vertex* computed;
            Vec3 offset;
            Float4* out;
            bool valid=false;
        };
        std::unordered_map<CRenderMesh*,std::unique_ptr<DeformationRead>> reads;
        std::vector<Task> tasks;
        reads.reserve(streamUpdates.size());
        tasks.reserve(streamUpdates.size());
        size_t vertices=0;
        for (const auto& request:streamUpdates)
        {
            auto& read=reads[request.mesh];
            if (!read) read=std::make_unique<DeformationRead>(*request.mesh);
            const bool computed=request.binding->source==Source::ComputeVertices;
            if (!computed) read->ReadTangents();
            const auto* gpu=computed ? deformation.Get(*request.obj,request.binding->vertexCount) : nullptr;
            const Vec3 offset=gpu ? request.obj->GetObjData()->m_pSkinningData->vecAdditionalOffset : Vec3(ZERO);
            tasks.push_back({request.binding,read.get(),gpu,offset,geometry.palette.data()+request.binding->offset});
            vertices+=request.binding->vertices.size();
        }
        auto decode=[&tasks](size_t first,size_t last)
        {
            for (size_t i=first;i<last;++i)
            {
                auto& task=tasks[i];
                task.valid=WriteDeformation(*task.binding,*task.data,task.computed,task.offset,task.out);
            }
        };
        const size_t workers=gEnv->pJobManager ? std::min<size_t>(8,gEnv->pJobManager->GetNumWorkerThreads()) : 0;
        if (workers>1 && tasks.size()>1 && vertices>=32768)
        {
            // The render thread decodes one batch as well. Its mesh locks
            // and the shared staging buffer live until the job fence ends.
            // A face, garment and weapon can have very different vertex
            // counts. Balance work by the number of vertices to decode.
            std::array<size_t,9> boundaries{};
            size_t batches=1, accumulated=0;
            const size_t target=(vertices+workers-1)/workers;
            for (size_t i=0;i+1<tasks.size() && batches<workers;++i)
            {
                accumulated+=tasks[i].binding->vertices.size();
                if (accumulated>=target)
                {
                    boundaries[batches++]=i+1;
                    accumulated=0;
                }
            }
            boundaries[batches]=tasks.size();
            JobManager::SJobState jobs;
            for (size_t i=1;i<batches;++i)
            {
                const size_t first=boundaries[i],last=boundaries[i+1];
                gEnv->pJobManager->AddLambdaJob("PathTracingDeformedVertices",[&,first,last] { decode(first,last); },
                                              JobManager::eHighPriority,&jobs);
            }
            decode(0,boundaries[1]);
            gEnv->pJobManager->WaitForJob(jobs);
        }
        else
            decode(0,tasks.size());
        for (const auto& task:tasks) valid&=task.valid;
    }
#else
    for (const auto& request:streamUpdates)
    {
        DeformationRead read(*request.mesh);
        const bool computed=request.binding->source==Source::ComputeVertices;
        if (!computed) read.ReadTangents();
        const auto* gpu=computed ? deformation.Get(*request.obj,request.binding->vertexCount) : nullptr;
        const Vec3 offset=gpu ? request.obj->GetObjData()->m_pSkinningData->vecAdditionalOffset : Vec3(ZERO);
        if (!WriteDeformation(*request.binding,read,gpu,offset,geometry.palette.data()+request.binding->offset)) valid=false;
    }
#endif
    const auto decoded=std::chrono::steady_clock::now();
    for (const auto& pair:draws)
    {
        const auto& b=pair.second;
        // For a visible actor, a removed/hidden attachment may no longer be
        // submitted at all. Disable its triangles until it returns or rebuilds.
        if (b.last!=tick && b.instance && visibleNodes.count(b.node))
            geometry.palette[b.offset+3].w=1.f;
    }
    missing=int(draws.size()-found);
    const auto& camera=view.GetCamera(CCamera::eEye_Left);
    const Vec3 eye=camera.GetPosition(),dir=camera.GetMatrix().GetColumn1();
    const bool steady=(eye-lastEye).GetLengthSquared()<1.e-8f && (dir-lastDir).GetLengthSquared()<1.e-9f;
    const auto now=std::chrono::steady_clock::now();
    if (tick>1)
    {
        const float dt=std::chrono::duration<float>(now-lastUpdate).count();
        velocity=dt>.25f ? Vec3(ZERO) : velocity*.85f+(eye-lastEye)*(.15f/max(.001f,dt));
    }
    lastUpdate=now;
    unknownFrames=unknown ? (signature==unknownSignature ? unknownFrames+1 : 1) : 0;
    unknownSignature=signature;
    lastEye=eye;lastDir=dir;
    missingFrames=steady && !radius && (unknown || missing) ? missingFrames+1 : 0;
    if (geometryInvalid!=!valid)
        CryLogAlways("[PathTracingLive] Character geometry %s",valid ? "current" : "requires replacement; using raster");
    geometryInvalid=!valid;
    if (ptStats && (tick==1 || tick%120==0))
        CryLogAlways("[PathTracingLive] Poses %u matched %u missing %d unbound %u buffers %u streams %u GPU readback %llu bytes %.3f ms",
            tick,found,missing,unknown,replacements,unsigned(streamUpdates.size()),(unsigned long long)deformation.bytes,deformation.waitMs);
    if (ptStats && (tick==1 || tick%120==0) && deformation.queued)
        CryLogAlways("[PathTracingLive] GPU deformation %u attachments, %u vertices, %u active morphs, %u readback batches",
            unsigned(deformation.streams.size()),deformation.queued,deformation.activeMorphs,unsigned(deformation.bytes!=0));
    if (ptStats && (tick==1 || tick%60==0))
    {
        const auto ms=[](auto a,auto b) { return std::chrono::duration<double,std::milli>(b-a).count(); };
        CryLogAlways("[PathTracingLive] CPU update %.3f ms: render items %.3f, match %.3f, GPU deformation %.3f, stream decode %.3f, finish %.3f",
            ms(begin,now),ms(begin,gathered),ms(gathered,matched),ms(matched,copied),ms(copied,decoded),ms(decoded,now));
    }
    return valid;
}

namespace
{
bool GatherLights(CRenderView& view,const Vec3& origin,std::vector<AreaLight>& lights,bool finiteRange)
{
    lights.clear();
    const Vec3 sun=gEnv->p3DEngine->GetSunColor();
    const bool hasSun=sun.GetLengthSquared()>0.f;
    if (hasSun)
    {
        constexpr float distance=100000.f;
        const Vec3 dir=view.GetSunLightDirection();
        // TimeOfDay divides illuminance by pi for the raster diffuse term.
        lights.push_back({PackVector(dir*distance),PackVector(sun*(gf_PI*distance*distance)),distance*.00465f});
    }
    for (const auto& source:view.GetLightsArray(eDLT_DeferredLight))
    {
        if (lights.size()>=16) break;
        if (source.m_Flags & (DLF_SUN | DLF_DISABLED)) continue;
        const float range=finiteRange && !(source.m_Flags & DLF_DIRECTIONAL) ? source.m_fRadius : 0.f;
        if (finiteRange && !(source.m_Flags & DLF_DIRECTIONAL) && !(range>0.f)) continue;
        lights.push_back({PackVector(source.GetPosition()-origin),PackVector(source.GetFinalColor().toVec3()),.12f,range});
    }
    return hasSun;
}

struct Snapshot
{
    Scene scene;
    SLivePathState* live = nullptr;
    bool hasSun = false;
    Vec3 eye;
    std::unordered_map<IRenderShaderResources*, uint32> resources;
    struct Chunk { uint32 vertex, count, material; const CREMesh* mesh; };
    std::unordered_multimap<uint32, Chunk> chunks;
    uint32 duplicates = 0;
    struct Ground
    {
        int indices = 0;
        uint32 material = 0;
        Vec3 u = Vec3(1,0,0), v = Vec3(0,-1,0);
    };
    std::unordered_map<CRenderMesh*, Ground> ground;
    size_t texelBytes = 0, emittanceBytes = 0, characterMapBytes = 0;
    int diffuseLimit = 128, opticalLimit = 256;
    uint32 skipped = 0, skinned = 0, terrain = 0, textured = 0, projected = 0;

    // A flat terrain sector can contain thousands of grid triangles plus
    // vertical stitching skirts. Only collapse a fully covered rectangle at
    // one elevation. Do not fill holes or flatten actual topography.
    void CompactPlane(uint32 base, size_t first, uint32 material)
    {
        AABB bounds(AABB::RESET);
        double area = 0;
        for (size_t i = first; i < scene.triangles.size(); ++i)
        {
            const auto& t = scene.triangles[i];
            const auto a = UnpackVector(scene.vertices[t.i[0]].position);
            const auto b = UnpackVector(scene.vertices[t.i[1]].position);
            const auto c = UnpackVector(scene.vertices[t.i[2]].position);
            const float projected = fabsf(((b-a) ^ (c-a)).z);
            if (projected == 0.f) continue;
            bounds.Add(a);
            bounds.Add(b);
            bounds.Add(c);
            if (bounds.max.z != bounds.min.z) return;
            area += .5 * projected;
        }
        if (!area || fabs(area - double(bounds.GetSize().x)*bounds.GetSize().y) > 1.e-4) return;
        scene.vertices.resize(base);
        scene.triangles.resize(first);
        for (int i = 0; i < 4; ++i)
        {
            const float x = (i & 1) ? bounds.max.x : bounds.min.x;
            const float y = (i & 2) ? bounds.max.y : bounds.min.y;
            scene.vertices.push_back({{x,y,bounds.max.z}, {0,0,1}, x+eye.x, y+eye.y});
        }
        scene.triangles.push_back({{base,base+1,base+2},material});
        scene.triangles.push_back({{base+2,base+1,base+3},material});
    }

    struct ImageRequest { uint32 material; _smart_ptr<ITexture> texture; int map = -1; string source; };
    std::vector<ImageRequest> images;
    size_t nextImage = 0;

    template<class Map>
    void ReadPixels(Map& m, ITexture* texture, size_t& used, size_t budget, int limit = 128)
    {
        if (used>=budget) return;
        uint16 w = 0, h = 0;
        const ColorB* pixels = texture->GetLowResSystemCopy(w, h, nullptr, limit);
        if (pixels && w && h && w <= limit && h <= limit && size_t(w)*h*4<=budget-used)
        {
            m.width = w;
            m.height = h;
            m.rgba.resize(size_t(w)*h*4);
            memcpy(m.rgba.data(), pixels, m.rgba.size());
            used += m.rgba.size();
        }
    }

    void ReadTexture(Material& m, ITexture* texture, const string& source)
    {
        const size_t budget=(diffuseLimit>128 ? 192u : 64u)*1024*1024;
        // Named diffuse images include uncompressed DDS files without a mip
        // chain. The renderer's low-res copy only decodes BC textures.
        if (!ReadAssetPixels(m,texture,source,texelBytes,budget,diffuseLimit,false,true) &&
            texture && texture->IsTextureLoaded() && texture->GetTextureSrcFormat()>=eTF_BC1 && texture->GetTextureSrcFormat()<=eTF_BC7)
            ReadPixels(m,texture,texelBytes,budget,diffuseLimit);
        m.linearColour = m.width != 0;
        if (m.width) ++textured;
    }

    template<class Map>
    bool ReadAssetPixels(Map& map,ITexture* texture,const string& source,size_t& used,size_t budget,int limit,bool vectorMap,bool diffuse)
    {
        if (source.empty() || used>=budget) return false;

        // The renderer's low-resolution system copy is limited to block
        // compressed formats. Optical data can additionally be RG SNORM
        // tangent vectors, scalar masks or uncompressed RGBA maps. Read the
        // named asset without creating or modifying a raster texture binding.
        const uint32 flags=texture && (texture->GetFlags()&FT_ALPHA)?FIM_ALPHA:0;
        const auto image=gEnv->pRenderer->EF_LoadImage(source.c_str(),flags);
        if (!image || image->mfGet_NumSides()!=1 || image->mfGet_depth()!=1 || !image->mfIs_image(0) ||
            image->mfGet_ImageSize()<=0) return false;
        const auto format=image->mfGetFormat();
        int width=image->mfGet_width(),height=image->mfGet_height();
        if (width<=0 || height<=0 || width>16384 || height>16384) return false;
        const bool compressed=format>=eTF_BC1 && format<=eTF_BC7;
        int channels=0;
        switch (format)
        {
        case eTF_R8: case eTF_R8S: case eTF_A8: channels=1; break;
        case eTF_R8G8: case eTF_R8G8S: channels=2; break;
        case eTF_R8G8B8A8: case eTF_R8G8B8A8S: case eTF_B8G8R8A8: channels=4; break;
        default: if (!compressed) return false;
        }
        const size_t size=size_t(image->mfGet_ImageSize());
        size_t offset=0;
        auto mipBytes=[&]() { return size_t(gEnv->pRenderer->GetTextureFormatDataSize(width,height,1,1,format,eTM_None)); };
        for (int mip=1; mip<image->mfGet_numMips() && (width>limit || height>limit); ++mip)
        {
            const size_t bytes=mipBytes();
            if (bytes>size-offset) return false;
            offset+=bytes;
            width=max(1,width/2); height=max(1,height/2);
        }
        const size_t bytes=mipBytes();
        if (!bytes || bytes>size-offset) return false;
        const byte* data=image->mfGet_image(0)+offset;
        int outW=width,outH=height;
        while (outW>limit || outH>limit) { outW=max(1,outW/2); outH=max(1,outH/2); }
        const size_t outBytes=size_t(outW)*outH*4;
        if (outBytes>budget-used) return false;
        std::vector<uint8_t> rgba(outBytes);
        std::vector<uint8_t> decoded;
        bool bgra=format==eTF_B8G8R8A8;
        bool signedData=format==eTF_R8S || format==eTF_R8G8S || format==eTF_R8G8B8A8S;
        if (compressed)
        {
            // A compressed image may also omit lower mips. Decode the
            // available mip once and reduce it with the same bounded filter.
            if (size_t(width)*height>16u*1024*1024)return false;
            decoded.resize(size_t(width)*height*4);
            if(!gcpRendD3D->DXTDecompress(data,bytes,decoded.data(),width,height,1,format,false,4))return false;
            data=decoded.data();channels=4;bgra=false;signedData=false;
        }
        else if (size_t(width)*height*channels>bytes) return false;
        if (compressed && outW==width && outH==height)rgba=std::move(decoded);
        else
        {
            auto component=[&](byte b) {
                return signedData ? .5f+.5f*max(-1.f,float(int8(b))/127.f) : float(b)/255.f;
            };
            auto quantize=[](float value) { return byte(clamp_tpl(value,0.f,1.f)*255.f+.5f); };
            for (int y=0; y<outH; ++y)
            for (int x=0; x<outW; ++x)
            {
                // Average source texels for authored images without a mip
                // chain, keeping texture masks and fiber direction linear.
                float sum[4]={};
                const int x0=x*width/outW,x1=(x+1)*width/outW,y0=y*height/outH,y1=(y+1)*height/outH;
                for (int sy=y0; sy<y1; ++sy)
                for (int sx=x0; sx<x1; ++sx)
                {
                    const byte* pixel=data+(size_t(sy)*width+sx)*channels;
                    const float r=component(pixel[bgra?2:0]);
                    const float g=channels>=2?component(pixel[1]):r;
                    const float b=channels==4?component(pixel[bgra?0:2]):r;
                    sum[0]+=r; sum[1]+=g; sum[2]+=b;
                    sum[3]+=channels==4?component(pixel[3]):format==eTF_A8?r:1.f;
                }
                const float count=float((x1-x0)*(y1-y0));
                for (float& value:sum) value/=count;
                if (channels==2 && vectorMap)
                {
                    const float nx=2.f*sum[0]-1.f,ny=2.f*sum[1]-1.f;
                    sum[2]=.5f+.5f*sqrtf(max(0.f,1.f-nx*nx-ny*ny));
                }
                byte* pixel=rgba.data()+(size_t(y)*outW+x)*4;
                for (int c=0;c<4;++c) pixel[c]=quantize(sum[c]);
            }
        }
        // Legacy uncompressed diffuse DDS files carry colour in sRGB but may
        // omit the DX10 colour-space metadata. Data maps retain linear bytes.
        if (!vectorMap && ((image->mfGet_Flags()&FIM_SRGB_READ) || (diffuse && !compressed)))
        {
            for (size_t i=0;i<rgba.size();i+=4)
            {
                ColorF color(ColorB(rgba[i],rgba[i+1],rgba[i+2],rgba[i+3]));
                color.srgb2rgb();
                const ColorB linear(color);
                rgba[i]=linear.r; rgba[i+1]=linear.g; rgba[i+2]=linear.b;
            }
        }
        map.width=outW; map.height=outH; map.rgba=std::move(rgba);
        used+=outBytes;
        return true;
    }

    void ReadCharacterPixels(CharacterMap& map, CharacterMapSlot slot, ITexture* texture, const string& source)
    {
        constexpr size_t budget=96u*1024*1024;
        const bool vectorMap=slot==CharacterMapSlot::Normal || slot==CharacterMapSlot::Flow ||
            slot==CharacterMapSlot::DetailNormal || slot==CharacterMapSlot::CorneaNormal;
        if(!ReadAssetPixels(map,texture,source,characterMapBytes,budget,opticalLimit,vectorMap,false) &&
            texture && texture->IsTextureLoaded() && texture->GetTextureSrcFormat()>=eTF_BC1 && texture->GetTextureSrcFormat()<=eTF_BC7)
            ReadPixels(map,texture,characterMapBytes,budget,opticalLimit);
    }

    // Cold copies can read and decompress a full texture. Keep these calls
    // on the renderer thread, in material order, while the worker expands
    // only the vertex/index arrays. Never publish a partially textured scene.
    bool ReadImages()
    {
        const auto until = std::chrono::steady_clock::now()+std::chrono::milliseconds(8);
        while (nextImage<images.size())
        {
            const auto& request = images[nextImage++];
            if (request.map<0) ReadTexture(scene.materials[request.material],request.texture,request.source);
            else ReadCharacterPixels(scene.materials[request.material].characterMaps[request.map],
                                     CharacterMapSlot(request.map),request.texture,request.source);
            if (nextImage<images.size() && std::chrono::steady_clock::now()>=until)
                return false;
        }
        images.clear();
        return true;
    }

    uint32 MaterialIndex(const SShaderItem& shader)
    {
        IRenderShaderResources* res = shader.m_pShaderResources;
        auto id = resources.emplace(res, uint32(scene.materials.size()));
        if (!id.second) return id.first->second;
        scene.materials.emplace_back();
        Material& m = scene.materials.back();
        if (shader.m_pShader)
        {
            const char* name=shader.m_pShader->GetName();
            if (!stricmp(name,"HumanSkin")) m.surface=Surface::Skin;
            else if (!stricmp(name,"Eye")) m.surface=Surface::Eye;
            else if (ptCharacterMaterials && !stricmp(name,"Hair")) m.surface=Surface::Hair;
            else if (ptCharacterMaterials && (!stricmp(name,"Cloth")||!stricmp(name,"Fabric"))) m.surface=Surface::Textile;
        }
        if (ptCharacterMaterials)
        {
            auto model=res?OpticalModel(res->GetParameters()):CharacterModel::Automatic;
            m.surface=CharacterSurface(model,m.surface);
            model=ResolveCharacterModel(m.surface,model);
            // A conventional Glass shader remains glass unless its author
            // assigns an eye interface explicitly.
            if (model!=CharacterModel::Automatic) m.optics=DefaultCharacterOptics(model);
            else m.optics.enabled=m.surface==Surface::Skin;
            if (res && m.optics.enabled) ApplyOpticalParams(m.optics,res->GetParameters());
        }
        if (res)
        {
            m.albedo = PackVector(res->GetColorValue(EFTT_DIFFUSE).toVec3());
            m.roughness = clamp_tpl(1.f-res->GetStrengthValue(EFTT_SMOOTHNESS), .07f, 1.f);
            m.opacity = clamp_tpl(res->GetStrengthValue(EFTT_OPACITY), 0.f, 1.f);
            m.cutoff = res->GetAlphaRef();
            // A white specular multiplier on a textured dielectric is not
            // unit reflectance. The preview does not evaluate that texture.
            const bool metal = shader.m_pShader && shader.m_pShader->GetShaderType() == eST_Metal;
            const auto* specMap = res->GetTexture(EFTT_SPECULAR);
            if (specMap && specMap->m_Sampler.m_pITex && !metal && !m.optics.enabled)
                m.roughness = max(m.roughness, .45f);
            else
                m.specular = clamp_tpl(res->GetColorValue(EFTT_SPECULAR).r, .02f, metal ? .95f : .08f);
            m.emission = PackVector(res->GetColorValue(EFTT_EMITTANCE).toVec3() * res->GetStrengthValue(EFTT_EMITTANCE));
            if (const auto* slot = res->GetTexture(EFTT_DIFFUSE))
            {
                ITexture* texture = slot->m_Sampler.m_pITex;
                if ((texture && texture->IsTextureLoaded()) || !slot->m_Name.empty())
                {
                    if (live || diffuseLimit>128)
                        images.push_back({id.first->second,texture,-1,slot->m_Name});
                    else
                        ReadTexture(m,texture,slot->m_Name);
                }
            }
            if (m.optics.enabled)
            {
                auto capture=[&](CharacterMapSlot map,EEfResTextures slot,uint32 channel){
                    const auto* resource=res->GetTexture(slot);
                    ITexture* texture=resource?resource->m_Sampler.m_pITex:nullptr;
                    if (!resource || ((!texture || !texture->IsTextureLoaded()) && resource->m_Name.empty())) return false;
                    m.Map(map).channel=channel;
                    if (live || diffuseLimit>128) images.push_back({id.first->second,texture,int(map),resource->m_Name});
                    else ReadCharacterPixels(m.Map(map),map,texture,resource->m_Name);
                    return true;
                };
                capture(CharacterMapSlot::Normal,EFTT_NORMALS,0);
                // Native CryEngine shaders multiply their material reflectance by the specular texture.
                capture(CharacterMapSlot::Specular,EFTT_SPECULAR,4u|CharacterMapSpecularMultiplier);
                if (!capture(CharacterMapSlot::Roughness,EFTT_SMOOTHNESS,8))
                    capture(CharacterMapSlot::Roughness,EFTT_SPECULAR,11);
                if (m.surface==Surface::Skin)
                {
                    if (!capture(CharacterMapSlot::Scattering,EFTT_SUBSURFACE,0))
                        capture(CharacterMapSlot::Scattering,EFTT_TRANSLUCENCY,0);
                }
                if (m.surface==Surface::Hair)
                    capture(CharacterMapSlot::Flow,OpticalParam(res->GetParameters(),"PTFlowMap",0)>.5f?
                            EFTT_CUSTOM_SECONDARY:EFTT_DETAIL_OVERLAY,0);
                if (m.surface==Surface::Textile)
                {
                    if (OpticalParam(res->GetParameters(),"PTFlowMap",0)>.5f)
                        capture(CharacterMapSlot::Flow,EFTT_CUSTOM_SECONDARY,0);
                    if (OpticalParam(res->GetParameters(),"PTDetailMap",0)>.5f)
                        capture(CharacterMapSlot::DetailNormal,EFTT_DETAIL_OVERLAY,0);
                    capture(CharacterMapSlot::Transmission,EFTT_TRANSLUCENCY,0);
                }
                if (m.surface==Surface::Eye || IsCharacterInterface(m.optics.model))
                {
                    capture(CharacterMapSlot::CorneaNormal,EFTT_CUSTOM,0);
                    capture(CharacterMapSlot::Height,EFTT_HEIGHT,0);
                    if (OpticalParam(res->GetParameters(),"PTEyeMask",0)>.5f)
                        capture(CharacterMapSlot::EyeMask,EFTT_CUSTOM_SECONDARY,0);
                }
            }
            // Legacy GlowAmount uses diffuse RGB * alpha as its emittance
            // mask. Ignoring it turns even non-glowing surfaces into lights.
            // Keep the hardware material and live capture contract unchanged.
            if (!live && (ptMode==1 || ptMode==2 || ptMode==6) &&
                (m.emission.x>0 || m.emission.y>0 || m.emission.z>0))
            {
                auto& glow = m.softwareEmittance;
                glow.enabled = true;
                glow.radiance = PackVector(res->GetFinalEmittance().toVec3());
                if (const auto* slot = res->GetTexture(EFTT_EMITTANCE))
                {
                    ITexture* mask = slot->m_Sampler.m_pITex;
                    if (mask && mask->IsTextureLoaded())
                        ReadPixels(glow,mask,emittanceBytes,16u*1024*1024);
                    // Never substitute a full-strength white mask for a
                    // named map which has not streamed in yet.
                    if (!glow.width && !slot->m_Name.empty())
                        glow.radiance = {};
                }
            }
        }
        if (shader.m_pShader)
        {
            switch (shader.m_pShader->GetShaderType())
            {
            case eST_Terrain:
                // The base terrain pass can have no diffuse material. Its
                // actual colour normally comes from the separate layer list.
                if (m.albedo.x + m.albedo.y + m.albedo.z == 0.f)
                    m.albedo = m.width ? Float3{1,1,1} : Float3{.18f,.18f,.18f};
                m.roughness = .8f;
                break;
            case eST_Glass: if (!m.optics.enabled) m.surface = Surface::Cornea; break;
            case eST_Metal: if (!m.optics.enabled) { m.surface = Surface::Metal; m.metal = 1.f; } break;
            default: break;
            }
        }
        return id.first->second;
    }

    // Dynamic draws can contain millions of triangles. Hold compact copies
    // of the original streams, never render item pointers or mesh locks.
    struct Streams
    {
        InputLayoutHandle format;
        int count = 0, stride = 0, skinStride = 0;
        std::vector<byte> points, weights;
        std::vector<SMeshBoneMapping_uint16> extra;
        std::vector<SLivePathState::GpuDeformation::Vertex> deformed;
    };
    using StreamKey = std::pair<uintptr_t,uintptr_t>;
    struct PendingDraw
    {
        SLivePathState::Binding binding;
        StreamKey key;
        SLivePathState::Palette palette;
        std::vector<byte> invalid;
        std::vector<vtx_idx> indices;
        uint32 material;
        bool weighted;
        Vec3 computeOffset=Vec3(ZERO);
    };
    std::vector<PendingDraw> pending;
    std::map<StreamKey,Streams> sources;
    size_t pendingIndices = 0;
    size_t pendingBytes = 0;
    bool exceeded = false;

    bool Queue(const CREMesh& element, const CRenderObject& obj, MeshRead& data,
               int n, int first, int count, uint32 material, const SSkinningData* skin,
               SLivePathState::Source source, uintptr_t resource)
    {
        const uintptr_t mesh = uintptr_t(element.m_pRenderMesh);
        const bool gpuDeformed=source==SLivePathState::Source::ComputeVertices;
        const StreamKey key{mesh,gpuDeformed ? SLivePathState::Instance(obj) : 0};
        auto& streams = sources[key];
        const auto* initial=gpuDeformed ? live->deformation.Get(obj,n) : nullptr;
        if (gpuDeformed && !initial) return false;
        const bool weighted = skin && data.weights && data.skinStride>=sizeof(SVF_W4B_I4S);
        // Bound the transient snapshot too, before copying the next stream.
        const size_t points = streams.points.empty() ? size_t(n)*data.stride : 0;
        const size_t weights = weighted && streams.weights.empty() ? size_t(n)*data.skinStride : 0;
        const uint32 bones = skin ? skin->nNumBones : 0;
        const bool streamed = SLivePathState::Streamed(source);
        const size_t deformedBytes=initial && streams.deformed.empty() ? size_t(n)*sizeof(*initial) : 0;
        const size_t extraWeights = weighted && streams.extra.empty() && data.vertices.m_pExtraBoneMapping &&
            !data.mesh.m_extraBonesBuffer.IsNullBuffer() ?
            size_t(n)*sizeof(SMeshBoneMapping_uint16) : 0;
        pendingBytes += points+weights+extraWeights+deformedBytes+count*sizeof(vtx_idx)+(4+2*bones)*sizeof(Float4)+
            (streamed ? size_t(std::min(n,count))*2*sizeof(Float4) : 0);
        pendingIndices += count;
        if (pendingBytes>size_t(512)*1024*1024 || pendingIndices>36000000)
        {
            exceeded = true;
            return false;
        }
        if (points)
        {
            streams.format = data.vertices._GetVertexFormat();
            streams.count = n;
            streams.stride = data.stride;
            streams.points.assign(data.points,data.points+points);
        }
        if (weights)
        {
            streams.skinStride = data.skinStride;
            streams.weights.assign(data.weights,data.weights+weights);
        }
        if (extraWeights)
        {
            const auto* original=data.vertices.GetOriginalExtraBoneMapping();
            streams.extra.assign(original,original+n);
        }
        if (deformedBytes) streams.deformed.assign(initial,initial+n);
        pending.emplace_back();
        auto& draw = pending.back();
        draw.key=key;
        draw.binding.node=uintptr_t(obj.m_pRenderNode);
        draw.binding.instance=SLivePathState::Instance(obj);
        draw.binding.mesh=mesh;
        draw.binding.material=resource;
        draw.binding.first=uint32(first);
        draw.binding.count=uint32(count);
        draw.binding.bones=bones;
        draw.binding.source=source;
        draw.binding.linear=skin && (skin->nHWSkinningFlags & eHWS_SkinnedLinear);
        draw.binding.vertexCount=uint32(n);
        if (gpuDeformed) draw.computeOffset=obj.GetObjData()->m_pSkinningData->vecAdditionalOffset;
        draw.material = material;
        draw.weighted = weighted;
        draw.indices.assign(data.indices+first,data.indices+first+count);
        draw.palette.resize(4+2*bones);
        live->Write(draw.palette.data(),nullptr,bones,obj,skin);
        if (bones && skin->pRemapTable)
        {
            draw.invalid.resize(bones);
            for (uint32 i=0; i<bones; ++i)
                draw.invalid[i] = skin->pRemapTable[i]>=MAX_JOINT_AMOUNT;
        }
        return true;
    }

    bool Expand(const vtx_idx* indices, int count, InputLayoutHandle format, int n,
                const byte* points, int stride, const byte* weights, int skinStride,
                uint32 material, const Matrix34& transform, const SSkinningData* skin, PendingDraw* dynamic,
                const SMeshBoneMapping_uint16* extra = nullptr,
                const SLivePathState::GpuDeformation::Vertex* deformed = nullptr)
    {
        const uint32 base = uint32(scene.vertices.size());
        const size_t start = scene.triangles.size();
        std::vector<LiveVertex> bindings;
        if (dynamic) bindings.reserve(std::min(count,n));
        const bool streamed=dynamic && SLivePathState::Streamed(dynamic->binding.source);
        std::vector<uint32> remap(n, ~0u);
        for (int i = 0; i+2 < count; i += 3)
        {
            CryPathTracing::Triangle face{{},material};
            bool valid = true;
            for (int k = 0; k < 3; ++k)
            {
                const uint32 v = indices[i+k];
                if (v >= uint32(n)) { valid = false; break; }
                if (remap[v] == ~0u)
                {
                    Vec3 p;
                    Vec2 uv;
                    bool decoded;
                    if (deformed)
                    {
                        p=deformed[v].pos+(dynamic ? dynamic->computeOffset : Vec3(ZERO));
                        uv=deformed[v].uv;
                        decoded=p.IsValid() && uv.IsValid();
                    }
                    else decoded=Decode(format, points + size_t(v)*stride, stride, p, uv);
                    if (!decoded)
                    {
                        scene.vertices.resize(base);
                        scene.triangles.resize(start);
                        return false;
                    }
                    if (dynamic)
                    {
                        LiveVertex bind{};
                        bind.position = PackVector(p);
                        bind.palette = uint32(live->geometry.palette.size());
                        bind.linear = dynamic->binding.linear;
                        if (streamed)
                        {
                            bind.deformed=4+uint32(bindings.size())*2;
                            dynamic->binding.vertices.push_back(v);
                        }
                        if (weights && skinStride >= sizeof(SVF_W4B_I4S))
                        {
                            const auto& w = *reinterpret_cast<const SVF_W4B_I4S*>(weights+size_t(v)*skinStride);
                            for (unsigned j=0; j<4; ++j)
                            {
                                const uint32 id = w.indices[j];
                                if (id>=dynamic->binding.bones || (!dynamic->invalid.empty() && dynamic->invalid[id])) continue;
                                bind.weights |= uint32(w.weights.bcolor[j]) << (8*j);
                                (j<2 ? bind.joints01 : bind.joints23) |= id << (16*(j&1));
                            }
                        }
                        if (extra && dynamic->binding.bones)
                        {
                            for (unsigned j=0;j<4;++j)
                            {
                                const uint32 id=extra[v].boneIds[j];
                                if (id>=dynamic->binding.bones || (!dynamic->invalid.empty() && dynamic->invalid[id])) continue;
                                bind.extraWeights |= uint32(extra[v].weights[j])<<(8*j);
                                (j<2 ? bind.extraJoints01 : bind.extraJoints23) |= id<<(16*(j&1));
                            }
                        }
                        bindings.push_back(bind);
                    }
                    else if (weights && skinStride >= sizeof(SVF_W4B_I4S))
                        p = SkinPosition(*skin, *reinterpret_cast<const SVF_W4B_I4S*>(weights+size_t(v)*skinStride), p);
                    const Vec3 world = dynamic ? p : transform.TransformPoint(p) - eye;
                    remap[v] = uint32(scene.vertices.size());
                    scene.vertices.push_back({PackVector(world), {}, uv.x, uv.y});
                }
                face.i[k] = remap[v];
            }
            if (!valid) continue;
            const Vec3 a = UnpackVector(scene.vertices[face.i[0]].position);
            const Vec3 b = UnpackVector(scene.vertices[face.i[1]].position);
            const Vec3 c = UnpackVector(scene.vertices[face.i[2]].position);
            const Vec3 normal = (b-a) ^ (c-a);
            if (!streamed && normal.GetLengthSquared() < 1.e-18f) continue;
            if (streamed)
                for (auto index:face.i) dynamic->binding.triangles.push_back(index-base);
            for (auto v : face.i)
            {
                auto& out = scene.vertices[v].normal;
                out = PackVector(UnpackVector(out) + normal);
            }
            scene.triangles.push_back(face);
        }
        for (size_t i = base; i < scene.vertices.size(); ++i)
        {
            auto& normal = scene.vertices[i].normal;
            normal = PackVector(UnpackVector(normal).GetNormalizedSafe(Vec3(0,0,1)));
        }
        if (dynamic)
        {
            if (scene.triangles.size()==start)
            {
                scene.vertices.resize(base);
                return false;
            }
            for (size_t v=0; v<bindings.size(); ++v)
                bindings[v].normal = scene.vertices[base+v].normal;
            if (streamed)
            {
                dynamic->binding.indices.assign(indices,indices+count);
                for (size_t i=base;i<scene.vertices.size();++i)
                {
                    const auto& v=scene.vertices[i];
                    dynamic->palette.push_back({v.position.x,v.position.y,v.position.z,v.u});
                    dynamic->palette.push_back({v.normal.x,v.normal.y,v.normal.z,v.v});
                }
            }
            live->Add(dynamic->binding,dynamic->palette,bindings,uint32(scene.triangles.size()-start));
            if (weights) ++skinned;
            return true;
        }
        return true;
    }

    bool ExpandPending()
    {
        // Allocate once in original draw order. Geometry and palette indices
        // must remain identical to those consumed by skinning and the BVH.
        const size_t extra = std::min<size_t>(pendingIndices,12000000);
        size_t vertices = 0;
        for (const auto& draw : pending)
            vertices += std::min<size_t>(draw.indices.size(),sources.at(draw.key).count);
        vertices = std::min(vertices,extra);
        scene.triangles.reserve(std::min<size_t>(12000000,scene.triangles.size()+pendingIndices/3));
        scene.vertices.reserve(std::min<size_t>(12000000,scene.vertices.size()+vertices));
        live->geometry.bind.reserve(vertices);
        for (auto& draw : pending)
        {
            const auto& stream = sources.at(draw.key);
            const byte* weights = draw.weighted ? stream.weights.data() : nullptr;
            if (!Expand(draw.indices.data(),int(draw.indices.size()),stream.format,stream.count,
                        stream.points.data(),stream.stride,weights,stream.skinStride,draw.material,
                        Matrix34(IDENTITY),nullptr,&draw,stream.extra.empty() ? nullptr : stream.extra.data(),
                        stream.deformed.empty() ? nullptr : stream.deformed.data()))
                ++skipped;
            if (scene.vertices.size()>12000000 || scene.triangles.size()>12000000) return false;
        }
        pending.clear();
        sources.clear();
        return !scene.triangles.empty();
    }

    bool AddMesh(const CREMesh& element, const CCompiledRenderObject& compiled)
    {
        CRenderMesh* rm = element.m_pRenderMesh;
        const auto* obj = compiled.m_pRO;
        if (!obj || !rm || !rm->_HasIBStream() || !rm->_GetVertexContainer()->_HasVBStream(VSF_GENERAL) ||
            rm->_GetPrimitiveType() != eptTriangleList || (obj->m_ObjFlags & FOB_NEAREST)) return false;

        const int first = element.m_nFirstIndexId, count = element.m_nNumIndices;
        if (first < 0 || count < 3 || first > rm->_GetNumInds() || count > rm->_GetNumInds()-first) return false;
        const bool dynamic = live && SLivePathState::Dynamic(*obj,*rm);
        const auto source = SLivePathState::Deformation(*obj,*rm);
        const auto* skin = dynamic ? (source==SLivePathState::Source::Skin ? SLivePathState::Pose(*obj) : nullptr) :
            (obj->m_ObjFlags & FOB_SKINNED) ? obj->GetObjData()->m_pSkinningData : nullptr;
        if (dynamic && source==SLivePathState::Source::Skin && !skin) return false;
        const auto projection = ground.find(rm->_GetVertexContainer());
        const uint32 material = projection == ground.end() ? MaterialIndex(compiled.m_shaderItem) : projection->second.material;
        const Matrix34& transform = obj->GetMatrix();
        MeshRead data(*rm, skin && skin->pBoneQuatsS);
        if (!data.indices || !data.points) return false;
        const int n = data.vertices._GetNumVerts();
        if (n <= 0 || n > 4000000) return false;
        const auto format = data.vertices._GetVertexFormat();
        if (dynamic) return Queue(element,*obj,data,n,first,count,material,skin,source,
                                   uintptr_t(compiled.m_shaderItem.m_pShaderResources));
        const uint32 base = uint32(scene.vertices.size());
        const size_t start = scene.triangles.size();
        if (!Expand(data.indices+first,count,format,n,data.points,data.stride,data.weights,data.skinStride,
                    material,transform,skin,nullptr)) return false;
        // Some scenes submit repeated instances on top of one another.
        // Only merge exact copies of an opaque chunk after posing. A common
        // bind mesh or a shared root transform is not sufficient.
        const Material& m = scene.materials[material];
        if (format != EDefaultInputLayouts::P2S_N4B_C4B_T1F && m.opacity >= 1.f && !m.cutoff && m.surface == Surface::Opaque && scene.vertices.size() > base)
        {
            const uint32 vertices = uint32(scene.vertices.size()) - base;
            const size_t bytes = size_t(vertices) * sizeof(CryPathTracing::Vertex);
            const auto hash = CCrc32::Compute(scene.vertices.data()+base, bytes);
            const auto range = chunks.equal_range(hash);
            for (auto entry = range.first; entry != range.second; ++entry)
            {
                const Chunk& old = entry->second;
                if (old.mesh == &element && old.count == vertices && old.material == material &&
                    !memcmp(scene.vertices.data()+old.vertex, scene.vertices.data()+base, bytes))
                {
                    scene.vertices.resize(base);
                    scene.triangles.resize(start);
                    ++duplicates;
                    return true;
                }
            }
            chunks.emplace(hash, Chunk{base, vertices, material, &element});
        }
        if (data.weights) ++skinned;
        if (format == EDefaultInputLayouts::P2S_N4B_C4B_T1F)
        {
            ++terrain;
            CompactPlane(base, start, material);
            if (projection != ground.end())
                for (size_t i = base; i < scene.vertices.size(); ++i)
                {
                    auto& vertex = scene.vertices[i];
                    const Vec3 pos = UnpackVector(vertex.position)+eye;
                    vertex.u = pos | projection->second.u;
                    vertex.v = pos | projection->second.v;
                }
        }
        return scene.triangles.size() > start;
    }

    bool Capture(CRenderView& view, Settings& settings)
    {
        const CCamera& camera = view.GetCamera(CCamera::eEye_Left);
        eye = camera.GetPosition();
        const Matrix34& tm = camera.GetMatrix();
        scene.camera = {{}, PackVector(tm.GetColumn0()), PackVector(tm.GetColumn1()),
                        PackVector(tm.GetColumn2()), RAD2DEG(camera.GetFov())};
        // Sample the current level's sky and solar disk. Approximate the sun
        // with a distant emitter, scaling its power with squared distance.
        Vec3 sky = gEnv->p3DEngine->GetSkyColor();
        if (const auto* dome = gEnv->p3DEngine->GetSkyLightRenderParams())
        {
            const Vec3 hemi = dome->m_skyColorTop*.5f + (dome->m_skyColorNorth + dome->m_skyColorEast +
                              dome->m_skyColorSouth + dome->m_skyColorWest)*.125f;
            if (hemi.IsValid() && hemi.GetLengthSquared() > 0.f) sky = hemi;
        }
        const Vec3 sun = gEnv->p3DEngine->GetSunColor();
        const Vec3 dir = view.GetSunLightDirection();
        scene.sky = PackVector(sky);
        // The normal HDR eye-adaptation pass is bypassed for stills. Meter a
        // horizontal diffuse reference once so exposure cannot drift between
        // successive samples. Leave dim interiors and night scenes unboosted.
        const float daylight = (sky + sun*max(0.f, dir.z)) | Vec3(.2126f, .7152f, .0722f);
        if (!live || !live->geometry.linearFilm)
            settings.exposure = clamp_tpl(settings.exposure - log2f(max(1.f, daylight*.4f)), -16.f, 16.f);
        hasSun=GatherLights(view,eye,scene.lights,live && live->geometry.dynamicLights);
        if (live) live->geometry.hasSun=hasSun;
        // The terrain layer draw shares the base sector's vertex buffer.
        // Reuse its dominant material and world-space projection without
        // introducing a second coincident surface.
        for (const auto& item : view.GetRenderItems(EFSLIST_TERRAINLAYER))
        {
            if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject ||
                !item.pElem || item.pElem->mfGetType() != eDATA_Mesh) continue;
            const auto& element = *static_cast<const CREMesh*>(item.pElem);
            if (!element.m_pRenderMesh || !element.m_CustomData) continue;
            auto& layer = ground[element.m_pRenderMesh->_GetVertexContainer()];
            if (element.m_nNumIndices <= layer.indices) continue;
            const float* params = static_cast<const float*>(element.m_CustomData);
            layer.indices = element.m_nNumIndices;
            layer.material = MaterialIndex(item.pCompiledObject->m_shaderItem);
            layer.u = Vec3(params[0], params[1], params[2]);
            layer.v = Vec3(params[4], params[5], params[6]);
        }
        // Use the primary submitted lists only. Depth, shadow, highlight and
        // terrain layer passes contain duplicates of the same triangles.
        const auto append = [&](const SRendItem& item)
        {
            if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject ||
                !AddMesh(*static_cast<CREMesh*>(item.pElem), *item.pCompiledObject))
                ++skipped;
            if (!exceeded && scene.triangles.size() <= 12000000 && scene.vertices.size() <= 12000000) return true;
            CryLogAlways("[PathTracing] View exceeds the still preview budget (%u triangles, %u vertices, %u terrain, %u skinned). Retaining raster.",
                         unsigned(scene.triangles.size()), unsigned(scene.vertices.size()), terrain, skinned);
            return false;
        };
        // The raster lists are material-sorted. Regroup only the private
        // dynamic capture so movement of one actor doesn't dirty unrelated
        // meshes. Keep first-seen ordering, independent of pointer values.
        std::unordered_map<uintptr_t,uint32> owners;
        std::vector<std::pair<uint32,const SRendItem*>> moving;
        if (live)
        {
            // Capture the same posed positions supplied to the first refit,
            // so a new BVH is built with the real character shape.
            live->deformation.Begin(view.GetFrameId());
            bool complete=true;
            for (auto list : {EFSLIST_GENERAL,EFSLIST_FORWARD_OPAQUE,EFSLIST_TRANSP_BW,EFSLIST_TRANSP_AW})
                for (const auto& item:view.GetRenderItems(list))
                {
                    if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject ||
                        !item.pElem || item.pElem->mfGetType()!=eDATA_Mesh) continue;
                    if (live->geometry.linearFilm &&
                        !CPathTracingStage::TraceWorldItem(item,list==EFSLIST_TRANSP_AW || list==EFSLIST_TRANSP_BW)) continue;
                    const auto* obj=item.pCompiledObject->m_pRO;
                    auto* mesh=static_cast<const CREMesh*>(item.pElem)->m_pRenderMesh;
                    if (!obj || !mesh || (obj->m_ObjFlags & FOB_NEAREST)) continue;
                    if (SLivePathState::Deformation(*obj,*mesh)==SLivePathState::Source::ComputeVertices &&
                        !live->deformation.Queue(*obj,*mesh)) complete=false;
                }
            // A partial capture would either detach attachments or rebuild
            // the same incomplete scene every time the view is submitted.
            if (!complete || !live->deformation.Finish()) return false;
            if (ptStats && live->geometry.linearFilm)
            {
                uint32 traced=0, raster=0, particles=0, refraction=0;
                for (auto list : {EFSLIST_TRANSP_BW,EFSLIST_TRANSP_AW})
                    for (const auto& item:view.GetRenderItems(list))
                    {
                        if (CPathTracingStage::TraceWorldItem(item,true)) ++traced;
                        else ++raster;
                        if (item.pElem && item.pElem->mfGetType()==eDATA_Particle) ++particles;
                        if (item.nBatchFlags & FB_REFRACTION) ++refraction;
                    }
                CryLogAlways("[PathTracingLive] Transparent lists: traced %u, raster %u, particle elements %u, refraction %u, half-res %u",
                    traced,raster,particles,refraction,unsigned(view.GetRenderItems(EFSLIST_HALFRES_PARTICLES).size()));
            }
        }
        SLivePathState::DrawSet seen;
        for (auto list : {EFSLIST_GENERAL, EFSLIST_FORWARD_OPAQUE, EFSLIST_TRANSP_BW, EFSLIST_TRANSP_AW})
        {
            for (const auto& item : view.GetRenderItems(list))
            {
                if (!item.pElem || item.pElem->mfGetType() != eDATA_Mesh) continue;
                if (live && live->geometry.linearFilm &&
                    !CPathTracingStage::TraceWorldItem(item,list==EFSLIST_TRANSP_AW || list==EFSLIST_TRANSP_BW)) continue;
                const auto* ro = live && (item.nBatchFlags & FB_COMPILED_OBJECT) && item.pCompiledObject ? item.pCompiledObject->m_pRO : nullptr;
                const auto* element=static_cast<const CREMesh*>(item.pElem);
                if (ro && (ro->m_ObjFlags & FOB_NEAREST)) continue;
                if (ro && element->m_pRenderMesh && SLivePathState::Dynamic(*ro,*element->m_pRenderMesh))
                {
                    if (!seen.insert(SLivePathState::Key(item)).second) continue;
                    const uint32 index = owners.emplace(uintptr_t(ro->m_pRenderNode),uint32(owners.size())).first->second;
                    moving.emplace_back(index | (SLivePathState::Deformation(*ro,*element->m_pRenderMesh)!=
                        SLivePathState::Source::Rigid ? 0x80000000u : 0u), &item);
                }
                else if (!append(item)) return false;
            }
        }
        if (live)
        {
            live->geometry.staticTriangles = uint32(scene.triangles.size());
            std::stable_sort(moving.begin(),moving.end(),[](const auto& a, const auto& b){return a.first<b.first;});
            for (const auto& draw : moving)
                if (!append(*draw.second)) return false;
        }
        projected = uint32(ground.size());
        resources.clear();
        ground.clear();
        chunks.clear();
        // Reserve the texture budgets for all named slots before decoding.
        // Live scenes must not lose the last materials merely because they
        // were enumerated after a large wardrobe or environment.
        const size_t diffuseCount=std::count_if(images.begin(),images.end(),[](const ImageRequest& request){return request.map<0;});
        const size_t opticalCount=images.size()-diffuseCount;
        while(diffuseLimit>128 && diffuseCount>192u*1024*1024/(4u*diffuseLimit*diffuseLimit))diffuseLimit/=2;
        opticalLimit=max(256,diffuseLimit);
        while(opticalLimit>256 && opticalCount>96u*1024*1024/(4u*opticalLimit*opticalLimit))opticalLimit/=2;
        if (live) return !pending.empty() || !scene.triangles.empty();
        if (!images.empty())
        {
            // Reserve room for every diffuse slot before decoding. Large
            // scenes step down a mip together, preserving the legacy floor.
            while (!ReadImages()) {}
            CryLogAlways("[PathTracing] Software diffuse limit %d px, %u KiB captured",
                         diffuseLimit, unsigned(texelBytes/1024));
        }
        Report(uint32(scene.triangles.size()));
        return !scene.triangles.empty();
    }

    void Report(uint32 triangles) const
    {
        CryLogAlways("[PathTracing] Snapshot %u triangles, %u materials, %u textured, %u terrain chunks, %u projected, %u skinned, %u skipped, %u lights, %u duplicates",
                     triangles, unsigned(scene.materials.size()), textured, terrain, projected, skinned,
                     skipped, unsigned(scene.lights.size()), duplicates);
        unsigned skin=0,hair=0,eyes=0,interfaces=0,textile=0,flow=0;
        unsigned normal=0,detail=0,transmission=0,eyeMask=0,corneaNormal=0,height=0;
        for (const auto& m:scene.materials)
        {
            if (!m.optics.enabled) continue;
            const auto model=ResolveCharacterModel(m.surface,m.optics.model);
            skin+=m.surface==Surface::Skin;
            hair+=IsCharacterHair(model);
            eyes+=m.surface==Surface::Eye;
            interfaces+=IsCharacterInterface(model);
            textile+=IsCharacterTextile(model);
            flow+=m.Map(CharacterMapSlot::Flow).width!=0;
            normal+=m.Map(CharacterMapSlot::Normal).width!=0;
            detail+=m.Map(CharacterMapSlot::DetailNormal).width!=0;
            transmission+=m.Map(CharacterMapSlot::Transmission).width!=0;
            eyeMask+=m.Map(CharacterMapSlot::EyeMask).width!=0;
            corneaNormal+=m.Map(CharacterMapSlot::CorneaNormal).width!=0;
            height+=m.Map(CharacterMapSlot::Height).width!=0;
        }
        if (skin+hair+eyes+interfaces+textile)
        {
            CryLogAlways("[PathTracing] Optical materials skin %u, hair %u, eye %u, interface %u, textile %u, flow maps %u",
                         skin,hair,eyes,interfaces,textile,flow);
            CryLogAlways("[PathTracing] Optical maps normal %u, detail %u, transmission %u, eye mask %u, cornea normal %u, height %u",
                         normal,detail,transmission,eyeMask,corneaNormal,height);
        }
    }
};
} // namespace

// Ownership stays with the render thread. A build never reads a view, a
// render object or a mutable command list. The future joins before destruction.
struct SLivePathBuild
{
    std::shared_ptr<SLivePathState> live;
    uint32 triangles = 0;
    CryPathTracing::Settings settings;
    CryPathTracing::ISharedFilm* output = nullptr;
    std::shared_ptr<Snapshot> shot;
    std::atomic<bool> stale{false};
    double captureMs = 0, expandMs = 0, openMs = 0, imageMs = 0, maxImageMs = 0;
    bool expanding = true;
    std::future<bool> task;

    ~SLivePathBuild()
    {
        stale = true;
        if (task.valid()) task.wait();
    }

    static double Elapsed(std::chrono::steady_clock::time_point start)
    {
        return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    }

    bool Expand()
    {
        try
        {
            const auto start = std::chrono::steady_clock::now();
            if (!shot->ExpandPending() || stale) return false;
            expandMs = Elapsed(start);
            triangles = uint32(shot->scene.triangles.size());
            return true;
        }
        catch (...) { return false; }
    }

    bool Open()
    {
        try
        {
            const auto start = std::chrono::steady_clock::now();
            const bool ok = live->session->Open(shot->scene,live->geometry,settings,nullptr,output);
#if defined(CRY_PATH_TRACING_CAPTURE_TEST)
            if(ok)live->captureSession=RuntimeCapture::Scene(shot->scene,live->geometry);
#endif
            openMs = Elapsed(start);
            // Release bulk temporary storage before publishing the result.
            std::vector<CryPathTracing::LiveVertex>().swap(live->geometry.bind);
            std::vector<CryPathTracing::Vertex>().swap(shot->scene.vertices);
            std::vector<CryPathTracing::Triangle>().swap(shot->scene.triangles);
            return ok;
        }
        catch (...) { return false; }
    }

    bool Launch(bool (SLivePathBuild::*fn)())
    {
#if CRY_LIVE_DESKTOP
        try
        {
            task = std::async(std::launch::async,fn,this);
            return true;
        }
        catch (const std::system_error&) {}
#endif
        return false;
    }

    // Never wait on an outstanding GPU build from the render loop. The
    // second phase may start only when both sources of data are complete.
    bool Poll(bool& opened)
    {
        if (expanding)
        {
            const auto start = std::chrono::steady_clock::now();
            const bool ready = shot->ReadImages();
            const double elapsed = Elapsed(start);
            imageMs += elapsed;
            maxImageMs = std::max(maxImageMs,elapsed);
            if (!ready || !Ready()) return false;
            if (!task.get()) return true;
            expanding = false;
            if (Launch(&SLivePathBuild::Open)) return false;
            opened = Open();
            return true;
        }
        if (!Ready()) return false;
        opened = task.get();
        return true;
    }

    void Report() const
    {
        shot->Report(triangles);
        if (ptStats)
            CryLogAlways("[PathTracingLive] Build ms capture %.3f expand %.3f open %.3f textures %.3f peak %.3f",captureMs,expandMs,openMs,imageMs,maxImageMs);
    }

    bool Ready() const
    {
        return task.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
    }
};

#ifdef CRY_LIVE_SHARED_FILM
// Only Vulkan producer resources leave the render thread. The lease and the
// compositor's handles outlive both the GPU's last copy and session destruction.
struct SRetiredPathProducer
{
    std::unique_ptr<CSharedPathFilm> film;
    std::unique_ptr<CryPathTracing::IRealtimePathTracer> session;

    ~SRetiredPathProducer()
    {
        if (film) film->Drain();
    }
};

bool CPathTracingStage::CollectRetiredProducer(bool wait)
{
    if (m_retirementTask.valid())
    {
        if (!wait && m_retirementTask.wait_for(std::chrono::seconds(0))!=std::future_status::ready)
            return false;
        const double released=m_retirementTask.get();
        if (ptStats) CryLogAlways("[PathTracingLive] Background producer release %.3f ms",released);
    }
    if (!m_retiredProducer) return true;
    if (wait)
    {
        m_retiredProducer.reset();
        return true;
    }
    if (!m_retiredProducer->film->TryDrain()) return false;

    try
    {
        m_retirementTask=std::async(std::launch::async,[producer=std::move(m_retiredProducer)]() mutable
        {
            const auto start=std::chrono::steady_clock::now();
            producer.reset();
            return SLivePathBuild::Elapsed(start);
        });
    }
    catch (const std::system_error&)
    {
        // A failed thread launch releases the captured, drained producer here.
    }
    return !m_retirementTask.valid();
}
#endif

CPathTracingStage::~CPathTracingStage()
{
#ifdef CRY_LIVE_SHARED_FILM
    CollectRetiredProducer(true);
#endif
}

bool CPathTracingStage::Retire()
{
    if (m_build)
    {
        m_build->stale = true;
        if (!m_build->Ready()) return false;
        m_build.reset();
    }
#ifdef CRY_LIVE_SHARED_FILM
    CollectRetiredProducer(true);
#endif
    m_live.reset();
    m_texture = nullptr;
    m_image = {};
    if (m_tracer)
    {
        m_tracer->RequestCancel();
        if (m_tracer->IsRunning()) return false;
        m_tracer.reset();
    }
    m_device = CryPathTracing::Device::Pending;
    return true;
}

bool CPathTracingStage::NeedsRasterDepth() const
{
    return ptRasterDepth || ptNeighborhood <= 0;
}

void CPathTracingStage::SubmitBeforeCompile(CRenderView& view)
{
#ifdef CRY_LIVE_SHARED_FILM
    if (!ptEarly || !CanSubmitShared() || m_build || gEnv->IsEditor() ||
        m_live->phase==SLivePathState::Phase::Submitted || !m_live->draws.empty() || view.IsRecursive()) return;
    // Render items are already allocated in the readable view. Use only
    // copied geometry and ready poses here. Mesh extraction, texture reads
    // and all resource creation stay at the ordinary post-compile point.
    for (auto list : {EFSLIST_GENERAL, EFSLIST_FORWARD_OPAQUE, EFSLIST_TRANSP_BW, EFSLIST_TRANSP_AW})
    for (const auto& item : view.GetRenderItems(list))
    {
        if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject) continue;
        const auto* obj = item.pCompiledObject->m_pRO;
        const auto* skin = obj ? SLivePathState::Pose(*obj) : nullptr;
        if (skin && skin->pAsyncJobs && skin->pAsyncJobs->IsRunning()) return;
    }
    m_beforeCompile = true;
    Execute(view,true);
    m_beforeCompile = false;
#endif
}

bool CPathTracingStage::CanSubmitShared() const
{
#ifdef CRY_LIVE_SHARED_FILM
    return ptLiveComposite && ptMode==5 && m_live && m_texture && m_live->session->Stats().sharedOutput;
#else
    return false;
#endif
}

bool CPathTracingStage::WantsHybrid(const CRenderView& view) const
{
#if CRY_LIVE_DESKTOP
    return ptHybrid && (ptMode==5 || ptMode==7 || ptMode==8) && view.GetType()==IRenderView::eViewType_Default &&
        view.GetRenderOutput() && !view.IsRecursive() &&
        !(view.GetShaderRenderingFlags() & (SHDF_SECONDARY_VIEWPORT | SHDF_CUBEMAPGEN | SHDF_FORWARD_MINIMAL)) &&
        !gcpRendD3D->GetS3DRend().IsStereoEnabled();
#else
    return false;
#endif
}

bool CPathTracingStage::BeginHybrid(CRenderView& view)
{
    if (!WantsHybrid(view)) return false;
    if (m_live && m_live->phase==SLivePathState::Phase::Submitted)
        return m_live->geometry.linearFilm;
    m_hybridSubmitting=true;
    Execute(view,true);
    m_hybridSubmitting=false;
    return m_live && m_live->geometry.linearFilm && m_live->phase==SLivePathState::Phase::Submitted;
}

CTexture* CPathTracingStage::ResolveHybrid(CRenderView& view)
{
    if (!m_live || m_live->phase!=SLivePathState::Phase::Submitted || !m_live->geometry.linearFilm)
        return nullptr;
    if (m_live->session->Stats().sharedOutput) return ResolveShared();
    return Execute(view);
}

bool CPathTracingStage::SubmitShared(CRenderView& view)
{
    if (m_live && m_live->phase==SLivePathState::Phase::Submitted) return true;
    // The first frame and mapped fallback always run the complete raster
    // pipeline. Failed submits and pending recaptures cannot skip scene color.
    Execute(view,true);
    return m_live && m_live->phase==SLivePathState::Phase::Submitted;
}

CTexture* CPathTracingStage::ResolveShared()
{
#ifdef CRY_LIVE_SHARED_FILM
    CRY_ASSERT(m_live && m_live->phase==SLivePathState::Phase::Submitted && m_texture);
    const auto slot = m_live->session->Stats().frame % CryPathTracing::ISharedFilm::Slots;
    const auto& active = m_live->session->Stats();
    m_live->sharedFilm->Copy(slot,*m_texture,active.width,active.height,true);
    m_live->phase = SLivePathState::Phase::Composited;
    return m_texture.get();
#else
    return nullptr;
#endif
}

CTexture* CPathTracingStage::Execute(CRenderView& view, bool submitOnly)
{
    using namespace CryPathTracing;
    if (submitOnly && !m_hybridSubmitting && (ptMode!=5 || !m_live)) return nullptr;
    if (ptMode <= 0 || ptMode > 8)
    {
        if (m_mode)
        {
            CryLogAlways("[PathTracing] Off. Raster restored.");
            Report(PreviewPhase::Off);
        }
        m_mode = 0;
        if (m_tracer || m_live || m_build) Retire();
        return nullptr;
    }
    if (view.GetType() != IRenderView::eViewType_Default || !view.GetRenderOutput() ||
        (view.GetShaderRenderingFlags() & (SHDF_SECONDARY_VIEWPORT | SHDF_CUBEMAPGEN)) ||
        !gEnv->p3DEngine || gcpRendD3D->GetS3DRend().IsStereoEnabled())
        return nullptr;
    const auto size = view.GetOutputResolution();
    if (!size.x || !size.y) return nullptr;
    const CCamera& cam = view.GetCamera(CCamera::eEye_Left);
    const Matrix34& tm = cam.GetMatrix();
    const uint32 width = clamp_tpl(ptWidth > 0 ? ptWidth : int(size.x), 64, 4096);
    const uint32 height = clamp_tpl(uint32((uint64(width)*size.y + size.x/2)/size.x), 1u, 4096u);
    if (ptMode==7 || ptMode==8)
    {
#if CRY_LIVE_DESKTOP
        return ExecuteLive(view,cam,width,height,submitOnly);
#else
        if (m_mode!=ptMode) CryLogAlways("[PathTracingLive] Requested live backend unavailable. Retaining raster.");
        m_mode = ptMode;
        if (m_tracer || m_live || m_build) Retire();
        Report(PreviewPhase::Failed);
        return nullptr;
#endif
    }
    if (ptMode==5) return ExecuteLive(view,cam,width,height,submitOnly);
    const uint32 samples = clamp_tpl(ptSamples, 1, 4096), bounces = clamp_tpl(ptBounces, 1, 24);
    const uint32 level = levelRevision.load();
    const uint32 materials = materialRevision.load();
    const int exposure = clamp_tpl(ptExposure, -160, 160);
    const int filter = clamp_tpl(ptStillFilter,-1,2);
    const LiveEnvironment env = filter>=0 ? ptEnvironment : LiveEnvironment{};
    const int textureLimit = Preset::TextureLimit(ptSoftwareTextureLimit);
    const std::array<float,9> controls{float(filter),env.exposure,env.sky,env.sun,env.sunRadius,
                                      env.local,env.indirect,env.denoise,float(textureLimit)};
    const bool moved = (m_camera.GetTranslation()-cam.GetPosition()).GetLengthSquared() > .000025f ||
                       (m_camera.GetColumn1()-tm.GetColumn1()).GetLengthSquared() > .000001f ||
                       (m_camera.GetColumn2()-tm.GetColumn2()).GetLengthSquared() > .000001f ||
                       fabsf(m_fov-cam.GetFov()) > .0001f;
    if (moved || m_level != level || m_mode != ptMode || m_width != width || m_height != height ||
        m_samples != samples || m_bounces != bounces || m_refresh != ptRefresh || m_exposure != exposure ||
        m_stillControls != controls || m_characterMaterials!=ptCharacterMaterials ||
        (ptCharacterMaterials && m_materialRevision!=materials))
    {
        m_stillControls = controls;
        m_camera = tm;
        m_fov = cam.GetFov();
        m_width = width;
        m_height = height;
        m_samples = samples;
        m_bounces = bounces;
        m_mode = ptMode;
        m_level = level;
        m_refresh = ptRefresh;
        m_characterMaterials = ptCharacterMaterials;
        m_materialRevision=materials;
        m_exposure = exposure;
        m_failed = false;
        m_reported = false;
        m_stationary = 0;
        m_retiring = !Retire();
        Report(PreviewPhase::Waiting);
        return nullptr;
    }
    if (m_retiring)
    {
        m_retiring = !Retire();
        return nullptr;
    }
    if (m_failed) return nullptr;
    if (!m_tracer)
    {
        if (++m_stationary < 6) return nullptr;
        Report(PreviewPhase::Capturing);
        Settings cfg;
        cfg.width = width;
        cfg.height = height;
        cfg.samples = samples;
        cfg.bounces = bounces;
        cfg.stratifySoftwareCamera = true;
        cfg.exposure = float(exposure)*.1f;
        Snapshot shot;
        // Explicit hardware and live paths keep their existing snapshots.
        // Auto may use the larger texture copies only on software-only hosts.
        if (textureLimit>128 && (m_mode==2 || m_mode==6 ||
            (m_mode==1 && !TracingDevices().dxr && !TracingDevices().vulkan)))
            shot.diffuseLimit = textureLimit;
        if (!shot.Capture(view, cfg))
        {
            m_failed = true;
            Report(PreviewPhase::Failed);
            return nullptr;
        }
        if (filter>=0)
        {
            cfg.exposure = clamp_tpl(cfg.exposure+env.exposure,-16.f,16.f);
            cfg.filterCPU = filter>0;
            cfg.filterRadius = uint32(filter);
            cfg.filterStrength = env.denoise;
            cfg.indirectGain = env.indirect;
            auto scale = [](Float3& rgb, float gain)
            {
                rgb.x *= gain; rgb.y *= gain; rgb.z *= gain;
            };
            scale(shot.scene.sky,env.sky);
            for (size_t i=0; i<shot.scene.lights.size(); ++i)
            {
                auto& light = shot.scene.lights[i];
                const bool sun = i==0 && shot.hasSun;
                scale(light.radiance,sun ? env.sun : env.local);
                if (sun) light.radius *= env.sunRadius;
            }
        }
#if CRY_RENDERER_VULKAN
        const Backend automatic = Backend::VulkanAuto;
#else
        const Backend automatic = Backend::Auto;
#endif
        m_tracer = CreatePathTracer(m_mode == 1 ? automatic : m_mode == 2 ? Backend::CPU :
                                    m_mode == 3 ? Backend::DXR : m_mode == 6 ? Backend::Compute : Backend::Vulkan);
        if (!m_tracer->Start(std::move(shot.scene), cfg))
        {
            CryLogAlways("[PathTracing] Snapshot rejected. Retaining raster.");
            m_failed = true;
            Report(PreviewPhase::Failed);
            return nullptr;
        }
        CryLogAlways("[PathTracing] Mode %d started %ux%u, %u spp, %u bounces, %.2f EV.", m_mode, width, height, samples, bounces, cfg.exposure);
    }
    const auto device = m_tracer->GetDevice();
    if (device != m_device)
    {
        m_device = device;
        m_image = {};
        m_texture = nullptr;
        if (device == Device::NoDXR || device == Device::DXRError)
            CryLogAlways("[PathTracing] %s. %s", device == Device::NoDXR ? "DXR 1.1 unavailable" : "DXR execution failed",
                         m_mode == 1 ? "Trying next backend" : "DXR required, retaining raster");
        else if (device == Device::NoVulkan || device == Device::VulkanError)
            CryLogAlways("[PathTracing] %s. %s", device == Device::NoVulkan ? "Vulkan Ray Query unavailable" : "Vulkan execution failed",
                         m_mode == 1 ? "Trying next backend" : "Vulkan required, retaining raster");
        else if (device == Device::NoCompute || device == Device::ComputeError)
            CryLogAlways("[PathTracing] GPU compute %s. %s", device == Device::NoCompute ? "unavailable" : "failed",
                         m_mode == 1 ? "CPU fallback" : "Compute required, retaining raster");
        else if (device != Device::Pending)
            CryLogAlways("[PathTracing] Device %s", device == Device::DXR ? "DXR 1.1" :
                         device == Device::Vulkan ? "Vulkan Ray Query" : device == Device::Compute ?
                         "GPU Compute (SM5 software BVH)" : m_mode == 1 ? "CPU fallback" : "CPU");
    }
    const uint32 previous = m_image.samples;
    if (!m_tracer->Poll(m_image))
    {
        CryLogAlways("[PathTracing] Sampling stopped. Retaining raster.");
        m_failed = true;
        Report(PreviewPhase::Failed);
        Retire();
        return nullptr;
    }
    if (previous != m_image.samples)
    {
        if (!UploadFilm(width,height,m_image.rgba.data()))
        {
            Report(PreviewPhase::Failed);
            Retire();
            return nullptr;
        }
        CryLogAlways("[PathTracing] Display %u/%u spp", m_image.samples, samples);
    }
    if (gEnv->IsEditor() || ptRuntimeStatus)
    {
        const uint32 count = m_tracer->GetCompletedSamples();
        if (m_image.samples == samples) Report(PreviewPhase::Complete,samples);
        else if (count) Report(PreviewPhase::Sampling,count);
        else Report(PreviewPhase::Building);
    }
    // Statistics are published after the last film and private queue teardown.
    // Read them once, without waiting on the render thread for GPU work.
    if (!m_reported && device == Device::Vulkan && m_image.samples == samples && !m_tracer->IsRunning())
    {
        const auto stats = m_tracer->GetVulkanStats();
        CryLogAlways("[PathTracing] Vulkan finished: %s (%04x:%04x), %u dispatches, AS %.3f ms, trace %.3f ms, result %d",
                     stats.adapter, stats.vendor, stats.device, stats.dispatches, stats.buildMs, stats.traceMs, stats.result);
        m_reported = true;
    }
    if (!m_reported && device == Device::Compute && m_image.samples == samples && !m_tracer->IsRunning())
    {
        const auto stats = m_tracer->GetComputeStats();
        CryLogAlways("[PathTracing] Compute finished: %s (%04x:%04x), %u dispatches, CPU BVH %.3f ms, GPU interval %.3f ms",
                     stats.adapter, stats.vendor, stats.device, stats.dispatches, stats.bvhMs,
                     stats.timestampsValid ? stats.gpuSpanMs : -1.);
        m_reported = true;
    }
    return m_texture.get();
}

bool CPathTracingStage::UploadFilm(uint32 width, uint32 height, const uint8* pixels, bool hdr)
{
    const ETEX_Format format=hdr ? eTF_R16G16B16A16F : eTF_R8G8B8A8;
    if (m_texture && (m_texture->GetWidth()!=int(width) || m_texture->GetHeight()!=int(height) ||
        m_texture->GetDstFormat()!=format)) m_texture=nullptr;
    if (!m_texture)
    {
        static uint32 serial = 0;
        CryFixedStringT<64> name;
        name.Format("$PathTracingFilm_%u", ++serial);
        m_texture.Assign_NoAddRef(CTexture::GetOrCreate2DTexture(name.c_str(), width, height, 1,
            FT_DONT_STREAM | FT_NOMIPS, pixels, format));
        if (!m_texture || !m_texture->GetDevTexture())
        {
            m_failed = true;
            CryLogAlways("[PathTracing] Film allocation failed. Retaining raster.");
            return false;
        }
    }
    else if (pixels)
        m_texture->UpdateTextureRegion(pixels, 0, 0, 0, width, height, 1, format);
    return true;
}

CTexture* CPathTracingStage::ExecuteLive(CRenderView& view, const CCamera& cam, uint32 width, uint32 height, bool submitOnly)
{
    using namespace CryPathTracing;
#ifdef CRY_LIVE_SHARED_FILM
    const bool retirementDone=CollectRetiredProducer(false);
#endif
    const uint32 spp = clamp_tpl(ptEnvSamples>0 ? ptEnvSamples : ptLiveSamples,1,4);
    const bool reuseGI = ptRestirGI!=0 && ptEnvReuse!=0;
    const bool hdr = WantsHybrid(view);
    const uint32 bounces = clamp_tpl(ptBounces,1,8);
    const uint32 level = levelRevision.load();
    const uint32 materials=materialRevision.load();
    const auto& m = cam.GetMatrix();
    const uint32 radius = uint32(clamp_tpl(ptNeighborhood,0,128));
    const int textureLimit=Preset::TextureLimit(ptLiveTextureLimit);
    const bool outside = m_live && !m_live->Covered(cam.GetPosition(),m.GetColumn1());
    const bool coverage = outside && !radius;
    if (m_mode!=ptMode || (m_live && m_live->radius!=radius) || m_refresh!=ptRefresh || m_width!=width || m_height!=height || m_level!=level ||
        m_samples!=spp || m_bounces!=bounces || m_exposure!=ptExposure || coverage || m_characterMaterials!=ptCharacterMaterials || m_liveTextureLimit!=textureLimit ||
        (ptCharacterMaterials && m_materialRevision!=materials) ||
        (m_live && (m_live->geometry.restirGI!=reuseGI || m_live->geometry.linearFilm!=hdr)))
    {
        if (submitOnly && !m_hybridSubmitting) return nullptr;
        m_retiring = !Retire();
        m_mode=ptMode;
        m_width=width;
        m_height=height;
        m_refresh=ptRefresh;
        m_characterMaterials=ptCharacterMaterials;
        m_liveTextureLimit=textureLimit;
        m_materialRevision=materials;
        m_level=level;
        m_samples=spp;
        m_bounces=bounces;
        m_exposure=ptExposure;
        m_stationary=0;
        m_failed=false;
        Report(PreviewPhase::Building);
    }
    if (m_failed) return nullptr;
    if (m_retiring)
    {
        m_retiring = !Retire();
        return nullptr;
    }
    // Switch only at a frame boundary. The old producer retains its own
    // queue and slot fences while an independent replacement is built.
    // The producer tick is frozen when rendering falls back to raster. A
    // camera cut beyond the region must not depend on 90 more traced frames.
    bool prefetch = false;
    if (m_live && m_live->phase!=SLivePathState::Phase::Submitted)
    {
        if (outside && radius)
            prefetch = std::chrono::steady_clock::now()>=m_live->nextRecovery;
        else if (m_live->geometryInvalid && std::chrono::steady_clock::now()>=m_live->nextRecovery)
            prefetch=true;
        else if (m_live->tick>=m_live->retryAt)
        {
            const Vec3 predicted = cam.GetPosition()+m_live->velocity*.45f;
            const bool movingOut = radius && (predicted-m_live->origin).GetLengthSquared() > .36f*radius*radius;
            prefetch = movingOut || m_live->missingFrames>=30 || (radius && m_live->unknownFrames>=30);
        }
    }
#ifdef CRY_LIVE_SHARED_FILM
    // Both reserved queues can be leased until the retiring producer has
    // finished. A replacement waits for the lease instead of using readback.
    if (!retirementDone && !m_build) prefetch=false;
#endif
    if (m_beforeCompile && (outside || prefetch || m_build || !m_live || ptDynamic || m_live->geometryInvalid)) return nullptr;
    if (m_live && radius && outside!=m_live->waitingForCoverage)
    {
        m_live->waitingForCoverage=outside;
        CryLogAlways("[PathTracingLive] Coverage %s", outside ? "lost, showing raster during rebuild" : "restored");
        if (outside) Report(PreviewPhase::Building);
    }
    bool poseReady=false;
#ifdef CRY_LIVE_SHARED_FILM
    auto deferRelease = [&](SLivePathState& state)
    {
        if (!retirementDone || state.phase!=SLivePathState::Phase::Idle ||
            !state.sharedFilm || !state.sharedFilm->GetNativeQueue()) return;
        auto producer=std::make_shared<SRetiredPathProducer>();
        producer->film=std::move(state.sharedFilm);
        producer->session=std::move(state.session);
        m_retiredProducer=std::move(producer);
    };
#endif
    auto prepare = [&]() -> bool
    {
        std::shared_ptr<SLivePathState> live;
        uint32 triangles = 0;
        float exposure = 0;
        bool opened = false;
        // Validate the completed geometry against the actual submitting view below.
        if (m_build)
        {
            if (!m_build->Poll(opened)) return false;
            auto result = std::move(m_build);
            result->Report();
            live = std::move(result->live);
            triangles = result->triangles;
            exposure = result->settings.exposure;
            if (result->stale || live->geometry.restirGI!=reuseGI || live->geometry.linearFilm!=hdr ||
                live->radius!=radius || !live->Covered(cam.GetPosition(),m.GetColumn1()))
            {
                m_stationary=0;
                return false;
            }
        }
        else
        {
            // Do not require a stationary view. Allow render items to populate at level start.
            if (!m_live && ++m_stationary<9) return false;
            live = std::make_shared<SLivePathState>();
            if (ptMode==7)
            {
                const auto& support=TracingDevices();
#if CRY_RENDERER_VULKAN >= 11
                if (support.vulkanCompute)
                {
                    live->session=m_liveFactory.CreateSoftware();
                    live->geometry.dynamicLights=bool(live->session);
                }
#endif
#if CRY_RENDERER_DIRECT3D == 120
                if (support.d3d12Compute)
                {
                    live->session=CreateD3D12ComputeRealtimePathTracer();
                    live->geometry.dynamicLights=bool(live->session);
                }
#endif
                if (!live->session && support.compute)
                {
                    live->session=CreateComputeRealtimePathTracer();
                    live->geometry.dynamicLights=bool(live->session);
                }
                if (!live->session && support.d3d12Compute)
                {
                    live->session=CreateD3D12ComputeRealtimePathTracer();
                    live->geometry.dynamicLights=bool(live->session);
                }
                if (!live->session && support.vulkanCompute)
                {
                    live->session=CreateVulkanComputeRealtimePathTracer();
                    live->geometry.dynamicLights=bool(live->session);
                }
            }
            else if (ptMode==8)
            {
                live->session=CreateDxrRealtimePathTracer();
                live->geometry.dynamicLights=true;
            }
            else
            {
#if defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN
                live->session = m_liveFactory.Create();
#else
                live->session = CreateRealtimePathTracer();
#endif
                live->geometry.dynamicLights=true;
            }
#if defined(CRY_PATH_TRACING_CAPTURE_TEST)
            if(std::getenv("CRY_PT_CAPTURE_ONLY"))
            {
                live->session=std::make_unique<RuntimeCapture::CaptureConsumer>();
                live->geometry.dynamicLights=true;
            }
#endif
            live->radius = radius;
            live->origin = cam.GetPosition();
            live->direction = m.GetColumn1();
            Settings cfg;
            cfg.width=width; cfg.height=height;
            cfg.samples=spp; cfg.bounces=bounces;
            cfg.exposure = clamp_tpl(ptExposure,-160,160)*.1f;
            auto shot = std::make_shared<Snapshot>();
            shot->live = live.get();
            shot->diffuseLimit=textureLimit;
            live->geometry.restirGI = reuseGI;
            live->geometry.linearFilm = hdr;
            live->geometry.rigidInstances = ptMode==5 || ptMode==8;
            if (ptMode==5 && ptDenoise)
                live->geometry.prewarm = ptDenoiser==2 ? LiveDenoiser::Relax : LiveDenoiser::Reblur;
            ISharedFilm* output = nullptr;
#ifdef CRY_LIVE_SHARED_FILM
            if (ptMode==5 && ptShareFilm)
            {
                live->sharedFilm = std::make_unique<CSharedPathFilm>(ptReuseDevice!=0);
                output = live->sharedFilm.get();
            }
#endif
            const auto start = std::chrono::steady_clock::now();
            view.WaitForOptimizeTransparentRenderItemsResolvesJob();
            if (live->session && shot->Capture(view,cfg))
            {
                auto build = std::make_shared<SLivePathBuild>();
                build->live = live;
                build->shot = shot;
                build->settings = cfg;
                build->output = output;
                build->captureMs = SLivePathBuild::Elapsed(start);
                if (build->Launch(&SLivePathBuild::Expand))
                {
                    m_build = std::move(build);
                    return false;
                }
                while (!shot->ReadImages()) {}
                opened = build->Expand() && build->Open();
                exposure = cfg.exposure;
                triangles = build->triangles;
                build->Report();
            }
        }
        if (!opened)
        {
            if (m_live)
            {
                CryLogAlways("[PathTracingLive] Replacement failed. Keeping the last covered region.");
                m_live->retryAt=m_live->tick+180;
                m_live->nextRecovery=std::chrono::steady_clock::now()+std::chrono::seconds(2);
                return false;
            }
            CryLogAlways("[PathTracingLive] Initialization failed (%d). Retaining raster.",
                         live->session ? live->session->Stats().device.result : -1);
            m_failed=true;
            Report(PreviewPhase::Failed,0,live->session ? live->session->Stats().device.result : -1);
            return false;
        }
        CryLogAlways("[PathTracingLive] Open %s, %ux%u, %u spp, %u bounces, %.2f EV, %u static triangles, %u dynamic triangles, %u poses",
            live->session->Stats().device.adapter,width,height,spp,bounces,exposure,
            live->geometry.staticTriangles,triangles-live->geometry.staticTriangles,uint32(live->draws.size()));
        const auto& stats = live->session->Stats();
#ifdef CRY_LIVE_SHARED_FILM
        if (!stats.sharedOutput) live->sharedFilm.reset();
        else if (live->sharedFilm->GetNativeQueue())
            CryLogAlways("[PathTracingLive] Using renderer device and reserved compute queue");
#endif
        CryLogAlways("[PathTracingLive] ReSTIR GI %u, compute-only queue %u", unsigned(stats.restirGI),unsigned(stats.computeOnly));
        CryLogAlways("[PathTracingLive] Film %s (%s)",stats.sharedOutput ? "shared GPU" :
                     stats.directOutput ? "mapped" : "readback",stats.linearFilm ? "RGBA16F HDR" : "RGBA8 display");
        CryLogAlways("[PathTracingLive] Traversal %u opaque, %u alpha-tested, %u transmissive, %u dynamic partitions",
            triangles-stats.candidateTriangles-stats.transmissiveTriangles,
            stats.candidateTriangles,stats.transmissiveTriangles,stats.parts);
        const bool replacing=bool(m_live);
        const auto retirementStart=std::chrono::steady_clock::now();
        if (m_live && m_live->phase==SLivePathState::Phase::Composited)
        {
            const uint8* unused = nullptr;
            m_live->Complete(unused);
        }
        if (m_live && m_live->phase==SLivePathState::Phase::Idle && !outside)
        {
            // A speculative capture takes several frames. A draw can enter
            // the view after it was captured, or change topology meanwhile.
            // Retain a covered scene that can bind the current view rather
            // than publish an incomplete replacement and rebuild it again.
            SLivePathState::DrawSet replacementUnbound;
            const bool valid=live->Update(view,&replacementUnbound);
            bool keepCurrent=!valid;
            if (valid && !replacementUnbound.empty())
            {
                SLivePathState::DrawSet currentUnbound;
                poseReady=m_live->Update(view,&currentUnbound);
                // A new scene may add one draw but lose others. Compare
                // exact draw identities, even if neither scene is complete.
                keepCurrent=poseReady && std::any_of(replacementUnbound.begin(),replacementUnbound.end(),
                    [&](const SLivePathState::DrawKey& draw) { return !currentUnbound.count(draw); });
            }
            if (keepCurrent)
            {
                m_live->retryAt=m_live->tick+90;
                if (ptStats)
                    CryLogAlways("[PathTracingLive] Retained resident topology: replacement valid %u, unbound %u",
                        unsigned(valid),unsigned(replacementUnbound.size()));
#ifdef CRY_LIVE_SHARED_FILM
                deferRelease(*live);
#endif
                return false;
            }
            poseReady=true;
        }
        live->retryAt = 90;
        // A replacement has cold history but the GPU budget is still valid.
        // Avoid resetting to full resolution on every crossing of a region.
        if (m_live && ptDynamic && m_live->session->Stats().width)
            live->resumePercent=(m_live->session->Stats().width*100u+width/2u)/width;
        if (m_live && m_live->waitingForCoverage) CryLogAlways("[PathTracingLive] Coverage restored by replacement");
        const auto retirementComplete=std::chrono::steady_clock::now();
#ifdef CRY_LIVE_SHARED_FILM
        if (m_live) deferRelease(*m_live);
#endif
        m_live = std::move(live);
        if (ptStats && replacing)
        {
            const auto ms=[](auto a,auto b){ return std::chrono::duration<double,std::milli>(b-a).count(); };
            CryLogAlways("[PathTracingLive] Retirement ms complete %.3f, release %.3f",
                         ms(retirementStart,retirementComplete),ms(retirementComplete,std::chrono::steady_clock::now()));
        }
        Report(PreviewPhase::Live);
        // The camera and skeletons can have moved during compilation.
        return true;
    };
    if (!m_live || (m_live->phase!=SLivePathState::Phase::Submitted && (m_build || prefetch)))
    {
        if (!prepare() && (!m_live || outside)) return nullptr;
    }
    if (outside && !m_live->Covered(cam.GetPosition(),m.GetColumn1())) return nullptr;
    if (submitOnly && !m_hybridSubmitting && !m_live->session->Stats().sharedOutput) return nullptr;
    using Phase = SLivePathState::Phase;
    auto fail = [&]() -> CTexture*
    {
        CryLogAlways("[PathTracingLive] Frame failed (%d). Retaining raster.",m_live->session->Stats().device.result);
        m_failed = true;
        Report(PreviewPhase::Failed,0,m_live->session->Stats().device.result);
        Retire();
        return nullptr;
    };
    const uint8* pixels = nullptr;
    // The graphics queue waits on the producer semaphore. Reclaim our
    // command pool and read its timestamps only when the NEXT frame needs
    // them, keeping camera, pose and counters paired with the submitted frame.
    if (m_live->phase==Phase::Composited && !m_live->Complete(pixels)) return fail();
    if (m_live->phase==Phase::Idle)
    {
        if (!poseReady && !m_live->Update(view)) return nullptr;
        Camera camera{PackVector(cam.GetPosition()-m_live->origin),PackVector(m.GetColumn0()),PackVector(m.GetColumn1()),
                      PackVector(m.GetColumn2()),RAD2DEG(cam.GetFov())};
        const int choice = ptDenoise && ptMode==5 ? ptDenoiser : 0;
        LiveOptions options{ptDynamic!=0,ptRefine!=0,ptSpatial!=0,
            uint32(clamp_tpl(ptTargetFPS,15,240)),uint32(clamp_tpl(ptMinScale,25,100)),uint32(clamp_tpl(ptMaxScale,25,100))};
        const auto submitTime=std::chrono::steady_clock::now();
        if (options.adaptive && m_live->session->Stats().frame && m_live->submittedFrameId+1==view.GetFrameId())
            options.frameMs=std::chrono::duration<double,std::milli>(submitTime-m_live->submittedTime).count();
        if (options.adaptive && !m_live->session->Stats().frame)
            options.maxPercent=clamp_tpl(m_live->resumePercent,min(options.minPercent,options.maxPercent),options.maxPercent);
        m_live->session->Configure(options);
        if (m_live->session->Stats().frame) Report(PreviewPhase::Live,m_live->session->Stats().frame);
        if (m_live->preparingDenoiser || choice != m_live->requestedDenoiser)
        {
            const bool changed = choice != m_live->requestedDenoiser;
            m_live->requestedDenoiser = choice;
            const auto status = m_live->session->RequestDenoiser(static_cast<LiveDenoiser>(choice));
            m_live->preparingDenoiser = status == DenoiserStatus::Preparing;
            if (m_live->preparingDenoiser)
            {
                if (changed) CryLogAlways("[PathTracingLive] Preparing %s in background",choice == 1 ? "NRD REBLUR" : "NRD RELAX");
            }
            else if (status == DenoiserStatus::Ready)
                CryLogAlways("[PathTracingLive] Denoiser %s", choice == 1 ? "NRD REBLUR" : choice == 2 ? "NRD RELAX" : "built-in");
            else
                CryLogAlways("[PathTracingLive] Denoiser %d unavailable. Using built-in filter.",choice);
        }
        m_live->session->SetEnvironment(ptEnvironment);
        bool frameHasSun=m_live->geometry.hasSun;
        if (m_live->geometry.dynamicLights)
        {
            const bool sun=GatherLights(view,m_live->origin,m_live->lights,true);
            frameHasSun=sun;
            if (!m_live->session->SetLights(m_live->lights,sun)) return fail();
        }
#if defined(CRY_PATH_TRACING_CAPTURE_TEST)
        RuntimeCapture::Frame(m_live->captureSession,m_live->captureFrame,camera,m_live->geometry.palette,m_live->lights,frameHasSun);
#else
        (void)frameHasSun;
#endif
        if (!m_live->session->SubmitFrame(camera,m_live->geometry.palette,ptDenoise!=0)) return fail();
        m_live->submittedEye = cam.GetPosition();
        m_live->submittedFrameId=view.GetFrameId();
        m_live->submittedTime=submitTime;
        m_live->submittedFilter = ptDenoise;
        m_live->phase = Phase::Submitted;
        const auto& active = m_live->session->Stats();
        if (active.sharedOutput && !UploadFilm(active.width,active.height,nullptr,active.linearFilm)) return fail();
    }
    if (submitOnly) return nullptr;
#ifdef CRY_LIVE_SHARED_FILM
    const auto& stats = m_live->session->Stats();
    if (stats.sharedOutput)
    {
        m_live->sharedFilm->Copy(stats.frame%ISharedFilm::Slots,*m_texture,stats.width,stats.height);
        m_live->phase = Phase::Composited;
        return m_texture.get();
    }
#endif
    const auto& film = m_live->session->Stats();
#if CRY_PLATFORM_WINDOWS && CRY_RENDERER_DIRECT3D == 110
    if (ptMode==7 && ptComputeShare)
    {
        if (!UploadFilm(film.width,film.height,nullptr,film.linearFilm)) return fail();
        m_live->session->SetComputeFilm(m_texture->GetDevTexture()->Get2DTexture());
    }
#endif
    if (!m_live->Complete(pixels)) return fail();
    if (pixels ? !UploadFilm(film.width,film.height,pixels,film.linearFilm) : !(ptMode==7 && film.directOutput)) return fail();
    return m_texture.get();
}
