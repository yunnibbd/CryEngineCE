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

constant float4 _93 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_COLOR0 [[user(locn4)]];
    float3 out_var_TEXCOORD4 [[user(locn5)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_ZPassVS_out out = {};
    float4 _105 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _113 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _150;
    int4 _151;
    if (_113)
    {
        _150 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _151 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _150 = float4(0.0);
        _151 = int4(0);
    }
    float4x4 _157 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _157[0] = CBPerDraw.CD_WorldMatrix[0];
    _157[1] = CBPerDraw.CD_WorldMatrix[1];
    _157[2] = CBPerDraw.CD_WorldMatrix[2];
    _157[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _171 = _157;
    _171[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _176 = _171;
    _176[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _179 = _105.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _186 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _200 = float((dot(_186, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _202 = _186 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _200);
    float _218 = float((dot(_202, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _220 = _202 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _218);
    float _236 = float((dot(_220, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _238 = _220 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _236);
    float4 _243 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _200)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _218)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _236);
    float4 _310;
    float4 _311;
    if (_113)
    {
        float _254 = float((dot(_238, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.x][0u]) < 0.0) ? (-1) : 1);
        float4 _256 = _238 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.x][0u] * _150.x) * _254);
        float _270 = float((dot(_256, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.y][0u]) < 0.0) ? (-1) : 1);
        float4 _272 = _256 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.y][0u] * _150.y) * _270);
        float _286 = float((dot(_272, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.z][0u]) < 0.0) ? (-1) : 1);
        float4 _288 = _272 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.z][0u] * _150.z) * _286);
        float _302 = float((dot(_288, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.w][0u]) < 0.0) ? (-1) : 1);
        _310 = (((_243 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.x][1u] * _150.x) * _254)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.y][1u] * _150.y) * _270)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.z][1u] * _150.z) * _286)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.w][1u] * _150.w) * _302);
        _311 = _288 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.w][0u] * _150.w) * _302);
    }
    else
    {
        _310 = _243;
        _311 = _238;
    }
    float _313 = rsqrt(dot(_311, _311));
    float4 _314 = _311 * _313;
    float4 _315 = _310 * _313;
    float3 _316 = _314.xyz;
    float _318 = _314.w;
    float3 _336 = ((cross(_316, (_179 * _318) + cross(_316, _179)) * 2.0) + _179) + ((float3(((_315 * _318) - (_314 * _315.w)).xyz) + cross(_316, _315.xyz)) * 2.0);
    float _341 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _343 = cross(_316, in.in_var_TANGENT.xyz);
    float4 _344 = float4(_343.x, _343.y, _343.z, _93.w);
    _344.w = -dot(_316, in.in_var_TANGENT.xyz);
    float4 _349 = (in.in_var_TANGENT * _318) + _344;
    float3 _357 = -float3(((_314 * in.in_var_TANGENT.w) + _349).xyz).xyz;
    float _359 = _357.x;
    float4 _362 = float4(_359, _357.yz, _349.w);
    float4 _363 = _362 + _362;
    float3 _365 = float3(-1.0, 0.0, 1.0) * _363.w;
    float3 _370 = _363.xyz;
    float3 _372 = (_370 * _359) + ((_362.wzy * _365.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _378 = (_370 * _357.y) + ((_362.zwx * _365.zzx) + float3(0.0, -1.0, 0.0));
    float4 _381 = float4(_336.x, _336.y, _336.z, _105.w) * _176;
    float3 _384 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3x3 _392 = float3x3(_157[0].xyz, _171[1].xyz, _176[2].xyz);
    float3 _394 = _378 * _392;
    float3 _395 = (cross(_372, _378) * _341) * _392;
    out.gl_Position = _381 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_372 * _392, _341);
    out.out_var_TEXCOORD2 = float4(_394.x, _394.y, _394.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_395.x, _395.y, _395.z, float4(0.0).w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    out.out_var_TEXCOORD4 = (_381.xyz + _384) - _384;
    return out;
}

