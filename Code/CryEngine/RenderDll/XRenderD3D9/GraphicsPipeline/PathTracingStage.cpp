#include "StdAfx.h"
#include "PathTracingStage.h"
#include "Common/RenderView.h"
#include "Common/RenderMesh.h"
#include "CompiledRenderObject.h"
#include <Cry3DEngine/I3DEngine.h>
#include <CryCore/CryCrc32.h>
#include <CryRenderer/RenderElements/CREMesh.h>
#include <atomic>
#include <unordered_map>

namespace
{
int ptMode, ptWidth, ptSamples, ptBounces, ptRefresh, ptExposure;
std::atomic<uint32> levelRevision{0};
}

void CPathTracingStage::RegisterCVars()
{
    REGISTER_CVAR3("r_PathTracing", ptMode, 0, VF_NULL, "Progressive still preview: 0 raster, 1 automatic GPU/CPU, 2 CPU, 3 require DXR 1.1, 4 require Vulkan Ray Query.");
    REGISTER_CVAR3("r_PathTracingWidth", ptWidth, 640, VF_NULL, "Preview width in pixels. Zero uses the viewport width.");
    REGISTER_CVAR3("r_PathTracingSamples", ptSamples, 16, VF_NULL, "Samples per pixel (1-4096).");
    REGISTER_CVAR3("r_PathTracingBounces", ptBounces, 4, VF_NULL, "Maximum path length (1-24).");
    REGISTER_CVAR3("r_PathTracingExposure", ptExposure, 0, VF_NULL, "Exposure compensation from the captured daylight in tenths of a stop.");
    REGISTER_CVAR3("r_PathTracingRefresh", ptRefresh, 0, VF_NULL, "Change this number to recapture actors, geometry, materials and lighting.");
}

