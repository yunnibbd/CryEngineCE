#pragma once
#include "GpuScene.h"
#include "LiveResolution.h"

namespace CryPathTracing
{
// Common host state for live compute integrators. The GPU backend owns the
// resources and synchronization; pose partitions and history validity have
// the same meaning independently of the graphics API.
struct LiveFrameState
{
    using U = uint32_t;
    static constexpr U MaxLights = 16;
    struct alignas(16) Constants
    {
        GpuData::Constants view;
        U frame, flags, dynamicBase, dynamicCount;
        float sun, radius, local, indirect;
        U traceOptions, firstNode, nodeCount, firstLine;
        U dirty[4];
    } k{};
    struct Previous
    {
        Float3 eye; float scale;
        Float3 forward; U width;
        Float3 right; U height;
        Float3 up; U samples;
        Float4 filter;
    } previous{};
    static_assert(sizeof(Constants)==160 && sizeof(Previous)==80 && sizeof(LiveVertex)==60);

    Settings capacity;
    LiveResolution resolution;
    LiveEnvironment lighting;
    LiveStats stats;
    Scene environment;
    std::vector<LiveGeometry::Part> parts;
    std::vector<Float4> pose;
    bool sun = false, dynamicLights = false, filtered = false, resetHistory = true, poseUploaded = false;
    bool lightsChanged = false;

    bool Prepare(const Scene& scene, const LiveGeometry& live, const Settings& s)
    {
        if (!s.width || !s.height || s.width>4096 || s.height>4096 || !s.samples || s.samples>4 ||
            !s.bounces || s.bounces>8 || scene.vertices.empty() || scene.triangles.empty() ||
            scene.vertices.size()>12000000 || scene.triangles.size()>12000000 ||
            live.staticTriangles>scene.triangles.size() || live.bind.size()>scene.vertices.size() ||
            live.palette.size()>0x7fffffffu/16 || live.parts.size()>128 ||
            (live.dynamicLights && scene.lights.size()>MaxLights)) return false;
        for (const auto& m : scene.materials)
            if (m.width>16384 || m.height>16384 || (!m.width!=!m.height) ||
                m.rgba.size()!=size_t(m.width)*m.height*4) return false;

        capacity = s;
        environment.sky = scene.sky;
        environment.lights = scene.lights;
        sun = live.hasSun;
        dynamicLights = live.dynamicLights;
        pose = live.palette;
        parts = live.parts;
        k.dynamicBase = U(scene.vertices.size()-live.bind.size());
        k.dynamicCount = U(live.bind.size());
        if (parts.empty() && k.dynamicCount)
            parts.push_back({U(scene.triangles.size())-live.staticTriangles,k.dynamicCount,U(pose.size())});
        U t = 0, v = 0, p = 0;
        for (;t<live.staticTriangles;++t)
            for (U index : scene.triangles[t].i) if (index>=k.dynamicBase) return false;
        for (const auto& part : parts)
        {
            if (!part.triangles || !part.vertices || part.vectors<4 || part.triangles>scene.triangles.size()-t ||
                part.vertices>k.dynamicCount-v || part.vectors>pose.size()-p) return false;
            for (U i=t;i<t+part.triangles;++i)
                for (U index : scene.triangles[i].i)
                    if (index-(k.dynamicBase+v)>=part.vertices) return false;
            for (U i=v;i<v+part.vertices;++i)
            {
                const auto& b = live.bind[i];
                if (b.palette<p || (b.deformed && (b.deformed<4 || b.deformed>part.vectors-2)) ||
                    size_t(b.palette)+b.Vectors()>size_t(p)+part.vectors) return false;
            }
            t += part.triangles;
            v += part.vertices;
            p += part.vectors;
        }
        stats.parts = U(parts.size());
        stats.linearFilm = live.linearFilm;
        stats.restirGI = live.restirGI && capacity.bounces>1;
        stats.lightReservoirs = (dynamicLights || scene.lights.size()>1) &&
            scene.lights.size()<=MaxLights && capacity.bounces>1;
        k.traceOptions = (capacity.samples==1 ? 4u : 0u) |
            (!dynamicLights && scene.lights.size()==1 ? 8u : 0u) |
            (stats.lightReservoirs ? 16u : 0u) | (stats.restirGI ? 32u : 0u) |
            (GpuData::HasOpticalShadows(scene) ? 128u : 0u);
        return t==scene.triangles.size() && v==k.dynamicCount && p==pose.size();
    }

    void Configure(const LiveOptions& options)
    {
        resetHistory |= options.refineStill!=resolution.options.refineStill || options.spatialGI!=resolution.options.spatialGI;
        resolution.options = options;
    }
    void SetEnvironment(const LiveEnvironment& values)
    {
        auto adjusted = values;
        adjusted.Visit([](float& f, float low, float high, const char*, const char*)
        {
            f = std::isfinite(f) ? std::clamp(f,low,high) : low;
        });
        resetHistory |= std::memcmp(&lighting,&adjusted,sizeof(adjusted))!=0;
        lighting = adjusted;
    }
    bool SetLights(const std::vector<AreaLight>& lights, bool hasSun)
    {
        if (!dynamicLights || lights.size()>MaxLights || (hasSun && lights.empty())) return false;
        lightsChanged |= sun!=hasSun || lights.size()!=environment.lights.size() ||
            (!lights.empty() && std::memcmp(lights.data(),environment.lights.data(),lights.size()*sizeof(AreaLight)));
        if (sun!=hasSun || (hasSun && (environment.lights.empty() ||
            std::memcmp(lights.data(),environment.lights.data(),sizeof(AreaLight)))))
            resetHistory = true;
        sun = hasSun;
        environment.lights = lights;
        return true;
    }

