#pragma once

#include <CryAnimation/CryClothIPC.h>

namespace StudioMesh
{
struct ClothColliderGeometry
{
    Points bind,pose;
    std::vector<Contacts::Face> faces;
    std::vector<CryClothIPCCapsule> capsules;

    bool Valid() const {return !capsules.empty() && !faces.empty() && bind.size()==pose.size();}
};

// Consume the engine's isolated Windows cloth solver through its public ABI.
class ImportedClothIPC
{
#if CRY_PLATFORM_WINDOWS
    static void ModuleAnchor() {}
    struct Api
    {
        decltype(&CryClothIPCActorCreate) create = nullptr;
        decltype(&CryClothIPCActorDestroy) destroy = nullptr;
        decltype(&CryClothIPCActorStep) step = nullptr;
        decltype(&CryClothIPCActorCopyRenderSurface) copySurface = nullptr;
        bool valid = false;

        static HMODULE LoadFrom(HMODULE owner)
        {
            wchar_t path[1024];
            DWORD n = GetModuleFileNameW(owner, path, CRY_ARRAY_COUNT(path));
            if (!n || n >= CRY_ARRAY_COUNT(path) - 24) return nullptr;
            while (n && path[n - 1] != L'\\' && path[n - 1] != L'/') --n;
            if (!n) return nullptr;
            wcscpy_s(path + n, CRY_ARRAY_COUNT(path) - n, L"CryClothIPC.dll");
            return LoadLibraryExW(path, nullptr, LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        }

        Api()
        {
            HMODULE owner = nullptr;
            if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(&ModuleAnchor), &owner)) return;
            // Both a project-local installation and the engine's own binary
            // directory are supported. Keep the matching module resident.
            HMODULE module = LoadFrom(owner);
            if (!module) module = LoadFrom(nullptr);
            if (!module) return;
            const auto version = reinterpret_cast<decltype(&CryClothIPCVersion)>(GetProcAddress(module, "CryClothIPCVersion"));
            if (!version || version() != CRY_CLOTH_IPC_VERSION) { FreeLibrary(module); return; }
            create = reinterpret_cast<decltype(create)>(GetProcAddress(module, "CryClothIPCActorCreate"));
            destroy = reinterpret_cast<decltype(destroy)>(GetProcAddress(module, "CryClothIPCActorDestroy"));
            step = reinterpret_cast<decltype(step)>(GetProcAddress(module, "CryClothIPCActorStep"));
            copySurface = reinterpret_cast<decltype(copySurface)>(GetProcAddress(module, "CryClothIPCActorCopyRenderSurface"));
            valid = create && destroy && step && copySurface;
            if (!valid) FreeLibrary(module);
        }
    };

    static const Api& GetApi() { static const Api api; return api; }
    struct Deleter { void operator()(void* handle) const { if (handle) GetApi().destroy(handle); } };
    std::unique_ptr<void, Deleter> m_actor;
    std::vector<float> m_bind,m_animated,m_request,m_corrected;
    std::vector<uint32_t> m_faces,m_groups,m_charts;
    std::vector<uint8_t> m_pinnedRender;
    size_t m_renderVertices=0,m_proxyVertices=0;
    CryClothIPCAssetStats m_stats;
    bool m_attempted=false;
    bool m_hasResult=false;
    bool m_solved=false;

    static void Pack(const Points& points,std::vector<float>& values)
    {
        values.resize(points.size()*3);
        for(size_t i=0;i<points.size();++i)
        {
            values[3*i]=points[i].x;
            values[3*i+1]=points[i].y;
            values[3*i+2]=points[i].z;
        }
    }

    bool IsPoseJump(const Points& points,const ClothColliderGeometry& colliders) const
    {
        if(points.empty() || m_renderVertices!=points.size() || m_animated.size()<points.size()*3)return false;
        const Vec3 translation=points[0]-Vec3(m_animated[0],m_animated[1],m_animated[2]);
        for(unsigned v:m_faces)
        {
            const Vec3 previous(m_animated[3*v],m_animated[3*v+1],m_animated[3*v+2]);
            const Vec3 current=v<m_renderVertices?points[v]:colliders.pose[v-m_renderVertices];
            // Match ConsecutiveSurfaceMotion's discontinuity envelope.
            if((current-previous-translation).GetLengthSquared()>.0225f)return true;
        }
        return false;
    }
#endif

public:
    void SetTopology(const Points& bind,const std::vector<Contacts::Face>& faces,const std::vector<uint32_t>& groups,
                     const std::vector<uint32_t>& charts,
                     const ClothColliderGeometry& colliders)
    {
#if CRY_PLATFORM_WINDOWS
        ResetHistory();
        m_renderVertices=bind.size();m_proxyVertices=colliders.Valid()?colliders.bind.size():0;
        Pack(bind,m_bind);
        m_faces.clear();m_faces.reserve(faces.size()*3);
        m_groups.clear();m_groups.reserve(groups.size());
        m_charts.clear();m_charts.reserve(charts.size());
        m_pinnedRender.assign(bind.size()+m_proxyVertices,0);
        for(size_t i=0;i<faces.size();++i)
        {
            if(!groups[i] && m_proxyVertices)
            {
                for(unsigned v:faces[i])m_pinnedRender[v]=1;
                continue;
            }
            m_faces.insert(m_faces.end(),faces[i].begin(),faces[i].end());m_groups.push_back(groups[i]);
            m_charts.push_back(charts[i]);
        }
        if(m_proxyVertices)
        {
            for(const auto& v:colliders.bind)m_bind.insert(m_bind.end(),{v.x,v.y,v.z});
            for(const auto& face:colliders.faces)
            {
                for(unsigned v:face)m_faces.push_back(uint32_t(m_renderVertices+v));
                m_groups.push_back(0);
                m_charts.push_back(0);
            }
        }
#endif
    }

