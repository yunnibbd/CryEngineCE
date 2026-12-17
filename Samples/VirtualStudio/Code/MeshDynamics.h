#pragma once
#include "DetailPacket.h"
#include <algorithm>
#include <vector>
#include <array>

namespace StudioMesh
{
// Fixed batches, deterministic accumulation. A worker only writes its own scratch list.
// The waiting vertex job participates as a worker and owns all memory until the join.
template<class Fn> void parallelJobs(int count,Fn fn)
{
    if(count<=1){fn(0);return;}
    struct Batch
    {
        Fn* fn;
        volatile LONG counter;
        int n;
        void consume()
        {
            int i;
            while((i=int(InterlockedIncrement(&counter)))<n)(*fn)(i);
        }
        static void CALLBACK start(PTP_CALLBACK_INSTANCE,void* context,PTP_WORK)
        {
            static_cast<Batch*>(context)->consume();
        }
    } batch{&fn,-1,count};
    PTP_WORK work=CreateThreadpoolWork(&Batch::start,&batch,nullptr);
    if(work)for(int k=1;k<min(count,6);++k)SubmitThreadpoolWork(work);
    batch.consume();
    if(work){WaitForThreadpoolWorkCallbacks(work,FALSE);CloseThreadpoolWork(work);}
}

using Points=std::vector<Vec3>;
using Quad=std::array<unsigned,4>;
using Weights=std::array<float,4>;
constexpr float H=1.f/120.f;

// Keep every force integration step, including in interactive previews.
// For a late preview frame group up to four substeps into one constraint
// solve. Offline sampling and the fixed-quality switch never group steps.
inline bool solveNow(const Frame& frame,int index,int steps)
{
    if(!frame.preview)return true;
    const int groups=(steps+3)/4;
    return ((index+1)*groups)/steps!=(index*groups)/steps;
}

struct Blob
{
    const unsigned char* bytes;
    size_t length;
    template<typename T> bool take(std::vector<T>& v,size_t n)
    {
        if (n>length/sizeof(T))return false;
        v.resize(n);
        memcpy(v.data(),bytes,n*sizeof(T));
        bytes+=n*sizeof(T);length-=n*sizeof(T);
        return true;
    }
};
struct Model
{
    unsigned kind=0,vertices=0,triangles=0,nodes=0,elements=0;
    Points bind;
    std::vector<Quad> samples,cells,embedding;
    std::vector<Weights> weights;
    std::vector<unsigned> remap;
    std::vector<unsigned char> fabric;
    // Optional list of {trim node, fabric anchor}. A trim strip follows
    // its substrate and does not push adjacent decorative strips apart.
    std::vector<std::array<unsigned,2>> followers;
    bool load(const void* data,unsigned n)
    {
        unsigned header[6];
        if (!data||n<sizeof(header))return false;
        memcpy(header,data,sizeof(header));
        if (header[0]!=0x34534456)return false;
        kind=header[1];vertices=header[2];triangles=header[3];nodes=header[4];elements=header[5];
        if (!nodes || !vertices || !triangles || vertices>100000 || nodes>100000 || triangles>300000 || elements>100000)return false;
        Blob b{(const unsigned char*)data+sizeof(header),n-sizeof(header)};
        if (kind==1)
        {
            if (!elements || !b.take(bind,nodes)||!b.take(samples,nodes)||!b.take(cells,elements)
                ||!b.take(embedding,vertices)||!b.take(weights,vertices))return false;
            for (const auto& cell:cells)
            {
                for(unsigned j:cell)if(j>=nodes)return false;
                const Vec3 o=bind[cell[0]];
                if(!(fabsf((bind[cell[1]]-o).Dot((bind[cell[2]]-o).Cross(bind[cell[3]]-o)))>1.e-12f))return false;
            }
            for (const auto& cell:embedding)for(unsigned j:cell)if(j>=nodes)return false;
            for (const auto& s:samples)for(unsigned j:s)if(j>=vertices)return false;
            for (const auto& p:bind)if(!p.IsValid()||p.GetLengthSquared()>100)return false;
            for(const auto& ws:weights)
            {
                float sum=0;
                for(float w:ws){if(!(w>=-.0001f && w<=1.0001f))return false;sum+=w;}
                if(fabsf(sum-1.f)>.0001f)return false;
            }
        }
        else if (kind==2||kind==3)
        {
            if (!b.take(remap,vertices))return false;
            if (kind==2&&!b.take(fabric,nodes))return false;
            followers.clear();
            if(kind==2 && b.length)
            {
                if(b.length>nodes*8ull || !b.take(followers,b.length/8))return false;
                std::vector<unsigned char> assigned(nodes,0);
                for(const auto& pair:followers)
                {
                    unsigned i=pair[0],j=pair[1];
                    if(i>=nodes||j>=nodes||fabric[i]||!fabric[j]||assigned[i])return false;
                    assigned[i]=1;
                }
            }
            const unsigned total=kind==2?nodes:nodes*22;
            if(total>vertices)return false;
            std::vector<unsigned> seen(total,0);
            for(unsigned i:remap){if(i>=total)return false;seen[i]++;}
            for(unsigned count:seen)if(!count)return false;
        }
        else return false;
        return b.length==0;
    }
};
inline Vec3 safeNormal(const Vec3& d){return d.GetNormalizedSafe(Vec3(0,0,1));}
inline float capsule(Vec3& p,const Vec3& a,const Vec3& b,float r,bool resolve)
{
    Vec3 edge=b-a;
    Vec3 d=p-a-edge*clamp_tpl((p-a).Dot(edge)/max(1.e-9f,edge.GetLengthSquared()),0.f,1.f);
    if (d.GetLengthSquared()>=r*r)return 0;
    const float h=r-d.GetLength();
    if(resolve)p+=safeNormal(d)*h;
    return h;
}
inline float vol6(const Vec3& a,const Vec3& b,const Vec3& c,const Vec3& d)
{
    return (b-a).Dot((c-a).Cross(d-a));
}

// A material-space tetrahedral lattice. Skeleton motion drives the nodal inertial load.
// The six signed-volume constraints per occupied voxel use the same diagonal as the embedding.
struct Solid
{
    Points x,v,prev,priorSpeed,goal,old;
    struct Edge {unsigned a,b;float len,stiffness,lambda;};
    struct Material {float follow,drag,density,shear,bulk;};
    std::vector<Material> materials;
    std::vector<float> invMass,bulk;
    // Coefficients are relative to the studio reference material, not
    // measured biomechanical constants. Blend zones in bind space.
    static Material sample(Vec3 p,unsigned mode)
    {
        if(mode==3)return {1,1,1,1,1};
        const float z=p.z,r=fabsf(p.x);
        const float arm=clamp_tpl((r-.16f)*8.f,0.f,1.f);
        const float thigh=clamp_tpl(1.f-fabsf(z-.793f)*4.1f,0.f,1.f);
        const float waist=clamp_tpl(1.f-fabsf(z-1.175f)*4.9f,0.f,1.f);
        const float joint=clamp_tpl(max(max(1-fabsf(z-.564f)*15,1-fabsf(z-.142f)*15),
                            max((1-fabsf(r-.43f)*18.f)*arm,(r-.57f)*10.f)),0.f,1.f);
        const float anchor=clamp_tpl(max(joint,(z-1.47f)*8.f),0.f,1.f);
        float firmness=clamp_tpl(.64f-.32f*waist-.29f*thigh-.17f*arm+.37f*anchor,0.f,1.f);
        if(mode==1)firmness*=.46f;
        if(mode==2)firmness=.53f+.47f*firmness;
        return {.60f+.97f*firmness+.55f*anchor,.78f+.49f*firmness,
                .86f+.24f*firmness,.31f+1.49f*firmness,.86f+.72f*firmness};
    }
    std::vector<Edge> edges;
    std::vector<float> rest,lambda;
    void start(const Model& m,unsigned mode)
    {
        x=m.bind;v.assign(x.size(),Vec3(ZERO));prev=v;priorSpeed=v;goal=v;old=v;
        rest.clear();edges.clear();
        invMass.assign(m.nodes,0);bulk.clear();
        materials.resize(m.nodes);
        for(unsigned i=0;i<m.nodes;++i)materials[i]=sample(m.bind[i],mode);
        std::vector<unsigned long long> unique;
        for (auto& t:m.cells)
        {
            rest.push_back(vol6(x[t[0]],x[t[1]],x[t[2]],x[t[3]]));
            float compressibility=0;
            for(auto i:t)
            {
                invMass[i]+=fabsf(rest.back())*materials[i].density/24.f;
                compressibility+=.25f/materials[i].bulk;
            }
            bulk.push_back(compressibility);
            for(int a=0;a<3;++a)for(int b=a+1;b<4;++b)
                unique.push_back((static_cast<unsigned long long>(min(t[a],t[b]))<<32)|max(t[a],t[b]));
        }
        // Lump volume to its four nodes. Normalize masses against a full
        // interior cell so boundary cells and stiffness scale consistently.
        const float full=fabsf(rest.front());
        for(auto& mass:invMass)mass=mode==3?1.f:clamp_tpl(full/max(mass,1.e-12f),.55f,3.f);
        std::sort(unique.begin(),unique.end());
        unique.erase(std::unique(unique.begin(),unique.end()),unique.end());
        for(auto key:unique)
        {
            unsigned a=unsigned(key>>32),b=unsigned(key);
            const float axial=fabsf(safeNormal(x[a]-x[b]).z);
            const float mod=.5f*(materials[a].shear+materials[b].shear);
            edges.push_back({a,b,(x[a]-x[b]).GetLength(),mod*(.84f+.33f*axial),0});
        }
    }
    // Both native and compute predictors share the same material model.
    void project(const Model& m,const Frame& f,Stats& st,float interval,int iterations)
    {
        const bool reference=f.material==3;
        lambda.assign(m.elements,0);
        const float alpha0=(1.e-12f+2.e-8f*(1.f-f.preserve))/(interval*interval);
        if(!reference)for(auto& e:edges)e.lambda=0;
        for(int it=0;it<iterations;++it)
        {
            // Project deviatoric strain early, finish with volume-only
            // passes to remove local compression without stiffening shear.
            if(reference||it==0||it==2)for(auto& e:edges)
            {
                const Vec3 d=x[e.a]-x[e.b];
                const float l=max(1.e-7f,d.GetLength());
                if(reference)
                {
                    const Vec3 k=d*((.05f+.13f*f.bounce)*(l-e.len)/l);
                    x[e.a]-=k;x[e.b]+=k;
                    continue;
                }
                const float w0=invMass[e.a],w1=invMass[e.b];
                const float strain=(l-e.len)/e.len;
                const float compliance=(.000065f+.00056f*(1.f-f.bounce))/
                    (interval*interval*e.stiffness*(1.f+55.f*strain*strain));
                const float dl=(e.len-l-compliance*e.lambda)/(w0+w1+compliance);
                e.lambda+=dl;
                const Vec3 k=d*(dl/l);
                x[e.a]+=k*w0;x[e.b]-=k*w1;
            }
            for(unsigned j=0;j<m.elements;++j)
            {
                const auto& t=m.cells[j];
                const Vec3 p=x[t[1]]-x[t[0]],q=x[t[2]]-x[t[0]],r=x[t[3]]-x[t[0]];
                const Vec3 b=q.Cross(r),c=r.Cross(p),d=p.Cross(q),a=-(b+c+d);
                const float C=p.Dot(b)-rest[j];
                if(!it)st.before=max(st.before,fabsf(C/rest[j])*100);
                const float w0=invMass[t[0]],w1=invMass[t[1]],w2=invMass[t[2]],w3=invMass[t[3]];
                const float den=w0*a.GetLengthSquared()+w1*b.GetLengthSquared()+w2*c.GetLengthSquared()+w3*d.GetLengthSquared();
                // Scale compliance with the fourth power of the voxel size.
                const float alpha=reference?alpha0:alpha0*bulk[j]*.043f;
                const float dl=(-C-alpha*lambda[j])/max(1.e-12f,den+alpha);
                lambda[j]+=dl;
                x[t[0]]+=a*(dl*w0);x[t[1]]+=b*(dl*w1);x[t[2]]+=c*(dl*w2);x[t[3]]+=d*(dl*w3);
            }
        }
    }
    void run(const Model& m,const Frame& f,const Points& input,Points& output,Stats& st,int steps,bool reset)
    {
        if(reset)start(m,f.material);
        st.elements=float(m.elements);
        for(unsigned i=0;i<m.nodes;++i)
        {
            Vec3 p=ZERO;
            for (unsigned j:m.samples[i])p+=input[j]*.25f;
            goal[i]=p+f.root;
            if(reset)prev[i]=goal[i];
        }
        const float drag=9.f+32.f*f.damping, spring=24.f+41.f*f.bounce;
        int begin=0;
        for(int n=0;n<steps;++n)
        {
            if(n==begin)old=x;
            for(unsigned i=0;i<m.nodes;++i)
            {
                Vec3 speed=(goal[i]-prev[i])/(H*steps);
                speed.ClampLength(4.f);
                const Vec3 inertial=speed-priorSpeed[i];
                priorSpeed[i]=speed;
                Vec3 pressure=ZERO;
                if((f.collision&1) && fabsf(m.bind[i].x)<.205f && m.bind[i].z<1.45f)
                {
                    Vec3 p=goal[i]-f.root;
                    for(int a=0;a<6;a+=3)
                        if(capsule(p,f.arms[a+1],f.arms[a+2],.046f,true)>0)++st.contacts;
                    pressure=p-(goal[i]-f.root);pressure.ClampLength(.018f);
                }
                const auto& mat=materials[i];
                v[i]=(v[i]+(m.bind[i]-x[i]+pressure*(.56f*f.strength))*(mat.follow*spring*spring*H)
                    -inertial*(.14f*f.strength))*expf(-H*drag*mat.drag);
                v[i].ClampLength(.85f);
                x[i]+=v[i]*H;
            }
            if(!solveNow(f,n,steps))continue;
            // Use the elapsed projection interval for both XPBD compliance and
            // recovered velocity. Dividing a grouped correction by H injects energy.
            const float interval=H*(n+1-begin);
            begin=n+1;
            project(m,f,st,interval,4);
            for(unsigned i=0;i<m.nodes;++i)
            {
                Vec3 u=x[i]-m.bind[i];u.ClampLength(.022f);
                x[i]=m.bind[i]+u;v[i]=(x[i]-old[i])/interval;
            }
        }
        prev=goal;
        for(unsigned j=0;j<m.elements;++j)
        {
            const auto& t=m.cells[j];
            float k=vol6(x[t[0]],x[t[1]],x[t[2]],x[t[3]])/rest[j];
            if(k<=0)++st.inverted;
            st.after=max(st.after,fabsf(k-1)*100);
        }
        for(unsigned i=0;i<m.vertices;++i)
        {
            Vec3 delta=ZERO;
            for(int k=0;k<4;++k)
            {
                unsigned j=m.embedding[i][k];
                delta+=(x[j]-m.bind[j])*m.weights[i][k];
            }
            // Hold eye, jaw and fingertip articulation rigidly to the authored pose.
            delta*=clamp_tpl((1.56f-input[i].z)/.13f,0.f,1.f)*clamp_tpl((.69f-fabsf(input[i].x))/.09f,0.f,1.f);
            output[i]=delta;
        }
    }
};


// Refit a BVH over the actual triangles after skinning. UV duplicates share a particle.
// Test both vertex/face and interior edge/edge contacts. An edge through a face
// needs its own test because none of the six vertices need be close to the other face.
struct Cloth
{
    struct Box
    {
        Vec3 lo;float zero1=0;
        Vec3 hi;float zero2=0;
        void set(Vec3 p){lo=hi=p;}
        void include(Vec3 p){lo.CheckMin(p);hi.CheckMax(p);}
        ILINE bool hit(const Box& other,float h) const
        {
            const auto d0=_mm_sub_ps(_mm_loadu_ps(&lo.x),_mm_loadu_ps(&other.hi.x));
            const auto d1=_mm_sub_ps(_mm_loadu_ps(&other.lo.x),_mm_loadu_ps(&hi.x));
            return (_mm_movemask_ps(_mm_cmpgt_ps(_mm_max_ps(d0,d1),_mm_set1_ps(h)))&7)==0;
        }
    };
    struct Node {Box box;int left=0,right=0,begin=0,end=0;bool dirty=true;};
    struct Face {unsigned a[3]; Box box;};
    std::vector<Node> tree;
    std::vector<Face> faces;
    std::vector<unsigned> ids,representative;
    std::vector<float> counts;
    Points x,velocity,last,goal,adds,sweepStart;
    bool sweep=false;
    unsigned sweptCount=0;
    std::vector<unsigned char> touched;
    float thickness=.0008f;
    bool correct=false;
    struct Hit {unsigned index;Vec3 delta;};
    struct Pair {int a,b;};
    struct Work
    {
        std::vector<Hit> hits;
        std::vector<Pair> repeat;
        std::array<std::vector<Pair>,16> nearby;
        unsigned sweeps=0;
        Stats stats;
        void add(unsigned i,Vec3 d){hits.push_back({i,d});}
    };
    static constexpr int Lanes=32;
    Work work[Lanes];
    unsigned refreshStep=0;
    std::vector<Pair> groups;
    void partition(int a,int b,int depth)
    {
        const Node& A=tree[a];const Node& B=tree[b];
        if(depth<=0||(!A.left&&!B.left)){groups.push_back({a,b});return;}
        if(a==b)
        {
            partition(A.left,A.left,depth-1);partition(A.right,A.right,depth-1);partition(A.left,A.right,depth-1);
        }
        else if(A.left && (!B.left||A.end-A.begin>=B.end-B.begin))
        {partition(A.left,b,depth-1);partition(A.right,b,depth-1);}
        else{partition(a,B.left,depth-1);partition(a,B.right,depth-1);}
    }
    int build(int begin,int end)
    {
        int at=int(tree.size());
        tree.emplace_back();
        tree[at].begin=begin;tree[at].end=end;
        if(end-begin>4)
        {
            Box centers;
            centers.set(faces[ids[begin]].box.lo);
            for(int i=begin;i<end;++i)centers.include(faces[ids[i]].box.lo);
            Vec3 span=centers.hi-centers.lo;
            int axis=span.x>span.y?0:1;
            if(span.z>span[axis])axis=2;
            int mid=(begin+end)/2;
            std::nth_element(ids.begin()+begin,ids.begin()+mid,ids.begin()+end,[&](unsigned a,unsigned b)
            {
                const Box& p=faces[a].box;const Box& q=faces[b].box;
                return p.lo[axis]+p.hi[axis]<q.lo[axis]+q.hi[axis];
            });
            int l=build(begin,mid),r=build(mid,end);
            tree[at].left=l;tree[at].right=r;
        }
        return at;
    }
    void bounds()
    {
        for(auto& f:faces)
        {
            f.box.set(x[f.a[0]]);
            f.box.include(x[f.a[1]]);f.box.include(x[f.a[2]]);
            if(sweep)for(unsigned i:f.a)f.box.include(sweepStart[i]);
        }
    }
    void refit()
    {
        for(int i=int(tree.size())-1;i>=0;--i)
        {
            auto& n=tree[i];
            if(n.left)
            {
                n.dirty=tree[n.left].dirty||tree[n.right].dirty;
                if(!n.dirty)continue;
                n.box=tree[n.left].box;
                n.box.include(tree[n.right].box.lo);n.box.include(tree[n.right].box.hi);
            }
            else
            {
                n.dirty=correct;
                for(int j=n.begin;!n.dirty && j<n.end;++j)
                {
                    auto* t=faces[j].a;
                    n.dirty=(touched[t[0]]|touched[t[1]]|touched[t[2]])!=0;
                }
                if(!n.dirty)continue;
                n.box=faces[ids[n.begin]].box;
                for(int j=n.begin+1;j<n.end;++j)
                {
                    auto& box=faces[ids[j]].box;
                    n.box.include(box.lo);n.box.include(box.hi);
                }
            }
        }
    }
    void impulse(Work& w,unsigned a,unsigned b,unsigned c,unsigned d,Vec3 normal,float depth,float w0,float w1,float w2,float w3)
    {
        Stats* stats=&w.stats;
        if(depth<=0)return;
        if(!correct){stats->after=max(stats->after,depth*1000);return;}
        stats->before=max(stats->before,depth*1000);
        ++stats->contacts;
        Vec3 p=normal*(min(.003f,depth)/(w0*w0+w1*w1+w2*w2+w3*w3));
        w.add(a,p*w0);w.add(b,p*w1);w.add(c,p*w2);w.add(d,p*w3);
    }
    // Measure the minimum exit distance of the two finite triangles, not
    // the distance to a far endpoint of a long edge that crosses a plane.
    void crossContact(Work& batch,const Face& a,const Face& b)
    {
        Stats* stats=&batch.stats;
        const Vec3 o=x[a.a[0]];
        Vec3 aa[3],bb[3],ea[3],eb[3];
        for(int j=0;j<3;++j){aa[j]=x[a.a[j]]-o;bb[j]=x[b.a[j]]-o;}
        for(int j=0;j<3;++j){ea[j]=aa[(j+1)%3]-aa[j];eb[j]=bb[(j+1)%3]-bb[j];}
        float dist=1.e10f;
        Vec3 dir=ZERO;
        auto axis=[&](Vec3 n)
        {
            float norm=n.GetLengthSquared();
            if(norm<1.e-19f)return;
            n*=1.f/sqrtf(norm);
            float p=aa[1].Dot(n),q=aa[2].Dot(n);
            float u=bb[0].Dot(n),v=bb[1].Dot(n),w=bb[2].Dot(n);
            float forward=max(u,max(v,w))-min(0.f,min(p,q));
            float back=max(0.f,max(p,q))-min(u,min(v,w));
            if(forward<dist){dist=forward;dir=n;}
            if(back<dist){dist=back;dir=-n;}
        };
        axis(ea[0].Cross(ea[1]));axis(eb[0].Cross(eb[1]));
        for(auto& e:ea)for(auto& z:eb)axis(e.Cross(z));
        if(dist<-1.e-6f||dist>=1.e9f)return;
        dist=max(0.f,dist)+thickness;
        if(!correct){stats->after=max(stats->after,1000*dist);return;}
        ++stats->contacts;
        stats->before=max(stats->before,dist*1000);
        const float boundary=min(aa[0].Dot(dir),min(aa[1].Dot(dir),aa[2].Dot(dir)))+.5f*dist;
        for(int k=0;k<3;++k)
        {
            const float x0=boundary-aa[k].Dot(dir),x1=bb[k].Dot(dir)-boundary+thickness;
            if(x0>0)batch.add(a.a[k],dir*min(x0,.008f));
            if(x1>0)batch.add(b.a[k],-dir*min(x1,.008f));
        }
    }
    bool against(Work& batch,const Face& source,const Face& target)
    {
        unsigned a=target.a[0],b=target.a[1],c=target.a[2];
        const Vec3 A=x[a],ab=x[b]-A,ac=x[c]-A,raw=ab.Cross(ac);
        const float sq=raw.GetLengthSquared();
        if(sq<1.e-18f)return false;
        const Vec3 normal=raw*(1.f/sqrtf(sq));
        const Vec3 U=ac.Cross(raw)/sq,V=raw.Cross(ab)/sq;
        float heights[3];
        for(int k=0;k<3;++k) heights[k]=normal.Dot(x[source.a[k]]-A);
        for(int k=0;k<3;++k)
        {
            int l=(k+1)%3;
            unsigned i=source.a[k];
            float h=heights[k],g=heights[l];
            bool crosses=h*g<0;
            if(fabsf(h)>=thickness&&!crosses)continue;
            Vec3 d=x[i]-A;
            float u=U.Dot(d),v=V.Dot(d);
            float sign=h<0?-1.f:1.f;
            if(u>=0&&v>=0&&u+v<=1&&fabsf(h)<thickness)
                impulse(batch,i,a,b,c,normal*sign,thickness-fabsf(h),1,u+v-1,-u,-v);
            if(!crosses)continue;
            d+=(x[source.a[l]]-x[i])*(h/(h-g));
            u=U.Dot(d);v=V.Dot(d);
            if(u<0||v<0||u+v>1)continue;
            return true;
        }
        return false;
    }
    // Vertex against a moving face. The scalar triple product is a cubic in
    // time. Split at both extrema so double crossings are not lost.
    static bool sweepPoint(const Vec3 o[4],const Vec3 e[4],float gap,Vec3& correction)
    {
        Vec3 a=o[1]-o[0],b=o[2]-o[0],c=o[3]-o[0];
        Vec3 p=e[1]-e[0]-a,q=e[2]-e[0]-b,r=e[3]-e[0]-c;
        Vec3 n0=a.Cross(b),n1=a.Cross(q)+p.Cross(b),n2=p.Cross(q);
        float d=n0.Dot(c),C=n0.Dot(r)+n1.Dot(c),B=n1.Dot(r)+n2.Dot(c),A=n2.Dot(r);
        float cut[4]={0,1};int size=2;
        auto add=[&](float t){if(t>0.f && t<1.f)cut[size++]=t;};
        if(fabsf(A)<1.e-15f){if(fabsf(B)>1.e-15f)add(-.5f*C/B);}
        else if(B*B>3*A*C)
        {
            float root=sqrtf(B*B-3*A*C);add((-B-root)/(3*A));add((-B+root)/(3*A));
        }
        for(int i=1;i<size;i++)for(int j=i;j>0&&cut[j]<cut[j-1];j--)std::swap(cut[j],cut[j-1]);
        auto eval=[&](float t){return ((A*t+B)*t+C)*t+d;};
        for(int i=1;i<size;i++){
            float l=cut[i-1],h=cut[i],v=eval(l);
            if(v*eval(h)>=0)continue;
            for(int j=0;j<12;j++){float m=(l+h)*.5f;if(v*eval(m)>0)l=m;else h=m;}
            float t=(l+h)*.5f;
            Vec3 u=a+p*t,w=b+q*t,m=c+r*t,n=u.Cross(w);
            float area=n.GetLengthSquared(),s=n.Dot(m.Cross(w)),g=n.Dot(u.Cross(m));
            if(area<=1.e-18f||s<=0||g<=0||s+g>=area)continue;
            n=(a+p).Cross(b+q).GetNormalizedSafe(n.GetNormalized());
            n*=v<0?-1.f:1.f;
            float delta=gap-n.Dot(c+r);
            if(delta<=0)continue;
            correction=n*min(delta,.020f);
            return true;
        }
        return false;
    }
    void sweepPair(Work& w,const Face& face,const Face& other)
    {
        Vec3 o[4],e[4],correction;
        for(int k=0;k<3;k++){o[k]=sweepStart[face.a[k]];e[k]=x[face.a[k]];}
        for(int k=0;k<3;k++){
            unsigned i=other.a[k];o[3]=sweepStart[i];e[3]=x[i];
            if(sweepPoint(o,e,thickness,correction)){
                w.add(i,correction);++w.stats.contacts;++w.sweeps;
            }
        }
    }
    void narrow(Work& batch,const Face& f,const Face& q)
    {
        Stats* stats=&batch.stats;
        if(!f.box.hit(q.box,thickness))return;
        for(unsigned a:f.a)for(unsigned b:q.a)if(a==b)return;
        if(sweep){sweepPair(batch,f,q);sweepPair(batch,q,f);}
        auto separate=[&](const Face& a,const Face& b)
        {
            const Vec3 orig=x[a.a[0]],dir=(x[a.a[1]]-orig).Cross(x[a.a[2]]-orig);
            float d0=dir.Dot(x[b.a[0]]-orig),d1=dir.Dot(x[b.a[1]]-orig),d2=dir.Dot(x[b.a[2]]-orig);
            float nearPlane=max(min(d0,min(d1,d2)),-max(d0,max(d1,d2)));
            return nearPlane>0 && nearPlane*nearPlane>thickness*thickness*dir.GetLengthSquared();
        };
        if(separate(f,q)||separate(q,f))return;
        if(correct)++stats->pairs;
        if(against(batch,f,q)||against(batch,q,f)){crossContact(batch,f,q);return;}
        for(int i=0;i<3;++i)
        {
            unsigned a=f.a[i],b=f.a[(i+1)%3];
            Vec3 u=x[b]-x[a];float A=u.Dot(u);
            for(int j=0;j<3;++j)
            {
                unsigned c=q.a[j],d=q.a[(j+1)%3];
                Vec3 v=x[d]-x[c],w=x[a]-x[c];
                float B=u.Dot(v),C=v.Dot(v),D=u.Dot(w),E=v.Dot(w);
                float den=A*C-B*B;
                if(den<1.e-16f)continue;
                float s=B*E-C*D,t=A*E-B*D;
                if(s<=0||s>=den||t<=0||t>=den)continue;
                s/=den;t/=den;
                Vec3 dist=w+u*s-v*t;
                float sq=dist.GetLengthSquared();
                if(sq>=thickness*thickness)continue;
                impulse(batch,a,b,c,d,sq>1.e-15f?safeNormal(dist):safeNormal(u.Cross(v)),thickness-sqrtf(sq),1-s,s,t-1,-t);
            }
        }
    }
    void visit(Work& batch,int i,int j)
    {
        const auto& a=tree[i];const auto& b=tree[j];
        if(!a.dirty&&!b.dirty)return;
        if(i!=j&&!a.box.hit(b.box,thickness))return;
        if(i==j && a.left)
        {
            visit(batch,a.left,a.left);visit(batch,a.right,a.right);visit(batch,a.left,a.right);return;
        }
        if(a.left && (!b.left||a.end-a.begin>=b.end-b.begin))
        {visit(batch,a.left,j);visit(batch,a.right,j);return;}
        if(b.left){visit(batch,i,b.left);visit(batch,i,b.right);return;}
        for(int p=a.begin;p<a.end;++p)
            for(int q=i==j?p+1:b.begin;q<b.end;++q)
            {
                const size_t old=batch.hits.size();
                narrow(batch,faces[ids[p]],faces[ids[q]]);
                if(old!=batch.hits.size())batch.repeat.push_back({int(ids[p]),int(ids[q])});
            }
    }
    template<class Index>
    void run(const Model& m,const Frame& f,const Points& input,Points& output,const Index* index,Stats& st,int steps,bool reset,const Points* computed=nullptr)
    {
        if(reset)
        {
            representative.resize(m.nodes);
            for(unsigned i=0;i<m.vertices;++i)representative[m.remap[i]]=i;
            faces.clear();tree.clear();ids.clear();groups.clear();
            refreshStep=0;
            for(unsigned i=0;i<m.triangles;++i)
            {
                Face face;
                for(int j=0;j<3;++j)face.a[j]=m.remap[index[3*i+j]];
                if(!m.fabric[face.a[0]])continue;
                if(face.a[0]==face.a[1]||face.a[1]==face.a[2]||face.a[2]==face.a[0])continue;
                ids.push_back(unsigned(faces.size()));faces.push_back(face);
            }
            x.resize(m.nodes);velocity.assign(m.nodes,Vec3(ZERO));last=x;goal=x;
        }
        if(faces.empty())return;
        sweptCount=0;sweep=false;
        bool continuous=!reset && f.layered && !computed && (f.collision&1);
        if(continuous)sweepStart=x;
        thickness=.00018f+.00088f*f.separation;
        if(f.layered && (!f.preview || computed))thickness*=1.32f;
        st.elements=float(faces.size());
        for(unsigned i=0;i<m.nodes;++i)
        {
            goal[i]=input[representative[i]]+f.root;
            if(reset)x[i]=last[i]=goal[i];
            if(!m.fabric[i]){x[i]=goal[i];continue;}
            if(computed)
            {
                // Warm-start only the contact correction, never the animation or inertial step.
                Vec3 shift=(*computed)[i];
                if(!reset && f.layered){
                    Vec3 carry=x[i]-last[i];
                    // Let the GPU predictor pull the shell progressively, giving
                    // stacked layers time to follow without a fresh jump each frame.
                    Vec3 increment=shift-carry;
                    increment.ClampLength(.0025f*float(steps));
                    shift=carry+increment*(1.f-expf(-H*float(steps)*12.f));
                    shift.ClampLength(.020f);
                }
                x[i]=goal[i]+shift;
                continue;
            }
            Vec3 move=(goal[i]-last[i])/float(steps);
            for(int k=0;k<steps;++k)
            {
                Vec3 target=last[i]+move*float(k+1);
                Vec3 diff=x[i]+move-target;
                velocity[i]=(velocity[i]-diff*((750.f+2050.f*f.bounce)*H)+f.wind*(.9f*H*f.strength))*expf(-H*(12.f+f.friction*26.f));
                x[i]+=move*(1.f-.045f*f.strength)+velocity[i]*H;
            }
        }
        if(continuous){
            // Remove common translation. Subdivide only the relative deformation.
            Vec3 mean=ZERO;for(unsigned i=0;i<m.nodes;i++)mean+=goal[i]-last[i];
            mean/=float(m.nodes);
            for(unsigned i=0;i<m.nodes;i++){
                Vec3 v=sweepStart[i]+mean-x[i];
                // Avoid a teleport becoming an unbounded sweep. Seek/reset clears history.
                if(v.GetLengthSquared()>.0016f)continuous=false;
                sweepStart[i]=x[i]+v;
            }
        }
        last=goal;
        const bool cached=computed && f.preview && f.layered;
        if((!computed || !f.preview || cached) && (f.collision&1))
        {
            bounds();
            if(tree.empty())
            {
                build(0,int(faces.size()));
                partition(0,0,9);
                std::vector<Face> sorted;
                sorted.reserve(ids.size());
                for(auto id:ids)sorted.push_back(faces[id]);
                faces.swap(sorted);
                for(unsigned i=0;i<ids.size();++i)ids[i]=i;
            }
            const int lanes=faces.size()<800?1:Lanes;
            // Rebuild the contacts at the predicted pose and at the corrected
            // pose. Each intermediate pass works directly on local contacts.
            touched.assign(m.nodes,0);
            const int passes=cached ? 2 : f.layered && !f.preview ? 10 : 4;
            const unsigned phase=refreshStep++%16;
            for(int iter=0;iter<=passes;++iter)
            {
                if(cached && iter==passes)break;
                sweep=continuous&&iter==0;
                if(sweep)bounds();
                correct=iter<passes;
                const bool global=iter==0 || !correct || (iter==5 && passes>5);
                if(global)
                {
                    if(iter)bounds();
                    refit();
                }
                parallelJobs(lanes,[&](int lane)
                {
                    Work& w=work[lane];
                    w.stats=Stats();w.hits.clear();w.sweeps=0;
                    if(global)
                    {
                        w.repeat.clear();
                        if(cached)
                        {
                            // GPU handles new vertex contacts. Recheck persistent
                            // edge/face pairs and rotate one sixteenth of the BVH
                            // search each frame, without stale contact impulses.
                            for(unsigned set=0;set<16;++set)
                            {
                                auto& pairs=w.nearby[set];
                                if(reset || phase==set)
                                {
                                    size_t mark=w.repeat.size();
                                    for(int k=lane+int(set)*lanes;k<int(groups.size());k+=16*lanes)
                                        visit(w,groups[k].a,groups[k].b);
                                    pairs.assign(w.repeat.begin()+mark,w.repeat.end());
                                }
                                else for(auto pair:pairs)
                                {
                                    const size_t mark=w.hits.size();
                                    narrow(w,faces[pair.a],faces[pair.b]);
                                    if(w.hits.size()!=mark)w.repeat.push_back(pair);
                                }
                            }
                        }
                        else for(int k=lane;k<int(groups.size());k+=lanes)visit(w,groups[k].a,groups[k].b);
                    }
                    else
                    {
                        // Contacts already separated by the preceding pass can
                        // leave the inner loop. The final broad phase still
                        // checks every moved region for newly formed contacts.
                        size_t retained=0;
                        for(auto pair:w.repeat)
                        {
                            const size_t count=w.hits.size();
                            narrow(w,faces[pair.a],faces[pair.b]);
                            if(count!=w.hits.size())w.repeat[retained++]=pair;
                        }
                        w.repeat.resize(retained);
                    }
                });
                if(correct){adds.assign(m.nodes,Vec3(ZERO));counts.assign(m.nodes,0);}
                for(int lane=0;lane<lanes;++lane)
                {
                    const auto& w=work[lane];
                    if(iter==0)
                    {
                        st.before=max(st.before,w.stats.before);
                        st.pairs+=w.stats.pairs;
                        st.contacts+=w.stats.contacts;sweptCount+=w.sweeps;
                    }
                    st.after=max(st.after,w.stats.after);
                    for(const auto& hit:w.hits)
                    {
                        float weight=.0000000025f+hit.delta.GetLengthSquared();
                        adds[hit.index]+=hit.delta*weight;
                        counts[hit.index]+=weight;
                    }
                }
                if(!correct || !st.contacts)break;
                for(unsigned i=0;i<m.nodes;++i)if(counts[i])
                {
                    Vec3 d=x[i]+adds[i]*(.94f/counts[i])-goal[i];
                    d.ClampLength(.020f);
                    touched[i]=1;
                    x[i]=goal[i]+d;
                    if(!computed)velocity[i]*=1-.7f*f.friction;
                }
            }
        }
        for(const auto& pair:m.followers)
        {
            const unsigned i=pair[0],j=pair[1];
            x[i]=goal[i]+(x[j]-goal[j]);
            velocity[i]=velocity[j];
        }
        for(unsigned i=0;i<m.vertices;++i)
        {
            if(!m.fabric[m.remap[i]] && m.followers.empty())continue;
            Vec3 delta=x[m.remap[i]]-goal[m.remap[i]];
            delta.ClampLength(.020f);
            output[i]=delta;
        }
    }
};

// Each strip has eleven independently integrated centreline particles and twenty-two render vertices.
struct Filaments
{
    Points x,v,prior,goal,old,offset,accum;
    std::vector<int> buckets,next;
    std::vector<unsigned> vertex;
    unsigned phase=0;
    // Head contact is common. Reject distant limbs against an expanded box
    // before evaluating the segment distance, reusing each rigid segment.
    struct Proxy {Vec3 a,axis,lo,hi;float inv,r;};
    Proxy body[8];
    void initProxies(const Frame& f)
    {
        const float margin=.002f+f.separation*.006f;
        auto set=[&](int index,Vec3 a,Vec3 b,float radius)
        {
            auto& p=body[index];
            p.a=a;p.axis=b-a;p.r=radius+margin;
            p.inv=1.f/max(1.e-9f,p.axis.GetLengthSquared());
            p.lo=p.hi=a;p.lo.CheckMin(b);p.hi.CheckMax(b);
            p.lo-=Vec3(p.r);p.hi+=Vec3(p.r);
        };
        const Vec3 shoulder=(f.arms[0]+f.arms[3])*.5f;
        set(0,f.head-Vec3(0,0,.012f),f.head+Vec3(0,0,.076f),.088f);
        set(1,shoulder,f.head,.063f);
        set(2,f.arms[0],f.arms[3],.074f);
        set(3,shoulder-Vec3(0,0,.078f),shoulder-Vec3(0,0,.30f),.143f);
        for(int k=0;k<2;++k)
        {
            set(4+2*k,f.arms[3*k],f.arms[3*k+1],.059f);
            set(5+2*k,f.arms[3*k+1],f.arms[3*k+2],.043f);
        }
    }
    float project(const Frame& f,Vec3& world,bool solve) const
    {
        Vec3 p=world-f.root;
        float h=0;
        for(const auto& proxy:body)
        {
            if(p.z>proxy.hi.z || p.z<proxy.lo.z || p.x<proxy.lo.x || p.x>proxy.hi.x ||
               p.y<proxy.lo.y || p.y>proxy.hi.y)continue;
            Vec3 r=p-proxy.a;
            r-=proxy.axis*clamp_tpl(r.Dot(proxy.axis)*proxy.inv,0.f,1.f);
            float sq=r.GetLengthSquared();
            if(sq<proxy.r*proxy.r)
            {
                float distance=sqrtf(sq),push=proxy.r-distance;
                if(solve)p+=distance>1.e-7f?r*(push/distance):Vec3(0,0,push);
                h=max(h,push);
            }
        }
        if(solve)world=f.root+p;
        return h;
    }
    void spread(Stats& st)
    {
        // Shift the grid each step to resolve close neighbours across cell boundaries.
        buckets.assign(131072,-1);next.resize(x.size());
        const float shift=float(phase%3)/3.f;
        ++phase;
        for(int i=0;i<int(x.size());++i)
        {
            if(i%11==0)continue;
            Vec3 p=x[i]*275.f;
            unsigned key=((unsigned(int(floorf(p.x+shift)))*73856093u)^(unsigned(int(floorf(p.y+shift)))*19349663u)
                     ^(unsigned(int(floorf(p.z+shift)))*83492791u))&131071u;
            for(int j=buckets[key];j>=0;j=next[j])
            {
                if(j/11==i/11)continue;
                Vec3 d=x[i]-x[j];
                float l=d.GetLengthSquared();
                if(l<.0013f*.0013f)
                {
                    Vec3 push=safeNormal(d)*(.5f*(.0013f-sqrtf(l)));
                    x[i]+=push;x[j]-=push;++st.pairs;
                }
            }
            next[i]=buckets[key];buckets[key]=i;
        }
    }
    void run(const Model& m,const Frame& f,const Points& input,Points& output,Stats& st,int steps,bool reset)
    {
        st.elements=float(m.nodes);
        initProxies(f);
        unsigned count=m.nodes*11;
        if(reset)
        {
            phase=0;
            vertex.resize(2*count);
            for(unsigned i=0;i<m.vertices;++i)vertex[m.remap[i]]=i;
            x.assign(count,Vec3(ZERO));v=x;prior=x;goal=x;old=x;offset=x;accum=x;
        }
        for(unsigned i=0;i<count;++i)
        {
            goal[i]=(input[vertex[2*i]]+input[vertex[2*i+1]])*.5f+f.root;
            if(reset)x[i]=prior[i]=goal[i];
        }
        const float drag=expf(-H*(7.f+f.damping*35.f)), k=12.f+54.f*f.bounce;
        int begin=0;
        for(int sub=0;sub<steps;++sub)
        {
            const float t=(sub+1.f)/float(steps);
            if(sub==begin)old=x;
            for(unsigned i=0;i<count;++i)
            {
                Vec3 target=prior[i]+(goal[i]-prior[i])*t;
                accum[i]=target;
                if(i%11==0){x[i]=target;continue;}
                float gain=f.strength*(i%11)*.1f;
                v[i]=drag*(v[i]+H*((target-x[i])*k*k+f.wind*gain));
                x[i]+=v[i]*H;
            }
            if(!solveNow(f,sub,steps))continue;
            const float interval=H*(sub+1-begin);
            begin=sub+1;
            if((f.collision&3)==3)spread(st);
            for(unsigned i=1;i<count;++i)if(i%11!=0)offset[i]=accum[i]-accum[i-1];
            constexpr unsigned lanes=16;
            float peaks[lanes]={},contacts[lanes]={};
            parallelJobs(lanes,[&](int lane)
            {
                unsigned first=11*(m.nodes*lane/lanes),last=11*(m.nodes*(lane+1)/lanes);
                for(int it=0;it<4;++it)
                {
                    for(unsigned i=first+1;i<last;++i)
                    {
                        if(i%11==0)continue;
                        Vec3 d=x[i]-x[i-1];
                        float l=max(d.GetLength(),.000001f);
                        Vec3 correction=d*(1.f-offset[i].GetLength()/l);
                        // Rest-direction bending retains curl even when the head rotates.
                        correction+=(d-offset[i])*(.025f+.18f*f.bounce);
                        if(i%11==1)x[i]-=correction*.87f;
                        else{x[i]-=correction*.43f;x[i-1]+=correction*.43f;}
                    }
                    if(f.collision&1)
                        for(unsigned i=first+1;i<last;++i)if(i%11!=0)
                        {
                            float d=project(f,x[i],true);
                            peaks[lane]=max(peaks[lane],1000*d);
                            if(d>0)++contacts[lane];
                        }
                }
                for(unsigned i=first;i<last;++i)
                {
                    if(i%11==0)continue;
                    if(f.collision&1)
                        for(int pass=0;pass<32;++pass)
                            if(project(f,x[i],true)<=.00005f)break;
                    v[i]=(x[i]-old[i])/interval;
                    v[i].ClampLength(3.8f);
                }
            });
            for(int k=0;k<lanes;++k)
            {
                st.before=max(st.before,peaks[k]);
                st.contacts+=contacts[k];
            }
        }
        prior=goal;
        for(unsigned i=0;i<count;++i)
        {
            offset[i]=x[i]-goal[i];
            if(i%11==0)offset[i]=ZERO;
            else if(f.collision&1)st.after=max(st.after,project(f,x[i],false)*1000);
        }
        for(unsigned i=0;i<m.vertices;++i)output[i]=offset[m.remap[i]/2];
    }
};

struct Simulation
{
    Model model;
    Solid solid;
    Cloth cloth;
    Filaments hair;
    Points input,output;
    unsigned lastSeq=0,epoch=0;
    float carry=0;
    Stats st;
    template<class Index,class Solver>
    void advanceImpl(const Frame& f,const Index* idx,Solver& solve)
    {
        bool reset=!lastSeq || epoch!=f.epoch || f.dt>.16f;
        carry=reset?H:carry+max(0.f,f.dt);
        int steps=min(20,int((carry+1.e-7f)/H));
        if(!steps)
        {
            // A command can execute again on the next draw. Consume this time
            // only once, including when the refresh rate exceeds 120 Hz.
            lastSeq=f.seq;st.seq=float(f.seq);st.steps=0;st.us=0;
            return;
        }
        carry-=steps*H;
        epoch=f.epoch;lastSeq=f.seq;
        st=Stats();st.seq=float(f.seq);st.epoch=float(epoch);st.kind=float(model.kind);
        st.steps=float(steps);st.vertices=float(model.vertices);st.triangles=float(model.triangles);
        output.assign(model.vertices,Vec3(ZERO));
        for(const auto& p:input)if(!p.IsValid()){st.finite=0;lastSeq=0;return;}
        if(f.strength>0)
        {
            if(!solve(*this,steps,reset)){
                if(model.kind==1)solid.run(model,f,input,output,st,steps,reset);
                if(model.kind==2)cloth.run(model,f,input,output,idx,st,steps,reset);
                if(model.kind==3)hair.run(model,f,input,output,st,steps,reset);
            }
        }
        else lastSeq=0;
        for(const auto& d:output)
        {
            if(!d.IsValid()||d.GetLengthSquared()>1.f){st.finite=0;lastSeq=0;output.assign(model.vertices,Vec3(ZERO));break;}
            st.peak=max(st.peak,1000.f*d.GetLength());
            if(d.GetLengthSquared()>1.e-14f)++st.written;
        }
    }
    template<class Index>
    void advance(const Frame& f,const Index* idx){
        auto cpu=[](Simulation&,int,bool){return false;};advanceImpl(f,idx,cpu);
    }
};
}
