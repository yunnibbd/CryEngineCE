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

struct BitonicSortItem
{
    uint key;
    uint payload;
};

struct type_RWStructuredBuffer_BitonicSortItem
{
    BitonicSortItem _m0[1];
};

struct type_bitonicParamsCB
{
    uint g_iLevel;
    uint g_iLevelMask;
    uint g_iWidth;
    uint g_iHeight;
};

struct BitonicSortItem_1
{
    uint key;
    uint payload;
};

kernel void BitonicTransposeCS(device type_RWStructuredBuffer_BitonicSortItem& BitonicInput [[buffer(0)]], device type_RWStructuredBuffer_BitonicSortItem& BitonicData [[buffer(1)]], constant type_bitonicParamsCB& bitonicParamsCB [[buffer(2)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]], uint gl_LocalInvocationIndex [[thread_index_in_threadgroup]])
{
    threadgroup spvUnsafeArray<BitonicSortItem_1, 1024> bitonic_transpose_shared;
    uint _45 = (gl_GlobalInvocationID.y * bitonicParamsCB.g_iWidth) + gl_GlobalInvocationID.x;
    bitonic_transpose_shared[gl_LocalInvocationIndex] = BitonicSortItem_1{ BitonicInput._m0[_45].key, BitonicInput._m0[_45].payload };
    threadgroup_barrier(mem_flags::mem_threadgroup);
    uint2 _56 = (gl_GlobalInvocationID.yx - gl_LocalInvocationID.yx) + gl_LocalInvocationID.xy;
    uint _60 = (gl_LocalInvocationID.x * 32u) + gl_LocalInvocationID.y;
    BitonicData._m0[(_56.y * bitonicParamsCB.g_iHeight) + _56.x] = BitonicSortItem{ bitonic_transpose_shared[_60].key, bitonic_transpose_shared[_60].payload };
}

