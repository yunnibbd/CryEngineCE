#include "StdAfx.h"
#include "PathTracingStage.h"
#include "Common/RenderView.h"
#include "Common/RenderMesh.h"
#include "CompiledRenderObject.h"
#include <Cry3DEngine/I3DEngine.h>
#include <CryRenderer/IRealtimePathTracer.h>
#include <CryCore/CryCrc32.h>
#include <CryRenderer/RenderElements/CREMesh.h>
#include <atomic>
#include <future>
#include <mutex>
#include <unordered_map>
#if CRY_PLATFORM_WINDOWS && defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN >= 11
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
int ptStillFilter, ptSoftwareTextureLimit;
std::mutex previewMutex;
CryPathTracing::PreviewStatus previewStatus;
const CryPathTracing::DeviceSupport& TracingDevices()
{
    static const auto support = CryPathTracing::ProbePathTracingDevices();
    return support;
}
CryPathTracing::LiveEnvironment ptEnvironment;
std::atomic<uint32> levelRevision{0};
}

void CPathTracingStage::RegisterCVars()
{
    REGISTER_CVAR3("r_PathTracing", ptMode, 0, VF_NULL, "Path tracing: 0 raster, 1 hardware / GPU compute / CPU, 2 CPU, 3 require DXR 1.1, 4 require Vulkan still, 5 live Vulkan Ray Query, 6 require GPU software tracing (SM5).");
    REGISTER_CVAR3("r_PathTracingLiveSamples", ptLiveSamples, 1, VF_NULL, "Fresh samples per live frame (1-4).");
    REGISTER_CVAR3("r_PathTracingEnvSamples", ptEnvSamples, 0, VF_RENDERER_CVAR, "Live samples per pixel from the environment preset. 0 inherits r_PathTracingLiveSamples.");
    REGISTER_CVAR3("r_PathTracingEnvReuse", ptEnvReuse, 1, VF_RENDERER_CVAR, "Allow ReSTIR GI in this environment. r_PathTracingReSTIRGI 0 always disables reuse.");
    REGISTER_CVAR3("r_PathTracingDenoise", ptDenoise, 1, VF_NULL, "Live Vulkan temporal reprojection and edge-aware spatial filter.");
    REGISTER_CVAR3("r_PathTracingDenoiser", ptDenoiser, 0, VF_NULL, "Live Vulkan only: 0 built-in, 1 NVIDIA NRD REBLUR, 2 NVIDIA NRD RELAX. Requires r_PathTracingDenoise.");
    REGISTER_CVAR3("r_PathTracingReSTIRGI", ptRestirGI, 1, VF_NULL, "Resample indirect paths in live Vulkan. 0 disables temporal and spatial GI reuse.");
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

CryPathTracing::PreviewStatus CPathTracingStage::QueryPreview()
{
    using namespace CryPathTracing;
    // Probe only on the first editor request. Never probe on a raster frame.
    const auto& support = TracingDevices();
    std::lock_guard<std::mutex> lock(previewMutex);
    PreviewStatus status = previewStatus;
    status.modes = BIT(1) | BIT(2);
    if (support.compute) status.modes |= BIT(6);
    if (support.dxr) status.modes |= BIT(3);
    if (support.vulkan) status.modes |= BIT(4) | BIT(5);
    status.nrd = support.nrd;
    return status;
}

void CPathTracingStage::Report(CryPathTracing::PreviewPhase phase, uint32 completed)
{
    using namespace CryPathTracing;
    if (!gEnv->IsEditor()) return;
    const uint32 device = m_mode==5 ? 5 : m_device==Device::Compute ? 6 : m_device==Device::CPU ? 2 :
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
    m_status.device = device;
    m_status.width = m_width;
    m_status.height = m_height;
    m_status.target = m_samples;
    m_status.completed = completed;
    if (phase==PreviewPhase::Sampling && completed>m_firstSample && completed<m_samples)
    {
        const float elapsed = std::chrono::duration<float>(now-m_firstSampleTime).count();
        m_status.remainingSeconds = elapsed * (m_samples-completed)/(completed-m_firstSample);
    }
    std::lock_guard<std::mutex> lock(previewMutex);
    previewStatus = m_status;
}

// IDs are never dereferenced after the submitting frame. Both the driver
// buffers and the pose cache are owned by the view, not the level.
struct SLivePathState
{
    using Palette = std::vector<CryPathTracing::Float4>;
    struct Binding
    {
        uintptr_t node, mesh, material;
        uint32 first, count, bones, offset, last;
        std::vector<uint16> joints;
    };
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
    Vec3 origin = Vec3(ZERO), direction = Vec3(ZERO);
    std::unordered_multimap<uintptr_t,Binding> draws;
    Vec3 lastEye = Vec3(ZERO), lastDir = Vec3(ZERO);
    uint32 tick = 0, missingFrames = 0;
    int missing = 0;
    enum class Phase { Idle, Submitted, Composited };
    Phase phase = Phase::Idle;
    Vec3 submittedEye = Vec3(ZERO);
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
            CryLogAlways("[PathTracingLive] Scheduling %u early %u spatial %.5f",s.frame,unsigned(s.earlyGeometry),s.spatialMs);
            CryLogAlways("[PathTracingLive] Work %u vertices %u BLAS %u opaquePromotions %u reservoirs %u sharedParts %u",
                s.frame,s.skinnedVertices,s.updatedBlas,s.opaquePromotions,unsigned(s.lightReservoirs),s.sharedParts);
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

    static bool Dynamic(const CRenderObject& obj)
    {
        return (obj.m_ObjFlags & (FOB_SKINNED | FOB_DYNAMIC_OBJECT)) != 0;
    }

    void Write(CryPathTracing::Float4* dst, const uint16* joints, uint32 count, const CRenderObject& obj, const SSkinningData* skin)
    {
        const auto& m = obj.GetMatrix();
        dst[0] = {m.m00,m.m01,m.m02,m.m03-origin.x};
        dst[1] = {m.m10,m.m11,m.m12,m.m13-origin.y};
        dst[2] = {m.m20,m.m21,m.m22,m.m23-origin.z};
        if (!skin) return;
        const auto& t = skin->vecAdditionalOffset;
        dst[3] = {t.x,t.y,t.z,0};
        for (uint32 i=0; i<count; ++i)
        {
            const uint32 j = joints ? joints[i] : i;
            const uint32 slot = skin->pRemapTable ? skin->pRemapTable[j] : j;
            if (slot >= MAX_JOINT_AMOUNT) continue;
            const DualQuat& q = skin->pBoneQuatsS[slot];
            dst[4+2*i] = {q.nq.v.x,q.nq.v.y,q.nq.v.z,q.nq.w};
            dst[5+2*i] = {q.dq.v.x,q.dq.v.y,q.dq.v.z,q.dq.w};
        }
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
        const bool newType = lastSkinned!=(bones!=0);
        // Preserve whole character boundaries for pose instancing. Rigid
        // fragments can still share larger groups to bound TLAS fan-out.
        const uint32 target = bones ? 262144 : 65536;
        if (parts.empty() || (parts.size()<128 && (newType || parts.back().triangles>=2*target ||
            (newNode && (bones || parts.back().triangles>=target)))))
            parts.push_back({});
        lastNode = binding.node;
        lastSkinned = bones!=0;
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
                for (uint32 k=0; k<4; ++k)
                {
                    if (!((v.weights>>(8*k))&255)) continue;
                    uint32& pair = k<2 ? v.joints01 : v.joints23;
                    const uint32 shift = 16*(k&1);
                    const uint16 joint = uint16(pair>>shift);
                    auto& compact = remap[joint];
                    if (compact==0xffff)
                    {
                        compact = uint16(binding.joints.size());
                        binding.joints.push_back(joint);
                    }
                    pair = (pair & ~(0xffffu<<shift)) | (uint32(compact)<<shift);
                }
        }
        const uint32 vectors = 4+2*uint32(binding.joints.size());
        part.vectors += vectors;
        geometry.palette.resize(offset+vectors);
        geometry.bind.insert(geometry.bind.end(),bind.begin(),bind.end());
        auto* out = geometry.palette.data()+offset;
        std::copy_n(palette.data(),4,out);
        for (size_t j=0; j<binding.joints.size(); ++j)
            std::copy_n(palette.data()+4+2*binding.joints[j],2,out+4+2*j);
        draws.emplace(binding.node,std::move(binding));
    }

    void Update(CRenderView& view)
    {
        // The renderer can still be sorting the transparent lists at early submission.
        view.WaitForOptimizeTransparentRenderItemsResolvesJob();
        ++tick;
        uint32 found = 0, unknown = 0, replacements = 0;
        for (auto list : {EFSLIST_GENERAL, EFSLIST_FORWARD_OPAQUE, EFSLIST_TRANSP_BW, EFSLIST_TRANSP_AW})
        for (const auto& item : view.GetRenderItems(list))
        {
            if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject || !item.pElem ||
                item.pElem->mfGetType()!=eDATA_Mesh) continue;
            const auto* obj = item.pCompiledObject->m_pRO;
            if (!obj || !Dynamic(*obj) || (obj->m_ObjFlags & FOB_NEAREST)) continue;
            const auto& el = *static_cast<const CREMesh*>(item.pElem);
            const auto* skin = Pose(*obj);
            auto range = draws.equal_range(uintptr_t(obj->m_pRenderNode));
            Binding* match = nullptr;
            float best=FLT_MAX;
            for (auto it=range.first; it!=range.second; ++it)
            {
                auto& b=it->second;
                if (b.last==tick ||
                    b.first!=uint32(el.m_nFirstIndexId) || b.count!=uint32(el.m_nNumIndices) ||
                    b.bones!=(skin ? skin->nNumBones : 0)) continue;
                // Render meshes may alternate between skinning buffers. Prefer an exact
                // match. Fall back only within the same node, material and index range.
                const bool sameMesh=b.mesh==uintptr_t(el.m_pRenderMesh);
                if (!sameMesh && (!b.node || b.material!=uintptr_t(obj->m_pCurrMaterial))) continue;
                const auto* rows = geometry.palette.data()+b.offset;
                const Vec3 delta = obj->GetMatrix().GetTranslation()-origin-Vec3(rows[0].w,rows[1].w,rows[2].w);
                float cost = delta.GetLengthSquared() + (sameMesh ? 0.f : 1.e5f);
                if (cost<best || (match && cost==best && b.offset<match->offset)) {match=&b;best=cost;}
            }
            if (!match) ++unknown;
            if (match)
            {
                match->last=tick;
                Write(geometry.palette.data()+match->offset,match->joints.data(),uint32(match->joints.size()),*obj,skin);
                if (match->mesh!=uintptr_t(el.m_pRenderMesh)) ++replacements;
                ++found;
            }
        }
        missing=int(draws.size()-found);
        // A changing visibility set is normal while moving. Keep the
        // last valid transforms for indirect rays. Only refresh topology
        // when the new set persists at a stationary viewpoint.
        const auto& camera = view.GetCamera(CCamera::eEye_Left);
        const Vec3 eye = camera.GetPosition(), dir = camera.GetMatrix().GetColumn1();
        const bool steady = (eye-lastEye).GetLengthSquared()<1.e-8f &&
                            (dir-lastDir).GetLengthSquared()<1.e-9f;
        lastEye = eye;
        lastDir = dir;
        missingFrames = steady && (unknown || missing) ? missingFrames+1 : 0;
        if (ptStats && (tick==1 || tick%120==0))
        {
            unsigned lostSkin = 0;
            for (const auto& p : draws)
                if (p.second.last!=tick && p.second.bones) ++lostSkin;
            CryLogAlways("[PathTracingLive] Poses %u matched %u unseen %u unbound %u buffers %u",tick,found,lostSkin,unknown,replacements);
        }
    }
};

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
    size_t texelBytes = 0, emittanceBytes = 0;
    int diffuseLimit = 128;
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

    std::vector<std::pair<uint32,_smart_ptr<ITexture>>> images;
    size_t nextImage = 0;

    template<class Map>
    void ReadPixels(Map& m, ITexture* texture, size_t& used, size_t budget, int limit = 128)
    {
        if (used>=budget) return;
        uint16 w = 0, h = 0;
        const ColorB* pixels = texture->GetLowResSystemCopy(w, h, nullptr, limit);
        if (pixels && w && h && w <= limit && h <= limit)
        {
            m.width = w;
            m.height = h;
            m.rgba.resize(size_t(w)*h*4);
            memcpy(m.rgba.data(), pixels, m.rgba.size());
            used += m.rgba.size();
        }
    }

    void ReadTexture(Material& m, ITexture* texture)
    {
        ReadPixels(m,texture,texelBytes,(diffuseLimit>128 ? 192u : 64u)*1024*1024,diffuseLimit);
        // CTexture::PrepareLowResSystemCopy already linearizes sRGB.
        m.linearColour = m.width != 0;
        if (m.width) ++textured;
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
            ReadTexture(scene.materials[request.first],request.second);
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
            if (specMap && specMap->m_Sampler.m_pITex && !metal)
                m.roughness = max(m.roughness, .45f);
            else
                m.specular = clamp_tpl(res->GetColorValue(EFTT_SPECULAR).r, .02f, metal ? .95f : .08f);
            m.emission = PackVector(res->GetColorValue(EFTT_EMITTANCE).toVec3() * res->GetStrengthValue(EFTT_EMITTANCE));
            if (const auto* slot = res->GetTexture(EFTT_DIFFUSE))
            {
                ITexture* texture = slot->m_Sampler.m_pITex;
                if (texture && texture->IsTextureLoaded())
                {
                    if (live || diffuseLimit>128)
                        images.emplace_back(id.first->second,texture);
                    else
                        ReadTexture(m,texture);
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
            if (!stricmp(shader.m_pShader->GetName(), "Humanskin")) m.surface = Surface::Skin;
            if (!stricmp(shader.m_pShader->GetName(), "Eye")) m.surface = Surface::Eye;
            switch (shader.m_pShader->GetShaderType())
            {
            case eST_Terrain:
                // The base terrain pass can have no diffuse material. Its
                // actual colour normally comes from the separate layer list.
                if (m.albedo.x + m.albedo.y + m.albedo.z == 0.f)
                    m.albedo = m.width ? Float3{1,1,1} : Float3{.18f,.18f,.18f};
                m.roughness = .8f;
                break;
            case eST_Glass: m.surface = Surface::Cornea; break;
            case eST_Metal: m.surface = Surface::Metal; m.metal = 1.f; break;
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
    };
    struct PendingDraw
    {
        SLivePathState::Binding binding;
        SLivePathState::Palette palette;
        std::vector<byte> invalid;
        std::vector<vtx_idx> indices;
        uint32 material;
        bool weighted;
    };
    std::vector<PendingDraw> pending;
    std::unordered_map<uintptr_t,Streams> sources;
    size_t pendingIndices = 0;
    size_t pendingBytes = 0;
    bool exceeded = false;

    bool Queue(const CREMesh& element, const CRenderObject& obj, MeshRead& data,
               int n, int first, int count, uint32 material, const SSkinningData* skin)
    {
        const uintptr_t mesh = uintptr_t(element.m_pRenderMesh);
        auto& streams = sources[mesh];
        const bool weighted = data.weights && data.skinStride>=sizeof(SVF_W4B_I4S);
        // Bound the transient snapshot too, before copying the next stream.
        const size_t points = streams.points.empty() ? size_t(n)*data.stride : 0;
        const size_t weights = weighted && streams.weights.empty() ? size_t(n)*data.skinStride : 0;
        const uint32 bones = skin ? skin->nNumBones : 0;
        pendingBytes += points+weights+count*sizeof(vtx_idx)+(4+2*bones)*sizeof(Float4);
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
        pending.emplace_back();
        auto& draw = pending.back();
        draw.binding = {uintptr_t(obj.m_pRenderNode),mesh,uintptr_t(obj.m_pCurrMaterial),
                        uint32(first),uint32(count),bones,0,0,{}};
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
                uint32 material, const Matrix34& transform, const SSkinningData* skin, PendingDraw* dynamic)
    {
        const uint32 base = uint32(scene.vertices.size());
        const size_t start = scene.triangles.size();
        std::vector<LiveVertex> bindings;
        if (dynamic) bindings.reserve(std::min(count,n));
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
                    if (!Decode(format, points + size_t(v)*stride, stride, p, uv))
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
            if (normal.GetLengthSquared() < 1.e-18f) continue;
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
            vertices += std::min<size_t>(draw.indices.size(),sources.at(draw.binding.mesh).count);
        vertices = std::min(vertices,extra);
        scene.triangles.reserve(std::min<size_t>(12000000,scene.triangles.size()+pendingIndices/3));
        scene.vertices.reserve(std::min<size_t>(12000000,scene.vertices.size()+vertices));
        live->geometry.bind.reserve(vertices);
        for (auto& draw : pending)
        {
            const auto& stream = sources.at(draw.binding.mesh);
            const byte* weights = draw.weighted ? stream.weights.data() : nullptr;
            if (!Expand(draw.indices.data(),int(draw.indices.size()),stream.format,stream.count,
                        stream.points.data(),stream.stride,weights,stream.skinStride,draw.material,
                        Matrix34(IDENTITY),nullptr,&draw))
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
        const bool dynamic = live && SLivePathState::Dynamic(*obj);
        const auto* skin = dynamic ? SLivePathState::Pose(*obj) : (obj->m_ObjFlags & FOB_SKINNED) ? obj->GetObjData()->m_pSkinningData : nullptr;
        const auto projection = ground.find(rm->_GetVertexContainer());
        const uint32 material = projection == ground.end() ? MaterialIndex(compiled.m_shaderItem) : projection->second.material;
        const Matrix34& transform = obj->GetMatrix();
        MeshRead data(*rm, skin && skin->pBoneQuatsS);
        if (!data.indices || !data.points) return false;
        const int n = data.vertices._GetNumVerts();
        if (n <= 0 || n > 4000000) return false;
        const auto format = data.vertices._GetVertexFormat();
        if (dynamic) return Queue(element,*obj,data,n,first,count,material,skin);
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
        settings.exposure = clamp_tpl(settings.exposure - log2f(max(1.f, daylight*.4f)), -16.f, 16.f);
        if (sun.GetLengthSquared() > 0.f)
        {
            hasSun = true;
            if (live) live->geometry.hasSun = true;
            constexpr float distance = 100000.f;
            // TimeOfDay has already divided illuminance by pi for the
            // raster diffuse term. The path tracer applies that factor itself.
            scene.lights.push_back({PackVector(dir*distance),
                                    PackVector(sun*(gf_PI*distance*distance)), distance*.00465f});
        }
        for (const SRenderLight& source : view.GetLightsArray(eDLT_DeferredLight))
        {
            if (scene.lights.size() >= 16) break;
            if (source.m_Flags & (DLF_SUN | DLF_DISABLED)) continue;
            scene.lights.push_back({PackVector(source.GetPosition()-eye),
                                    PackVector(source.GetFinalColor().toVec3()), .12f});
        }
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
        for (auto list : {EFSLIST_GENERAL, EFSLIST_FORWARD_OPAQUE, EFSLIST_TRANSP_BW, EFSLIST_TRANSP_AW})
        {
            for (const auto& item : view.GetRenderItems(list))
            {
                if (!item.pElem || item.pElem->mfGetType() != eDATA_Mesh) continue;
                const auto* ro = live && (item.nBatchFlags & FB_COMPILED_OBJECT) && item.pCompiledObject ? item.pCompiledObject->m_pRO : nullptr;
                if (ro && SLivePathState::Dynamic(*ro))
                {
                    const uint32 index = owners.emplace(uintptr_t(ro->m_pRenderNode),uint32(owners.size())).first->second;
                    moving.emplace_back(index | (SLivePathState::Pose(*ro) ? 0x80000000u : 0u), &item);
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
        if (live) return !pending.empty() || !scene.triangles.empty();
        if (!images.empty())
        {
            // Reserve room for every diffuse slot before decoding. Large
            // scenes step down a mip together, preserving the legacy floor.
            constexpr size_t budget = 192u*1024*1024;
            while (diffuseLimit>128 && images.size() > budget/(4*diffuseLimit*diffuseLimit))
                diffuseLimit /= 2;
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
#ifdef CRY_LIVE_SHARED_FILM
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

bool CPathTracingStage::Retire()
{
    if (m_build)
    {
        m_build->stale = true;
        if (!m_build->Ready()) return false;
        m_build.reset();
    }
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

bool CPathTracingStage::CanSubmitShared() const
{
#ifdef CRY_LIVE_SHARED_FILM
    return ptLiveComposite && ptMode==5 && m_live && m_texture && m_live->session->Stats().sharedOutput;
#else
    return false;
#endif
}

bool CPathTracingStage::SubmitShared(CRenderView& view)
{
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
    m_live->sharedFilm->Copy(slot,*m_texture,m_width,m_height,true);
    m_live->phase = SLivePathState::Phase::Composited;
    return m_texture.get();
#else
    return nullptr;
#endif
}

CTexture* CPathTracingStage::Execute(CRenderView& view, bool submitOnly)
{
    using namespace CryPathTracing;
    if (submitOnly && (ptMode!=5 || !m_live)) return nullptr;
    if (ptMode <= 0 || ptMode > 6)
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
    if (ptMode==5) return ExecuteLive(view,cam,width,height,submitOnly);
    const uint32 samples = clamp_tpl(ptSamples, 1, 4096), bounces = clamp_tpl(ptBounces, 1, 24);
    const uint32 level = levelRevision.load();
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
        m_stillControls != controls)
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
    if (gEnv->IsEditor())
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

bool CPathTracingStage::UploadFilm(uint32 width, uint32 height, const uint8* pixels)
{
    if (!m_texture)
    {
        static uint32 serial = 0;
        CryFixedStringT<64> name;
        name.Format("$PathTracingFilm_%u", ++serial);
        m_texture.Assign_NoAddRef(CTexture::GetOrCreate2DTexture(name.c_str(), width, height, 1,
            FT_DONT_STREAM | FT_NOMIPS, pixels, eTF_R8G8B8A8));
        if (!m_texture || !m_texture->GetDevTexture())
        {
            m_failed = true;
            CryLogAlways("[PathTracing] Film allocation failed. Retaining raster.");
            return false;
        }
    }
    else if (pixels)
        m_texture->UpdateTextureRegion(pixels, 0, 0, 0, width, height, 1, eTF_R8G8B8A8);
    return true;
}

CTexture* CPathTracingStage::ExecuteLive(CRenderView& view, const CCamera& cam, uint32 width, uint32 height, bool submitOnly)
{
    using namespace CryPathTracing;
    const uint32 spp = clamp_tpl(ptEnvSamples>0 ? ptEnvSamples : ptLiveSamples,1,4);
    const bool reuseGI = ptRestirGI!=0 && ptEnvReuse!=0;
    const uint32 bounces = clamp_tpl(ptBounces,1,8);
    const uint32 level = levelRevision.load();
    const auto& m = cam.GetMatrix();
    // A snapshot only contains submitted geometry. Large view changes
    // recapture coverage, normal camera motion just moves the ray origin.
    const bool coverage = m_live && ((cam.GetPosition()-m_live->origin).GetLengthSquared()>16.f ||
        (m.GetColumn1()|m_live->direction)<.85f || (m_live->phase!=SLivePathState::Phase::Submitted && m_live->missingFrames>=30));
    if (m_mode!=5 || m_refresh!=ptRefresh || m_width!=width || m_height!=height || m_level!=level ||
        m_samples!=spp || m_bounces!=bounces || m_exposure!=ptExposure || coverage ||
        (m_live && m_live->geometry.restirGI!=reuseGI))
    {
        if (submitOnly) return nullptr;
        m_retiring = !Retire();
        m_mode=5;
        m_width=width;
        m_height=height;
        m_refresh=ptRefresh;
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
    if (!m_live)
    {
        std::shared_ptr<SLivePathState> live;
        uint32 triangles = 0;
        float exposure = 0;
        bool opened = false;
        const bool asynchronous = m_build!=nullptr;
        if (m_build)
        {
            if (!m_build->Poll(opened)) return nullptr;
            auto result = std::move(m_build);
            result->Report();
            live = std::move(result->live);
            triangles = result->triangles;
            exposure = result->settings.exposure;
            if (result->stale || live->geometry.restirGI!=reuseGI ||
                (cam.GetPosition()-live->origin).GetLengthSquared()>16.f || (m.GetColumn1()|live->direction)<.85f)
            {
                m_stationary=0;
                return nullptr;
            }
        }
        else
        {
            // Do not require a stationary view. Allow render items to populate at level start.
            if (++m_stationary<9) return nullptr;
            live = std::make_shared<SLivePathState>();
#if defined(CRY_RENDERER_VULKAN) && CRY_RENDERER_VULKAN
            live->session = m_liveFactory.Create();
#else
            live->session = CreateRealtimePathTracer();
#endif
            live->origin = cam.GetPosition();
            live->direction = m.GetColumn1();
            Settings cfg;
            cfg.width=width; cfg.height=height;
            cfg.samples=spp; cfg.bounces=bounces;
            cfg.exposure = clamp_tpl(ptExposure,-160,160)*.1f;
            auto shot = std::make_shared<Snapshot>();
            shot->live = live.get();
            live->geometry.restirGI = reuseGI;
            if (ptDenoise)
                live->geometry.prewarm = ptDenoiser==2 ? LiveDenoiser::Relax : LiveDenoiser::Reblur;
            ISharedFilm* output = nullptr;
#ifdef CRY_LIVE_SHARED_FILM
            if (ptShareFilm)
            {
                live->sharedFilm = std::make_unique<CSharedPathFilm>(ptReuseDevice!=0);
                output = live->sharedFilm.get();
            }
#endif
            const auto start = std::chrono::steady_clock::now();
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
                    return nullptr;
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
            CryLogAlways("[PathTracingLive] Vulkan initialization failed (%d). Retaining raster.",
                         live->session ? live->session->Stats().device.result : -1);
            m_failed=true;
            Report(PreviewPhase::Failed);
            return nullptr;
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
        CryLogAlways("[PathTracingLive] Film %s",stats.sharedOutput ? "shared GPU" :
                     stats.directOutput ? "mapped" : "readback");
        CryLogAlways("[PathTracingLive] Traversal %u opaque, %u alpha-tested, %u transmissive, %u dynamic partitions",
            triangles-stats.candidateTriangles-stats.transmissiveTriangles,
            stats.candidateTriangles,stats.transmissiveTriangles,stats.parts);
        m_live = std::move(live);
        Report(PreviewPhase::Live);
        // The camera and skeletons can have moved during compilation.
        if (asynchronous) m_live->Update(view);
    }
    using Phase = SLivePathState::Phase;
    auto fail = [&]() -> CTexture*
    {
        CryLogAlways("[PathTracingLive] Frame failed (%d). Retaining raster.",m_live->session->Stats().device.result);
        m_failed = true;
        Report(PreviewPhase::Failed);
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
        if (m_live->session->Stats().frame) m_live->Update(view);
        Camera camera{PackVector(cam.GetPosition()-m_live->origin),PackVector(m.GetColumn0()),PackVector(m.GetColumn1()),
                      PackVector(m.GetColumn2()),RAD2DEG(cam.GetFov())};
        const int choice = ptDenoise ? ptDenoiser : 0;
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
        if (!m_live->session->SubmitFrame(camera,m_live->geometry.palette,ptDenoise!=0)) return fail();
        m_live->submittedEye = cam.GetPosition();
        m_live->submittedFilter = ptDenoise;
        m_live->phase = Phase::Submitted;
    }
    if (submitOnly) return nullptr;
#ifdef CRY_LIVE_SHARED_FILM
    const auto& stats = m_live->session->Stats();
    if (stats.sharedOutput)
    {
        if (!m_texture && !UploadFilm(width,height,nullptr)) return fail();
        m_live->sharedFilm->Copy(stats.frame%ISharedFilm::Slots,*m_texture,width,height);
        m_live->phase = Phase::Composited;
        return m_texture.get();
    }
#endif
    if (!m_live->Complete(pixels) || !pixels || !UploadFilm(width,height,pixels)) return fail();
    return m_texture.get();
}
