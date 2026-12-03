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

struct Common_CustomRenderPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1_centroid [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct Common_CustomRenderPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_CustomRenderPassVS_out Common_CustomRenderPassVS(Common_CustomRenderPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_CustomRenderPassVS_out out = {};
    float4 _95 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _98 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    bool _102 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _139;
    int4 _140;
    if (_102)
    {
        _139 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _140 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _139 = float4(0.0);
        _140 = int4(0);
    }
    float4x4 _148 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _148[0] = CBPerDraw.CD_WorldMatrix[0];
    _148[1] = CBPerDraw.CD_WorldMatrix[1];
    _148[2] = CBPerDraw.CD_WorldMatrix[2];
    float _156 = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _148[0].w = _156;
    float _161 = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _148[1].w = _161;
    float _166 = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    _148[2].w = _166;
    float3 _170 = _95.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _177 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _191 = float((dot(_177, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _193 = _177 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _191);
    float _209 = float((dot(_193, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _211 = _193 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _209);
    float _227 = float((dot(_211, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _229 = _211 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _227);
    float4 _234 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _191)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _209)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _227);
    float4 _301;
    float4 _302;
    if (_102)
    {
        float _245 = float((dot(_229, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.x][0u]) < 0.0) ? (-1) : 1);
        float4 _247 = _229 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.x][0u] * _139.x) * _245);
        float _261 = float((dot(_247, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.y][0u]) < 0.0) ? (-1) : 1);
        float4 _263 = _247 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.y][0u] * _139.y) * _261);
        float _277 = float((dot(_263, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.z][0u]) < 0.0) ? (-1) : 1);
        float4 _279 = _263 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.z][0u] * _139.z) * _277);
        float _293 = float((dot(_279, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.w][0u]) < 0.0) ? (-1) : 1);
        _301 = (((_234 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.x][1u] * _139.x) * _245)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.y][1u] * _139.y) * _261)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.z][1u] * _139.z) * _277)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.w][1u] * _139.w) * _293);
        _302 = _279 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.w][0u] * _139.w) * _293);
    }
    else
    {
        _301 = _234;
        _302 = _229;
    }
    float _304 = rsqrt(dot(_302, _302));
    float4 _305 = _302 * _304;
    float4 _306 = _301 * _304;
    float3 _307 = _305.xyz;
    float _309 = _305.w;
    float3 _327 = ((cross(_307, (_170 * _309) + cross(_307, _170)) * 2.0) + _170) + ((float3(((_306 * _309) - (_305 * _306.w)).xyz) + cross(_307, _306.xyz)) * 2.0);
    float4 _329 = float4(_327.x, _327.y, _327.z, _95.w) * _148;
    float4 _330 = _329 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    _98.z = _330.w;
    _98.w = fract(length(float3(_156, _161, _166) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w))) + 0.00999999977648258209228515625;
    float2 _352 = (((_330.xy * float2(1.0, -1.0)) + _330.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _330;
    out.out_var_TEXCOORD0 = _98;
    out.out_var_TEXCOORD1_centroid = float4(_352.x, _352.y, _330.z, _330.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_329.x, _329.y, _329.z, float4(0.0).w);
    return out;
}

