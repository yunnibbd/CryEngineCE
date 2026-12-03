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

struct GDSkinVertexIn
{
    packed_float3 pos;
    uint morphDeltaOffset;
    float4 qtangent;
    float2 uv;
    uint triOffset;
    uint triCount;
};

struct type_StructuredBuffer_GDSkinVertexIn
{
    GDSkinVertexIn _m0[1];
};

struct GDIndices
{
    uint ind;
};

struct type_StructuredBuffer_GDIndices
{
    GDIndices _m0[1];
};

kernel void VertexTangentsCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], device type_RWStructuredBuffer_CSSkinVertexOut& g_vertexOut [[buffer(1)]], device type_RWStructuredBuffer_GDTriangleNB& g_tangentsOut [[buffer(2)]], const device type_StructuredBuffer_GDSkinVertexIn& g_vertexIn [[buffer(3)]], const device type_StructuredBuffer_GDIndices& g_sharedTriIndices [[buffer(4)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    do
    {
        uint _67 = (gl_WorkGroupID.x * 64u) + gl_LocalInvocationID.x;
        if (_67 >= uint(PER_BATCH.g_DeformDispatchParams.x))
        {
            break;
        }
        float3 _77;
        float3 _80;
        _77 = float3(0.0);
        _80 = float3(0.0);
        for (uint _82 = 0u; _82 < g_vertexIn._m0[_67].triCount; )
        {
            uint _86 = g_vertexIn._m0[_67].triOffset + _82;
            _77 += g_tangentsOut._m0[g_sharedTriIndices._m0[_86].ind].tangent;
            _80 += g_tangentsOut._m0[g_sharedTriIndices._m0[_86].ind].normal;
            _82++;
            continue;
        }
        float3 _93 = fast::normalize(_80);
        float3 _94 = fast::normalize(_77);
        ((device float*)&g_vertexOut._m0[_67].qtangent)[3] = -1.0;
        g_vertexOut._m0[_67].tangent = _94 - (_93 * (_93 * _94));
        g_vertexOut._m0[_67].bitangent = cross(_94, _93);
        break;
    } while(false);
}