    void ResetHistory()
    {
#if CRY_PLATFORM_WINDOWS
        // A seek, visibility change or new draped starting pose is a new
        // simulation history. Do not sweep a body from an unrelated old
        // reference pose through the currently dressed character.
        m_actor.reset();m_attempted=false;m_hasResult=false;m_solved=false;m_stats={};
        m_animated.clear();m_request.clear();m_corrected.clear();
#endif
    }

    bool Advance(const Points& animated,float gap,bool preview,float timeStep,const ClothColliderGeometry& colliders,Points& corrected)
    {
#if CRY_PLATFORM_WINDOWS
        // The interactive adaptive path has its own inexpensive constraints.
        // Exact IPC is the existing fixed-quality authoring/capture path.
        // Avoid blocking the rendering thread on a high-resolution Newton solve.
        if(preview)
        {
            if(m_attempted)ResetHistory();
            return false;
        }
        if(m_renderVertices!=animated.size() || (m_proxyVertices && colliders.pose.size()!=m_proxyVertices) || m_groups.empty())return false;
        // Static pose/preset editing may jump the entire skeleton. Re-drape
        // a reconstructed compatibility asset for that explicit static
        // change. Time-stepped animation must traverse CCD substeps instead.
        if(timeStep<=0.f && m_actor && m_stats.reconstructed && m_hasResult && IsPoseJump(animated,colliders))
        {
            ResetHistory();
            CryLogAlways("[CryClothIPC] static pose discontinuity, preparing new draped asset");
        }
        const auto& api=GetApi();
        if(!m_attempted)
        {
            m_attempted=true;
            if(!api.valid)
            {
                CryLogAlways("[CryClothIPC] native Windows cloth solver unavailable");
                return false;
            }
            Pack(animated,m_animated);
            if(m_proxyVertices)for(const auto& v:colliders.pose)m_animated.insert(m_animated.end(),{v.x,v.y,v.z});
            CryClothIPCActorMesh mesh;
            mesh.vertexCount=unsigned(m_animated.size()/3);mesh.triangleCount=unsigned(m_groups.size());
            mesh.bind=m_bind.data();mesh.initial=m_animated.data();
            mesh.triangles=m_faces.data();mesh.triangleGroups=m_groups.data();
            mesh.triangleCharts=m_charts.data();
            if(m_proxyVertices)
            {
                mesh.capsules=colliders.capsules.data();mesh.capsuleCount=unsigned(colliders.capsules.size());
                mesh.pinnedRenderVertices=m_pinnedRender.data();
            }
            CryClothIPCParameters parameters;
            parameters.activationDistance=max(.0015f,gap*4.f);
            parameters.iterations=20u;
            parameters.substeps=32u;
            parameters.gravity=-9.81f;
            parameters.projectAnimationTargets=1;
            m_actor.reset(api.create(&mesh,&parameters,&m_stats));
            CryLogAlways("[CryClothIPC] prepare status=%u reconstructed=%u draped=%u garments=%u explicitBody=%u physicalVertices=%u physicalFaces=%u dynamic=%u spacingMM=%.3f bindingMM=%.3f bindingP95MM=%.3f bound=%u unbound=%u",
                m_stats.solver.status,m_stats.reconstructed,m_stats.initializedFromPose,m_stats.garmentGroups,m_stats.explicitBody,
                m_stats.physicalVertices,m_stats.physicalFaces,m_stats.physicalDynamicVertices,m_stats.spacing*1000.f,m_stats.maxRenderBindingDistance*1000.f,
                m_stats.renderBindingP95*1000.f,m_stats.boundRenderVertices,m_stats.unboundRenderVertices);
            if(m_actor)
            {
                CryClothIPCRenderSurfaceInfo info;
                if(api.copySurface(m_actor.get(),&info,nullptr,0,nullptr,0)==CryClothIPC_Ok)
                    CryLogAlways("[CryClothIPC] prepared surface faces=%u charts=%u/%u sourceP95MM=%.3f sourceMaxMM=%.3f",
                        info.faces,info.representedCharts,info.sourceCharts,info.sourceDistanceP95*1000.f,info.maxSourceDistance*1000.f);
            }
        }
        if(!m_actor)return false;
        Pack(animated,m_request);
        if(m_proxyVertices)for(const auto& v:colliders.pose)m_request.insert(m_request.end(),{v.x,v.y,v.z});
        if(!m_hasResult || m_request!=m_animated || timeStep>0.f)
        {
            m_animated.swap(m_request);m_corrected.resize(m_animated.size());
            const auto status=api.step(m_actor.get(),m_animated.data(),clamp_tpl(timeStep,0.f,.1f),m_corrected.data(),&m_stats);
            m_hasResult=true;m_solved=status==CryClothIPC_Ok;
        }
        if(!m_solved)return false;
        corrected.resize(animated.size());
        for(size_t i=0;i<corrected.size();++i)
            corrected[i]=Vec3(m_corrected[3*i],m_corrected[3*i+1],m_corrected[3*i+2]);
        return true;
#else
        return false;
#endif
    }

    bool Attempted() const
    {
#if CRY_PLATFORM_WINDOWS
        return m_attempted;
#else
        return false;
#endif
    }

    const CryClothIPCAssetStats& Stats() const
    {
#if CRY_PLATFORM_WINDOWS
        return m_stats;
#else
        static const CryClothIPCAssetStats stats;
        return stats;
#endif
    }
};
}
