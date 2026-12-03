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

constant float4 _89 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_ZPassVS_out out = {};
    float4 _100 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _107 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _144;
    int4 _145;
    if (_107)
    {
        _144 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _145 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _144 = float4(0.0);
        _145 = int4(0);
    }
    float4x4 _151 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _151[0] = CBPerDraw.CD_WorldMatrix[0];
    _151[1] = CBPerDraw.CD_WorldMatrix[1];
    _151[2] = CBPerDraw.CD_WorldMatrix[2];
    _151[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _165 = _151;
    _165[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _170 = _165;
    _170[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _173 = _100.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _180 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _194 = float((dot(_180, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _196 = _180 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _194);
    float _212 = float((dot(_196, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _214 = _196 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _212);
    float _230 = float((dot(_214, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _232 = _214 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _230);
    float4 _237 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _194)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _212)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _230);
    float4 _304;
    float4 _305;
    if (_107)
    {
        float _248 = float((dot(_232, CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.x][0u]) < 0.0) ? (-1) : 1);
        float4 _250 = _232 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.x][0u] * _144.x) * _248);
        float _264 = float((dot(_250, CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.y][0u]) < 0.0) ? (-1) : 1);
        float4 _266 = _250 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.y][0u] * _144.y) * _264);
        float _280 = float((dot(_266, CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.z][0u]) < 0.0) ? (-1) : 1);
        float4 _282 = _266 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.z][0u] * _144.z) * _280);
        float _296 = float((dot(_282, CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.w][0u]) < 0.0) ? (-1) : 1);
        _304 = (((_237 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.x][1u] * _144.x) * _248)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.y][1u] * _144.y) * _264)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.z][1u] * _144.z) * _280)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.w][1u] * _144.w) * _296);
        _305 = _282 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_145.w][0u] * _144.w) * _296);
    }
    else
    {
        _304 = _237;
        _305 = _232;
    }
    float _307 = rsqrt(dot(_305, _305));
    float4 _308 = _305 * _307;
    float4 _309 = _304 * _307;
    float3 _310 = _308.xyz;
    float _312 = _308.w;
    float3 _330 = ((cross(_310, (_173 * _312) + cross(_310, _173)) * 2.0) + _173) + ((float3(((_309 * _312) - (_308 * _309.w)).xyz) + cross(_310, _309.xyz)) * 2.0);
    float _335 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _337 = cross(_310, in.in_var_TANGENT.xyz);
    float4 _338 = float4(_337.x, _337.y, _337.z, _89.w);
    _338.w = -dot(_310, in.in_var_TANGENT.xyz);
    float4 _343 = (in.in_var_TANGENT * _312) + _338;
    float3 _351 = -float3(((_308 * in.in_var_TANGENT.w) + _343).xyz).xyz;
    float _353 = _351.x;
    float4 _356 = float4(_353, _351.yz, _343.w);
    float4 _357 = _356 + _356;
    float3 _359 = float3(-1.0, 0.0, 1.0) * _357.w;
    float3 _364 = _357.xyz;
    float3 _366 = (_364 * _353) + ((_356.wzy * _359.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _372 = (_364 * _351.y) + ((_356.zwx * _359.zzx) + float3(0.0, -1.0, 0.0));
    float3x3 _383 = float3x3(_151[0].xyz, _165[1].xyz, _170[2].xyz);
    float3 _385 = _372 * _383;
    float3 _386 = (cross(_366, _372) * _335) * _383;
    out.gl_Position = (float4(_330.x, _330.y, _330.z, _100.w) * _170) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_366 * _383, _335);
    out.out_var_TEXCOORD2 = float4(_385.x, _385.y, _385.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_386.x, _386.y, _386.z, float4(0.0).w);
    return out;
}

