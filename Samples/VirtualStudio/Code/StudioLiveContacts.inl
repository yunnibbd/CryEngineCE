#pragma once

#include <map>

namespace StudioMesh
{
// Import formats identify layers at the material/part boundary. The derived
// sidecar never changes the source topology, UVs or authored material roles.
class ImportedSurfaceContacts
{
    struct Chunk
    {
        unsigned slot;
        std::vector<Contacts::Face> faces;
    };
    struct Layer
    {
        std::vector<Chunk> chunks;
        std::vector<Contacts::Face> faces;
        Contacts::TriangleSurface surface;
        std::vector<unsigned> vertices;
        unsigned role=0;
    };
    std::vector<unsigned> m_roles;
    std::map<unsigned,Layer> m_layers;
    std::vector<unsigned char> m_visible;
    Points m_previous;
    bool m_ready=false;
public:
    void ResetHistory(){m_previous.clear();}

    bool Read(ICryPak& fs,const string& key,unsigned slots)
    {
        stack_string file;
        file.Format("objects/studio/imports/%.32s.vsc",key.c_str());
        FILE* fp=fs.FOpen(file.c_str(),"rb");
        if(!fp)return false; // Old pre-generated scenes can still use their authored contact patches.
        unsigned header[2]={};
        bool valid=fs.FGetSize(fp)==sizeof(header)+sizeof(unsigned)*slots &&
            fs.FReadRaw(header,1,sizeof(header),fp)==sizeof(header) &&
            header[0]==0x31435356 && header[1]==slots;
        if(valid)
        {
            m_roles.resize(slots);
            valid=fs.FReadRaw(m_roles.data(),sizeof(unsigned),slots,fp)==slots;
            for(unsigned role:m_roles)
                if(role && (!(role>>16) || (role>>16)>5))valid=false;
        }
        fs.FClose(fp);
        if(!valid)m_roles.clear();
        return valid;
    }

    template<class Corner>
    void AddPage(unsigned slot,const std::vector<Corner>& corners,const std::vector<unsigned>& indices)
    {
        if(slot>=m_roles.size() || !m_roles[slot])return;
        auto& layer=m_layers[m_roles[slot]];
        layer.role=m_roles[slot]>>16;
        Chunk chunk;chunk.slot=slot;
        chunk.faces.reserve(indices.size()/3);
        for(unsigned k=0;k<indices.size();k+=3)
            chunk.faces.push_back({corners[indices[k]].index,corners[indices[k+1]].index,corners[indices[k+2]].index});
        layer.chunks.push_back(std::move(chunk));
    }

    template<class Material>
    bool Prepare(const std::vector<Material>& materials,unsigned vertices)
    {
        std::vector<unsigned char> visible(materials.size());
        for(unsigned i=0;i<materials.size();++i)visible[i]=materials[i].show>.5f;
        if(m_ready && visible==m_visible)return false;
        m_visible=visible;m_ready=true;
        m_previous.clear();
        for(auto& kv:m_layers)
        {
            auto& layer=kv.second;
            layer.faces.clear();
            for(const auto& chunk:layer.chunks)
            {
                // The physical body may have an authored Nodraw region.
                // Visibility of a garment or hair group is respected.
                if(layer.role!=1 && !visible[chunk.slot])continue;
                layer.faces.insert(layer.faces.end(),chunk.faces.begin(),chunk.faces.end());
            }
            layer.surface.SetTopology(vertices,layer.faces);
            layer.vertices.clear();
            for(const auto& f:layer.faces)
                for(unsigned v:f)layer.vertices.push_back(v);
            std::sort(layer.vertices.begin(),layer.vertices.end());
            layer.vertices.erase(std::unique(layer.vertices.begin(),layer.vertices.end()),layer.vertices.end());
        }
        return true;
    }

