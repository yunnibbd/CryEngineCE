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

kernel void BitonicSortCS(device type_RWStructuredBuffer_BitonicSortItem& BitonicData [[buffer(0)]], constant type_bitonicParamsCB& bitonicParamsCB [[buffer(1)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]], uint gl_LocalInvocationIndex [[thread_index_in_threadgroup]])
{
    threadgroup spvUnsafeArray<BitonicSortItem_1, 1024> bitonic_shared;
    bitonic_shared[gl_LocalInvocationIndex] = BitonicSortItem_1{ BitonicData._m0[gl_GlobalInvocationID.x].key, BitonicData._m0[gl_GlobalInvocationID.x].payload };
    threadgroup_barrier(mem_flags::mem_threadgroup);
    uint _47 = bitonicParamsCB.g_iLevel >> 1u;
    for (uint _49 = _47; _49 > 0u; )
    {
        uint _54 = ~_49;
        uint _57 = bitonic_shared[gl_LocalInvocationIndex & _54].key;
        uint _58 = gl_LocalInvocationIndex | _49;
        uint _60 = bitonic_shared[_58].key;
        uint _67 = gl_LocalInvocationIndex ^ _49;
        BitonicSortItem_1 _70 = bitonic_shared[((_57 > _60) == ((bitonicParamsCB.g_iLevelMask & gl_GlobalInvocationID.x) != 0u)) ? _67 : gl_LocalInvocationIndex];
        threadgroup_barrier(mem_flags::mem_threadgroup);
        bitonic_shared[gl_LocalInvocationIndex] = _70;
        threadgroup_barrier(mem_flags::mem_threadgroup);
        _49 = _49 >> 1u;
        continue;
    }
    BitonicData._m0[gl_GlobalInvocationID.x] = BitonicSortItem{ bitonic_shared[gl_LocalInvocationIndex].key, bitonic_shared[gl_LocalInvocationIndex].payload };
}

