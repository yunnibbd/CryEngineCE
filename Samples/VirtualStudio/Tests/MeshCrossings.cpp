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
// Independent visibility proxy at 1280x720. This only classifies intersection
// endpoints from the garment and body buffers. It never renders or stores color.
struct Front
{
    static constexpr int width=1280,height=720;
    std::vector<float> depth;
    std::vector<unsigned char> marked;
    float dx=0,dy=0;
    const float cs=cosf(DEG2RAD(1.f)),sn=sinf(DEG2RAD(1.f)),scale=360.f/tanf(DEG2RAD(19.f));
    unsigned first=0,last=0;
    int hits=0;
    std::vector<unsigned char> hidden;
    bool enabled=false;
    void start(bool alternate,int frame)
    {
        float t=float(frame)/36.f,s=sinf(gf_PI*t);
        dx=alternate?.28f*s*s:0.f;dy=alternate?.12f*sinf(2*gf_PI*t):-.32f*t;
        depth.assign(width*height,0.f);
        marked.assign(width*height,0);
        hits=0;
    }
    Vec3 project(Vec3 p) const
    {
        float z=p.z-1.06f,y=p.y+dy;
        float inv=1.f/(2.94f+y*cs-z*sn);
        return Vec3(width*.5f+scale*(p.x+dx)*inv,height*.5f-scale*(y*sn+z*cs)*inv,inv);
    }
    void raster(const Audit& m,bool omit)
    {
        std::vector<Vec3> v;
        for(auto p:m.bvh.x)v.push_back(project(p));
        for(size_t i=0;i<m.idx.size();i+=3)
        {
            if(omit && i>=first && i<last)continue;
            Vec3 a=v[m.idx[i]],b=v[m.idx[i+1]],c=v[m.idx[i+2]];
            int x0=max(0,int(floorf(min(a.x,min(b.x,c.x))))),x1=min(width-1,int(ceilf(max(a.x,max(b.x,c.x)))));
            int y0=max(0,int(floorf(min(a.y,min(b.y,c.y))))),y1=min(height-1,int(ceilf(max(a.y,max(b.y,c.y)))));
            b-=a;c-=a;
            float area=b.x*c.y-b.y*c.x;
            if(fabsf(area)<1.e-8f)continue;
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                float h=x+.5f-a.x,k=y+.5f-a.y;
                float u=(h*c.y-k*c.x)/area,w=(k*b.x-h*b.y)/area;
                if(u>=0 && w>=0 && u+w<=1){
                    float& d=depth[y*width+x];
                    d=max(d,a.z+b.z*u+c.z*w);
                }
            }
        }
    }
    void mark(Vec3 p)
    {
        Vec3 q=project(p);
        if(q.x<0||q.y<0||q.x>=width||q.y>=height)return;
        int k=int(q.y)*width+int(q.x);
        if(!marked[k] && depth[k]>0 && fabsf(1/depth[k]-1/q.z)<.002f){
            marked[k]=1;++hits;
        }
    }
} front;
// Independent open-interval test. Touch, coplanar overlaps and shared edges
// do not count. No clearance distance or solver contact margin is used.
static bool pierce(const Vec3 a[],const Vec3 b[],bool visible)
{
    const Vec3 e=b[1]-b[0],f=b[2]-b[0],n=e.Cross(f);
    bool result=false;
    float h[3];
    for(int i=0;i<3;++i)h[i]=n.Dot(a[i]-b[0]);
    for(int i=0;i<3;++i){
        int j=(i+1)%3;
        if(h[i]*h[j]>=0)continue;
        Vec3 p=a[i]-b[0]+(a[j]-a[i])*(h[i]/(h[i]-h[j]));
        float u=n.Dot(p.Cross(f)),v=n.Dot(e.Cross(p)),area=n.GetLengthSquared();
        if(u>area*1.e-6f&&v>area*1.e-6f&&u+v<area*.999999f){
            result=true;if(visible)front.mark(b[0]+p);
        }
    }
    return result;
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
        bool visible=front.enabled&&!same&&!front.hidden[y.a[0]];
        bool a0=pierce(U,V,visible),a1=pierce(V,U,visible);
        hits+=int(a0||a1);
    }
    return hits;
}
int main(int argc,char**argv)
{
    if((argc!=3 && argc!=6) || strlen(argv[1])>450 || strlen(argv[2])>450)
    {
        fprintf(stderr,"Usage: MeshCrossings.exe <mesh-folder> <fabric_bench-capture-folder> [alternate nodrawFirstIndex nodrawIndexCount]\n");
        return 1;
    }
    // Same order as fabric_bench.py. Each case has one reset then 36 poses.
    // The suit trousers share their frame sequence with the upper garment.
    const char* names[]={"vs_blazer","outfit02","outfit11","outfit05","outfit17","vs_suitpants"};
    front.enabled=argc==6;
    printf(front.enabled?"mesh,frame,self,body,front_pixels\n":"mesh,frame,self,body\n");
    for(int i=0;i<6;++i)
    {
        int s=2+(i%5)*37;
        Audit top,body;top.load(argv[1],names[i]);body.load(argv[1],i==0||i==5?"vs_coveredbody":"vs_liner");
        Audit other;
        bool suit=i==0||i==5;
        if(front.enabled && suit)other.load(argv[1],names[5-i]);
        for(int j=1;j<=36;++j)
        {
            top.frame(argv[2],s+j,i==5?2:1);body.frame(argv[2],s+j,0);
            if(front.enabled)
            {
                front.start(atoi(argv[3])!=0,j);
                front.first=unsigned(atoi(argv[4]));front.last=front.first+unsigned(atoi(argv[5]));
                if(front.last>body.idx.size())exit(10);
                front.hidden.assign(body.mesh.vertices,0);
                if(suit)for(unsigned k=front.first;k<front.last;k++)front.hidden[body.idx[k]]=1;
                front.raster(top,false);front.raster(body,suit);
                if(suit){other.frame(argv[2],s+j,i==0?2:1);front.raster(other,false);}
            }
            int self=visit(top,top,0,0),cross=visit(top,body,0,0);
            printf("%s,%d,%d,%d",names[i],j,self,cross);
            if(front.enabled)printf(",%d",front.hits);
            printf("\n");
        }
        fflush(stdout);
    }
}
