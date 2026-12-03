#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct SGridCell
{
    uint count;
    uint sum;
    uint blockSum;
};

struct type_RWStructuredBuffer_SGridCell
{
    SGridCell _m0[1];
};

kernel void ClearGridCS(device type_RWStructuredBuffer_SGridCell& grid [[buffer(0)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    grid._m0[gl_GlobalInvocationID.x].count = 0u;
}

