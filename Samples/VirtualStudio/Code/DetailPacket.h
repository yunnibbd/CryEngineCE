#pragma once
// Private, versioned Win64 bridge. Never store application pointers in a render command.
namespace StudioMesh
{
constexpr unsigned Version=0x00060001;
struct Frame
{
    unsigned seq=0,epoch=0;
    float dt=0, strength=0, bounce=0, damping=0, preserve=0, separation=0, friction=0;
    Vec3 root=ZERO,head=ZERO,wind=ZERO;
    Vec3 arms[6];
    unsigned collision=0,material=0,preview=0,gpu=0,layered=0;
};
struct Stats
{
    float seq=0, kind=0, vertices=0, triangles=0, elements=0, contacts=0, pairs=0;
    float before=0, after=0, peak=0, us=0, inverted=0, finite=1, written=0, steps=0, epoch=0;
};
static_assert(sizeof(Stats)==64,"Desktop statistics");
struct Telemetry {float backend=0,readBytes=0,contacts=0,swept=0;};
using Dispatch=int(*)(unsigned,unsigned,IVertexAnimation*,const Frame*,const void*,unsigned,Stats*,Telemetry*);
}
