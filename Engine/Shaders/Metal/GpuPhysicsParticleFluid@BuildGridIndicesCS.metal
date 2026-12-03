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

kernel void BuildGridIndicesCS(device type_RWStructuredBuffer_SGridCell& grid [[buffer(0)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (grid._m0[gl_GlobalInvocationID.x].count > 0u)
    {
        int _31;
        _31 = 0;
        for (int _34 = 0; uint(_34) < (gl_GlobalInvocationID.x / 1024u); )
        {
            int _35 = _34 + 1;
            uint _42 = uint((_35 * 1024) - 1);
            _31 = int(uint(_31) + (grid._m0[_42].blockSum + grid._m0[_42].count));
            _34 = _35;
            continue;
        }
        grid._m0[gl_GlobalInvocationID.x].sum = uint(_31) + grid._m0[gl_GlobalInvocationID.x].blockSum;
    }
}

