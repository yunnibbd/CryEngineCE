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
    float3 _155 = _95.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _162 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _176 = float((dot(_162, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _178 = _162 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _176);
    float _194 = float((dot(_178, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _196 = _178 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _194);
    float _212 = float((dot(_196, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _214 = _196 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _212);
    float4 _219 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _176)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _194)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _212);
    float4 _286;
    float4 _287;
    if (_102)
    {
        float _230 = float((dot(_214, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.x][0u]) < 0.0) ? (-1) : 1);
        float4 _232 = _214 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.x][0u] * _139.x) * _230);
        float _246 = float((dot(_232, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.y][0u]) < 0.0) ? (-1) : 1);
        float4 _248 = _232 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.y][0u] * _139.y) * _246);
        float _262 = float((dot(_248, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.z][0u]) < 0.0) ? (-1) : 1);
        float4 _264 = _248 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.z][0u] * _139.z) * _262);
        float _278 = float((dot(_264, CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.w][0u]) < 0.0) ? (-1) : 1);
        _286 = (((_219 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.x][1u] * _139.x) * _230)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.y][1u] * _139.y) * _246)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.z][1u] * _139.z) * _262)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.w][1u] * _139.w) * _278);
        _287 = _264 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_140.w][0u] * _139.w) * _278);
    }
    else
    {
        _286 = _219;
        _287 = _214;
    }
    float _289 = rsqrt(dot(_287, _287));
    float4 _290 = _287 * _289;
    float4 _291 = _286 * _289;
    float3 _292 = _290.xyz;
    float _294 = _290.w;
    float3 _312 = ((cross(_292, (_155 * _294) + cross(_292, _155)) * 2.0) + _155) + ((float3(((_291 * _294) - (_290 * _291.w)).xyz) + cross(_292, _291.xyz)) * 2.0);
    float4 _314 = float4(_312.x, _312.y, _312.z, _95.w) * _148;
    float4 _315 = _314 * CBPerViewGlobal.CV_ViewProjNearestMatr;
    _98.z = _315.w;
    _98.w = fract(length(float3(CBPerDraw.CD_WorldMatrix[0].w, CBPerDraw.CD_WorldMatrix[1].w, CBPerDraw.CD_WorldMatrix[2].w) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w))) + 0.00999999977648258209228515625;
    float2 _346 = (((_315.xy * float2(1.0, -1.0)) + _315.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    out.gl_Position = _315;
    out.out_var_TEXCOORD0 = _98;
    out.out_var_TEXCOORD1_centroid = float4(_346.x, _346.y, _315.z, _315.w);
    out.out_var_TEXCOORD2 = CBPerDraw.CD_CustomData1;
    out.out_var_TEXCOORD3 = float4(_314.x, _314.y, _314.z, float4(0.0).w);
    return out;
}