    template<class Vertex,class Material>
    void Apply(std::vector<Vertex>& deformed,const std::vector<Vertex>& rest,
               const std::vector<Material>& materials,unsigned seq,float clearance,
               bool enabled,bool reset,bool auditOnly,ContactTelemetry* feedback)
    {
        if(feedback)for(unsigned i=0;i<4;++i)feedback[i]={};
        if(!enabled || m_layers.empty())
        {
            m_previous.clear();
            return;
        }
        reset |= Prepare(materials,unsigned(deformed.size()));
        if(reset)m_previous.clear();
        Points positions(deformed.size());
        for(unsigned i=0;i<positions.size();++i)positions[i]=deformed[i].p;
        const Points initial=positions;
        std::vector<float> mass(positions.size(),0.f);
        std::vector<unsigned char> fixed(positions.size(),0);
        std::vector<Layer*> colliders;
        const bool continuous=m_previous.size()==positions.size();
        for(auto& kv:m_layers)
        {
            auto& layer=kv.second;
            if(layer.faces.empty())continue;
            const unsigned role=layer.role;
            if(role!=1)
            {
                float hairTop=-1.e6f;
                if(role==5)
                    for(unsigned i:layer.vertices)hairTop=max(hairTop,rest[i].p.z);
                std::fill(mass.begin(),mass.end(),0.f);
                AABB bounds(AABB::RESET);
                for(unsigned i:layer.vertices)
                {
                    bounds.Add(positions[i]);
                    if(fixed[i])continue;
                    mass[i]=role==5?clamp_tpl((hairTop-.055f-rest[i].p.z)/.065f,0.f,1.f):1.f;
                }
                std::vector<Contacts::Face> movable;
                movable.reserve(layer.faces.size());
                for(const auto& f:layer.faces)
                    if(mass[f[0]]+mass[f[1]]+mass[f[2]]>0.f)movable.push_back(f);
                const unsigned slot=role==5?3:role==2?2:1;
                ContactTelemetry scratch;
                auto& report=feedback?feedback[slot]:scratch;
                report.seq=seq;
                ContactTelemetry layerReport;
                const Points beforeLayer=positions;
                std::vector<Layer*> tested;
                for(size_t i=0;i<colliders.size();++i)
                {
                    auto& collider=*colliders[i];
                    const unsigned mask=1u<<min(unsigned(i),31u);
                    layerReport.expected|=mask;
                    // Even a disjoint source is a successfully checked same-pose collider.
                    layerReport.resolved|=mask;
                    Contacts::RepairSettings settings;
                    settings.clearance=.00015f+.00045f*clearance;
                    settings.searchRadius=role==5?.013f:.011f;
                    settings.maxCorrection=role==5?.018f:.012f;
                    settings.outward=collider.role==1;
                    settings.sharedIndices=true;
                    settings.passes=auditOnly?0:1;
                    if(auditOnly)settings.maxCorrection=0.f;
                    if(!collider.surface.Overlaps(bounds,settings.searchRadius+settings.maxCorrection))continue;
                    const auto result=Contacts::Repair::Apply(collider.surface,positions,movable,{},mass,
                        settings,continuous?&m_previous:nullptr,ContactBatches());
                    AddContactTelemetry(layerReport,result);
                    tested.push_back(&collider);
                }
                if(tested.size()>1)
                {
                    unsigned before=0,after=0;
                    layerReport.correctionMM=0.f;
                    for(unsigned v:layer.vertices)
                    {
                        Vec3 delta=positions[v]-beforeLayer[v];
                        delta.ClampLength(role==5?.025f:.020f);
                        positions[v]=beforeLayer[v]+delta;
                        layerReport.correctionMM=max(layerReport.correctionMM,1000.f*delta.GetLength());
                    }
                    for(auto* collider:tested)
                    {
                        before+=Contacts::Repair::CountCrossings(collider->surface,beforeLayer,movable,{},true,ContactBatches());
                        after+=Contacts::Repair::CountCrossings(collider->surface,positions,movable,{},true,ContactBatches());
                    }
                    // Preserve the previous pose if satisfying one layer has
                    // produced more actual crossings against all earlier layers.
                    if(after>before)
                    {
                        positions=beforeLayer;
                        after=before;
                        layerReport.afterMM=layerReport.beforeMM;
                        layerReport.correctionMM=0.f;
                    }
                    layerReport.crossingsBefore=before;
                    layerReport.crossingsAfter=after;
                }
                report.expected|=layerReport.expected;report.resolved|=layerReport.resolved;
                report.crossingsBefore+=layerReport.crossingsBefore;report.crossingsAfter+=layerReport.crossingsAfter;
                report.points+=layerReport.points;report.swept+=layerReport.swept;
                report.beforeMM=max(report.beforeMM,layerReport.beforeMM);
                report.afterMM=max(report.afterMM,layerReport.afterMM);
                report.correctionMM=max(report.correctionMM,layerReport.correctionMM);
            }
            // Subsequent outer layers use the corrected, current body/fabric.
            if(role!=5 && layer.surface.Refit(positions,continuous,reset))
                colliders.push_back(&layer);
            for(unsigned i:layer.vertices)fixed[i]=1;
        }
        if(!auditOnly)
        {
            // Keep authored shading normals on untouched geometry. On the
            // moved panels, transport them by the local face normal change.
            Points normalDelta(positions.size(),Vec3(ZERO));
            std::vector<float> areas(positions.size(),0.f);
            for(const auto& kv:m_layers)
            {
                const auto& layer=kv.second;
                if(layer.role==1)continue;
                for(const auto& f:layer.faces)
                {
                    if(positions[f[0]]==initial[f[0]] && positions[f[1]]==initial[f[1]] &&
                        positions[f[2]]==initial[f[2]])continue;
                    Vec3 from,to;
                    if(!Contacts::TriangleNormal(initial[f[0]],initial[f[1]],initial[f[2]],from) ||
                        !Contacts::TriangleNormal(positions[f[0]],positions[f[1]],positions[f[2]],to))continue;
                    const float area=(initial[f[1]]-initial[f[0]]).Cross(initial[f[2]]-initial[f[0]]).GetLength();
                    for(unsigned i:f){normalDelta[i]+=(to-from)*area;areas[i]+=area;}
                }
            }
            for(unsigned i=0;i<positions.size();++i)
            {
                deformed[i].p=positions[i];
                if(areas[i]>1.e-14f)
                    deformed[i].n=(deformed[i].n+normalDelta[i]/areas[i]).GetNormalizedSafe(deformed[i].n);
            }
        }
        m_previous=std::move(positions);
    }
};
}