void CPathTracingStage::InvalidateLevel()
{
    ++levelRevision;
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

struct Snapshot
{
    Scene scene;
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
    size_t texelBytes = 0;
    uint32 skipped = 0, skinned = 0, terrain = 0, textured = 0;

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
                if (texture && texture->IsTextureLoaded() && texelBytes < 64u*1024*1024)
                {
                    uint16 w = 0, h = 0;
                    const ColorB* pixels = texture->GetLowResSystemCopy(w, h, nullptr, 128);
                    if (pixels && w && h && w <= 128 && h <= 128)
                    {
                        m.width = w;
                        m.height = h;
                        // CTexture::PrepareLowResSystemCopy already linearizes sRGB.
                        m.linearColour = true;
                        m.rgba.resize(size_t(w)*h*4);
                        memcpy(m.rgba.data(), pixels, m.rgba.size());
                        texelBytes += m.rgba.size();
                        ++textured;
                    }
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

    bool AddMesh(const CREMesh& element, const CCompiledRenderObject& compiled)
    {
        CRenderMesh* rm = element.m_pRenderMesh;
        const auto* obj = compiled.m_pRO;
        if (!obj || !rm || !rm->_HasIBStream() || !rm->_GetVertexContainer()->_HasVBStream(VSF_GENERAL) ||
            rm->_GetPrimitiveType() != eptTriangleList || (obj->m_ObjFlags & FOB_NEAREST)) return false;

        const int first = element.m_nFirstIndexId, count = element.m_nNumIndices;
        if (first < 0 || count < 3 || first > rm->_GetNumInds() || count > rm->_GetNumInds()-first) return false;
        const auto* skin = (obj->m_ObjFlags & FOB_SKINNED) ? obj->GetObjData()->m_pSkinningData : nullptr;
        const auto projection = ground.find(rm->_GetVertexContainer());
        const uint32 material = projection == ground.end() ? MaterialIndex(compiled.m_shaderItem) : projection->second.material;
        const Matrix34& transform = obj->GetMatrix();
        MeshRead data(*rm, skin && skin->pBoneQuatsS);
        if (!data.indices || !data.points) return false;
        const int n = data.vertices._GetNumVerts();
        if (n <= 0 || n > 4000000) return false;
        const auto format = data.vertices._GetVertexFormat();
        const uint32 base = uint32(scene.vertices.size());
        const size_t start = scene.triangles.size();
        std::vector<uint32> remap(n, ~0u);
        for (int i = first; i+2 < first+count; i += 3)
        {
            CryPathTracing::Triangle face{{},material};
            bool valid = true;
            for (int k = 0; k < 3; ++k)
            {
                const uint32 v = data.indices[i+k];
                if (v >= uint32(n)) { valid = false; break; }
                if (remap[v] == ~0u)
                {
                    Vec3 p;
                    Vec2 uv;
                    if (!Decode(format, data.points + size_t(v)*data.stride, data.stride, p, uv))
                    {
                        scene.vertices.resize(base);
                        scene.triangles.resize(start);
                        return false;
                    }
                    if (data.weights && data.skinStride >= sizeof(SVF_W4B_I4S))
                        p = SkinPosition(*skin, *reinterpret_cast<const SVF_W4B_I4S*>(data.weights+size_t(v)*data.skinStride), p);
                    const Vec3 world = transform.TransformPoint(p) - eye;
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
        for (auto list : {EFSLIST_GENERAL, EFSLIST_FORWARD_OPAQUE, EFSLIST_TRANSP_BW, EFSLIST_TRANSP_AW})
        {
            for (const auto& item : view.GetRenderItems(list))
            {
                if (!item.pElem || item.pElem->mfGetType() != eDATA_Mesh) continue;
                if (!(item.nBatchFlags & FB_COMPILED_OBJECT) || !item.pCompiledObject ||
                    !AddMesh(*static_cast<CREMesh*>(item.pElem), *item.pCompiledObject))
                    ++skipped;
                if (scene.triangles.size() > 12000000 || scene.vertices.size() > 12000000)
                {
                    CryLogAlways("[PathTracing] View exceeds the still preview budget (%u triangles, %u vertices, %u terrain, %u skinned). Retaining raster.",
                                 unsigned(scene.triangles.size()), unsigned(scene.vertices.size()), terrain, skinned);
                    return false;
                }
            }
        }
        CryLogAlways("[PathTracing] Snapshot %u triangles, %u materials, %u textured, %u terrain chunks, %u projected, %u skinned, %u skipped, %u lights, %u duplicates",
                     unsigned(scene.triangles.size()), unsigned(scene.materials.size()), textured, terrain, unsigned(ground.size()), skinned,
                     skipped, unsigned(scene.lights.size()), duplicates);
        return !scene.triangles.empty();
    }
};
} // namespace

bool CPathTracingStage::Retire()
{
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

CTexture* CPathTracingStage::Execute(CRenderView& view)
{
    using namespace CryPathTracing;
    if (ptMode <= 0 || ptMode > 4)
    {
        if (m_mode) CryLogAlways("[PathTracing] Off. Raster restored.");
        m_mode = 0;
        if (m_tracer) Retire();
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
    const uint32 samples = clamp_tpl(ptSamples, 1, 4096), bounces = clamp_tpl(ptBounces, 1, 24);
    const uint32 level = levelRevision.load();
    const int exposure = clamp_tpl(ptExposure, -160, 160);
    const bool moved = (m_camera.GetTranslation()-cam.GetPosition()).GetLengthSquared() > .000025f ||
                       (m_camera.GetColumn1()-tm.GetColumn1()).GetLengthSquared() > .000001f ||
                       (m_camera.GetColumn2()-tm.GetColumn2()).GetLengthSquared() > .000001f ||
                       fabsf(m_fov-cam.GetFov()) > .0001f;
    if (moved || m_level != level || m_mode != ptMode || m_width != width || m_height != height ||
        m_samples != samples || m_bounces != bounces || m_refresh != ptRefresh || m_exposure != exposure)
    {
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
        Settings cfg;
        cfg.width = width;
        cfg.height = height;
        cfg.samples = samples;
        cfg.bounces = bounces;
        cfg.exposure = float(exposure)*.1f;
        Snapshot shot;
        if (!shot.Capture(view, cfg))
        {
            m_failed = true;
            return nullptr;
        }
#if CRY_RENDERER_VULKAN
        const Backend automatic = Backend::VulkanAuto;
#else
        const Backend automatic = Backend::Auto;
#endif
        m_tracer = CreatePathTracer(m_mode == 1 ? automatic : m_mode == 2 ? Backend::CPU :
                                    m_mode == 3 ? Backend::DXR : Backend::Vulkan);
        if (!m_tracer->Start(std::move(shot.scene), cfg))
        {
            CryLogAlways("[PathTracing] Snapshot rejected. Retaining raster.");
            m_failed = true;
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
                         m_mode == 1 ? "CPU fallback" : "DXR required, retaining raster");
        else if (device == Device::NoVulkan || device == Device::VulkanError)
            CryLogAlways("[PathTracing] %s. %s", device == Device::NoVulkan ? "Vulkan Ray Query unavailable" : "Vulkan execution failed",
                         m_mode == 1 ? "CPU fallback" : "Vulkan required, retaining raster");
        else
            CryLogAlways("[PathTracing] Device %s", device == Device::DXR ? "DXR 1.1" :
                         device == Device::Vulkan ? "Vulkan Ray Query" : "CPU");
    }
    const uint32 previous = m_image.samples;
    if (!m_tracer->Poll(m_image))
    {
        CryLogAlways("[PathTracing] Sampling stopped. Retaining raster.");
        m_failed = true;
        Retire();
        return nullptr;
    }
    if (previous != m_image.samples)
    {
        if (!m_texture)
        {
            static uint32 serial = 0;
            CryFixedStringT<64> name;
            name.Format("$PathTracingFilm_%u", ++serial);
            m_texture.Assign_NoAddRef(CTexture::GetOrCreate2DTexture(name.c_str(), width, height, 1,
                FT_DONT_STREAM | FT_NOMIPS, m_image.rgba.data(), eTF_R8G8B8A8));
            if (!m_texture || !m_texture->GetDevTexture())
            {
                m_failed = true;
                Retire();
                CryLogAlways("[PathTracing] Film allocation failed. Retaining raster.");
                return nullptr;
            }
        }
        else
            m_texture->UpdateTextureRegion(m_image.rgba.data(), 0, 0, 0, width, height, 1, eTF_R8G8B8A8);
        CryLogAlways("[PathTracing] Display %u/%u spp", m_image.samples, samples);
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
    return m_texture.get();
}
