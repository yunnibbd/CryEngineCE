#pragma once
#include "StudioCompute.h"
namespace StudioMesh
{
// Each slot has its own topology, node history and host readback. No renderer resources escape.
struct GpuAdapter
{
    using U=StudioGpu::U;
    using V=StudioGpu::V;
    static V pack(Vec3 p,float w=1){return {p.x,p.y,p.z,w};}
    static StudioGpu::Run entry()
    {
        static StudioGpu::Run dispatch=[]()->StudioGpu::Run{
            wchar_t path[1024];
            DWORD n=GetModuleFileNameW(nullptr,path,1024);
            if(!n||n>=994)return nullptr;
            while(n && path[n-1]!=L'\\' && path[n-1]!=L'/')--n;
            if(!n)return nullptr;
            wcscpy_s(path+n,1024-n,L"StudioCompute.dll");
            // Keep the private module resident until process exit. Workers can be outstanding at teardown.
            HMODULE dll=LoadLibraryW(path);
            return dll?reinterpret_cast<StudioGpu::Run>(GetProcAddress(dll,"StudioCompute6")):nullptr;
        }();
        return dispatch;
    }
    void* handle=nullptr;
    unsigned epoch=0,triCount=0;
    int state=0;
    std::vector<unsigned> repr,packed;
    std::vector<V> input,bind;
    std::vector<U> limits,links;
    Points motion;
    void clear()
    {
        if(handle)entry()(StudioGpu::Api,&handle,nullptr);
        epoch=0;state=0;triCount=0;
    }
    template<class Index> void prepare(const Model& m,const Frame& f,const Index* idx)
    {
        unsigned n=m.kind==3?m.nodes*11:m.nodes;
        input.resize(n);motion.resize(n);packed.resize(n);
        bind.assign(n,V{});limits.assign(n,U{});
        repr.resize(m.kind==3?2*n:n);
        std::vector<std::vector<U>> lists(n);
        links.clear();triCount=0;
        if(m.kind==1)
        {
            for(unsigned j=0;j<n;j++)bind[j]=pack(m.bind[j],Solid::sample(m.bind[j],f.material).follow);
            for(auto& t:m.cells)for(int j=0;j<4;j++)
                lists[t[j]].push_back({t[(j+1)%4],t[(j+2)%4],t[(j+3)%4],0});
        }
        else
        {
            for(unsigned i=0;i<m.vertices;i++)repr[m.remap[i]]=i;
            if(m.kind==2)
            {
                for(unsigned k=0;k<m.triangles;k++)
                {
                    unsigned t[3];
                    for(int j=0;j<3;j++)t[j]=m.remap[idx[k*3+j]];
                    if(!m.fabric[t[0]]||t[0]==t[1]||t[1]==t[2]||t[0]==t[2])continue;
                    links.push_back({t[0],t[1],t[2],0});
                    for(int j=0;j<3;j++)lists[t[j]].push_back({t[(j+1)%3],0,0,0});
                }
                triCount=unsigned(links.size());
            }
        }
        for(unsigned j=0;j<n;j++)
        {
            limits[j].x=unsigned(links.size());
            links.insert(links.end(),lists[j].begin(),lists[j].end());
            limits[j].y=unsigned(links.size());limits[j].z=j;
        }
        if(links.empty())links.push_back(U{});
    }
    template<class Index> bool solve(Simulation& sim,const Frame& f,const Index* idx,int steps,bool reset,Telemetry& out)
    {
        auto& m=sim.model;
        auto& s=sim.st;
        if(!entry()){state=-1;return false;}
        if(state<0 && epoch==f.epoch)return false;
        if(epoch!=f.epoch||!handle){clear();epoch=f.epoch;prepare(m,f,idx);reset=true;}
        const unsigned n=unsigned(input.size());
        if(m.kind==1)
        {
            for(unsigned i=0;i<n;i++)
            {
                Vec3 p=ZERO;
                for(auto j:m.samples[i])p+=sim.input[j]*.25f;
                input[i]=pack(p+f.root);
            }
        }
        else if(m.kind==2)
        {
            for(unsigned i=0;i<n;i++)input[i]=pack(sim.input[repr[i]]+f.root,m.fabric[i]?1.f:0.f);
        }
        else
        {
            for(unsigned i=0;i<n;i++)
                input[i]=pack((sim.input[repr[2*i]]+sim.input[repr[2*i+1]])*.5f+f.root);
            if(!handle)
            {
                // Bind adjacent roots in the same spatial neighbourhood once, keeping separate strand histories.
                std::vector<unsigned> order(m.nodes);
                for(unsigned i=0;i<m.nodes;i++)order[i]=i;
                std::sort(order.begin(),order.end(),[&](unsigned i,unsigned j){return input[i*11].x<input[j*11].x;});
                for(int k=0;k<int(m.nodes);k++)
                {
                    unsigned a=order[k],b=a;float best=.0004f;
                    for(int j=max(k-32,0);j<min(k+33,int(m.nodes));j++)if(j!=k)
                    {
                        auto p=input[11*a],q=input[11*order[j]];
                        float d=Vec3(p.x-q.x,p.y-q.y,p.z-q.z).GetLengthSquared();
                        if(d<best){best=d;b=order[j];}
                    }
                    for(int j=0;j<11;j++)limits[11*a+j].z=11*b+j;
                }
            }
        }
        StudioGpu::Task task={};
        auto& p=task.params;
        p.count=n;p.kind=m.kind;p.steps=steps;p.reset=reset?1:0;
        p.bounce=f.bounce;p.drag=m.kind==2?f.friction:f.damping;p.strength=f.strength;
        p.wind=pack(f.wind);p.gap=.00018f+.00088f*f.separation;
        p.faces=triCount;p.collisions=f.collision|(f.layered?4u:0u);p.reduced=f.preview;
        if(m.kind==3)
        {
            sim.hair.initProxies(f);
            for(int i=0;i<8;i++)
            {
                auto& proxy=sim.hair.body[i];
                p.limits[i*2]=pack(proxy.a+f.root,proxy.r);
                p.limits[i*2+1]=pack(proxy.axis,proxy.inv);
            }
        }
        task.goals=input.data();task.intervals=limits.data();task.bind=bind.data();task.links=links.data();
        task.linkCount=unsigned(links.size());task.packed=packed.data();
        state=entry()(StudioGpu::Api,&handle,&task);
        if(state<=0)return false;
        out.readBytes=float(n*4+20);out.swept=float(task.swept);out.contacts=float(task.contacts);
        const float unit=m.kind==3?.00023f:m.kind==2?.00004f:.000008f;
        for(unsigned i=0;i<n;i++)
        {
            unsigned v=packed[i];
            motion[i]=Vec3(float(int(v&1023)-512),float(int((v>>10)&1023)-512),float(int(v>>20)-512))*unit;
        }
        if(m.kind==1)
        {
            // Finish XPBD volume constraints on the compact lattice. Only node deltas cross the PCIe bus.
            if(reset)sim.solid.start(m,f.material);
            auto& sol=sim.solid;
            for(unsigned i=0;i<n;i++)
            {
                Vec3 offset=motion[i];
                if((f.collision&1) && fabsf(m.bind[i].x)<.205f && m.bind[i].z<1.45f)
                {
                    Vec3 base=Vec3(input[i].x,input[i].y,input[i].z)-f.root+offset,pt=base;
                    for(int a=0;a<6;a+=3)
                        if(capsule(pt,f.arms[a+1],f.arms[a+2],.046f,true)>0)++s.contacts;
                    Vec3 pressure=pt-base;
                    pressure.ClampLength(.018f);
                    offset+=pressure*(.56f*f.strength);
                }
                sol.x[i]=m.bind[i]+offset;
            }
            sol.project(m,f,s,H*steps,f.preview?2:4);
            for(unsigned j=0;j<m.elements;j++)
            {
                auto t=m.cells[j];auto& x=sol.x;
                float r=vol6(x[t[0]],x[t[1]],x[t[2]],x[t[3]])/sol.rest[j];
                s.after=max(s.after,100*fabsf(1-r));if(r<=0)s.inverted++;
            }
            if(s.inverted||s.after>5){state=-12;return false;}
            s.elements=float(m.elements);
            for(unsigned i=0;i<m.vertices;i++)
            {
                Vec3 d=ZERO;
                for(unsigned k=0;k<4;k++){
                    unsigned j=m.embedding[i][k];d+=(sol.x[j]-m.bind[j])*m.weights[i][k];
                }
                sim.output[i]=d*clamp_tpl((1.56f-sim.input[i].z)/.13f,0.f,1.f)*clamp_tpl((.69f-fabsf(sim.input[i].x))/.09f,0.f,1.f);
            }
        }
        else if(m.kind==3)
        {
            s.elements=float(m.nodes);s.before=task.depth;s.contacts=float(task.contacts);
            for(unsigned i=0;i<n;i++)if(i%11 && (f.collision&1))
            {
                Vec3 pt(input[i].x,input[i].y,input[i].z),end=pt+motion[i];
                for(int j=0;j<12;j++)if(sim.hair.project(f,end,true)<.00005f)break;
                s.after=max(s.after,sim.hair.project(f,end,false)*1000);
                motion[i]=end-pt;
            }
            for(unsigned i=0;i<m.vertices;i++)sim.output[i]=motion[m.remap[i]/2];
        }
        else
        {
            sim.cloth.run(m,f,sim.input,sim.output,idx,s,steps,reset,&motion);
            if(f.preview){s.before=max(s.before,task.depth);s.after=-1;s.contacts+=float(task.contacts);s.pairs+=float(task.tested);}
        }
        return true;
    }
};
}
