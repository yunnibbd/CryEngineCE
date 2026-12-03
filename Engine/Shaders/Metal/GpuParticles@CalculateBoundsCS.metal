#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>
#include <metal_atomic>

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

struct type_g_particleParameters
{
    float4x4 c_viewProjection;
    float4 c_emitterOrientation;
    packed_float3 c_emitterPosition;
    float c_deltaTime;
    packed_float3 c_physAccel;
    float c_currentTime;
    packed_float3 c_physWind;
    float c_farToNearDistance;
    packed_float3 c_cameraPosition;
    float c_minDrawAngle;
    float c_lifeTime;
    int c_numParticles;
    int c_numNewBorns;
    int c_numKilled;
    int c_sortMode;
    int c_managerSlot;
};

struct SDefaultParticleData
{
    packed_float3 position;
    uint color;
    packed_float3 velocity;
    uint auxData;
};

struct type_RWStructuredBuffer_SDefaultParticleData
{
    SDefaultParticleData _m0[1];
};

struct SReadbackData
{
    int _min[3];
    int _max[3];
};

struct type_RWStructuredBuffer_SReadbackData
{
    SReadbackData _m0[1];
};

struct SParticleBounds
{
    int3 _min;
    int3 _max;
};

kernel void CalculateBoundsCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(1)]], device type_RWStructuredBuffer_SReadbackData& readback [[buffer(2)]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]])
{
    threadgroup spvUnsafeArray<SParticleBounds, 256> calcBoundsShared;
    int _65 = int(gl_LocalInvocationID.x);
    int _70 = int((256u * gl_WorkGroupID.x) + uint(_65));
    int3 _72;
    int3 _75;
    _72 = int3(200000000);
    _75 = int3(-200000000);
    for (int _77 = _70; _77 < g_particleParameters.c_numParticles; )
    {
        int3 _88 = int3(fast::clamp(float3(defaultParticleData._m0[uint(_77)].position) * 100.0, float3(-200000000.0), float3(200000000.0)));
        _72 = min(_72, _88);
        _75 = max(_75, _88);
        _77 += 4096;
        continue;
    }
    calcBoundsShared[_65] = SParticleBounds{ _72, _75 };
    threadgroup_barrier(mem_flags::mem_threadgroup);
    for (int _92 = 128; _92 > 0; _92 = _92 >> 1)
    {
        if ((_65 < _92) && (_70 < g_particleParameters.c_numParticles))
        {
            int _106 = _65 + _92;
            calcBoundsShared[_65] = SParticleBounds{ min(calcBoundsShared[_65]._min, calcBoundsShared[_106]._min), max(calcBoundsShared[_65]._max, calcBoundsShared[_106]._max) };
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
    }
    if (_65 == 0)
    {
        uint _119 = uint(g_particleParameters.c_managerSlot);
        int _123 = atomic_fetch_min_explicit((device atomic_int*)&readback._m0[_119]._min[0], ((threadgroup int*)&calcBoundsShared[0]._min)[0], memory_order_relaxed);
        int _127 = atomic_fetch_min_explicit((device atomic_int*)&readback._m0[_119]._min[1], ((threadgroup int*)&calcBoundsShared[0]._min)[1], memory_order_relaxed);
        int _131 = atomic_fetch_min_explicit((device atomic_int*)&readback._m0[_119]._min[2], ((threadgroup int*)&calcBoundsShared[0]._min)[2], memory_order_relaxed);
        int _135 = atomic_fetch_max_explicit((device atomic_int*)&readback._m0[_119]._max[0], ((threadgroup int*)&calcBoundsShared[0]._max)[0], memory_order_relaxed);
        int _139 = atomic_fetch_max_explicit((device atomic_int*)&readback._m0[_119]._max[1], ((threadgroup int*)&calcBoundsShared[0]._max)[1], memory_order_relaxed);
        int _143 = atomic_fetch_max_explicit((device atomic_int*)&readback._m0[_119]._max[2], ((threadgroup int*)&calcBoundsShared[0]._max)[2], memory_order_relaxed);
    }
}

