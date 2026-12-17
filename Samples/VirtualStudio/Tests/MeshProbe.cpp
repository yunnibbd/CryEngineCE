// Independent synthetic geometry regression, no renderer or project dependencies.
#include <CryCore/Project/CryModuleDefs.h>
#define eCryModule eCryM_EnginePlugin
#include <CryCore/Platform/platform.h>
#include <CryCore/Platform/CryWindows.h>
#include <CryMath/Cry_Math.h>
#include <CryAnimation/IVertexAnimation.h>

#include "../Code/MeshDynamics.h"

using namespace StudioMesh;
static int Collision(float height,bool pierce,bool adjacent)
{
    Simulation sim;
    auto& m=sim.model;
    m.kind=2;m.vertices=m.nodes=6;m.triangles=2;m.fabric.assign(6,1);m.remap={0,1,2,3,4,5};
    sim.input={{-.03f,-.02f,0},{.03f,-.02f,0},{0,.03f,0},
               {-.004f,-.006f,height},{.004f,-.006f,height},{.0f,.006f,pierce?-height:height}};
    unsigned short idx[]={0,1,2,3,4,5};
    if(adjacent)idx[3]=0;
    Frame f={};f.seq=f.epoch=1;f.dt=H;f.collision=1;f.strength=1;f.separation=.5f;
    sim.advance(f,idx);
    auto first=sim.st;
    for(int i=0;i<6;++i)
    {
        ++f.seq;
        sim.advance(f,idx);
    }
    printf("h=%.3f mm pierce=%d adjacent=%d depth=%.5f first=%.5f settled=%.5f corrections=%.0f\n",
        height*1000,pierce,adjacent,first.before,first.after,sim.st.after,first.contacts);
    if(adjacent||height>.002f)return first.contacts!=0||first.written!=0;
    float expected=pierce?height*1000+.62f:.62f-height*1000;
    return !first.written || fabsf(first.before-expected)>.01f || first.after>=first.before || sim.st.after>.08f;
}
static int TrimAndClock()
{
    Simulation sim;
    auto& m=sim.model;
    m.kind=2;m.vertices=m.nodes=8;m.triangles=2;
    m.fabric={1,1,1,1,1,1,0,0};m.remap={0,1,2,3,4,5,6,7};m.followers.push_back({6,3});
    sim.input={{-.03f,-.02f,0},{.03f,-.02f,0},{0,.03f,0},
               {-.004f,-.006f,.001f},{.004f,-.006f,.001f},{.0f,.006f,-.001f},
               {-.004f,-.006f,.005f},{0,0,.007f}};
    unsigned short idx[]={0,1,2,3,4,5};
    Frame f={};f.seq=f.epoch=1;f.dt=H;f.collision=1;f.strength=1;f.separation=.5f;
    sim.advance(f,idx);
    if(sim.output[6].GetLength()<.00001f || (sim.output[3]-sim.output[6]).GetLength()>1.e-7f || !sim.output[7].IsZero())return 1;
    f.dt=H/2; ++f.seq; sim.advance(f,idx);
    if(sim.lastSeq!=f.seq||sim.st.steps!=0)return 1;
    ++f.seq; sim.advance(f,idx);
    printf("Trim offset follows anchor, disjoint rigid piece held, two half frames = %.0f step\n",sim.st.steps);
    return sim.st.steps!=1;
}
// A small connected 3x3x3 lattice under uneven frame intervals. Recovering
// velocity over a single tick after grouped projections injects material energy.
static int SlowFrames()
{
    Simulation sim;
    auto& m=sim.model;
    m.kind=1;m.vertices=m.nodes=27;m.triangles=1;
    for(unsigned z=0;z<3;++z)for(unsigned y=0;y<3;++y)for(unsigned x=0;x<3;++x)
    {
        unsigned i=x+3*y+9*z;
        m.bind.emplace_back(.042f*(int(x)-1),.042f*(int(y)-1),.90f+.042f*z);
        m.samples.push_back({i,i,i,i});
        m.embedding.push_back({i,i,i,i});
        m.weights.push_back({1,0,0,0});
        if(x<2 && y<2 && z<2)
            for(unsigned a:{1u,3u,9u})for(unsigned b:{1u,3u,9u})if(a!=b)
                m.cells.push_back({i,i+a,i+a+b,i+13});
    }
    m.elements=unsigned(m.cells.size());
    Frame f={}; f.epoch=1; f.strength=.65f; f.preserve=.93f;
    f.bounce=.52f; f.damping=.64f;
    unsigned idx[3]={};
    float worst=0,peak=0;
    for(unsigned k=0;k<4;++k)
    {
        f.material=k;++f.epoch;
        for(unsigned tick=0;tick<178;++tick)
        {
            ++f.seq; f.dt=H*(1+(tick*7)%14); f.preview=1;
            sim.input=m.bind;
            if(tick<118)
                for(auto& p:sim.input)p.y+=.1f*sinf(float(tick)*.61f)*(1.f+p.x);
            sim.advance(f,idx);
            if(sim.st.inverted || sim.st.finite!=1)return 1;
            worst=max(worst,sim.st.after);peak=max(peak,sim.st.peak);
        }
        if(sim.st.peak>.06f)return 1;
    }
    printf("Jittered preview, 4 materials: worst volume %.4f%% peak %.3f mm\n",worst,peak);
    return worst>4.f || peak<=.01f;
}
static int Swept()
{
    Vec3 a[4]={{0,0,0},{1,0,0},{0,1,0},{.3f,.2f,.009f}};
    Vec3 b[4]={a[0],a[1],a[2],{.3f,.2f,-.008f}};
    Vec3 d=ZERO;
    if(!Cloth::sweepPoint(a,b,.001f,d)||fabsf(d.z-.009f)>.00002f)return 1;
    if(!Cloth::sweepPoint(b,a,.001f,d)||fabsf(d.z+.010f)>.00002f)return 1;
    a[3].x=b[3].x=1.2f;
    if(Cloth::sweepPoint(a,b,.001f,d))return 1;
    a[3].x=b[3].x=.2f;
    for(int i=0;i<3;i++){a[i].z=.004f;b[i].z=.012f;}
    b[3].z=a[3].z;
    return !Cloth::sweepPoint(a,b,.001f,d) || d.z<=0;
}
int main()
{
    int failures=Swept()+SlowFrames()+TrimAndClock()+Collision(.0002f,false,false)+Collision(.001f,true,false)
                +Collision(.004f,false,false)+Collision(.0002f,false,true);
    printf("%s post-skin contact tests\n",failures?"FAIL":"PASS");
    return failures;
}
