#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_DeformDispatchParams;
};

struct type_CB_SkinQuat_Cur
{
    float2x4 _g_SkinQuat_Cur[768];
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

struct GDSkinning
{
    uint weightIndex;
};

struct type_StructuredBuffer_GDSkinning
{
    GDSkinning _m0[1];
};

struct GDSkinningMap
{
    uint offset;
    uint count;
};

struct type_StructuredBuffer_GDSkinningMap
{
    GDSkinningMap _m0[1];
};

constant float4 _69 = {};

kernel void DeformCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], device type_RWStructuredBuffer_CSSkinVertexOut& g_vertexOut [[buffer(2)]], const device type_StructuredBuffer_GDSkinVertexIn& g_vertexIn [[buffer(3)]], const device type_StructuredBuffer_GDSkinning& g_skinning [[buffer(4)]], const device type_StructuredBuffer_GDSkinningMap& g_skinningMap [[buffer(5)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    do
    {
        uint _87 = (gl_WorkGroupID.x * 64u) + gl_LocalInvocationID.x;
        if (_87 >= uint(PER_BATCH.g_DeformDispatchParams.x))
        {
            break;
        }
        float4 _96;
        float4 _99;
        _96 = float4(0.0);
        _99 = float4(0.0);
        for (uint _101 = 0u; _101 < g_skinningMap._m0[_87].count; )
        {
            float _111 = float(g_skinning._m0[g_skinningMap._m0[_87].offset + _101].weightIndex >> 24u) * 0.0039215688593685626983642578125;
            uint _112 = g_skinning._m0[g_skinningMap._m0[_87].offset + _101].weightIndex & 16777215u;
            _96 += (CB_SkinQuat_Cur._g_SkinQuat_Cur[_112][1u] * _111);
            _99 += (CB_SkinQuat_Cur._g_SkinQuat_Cur[_112][0u] * _111);
            _101++;
            continue;
        }
        float _120 = rsqrt(dot(_99, _99));
        float4 _121 = _99 * _120;
        float4 _122 = _96 * _120;
        float3 _125 = float3(g_vertexIn._m0[_87].pos);
        float4 _127 = g_vertexIn._m0[_87].qtangent;
        float2 _129 = g_vertexIn._m0[_87].uv;
        float3 _130 = _121.xyz;
        float _132 = _121.w;
        float3 _156 = cross(_130, _127.xyz);
        float4 _157 = float4(_156.x, _156.y, _156.z, _69.w);
        _157.w = -dot(_130, _127.xyz);
        float4 _162 = (_127 * _132) + _157;
        float3 _170 = -float3(((_121 * _127.w) + _162).xyz).xyz;
        float _172 = _170.x;
        float4 _175 = float4(_172, _170.yz, _162.w);
        float4 _176 = _175 + _175;
        float3 _178 = float3(-1.0, 0.0, 1.0) * _176.w;
        float3 _183 = _176.xyz;
        float4 _192 = _127;
        _192.w = float(int(sign(_127.w)));
        g_vertexOut._m0[_87].tangent = (_183 * _172) + ((_175.wzy * _178.zxz) + float3(-1.0, 0.0, 0.0));
        g_vertexOut._m0[_87].bitangent = (_183 * _170.y) + ((_175.zwx * _178.zzx) + float3(0.0, -1.0, 0.0));
        g_vertexOut._m0[_87].pos = ((cross(_130, (_125 * _132) + cross(_130, _125)) * 2.0) + _125) + ((float3(((_122 * _132) - (_121 * _122.w)).xyz) + cross(_130, _122.xyz)) * 2.0);
        g_vertexOut._m0[_87].qtangent = _192;
        g_vertexOut._m0[_87].uv = _129;
        break;
    } while(false);
}

