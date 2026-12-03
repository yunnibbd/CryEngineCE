#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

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

kernel void PrefixSumBlocksCS(device type_RWStructuredBuffer_SGridCell& grid [[buffer(0)]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]])
{
    threadgroup spvUnsafeArray<uint, 1024> temp;
    int _35 = int(gl_LocalInvocationID.x);
    int _41 = int(uint(int(gl_WorkGroupID.x * 1024u)) + gl_LocalInvocationID.x);
    int _43 = _35 + 512;
    uint _44 = uint(_41);
    temp[_35] = grid._m0[_44].count;
    uint _48 = uint(_41 + 512);
    temp[_43] = grid._m0[_48].count;
    uint _53;
    _53 = 1u;
    uint _54;
    for (int _56 = 512; _56 > 0; _53 = _54, _56 = _56 >> 1)
    {
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (_35 < _56)
        {
            int _71 = int((uint(int((2u * _53) * uint(_35))) + _53) - 1u);
            int _74 = int(uint(_71) + _53);
            temp[_74] += temp[_71];
        }
        _54 = _53 * 2u;
    }
    if (_35 == 0)
    {
        temp[1023] = 0u;
    }
    uint _86;
    uint _85 = _53;
    int _88 = 1;
    for (; _88 <= 512; _85 = _86, _88 *= 2)
    {
        _86 = _85 >> 1u;
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (_35 < _88)
        {
            int _103 = int((uint(int((2u * _86) * uint(_35))) + _86) - 1u);
            int _106 = int(uint(_103) + _86);
            uint _108 = temp[_103];
            temp[_103] = temp[_106];
            temp[_106] += uint(int(_108));
        }
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);
    grid._m0[_44].blockSum = temp[_35];
    grid._m0[_48].blockSum = temp[_43];
}

