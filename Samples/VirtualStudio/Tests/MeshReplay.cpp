// Read-only contact audit on recorded, clothed LOD0 surfaces. No renderer dependency.
#include <CryCore/Project/CryModuleDefs.h>
#define eCryModule eCryM_EnginePlugin
#include <CryCore/Platform/platform.h>
#include <CryCore/Platform/CryWindows.h>
#include <CryMath/Cry_Math.h>
#include <CryAnimation/IVertexAnimation.h>
// Re-evaluate exactly the same animation samples with live-preview quality.
// The V5 include directory is the source snapshot from the baseline build.
#include "MeshDynamics.h"
#if !defined(STUDIO_BASELINE)
#include "../Code/StudioComputeAdapter.inl"
#endif
using namespace StudioMesh;
static bool live=true;

static bool run(const char* assets,const char* sample,const char* out,const char* name,unsigned start,unsigned slot)
{
    Simulation sim;
    auto& m=sim.model;
    char path[768];
    sprintf_s(path,"%s/%s.vsm",assets,name);
    FILE* src=fopen(path,"rb");
    if(!src)return false;
    fseek(src,0,SEEK_END);
    long bytes=ftell(src);
    rewind(src);
    if(bytes<=0||bytes>16*1024*1024)return false;
    std::vector<unsigned char> raw(bytes);
    if(fread(raw.data(),1,bytes,src)!=bytes)return false;
    fclose(src);
    if(!m.load(raw.data(),unsigned(bytes)))return false;
    sim.input.resize(m.vertices);
    std::vector<unsigned> idx(m.triangles*3);
#if !defined(STUDIO_BASELINE)
    GpuAdapter gpu;
#endif
    for(unsigned j=0;j<37;j++)
    {
        unsigned id=start+j;
        sprintf_s(path,"%s/%03u-%u.bin",sample,id,slot);
        src=fopen(path,"rb");
        Frame f;
        static_assert(offsetof(Frame,material)==148,"unexpected capture layout");
        if(!src||fread(&f,1,148,src)!=148||f.seq!=id)return false;
        if(fread(sim.input.data(),12,m.vertices,src)!=m.vertices||fseek(src,12*m.vertices,SEEK_CUR))return false;
        if(fread(idx.data(),4,idx.size(),src)!=idx.size()||fgetc(src)!=EOF)return false;
        fclose(src);
        for(auto i:idx)if(i>=m.vertices)return false;
        f.preview=live?1:0;
#if defined(STUDIO_BASELINE)
        sim.advance(f,idx.data());
#else
        f.gpu=1;f.layered=1;
        Telemetry status;
        auto evaluate=[&](Simulation& p,int steps,bool reset){
            return gpu.solve(p,f,idx.data(),steps,reset,status);
        };
        sim.advanceImpl(f,idx.data(),evaluate);
        if(gpu.state!=1)return false;
#endif
        if(sim.st.finite<=0||sim.st.inverted||sim.output.size()!=m.vertices)return false;
        sprintf_s(path,"%s/%03u-%u.bin",out,id,slot);
        FILE* fp=fopen(path,"wb");
        if(!fp)return false;
        fwrite(&f,1,148,fp);
        fwrite(sim.input.data(),12,m.vertices,fp);
        fwrite(sim.output.data(),12,m.vertices,fp);
        fwrite(idx.data(),4,idx.size(),fp);
        if(ferror(fp)||fclose(fp))return false;
    }
#if !defined(STUDIO_BASELINE)
    gpu.clear();
#endif
    return true;
}
int main(int argc,char**argv)
{
    if(argc==5 && !strcmp(argv[4],"--fixed"))live=false;
    if((argc!=4 && live)||strlen(argv[1])>680||strlen(argv[2])>680||strlen(argv[3])>680||!_stricmp(argv[2],argv[3]))return 1;
    const char* names[]={"vs_blazer","outfit02","outfit11","outfit05","outfit17"};
    for(int i=0;i<5;i++)
    {
        if(!run(argv[1],argv[2],argv[3],i?"vs_liner":"vs_coveredbody",2+37*i,0))return 2;
        if(!run(argv[1],argv[2],argv[3],names[i],2+37*i,1))return 3;
    }
    return run(argv[1],argv[2],argv[3],"vs_suitpants",2,2)?0:4;
}
