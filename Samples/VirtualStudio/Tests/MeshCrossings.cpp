// Read-only contact audit on recorded, clothed LOD0 surfaces. No renderer dependency.
#include <CryCore/Project/CryModuleDefs.h>
#define eCryModule eCryM_EnginePlugin
#include <CryCore/Platform/platform.h>
#include <CryCore/Platform/CryWindows.h>
#include <CryMath/Cry_Math.h>
#include <CryAnimation/IVertexAnimation.h>
#include "../Code/MeshDynamics.h"
using namespace StudioMesh;
struct Audit
{
    Model mesh;
    Cloth bvh;
    Points input,disp;
    std::vector<unsigned> idx, originalIndices;
    void load(const char* folder,const char* name)
    {
        char path[500];sprintf_s(path,"%s/%s.vsm",folder,name);
        FILE* fp=fopen(path,"rb");if(!fp)exit(2);
        fseek(fp,0,SEEK_END);long n=ftell(fp);rewind(fp);
        if(n<=0 || n>16*1024*1024)exit(3);
        std::vector<unsigned char>b(n);
        if(fread(b.data(),n,1,fp)!=1)exit(3);fclose(fp);
        if(!mesh.load(b.data(),unsigned(n)) || (mesh.kind!=1 && mesh.kind!=2))exit(4);
        idx.resize(mesh.triangles*3);
        input.resize(mesh.vertices);disp.resize(mesh.vertices);bvh.x.resize(mesh.vertices);
    }
    void frame(const char* samples,int seq,int part)
    {
        char path[500];sprintf_s(path,"%s/%03d-%d.bin",samples,seq,part);
        FILE* fp=fopen(path,"rb");if(!fp)exit(5);
        // Local QA fixture: 148-byte pose prefix followed by the skinned stream,
        // the correction, and 32-bit triangle indices. No application ABI lookup.
        unsigned prefix[37];
        if(fread(prefix,sizeof(prefix),1,fp)!=1 || prefix[0]!=unsigned(seq))exit(5);
        bool ok=fread(input.data(),12,mesh.vertices,fp)==mesh.vertices && fread(disp.data(),12,mesh.vertices,fp)==mesh.vertices &&
              fread(idx.data(),4,idx.size(),fp)==idx.size() && fgetc(fp)==EOF;
        fclose(fp);if(!ok)exit(6);
        for(unsigned i=0;i<mesh.vertices;++i)
        {
            bvh.x[i]=input[i]+disp[i];
            if(!bvh.x[i].IsValid())exit(8);
        }
        if(originalIndices.empty())originalIndices=idx;
        else if(originalIndices!=idx)exit(9);
        if(bvh.faces.empty())
        {
            for(unsigned i=0;i<mesh.triangles;++i)
            {
                Cloth::Face face;
                for(int j=0;j<3;++j){face.a[j]=idx[3*i+j];if(face.a[j]>=mesh.vertices)exit(7);}
                if(mesh.kind==2&&!mesh.fabric[mesh.remap[face.a[0]]])continue;
                bvh.ids.push_back(unsigned(bvh.faces.size()));bvh.faces.push_back(face);
            }
            bvh.bounds();bvh.build(0,int(bvh.faces.size()));
            std::vector<Cloth::Face> sorted;
            for(auto i:bvh.ids)sorted.push_back(bvh.faces[i]);
            bvh.faces.swap(sorted);
            for(unsigned i=0;i<bvh.ids.size();++i)bvh.ids[i]=i;
        }
        bvh.correct=true;bvh.bounds();bvh.refit();
    }
};
// Independent open-interval test. Touch, coplanar overlaps and shared edges
// do not count. No clearance distance or solver contact margin is used.
static bool pierce(const Vec3 a[],const Vec3 b[])
{
    const Vec3 e=b[1]-b[0],f=b[2]-b[0],n=e.Cross(f);
    float h[3];
    for(int i=0;i<3;++i)h[i]=n.Dot(a[i]-b[0]);
    for(int i=0;i<3;++i){
        int j=(i+1)%3;
        if(h[i]*h[j]>=0)continue;
        Vec3 p=a[i]-b[0]+(a[j]-a[i])*(h[i]/(h[i]-h[j]));
        float u=n.Dot(p.Cross(f)),v=n.Dot(e.Cross(p)),area=n.GetLengthSquared();
        if(u>area*1.e-6f&&v>area*1.e-6f&&u+v<area*.999999f)return true;
    }
    return false;
}
static int visit(const Audit& A,const Audit& B,int i,int j)
{
    const auto& a=A.bvh.tree[i];const auto& b=B.bvh.tree[j];
    if(!a.box.hit(b.box,0))return 0;
    bool same=&A==&B;
    if(same&&i==j&&a.left)return visit(A,B,a.left,a.left)+visit(A,B,a.right,a.right)+visit(A,B,a.left,a.right);
    if(a.left&&(!b.left||a.end-a.begin>=b.end-b.begin))return visit(A,B,a.left,j)+visit(A,B,a.right,j);
    if(b.left)return visit(A,B,i,b.left)+visit(A,B,i,b.right);
    int hits=0;
    for(int r=a.begin;r<a.end;++r)for(int s=same&&i==j?r+1:b.begin;s<b.end;++s)
    {
        const auto& x=A.bvh.faces[r];const auto& y=B.bvh.faces[s];
        if(!x.box.hit(y.box,0))continue;
        bool adjacent=false;
        if(same)for(unsigned k:x.a)for(unsigned l:y.a)if(A.mesh.remap[k]==B.mesh.remap[l])adjacent=true;
        if(adjacent)continue;
        Vec3 U[3],V[3];
        for(int k=0;k<3;++k){U[k]=A.bvh.x[x.a[k]];V[k]=B.bvh.x[y.a[k]];}
        hits+=int(pierce(U,V)||pierce(V,U));
    }
    return hits;
}
int main(int argc,char**argv)
{
    if(argc!=3 || strlen(argv[1])>450 || strlen(argv[2])>450)
    {
        fprintf(stderr,"Usage: MeshCrossings.exe <mesh-folder> <fabric_bench-capture-folder>\n");
        return 1;
    }
    // Same order as fabric_bench.py. Each case has one reset then 36 poses.
    // The suit trousers share their frame sequence with the upper garment.
    const char* names[]={"vs_blazer","outfit02","outfit11","outfit05","outfit17","vs_suitpants"};
    printf("mesh,frame,self,body\n");
    for(int i=0;i<6;++i)
    {
        int s=2+(i%5)*37;
        Audit top,body;top.load(argv[1],names[i]);body.load(argv[1],i==0||i==5?"vs_coveredbody":"vs_liner");
        for(int j=1;j<=36;++j)
        {
            top.frame(argv[2],s+j,i==5?2:1);body.frame(argv[2],s+j,0);
            printf("%s,%d,%d,%d\n",names[i],j,visit(top,top,0,0),visit(top,body,0,0));
        }
        fflush(stdout);
    }
}
