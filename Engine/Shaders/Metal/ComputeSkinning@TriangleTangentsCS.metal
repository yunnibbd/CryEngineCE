#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_DeformDispatchParams;
};

struct CSSkinVertexOut
{
    packed_float3 pos;
    float pad1;
    float4 qtangent;
    packed_float3 tangent;
    float pad2;
    packed_float3 bitangent;
    float pad3;
    float2 uv;
    float2 pad4;
};

struct type_RWStructuredBuffer_CSSkinVertexOut
{
    CSSkinVertexOut _m0[1];
};

struct GDTriangleNB
{
    float3 normal;
    float3 tangent;
};

struct type_RWStructuredBuffer_GDTriangleNB
{
    GDTriangleNB _m0[1];
};

struct GDIndices
{
    uint ind;
};

struct type_StructuredBuffer_GDIndices
{
    GDIndices _m0[1];
};

kernel void TriangleTangentsCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], device type_RWStructuredBuffer_CSSkinVertexOut& g_vertexOut [[buffer(1)]], device type_RWStructuredBuffer_GDTriangleNB& g_tangentsOut [[buffer(2)]], const device type_StructuredBuffer_GDIndices& g_indices [[buffer(3)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    do
    {
        uint _60 = (gl_WorkGroupID.x * 64u) + gl_LocalInvocationID.x;
        if (_60 >= uint(PER_BATCH.g_DeformDispatchParams.x))
        {
            break;
        }
        uint _64 = _60 * 3u;
        uint _66 = g_indices._m0[_64].ind;
        uint _67 = _64 + 1u;
        uint _69 = g_indices._m0[_67].ind;
        uint _70 = _64 + 2u;
        uint _72 = g_indices._m0[_70].ind;
        float3 _75 = float3(g_vertexOut._m0[_66].pos);
        float2 _77 = g_vertexOut._m0[_66].uv;
        float3 _80 = float3(g_vertexOut._m0[_69].pos);
        float2 _82 = g_vertexOut._m0[_69].uv;
        float3 _85 = float3(g_vertexOut._m0[_72].pos);
        float2 _87 = g_vertexOut._m0[_72].uv;
        float3 _88 = _80 - _75;
        float3 _89 = _85 - _75;
        float2 _90 = _82 - _77;
        float2 _91 = _87 - _77;
        float _93 = _91.y;
        float _96 = _91.x;
        float _99 = 1.0 / ((_90.x * _93) - (_90.y * _96));
        ((device float*)&g_tangentsOut._m0[_60].tangent)[0] = ((_93 * _88.x) - (_96 * _89.x)) * _99;
        ((device float*)&g_tangentsOut._m0[_60].tangent)[1] = ((_93 * _88.y) - (_96 * _89.y)) * _99;
        ((device float*)&g_tangentsOut._m0[_60].tangent)[2] = ((_93 * _88.z) - (_96 * _89.z)) * _99;
        g_tangentsOut._m0[_60].normal = cross(_88, _89);
        break;
    } while(false);
}

