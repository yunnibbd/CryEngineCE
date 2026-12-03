#pragma clang diagnostic ignored "-Wunused-variable"

#include <metal_stdlib>
#include <simd/simd.h>
#include <metal_atomic>

using namespace metal;

struct type_PER_BATCH
{
    float4 irreg_kernel_2d[8];
    float4 ProjParams;
    float4 ScreenSize;
};

struct type_RWStructuredBuffer_uint
{
    uint _m0[1];
};

struct STiledLightCullInfo
{
    uint volumeType;
    uint PADDING0;
    float2 depthBounds;
    float4 posRad;
    float4 volumeParams0;
    float4 volumeParams1;
    float4 volumeParams2;
};

struct type_StructuredBuffer_STiledLightCullInfo
{
    STiledLightCullInfo _m0[1];
};

kernel void TiledDeferredShadingCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], device type_RWStructuredBuffer_uint& TileTranspLightMaskUAV [[buffer(1)]], const device type_StructuredBuffer_STiledLightCullInfo& TiledLightsCullInfo [[buffer(2)]], texture2d<float> DepthRT [[texture(0)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    threadgroup uint sTileLightCount;
    threadgroup uint sTileMinZ;
    threadgroup uint sTileMaxZ;
    threadgroup uint sTileWithinProjection;
    do
    {
        uint _83 = (gl_LocalInvocationID.y * 8u) + gl_LocalInvocationID.x;
        uint2 _87 = (gl_WorkGroupID.xy * uint2(8u)) + gl_LocalInvocationID.xy;
        float2 _101 = float2((float(_87.x) + 0.5) * PER_BATCH.ScreenSize.z, (float(_87.y) + 0.5) * PER_BATCH.ScreenSize.w);
        bool _102 = _83 == 0u;
        if (_102)
        {
            sTileLightCount = 0u;
            sTileWithinProjection = 0u;
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _111 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileWithinProjection, uint(all(_101 > float2(0.0)) && all(_101 < float2(1.0))), memory_order_relaxed);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (sTileWithinProjection == 0u)
        {
            break;
        }
        if (_102)
        {
            sTileMinZ = 2139095039u;
            sTileMaxZ = 0u;
        }
        float4 _119 = DepthRT.read(uint2(_87), 0u);
        float _120 = _119.x;
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _123 = atomic_fetch_min_explicit((threadgroup atomic_uint*)&sTileMinZ, as_type<uint>(_120), memory_order_relaxed);
        uint _125 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileMaxZ, as_type<uint>(_120 + 9.9999997473787516355514526367188e-05), memory_order_relaxed);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        float _127 = as_type<float>(sTileMinZ);
        float _129 = as_type<float>(sTileMaxZ);
        bool _130 = _127 == 1.0;
        float2 _134 = ceil(PER_BATCH.ScreenSize.xy * float2(0.125));
        float2 _135 = _134 * float2(0.5);
        float2 _137 = _135 - float2(gl_WorkGroupID.xy);
        float4 _146 = float4(PER_BATCH.ProjParams.x * _135.x, 0.0, PER_BATCH.ProjParams.z + _137.x, 0.0);
        float4 _156 = float4(0.0, (-PER_BATCH.ProjParams.y) * _135.y, PER_BATCH.ProjParams.w + _137.y, 0.0);
        float4 _158 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) - _146);
        float4 _160 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) + _146);
        float4 _162 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) - _156);
        float4 _164 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) + _156);
        uint _174 = uint((float(gl_WorkGroupID.y) * _134.x) + float(gl_WorkGroupID.x));
        for (uint _176 = _83; _176 < 255u; _176 += 64u)
        {
            uint _183 = TiledLightsCullInfo._m0[_176].volumeType;
            if (_183 == 0u)
            {
                break;
            }
            bool _191 = ((device float*)&TiledLightsCullInfo._m0[_176].depthBounds)[0] < _129;
            if (_191)
            {
                float4 _199 = float4(TiledLightsCullInfo._m0[_176].posRad.xyz, 1.0);
                float _200 = dot(_158, _199);
                float _201 = dot(_160, _199);
                float _202 = dot(_162, _199);
                float _203 = dot(_164, _199);
                bool _365;
                if (_183 == 1u)
                {
                    float _209 = -TiledLightsCullInfo._m0[_176].posRad.w;
                    _365 = (((_191 && (_200 >= _209)) && (_201 >= _209)) && (_202 >= _209)) && (_203 >= _209);
                }
                else
                {
                    bool _364;
                    if (_183 == 2u)
                    {
                        float3 _228 = TiledLightsCullInfo._m0[_176].posRad.xyz - (TiledLightsCullInfo._m0[_176].volumeParams0.xyz * TiledLightsCullInfo._m0[_176].posRad.w);
                        float3 _229 = _158.xyz;
                        float _244 = -TiledLightsCullInfo._m0[_176].posRad.w;
                        float3 _248 = _160.xyz;
                        float3 _265 = _162.xyz;
                        float3 _282 = _164.xyz;
                        _364 = (((_191 && (((_200 > 0.0) || (dot(_158, float4(_228 + ((_229 - (TiledLightsCullInfo._m0[_176].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_176].volumeParams0.xyz, _229))) * TiledLightsCullInfo._m0[_176].volumeParams0.w), 1.0)) > 0.0)) && (_200 >= _244))) && (((_201 > 0.0) || (dot(_160, float4(_228 + ((_248 - (TiledLightsCullInfo._m0[_176].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_176].volumeParams0.xyz, _248))) * TiledLightsCullInfo._m0[_176].volumeParams0.w), 1.0)) > 0.0)) && (_201 >= _244))) && (((_202 > 0.0) || (dot(_162, float4(_228 + ((_265 - (TiledLightsCullInfo._m0[_176].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_176].volumeParams0.xyz, _265))) * TiledLightsCullInfo._m0[_176].volumeParams0.w), 1.0)) > 0.0)) && (_202 >= _244))) && (((_203 > 0.0) || (dot(_164, float4(_228 + ((_282 - (TiledLightsCullInfo._m0[_176].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_176].volumeParams0.xyz, _282))) * TiledLightsCullInfo._m0[_176].volumeParams0.w), 1.0)) > 0.0)) && (_203 >= _244));
                    }
                    else
                    {
                        bool _363;
                        if (_183 == 3u)
                        {
                            float3 _311 = float3(TiledLightsCullInfo._m0[_176].volumeParams0.w, TiledLightsCullInfo._m0[_176].volumeParams1.w, TiledLightsCullInfo._m0[_176].volumeParams2.w);
                            float3 _312 = _158.xyz;
                            float3 _327 = _160.xyz;
                            float3 _339 = _162.xyz;
                            float3 _351 = _164.xyz;
                            _363 = (((_191 && ((-_200) <= dot(_311, float3(abs(dot(_312, TiledLightsCullInfo._m0[_176].volumeParams0.xyz)), abs(dot(_312, TiledLightsCullInfo._m0[_176].volumeParams1.xyz)), abs(dot(_312, TiledLightsCullInfo._m0[_176].volumeParams2.xyz)))))) && ((-_201) <= dot(_311, float3(abs(dot(_327, TiledLightsCullInfo._m0[_176].volumeParams0.xyz)), abs(dot(_327, TiledLightsCullInfo._m0[_176].volumeParams1.xyz)), abs(dot(_327, TiledLightsCullInfo._m0[_176].volumeParams2.xyz)))))) && ((-_202) <= dot(_311, float3(abs(dot(_339, TiledLightsCullInfo._m0[_176].volumeParams0.xyz)), abs(dot(_339, TiledLightsCullInfo._m0[_176].volumeParams1.xyz)), abs(dot(_339, TiledLightsCullInfo._m0[_176].volumeParams2.xyz)))))) && ((-_203) <= dot(_311, float3(abs(dot(_351, TiledLightsCullInfo._m0[_176].volumeParams0.xyz)), abs(dot(_351, TiledLightsCullInfo._m0[_176].volumeParams1.xyz)), abs(dot(_351, TiledLightsCullInfo._m0[_176].volumeParams2.xyz)))));
                        }
                        else
                        {
                            _363 = _191;
                        }
                        _364 = _363;
                    }
                    _365 = _364;
                }
                if (_365)
                {
                    if ((((device float*)&TiledLightsCullInfo._m0[_176].depthBounds)[1] >= _127) && (!_130))
                    {
                        uint _373 = atomic_fetch_add_explicit((threadgroup atomic_uint*)&sTileLightCount, 1u, memory_order_relaxed);
                    }
                    if (_183 != 4u)
                    {
                        uint _384 = atomic_fetch_or_explicit((device atomic_uint*)&TileTranspLightMaskUAV._m0[(_174 * 8u) + (_176 / 32u)], 1u << ((_176 & 31u) & 31u), memory_order_relaxed);
                    }
                }
            }
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        for (uint _386 = 2u; _386 <= 64u; _386 = 2u * _386)
        {
            uint _392 = _386 / 2u;
            for (uint _394 = _392; _394 > 0u; )
            {
                threadgroup_barrier(mem_flags::mem_threadgroup);
                threadgroup_barrier(mem_flags::mem_threadgroup);
                _394 /= 2u;
                continue;
            }
        }
        break;
    } while(false);
}

