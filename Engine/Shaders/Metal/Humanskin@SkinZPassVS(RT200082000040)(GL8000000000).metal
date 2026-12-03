#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_CBPerViewGlobal
{
    float4x4 CV_ViewProjZeroMatr;
    float4 CV_AnimGenParams;
    float4x4 CV_ViewProjMatr;
    float4x4 CV_ViewProjNearestMatr;
    float4x4 CV_InvViewProj;
    float4x4 CV_PrevViewProjMatr;
    float4x4 CV_PrevViewProjNearestMatr;
    float3x4 CV_ScreenToWorldBasis;
    float4 CV_TessInfo;
    float4 CV_WorldViewPosition;
    float4 CV_CameraRightVector;
    float4 CV_CameraFrontVector;
    float4 CV_CameraUpVector;
    float4 CV_ScreenSize;
    float4 CV_HPosScale;
    float4 CV_ProjRatio;
    float4 CV_NearestScaled;
    float4 CV_NearFarClipDist;
    float4 CV_SunLightDir;
    float4 CV_SunColor;
    float4 CV_SkyColor;
    float4 CV_FogColor;
    float4 CV_TerrainInfo;
    float4 CV_DecalZFightingRemedy;
    float4x4 CV_FrustumPlaneEquation;
    float4 CV_WindGridOffset;
    float4x4 CV_ViewMatr;
    float4x4 CV_InvViewMatr;
    float4x4 CV_ProjMatr;
    float4x4 CV_ProjMatrUnjittered;
};

struct type_CB_SkinQuat_Cur
{
    float2x4 _g_SkinQuat_Cur[768];
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
    float4 CD_SkinningInfo;
    float4 CD_WrinklesMask0;
    float4 CD_WrinklesMask1;
    float4 CD_WrinklesMask2;
};

struct SSkinExtraBlendWeights
{
    uint BlendWeights;
    uint BlendIndices[2];
};

struct type_StructuredBuffer_SSkinExtraBlendWeights
{
    SSkinExtraBlendWeights _m0[1];
};

constant float4 _85 = {};

struct SkinZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct SkinZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex SkinZPassVS_out SkinZPassVS(SkinZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    SkinZPassVS_out out = {};
    float4 _94 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _101 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _138;
    int4 _139;
    if (_101)
    {
        _138 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _139 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _138 = float4(0.0);
        _139 = int4(0);
    }
    float4x4 _145 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _145[0] = CBPerDraw.CD_WorldMatrix[0];
    _145[1] = CBPerDraw.CD_WorldMatrix[1];
    _145[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _152 = _94.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _159 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _173 = float((dot(_159, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _175 = _159 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _173);
    float _191 = float((dot(_175, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _193 = _175 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _191);
    float _209 = float((dot(_193, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _211 = _193 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _209);
    float4 _216 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _173)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _191)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _209);
    float4 _283;
    float4 _284;
    if (_101)
    {
        float _227 = float((dot(_211, CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.x][0u]) < 0.0) ? (-1) : 1);
        float4 _229 = _211 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.x][0u] * _138.x) * _227);
        float _243 = float((dot(_229, CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.y][0u]) < 0.0) ? (-1) : 1);
        float4 _245 = _229 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.y][0u] * _138.y) * _243);
        float _259 = float((dot(_245, CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.z][0u]) < 0.0) ? (-1) : 1);
        float4 _261 = _245 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.z][0u] * _138.z) * _259);
        float _275 = float((dot(_261, CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.w][0u]) < 0.0) ? (-1) : 1);
        _283 = (((_216 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.x][1u] * _138.x) * _227)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.y][1u] * _138.y) * _243)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.z][1u] * _138.z) * _259)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.w][1u] * _138.w) * _275);
        _284 = _261 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_139.w][0u] * _138.w) * _275);
    }
    else
    {
        _283 = _216;
        _284 = _211;
    }
    float _286 = rsqrt(dot(_284, _284));
    float4 _287 = _284 * _286;
    float4 _288 = _283 * _286;
    float3 _289 = _287.xyz;
    float _291 = _287.w;
    float3 _309 = ((cross(_289, (_152 * _291) + cross(_289, _152)) * 2.0) + _152) + ((float3(((_288 * _291) - (_287 * _288.w)).xyz) + cross(_289, _288.xyz)) * 2.0);
    float3 _316 = cross(_289, in.in_var_TANGENT.xyz);
    float4 _317 = float4(_316.x, _316.y, _316.z, _85.w);
    _317.w = -dot(_289, in.in_var_TANGENT.xyz);
    float4 _322 = (in.in_var_TANGENT * _291) + _317;
    float3 _330 = -float3(((_287 * in.in_var_TANGENT.w) + _322).xyz).xyz;
    float _332 = _330.x;
    float4 _335 = float4(_332, _330.yz, _322.w);
    float4 _336 = _335 + _335;
    float3 _338 = float3(-1.0, 0.0, 1.0) * _336.w;
    float3 _343 = _336.xyz;
    float3x3 _357 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float3 _361 = fast::normalize(((_343 * _330.y) + ((_335.zwx * _338.zzx) + float3(0.0, -1.0, 0.0))) * _357);
    out.gl_Position = (float4(_309.x, _309.y, _309.z, _94.w) * _145) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(((_343 * _332) + ((_335.wzy * _338.zxz) + float3(-1.0, 0.0, 0.0))) * _357), float(int(sign(in.in_var_TANGENT.w))));
    out.out_var_TEXCOORD2 = float4(_361.x, _361.y, _361.z, float4(0.0).w);
    return out;
}