    bool Begin(const Camera& camera, const std::vector<Float4>& next, bool denoise)
    {
        if (next.size()!=pose.size()) return false;
        const bool resized = resolution.Update(capacity,stats);
        Settings active = capacity;
        active.width = stats.width;
        active.height = stats.height;
        environment.camera = camera;
        k.view = GpuData::MakeConstants(environment,active);
        k.view.gain *= std::exp2(lighting.exposure);
        k.view.sky.x *= lighting.sky;
        k.view.sky.y *= lighting.sky;
        k.view.sky.z *= lighting.sky;
        k.view.pass = active.samples;
        k.sun = sun ? lighting.sun : lighting.local;
        k.radius = sun ? lighting.sunRadius : 1.f;
        k.local = lighting.local;
        k.indirect = lighting.indirect;
        k.frame = stats.frame;
        stats.paletteBytes = stats.dirtyParts = stats.skinnedVertices = stats.updatedTriangles = stats.updatedBlas = 0;
        stats.structureMs = stats.traceMs = stats.spatialMs = stats.filterMs = stats.copyMs = 0;
        std::fill_n(k.dirty,4,0u);
        const auto& a = previous.forward;
        const auto& b = camera.forward;
        const float dx = previous.eye.x-camera.eye.x, dy = previous.eye.y-camera.eye.y, dz = previous.eye.z-camera.eye.z;
        const bool reset = resetHistory || resized || !stats.frame || filtered!=denoise ||
            dx*dx+dy*dy+dz*dz>2.25f || a.x*b.x+a.y*b.y+a.z*b.z<.92f ||
            std::fabs(previous.scale-k.view.scale)>.05f*k.view.scale;
        const bool still = resolution.options.refineStill && !lightsChanged &&
            (reset || !std::memcmp(&previous,&k.view,64));
        stats.history = still && denoise && !reset ? std::min(stats.history+1,U(lighting.history)) : 0;
        k.flags = (reset?1u:0u)|(denoise?4u:0u)|(still?8u:0u)|(stats.linearFilm?32u:0u)|(lightsChanged?64u:0u)|
            (U(lighting.historyDepth*100+.5f)<<16);
        if (reset) { ++stats.resets; std::memcpy(&previous,&k.view,64); }
        previous.filter = {resolution.options.refineStill?lighting.history:lighting.motionHistory,
            lighting.motionHistory,lighting.denoise,lighting.detail};
        filtered = denoise;
        return true;
    }

    bool PoseChanged(const std::vector<Float4>& next, U offset, U count) const
    {
        if (!poseUploaded) return true;
        if (!std::memcmp(pose.data()+offset,next.data()+offset,count*sizeof(Float4))) return false;
        for (U i=offset;i<offset+count;++i)
        {
            const auto& a=pose[i]; const auto& b=next[i];
            if (std::abs(a.x-b.x)>1.e-5f || std::abs(a.y-b.y)>1.e-5f ||
                std::abs(a.z-b.z)>1.e-5f || std::abs(a.w-b.w)>1.e-5f) return true;
        }
        return false;
    }

    template<class Update> void UpdatePose(const std::vector<Float4>& next, Update update)
    {
        U v = 0, p = 0;
        for (U i=0;i<parts.size();++i)
        {
            const auto& part = parts[i];
            if (PoseChanged(next,p,part.vectors))
            {
                k.dirty[i>>5] |= 1u<<(i&31);
                ++stats.dirtyParts;
                stats.paletteBytes += part.vectors*16;
                stats.updatedTriangles += part.triangles;
                stats.skinnedVertices += part.vertices;
                std::copy_n(next.data()+p,part.vectors,pose.data()+p);
                k.view.firstRow = v;
                k.dynamicCount = part.vertices;
                update(i,p,part);
            }
            p += part.vectors;
            v += part.vertices;
        }
        k.dynamicCount = v;
        k.view.firstRow = 0;
        if (stats.dirtyParts) { ++stats.refits; k.flags |= 2; }
        poseUploaded = true;
    }
    bool Dirty(U i) const { return (k.dirty[i>>5] & (1u<<(i&31)))!=0; }
    bool Spatial() const { return stats.restirGI && resolution.options.spatialGI; }
    bool Detail() const { return filtered && !(k.flags&8) && lighting.detail>0 && lighting.denoise>0; }
    void End()
    {
        std::memcpy(&previous,&k.view,64);
        resetHistory = false;
        lightsChanged = false;
    }
};
}
