#pragma once
// Private Win64 compute ABI. Only plain data may cross the two DLL boundaries.
namespace StudioGpu {
struct V { float x,y,z,w; };
struct U { unsigned x,y,z,w; };
struct Constants {
    unsigned count,kind,steps,reset;
    float bounce,drag,strength,gap;
    V wind;
    unsigned collisions,faces,reduced,iteration;
    V limits[16]; // eight posed capsules
};
struct Task {
    Constants params;
    const V* goals;
    const V* bind;
    const U* intervals;
    const U* links;
    unsigned linkCount;
    unsigned* packed;
    unsigned contacts, tested, swept;
    float depth;
};
static_assert(sizeof(Constants)==320,"shader cbuffer layout");
using Run=int (*)(unsigned,void**,Task*);
constexpr unsigned Api=0x60004;
}
