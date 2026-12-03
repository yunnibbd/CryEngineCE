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

struct Common_DebugPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct Common_DebugPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_DebugPassVS_out Common_DebugPassVS(Common_DebugPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_DebugPassVS_out out = {};
    float4 _85 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _92 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _129;
    int4 _130;
    if (_92)
    {
        _129 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _130 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _129 = float4(0.0);
        _130 = int4(0);
    }
    float4x4 _136 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _136[0] = CBPerDraw.CD_WorldMatrix[0];
    _136[1] = CBPerDraw.CD_WorldMatrix[1];
    _136[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _143 = _85.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _150 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _164 = float((dot(_150, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _166 = _150 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _164);
    float _182 = float((dot(_166, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _184 = _166 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _182);
    float _200 = float((dot(_184, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _202 = _184 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _200);
    float4 _207 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _164)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _182)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _200);
    float4 _274;
    float4 _275;
    if (_92)
    {
        float _218 = float((dot(_202, CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.x][0u]) < 0.0) ? (-1) : 1);
        float4 _220 = _202 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.x][0u] * _129.x) * _218);
        float _234 = float((dot(_220, CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.y][0u]) < 0.0) ? (-1) : 1);
        float4 _236 = _220 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.y][0u] * _129.y) * _234);
        float _250 = float((dot(_236, CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.z][0u]) < 0.0) ? (-1) : 1);
        float4 _252 = _236 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.z][0u] * _129.z) * _250);
        float _266 = float((dot(_252, CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.w][0u]) < 0.0) ? (-1) : 1);
        _274 = (((_207 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.x][1u] * _129.x) * _218)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.y][1u] * _129.y) * _234)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.z][1u] * _129.z) * _250)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.w][1u] * _129.w) * _266);
        _275 = _252 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_130.w][0u] * _129.w) * _266);
    }
    else
    {
        _274 = _207;
        _275 = _202;
    }
    float _277 = rsqrt(dot(_275, _275));
    float4 _278 = _275 * _277;
    float4 _279 = _274 * _277;
    float3 _280 = _278.xyz;
    float _282 = _278.w;
    float3 _300 = ((cross(_280, (_143 * _282) + cross(_280, _143)) * 2.0) + _143) + ((float3(((_279 * _282) - (_278 * _279.w)).xyz) + cross(_280, _279.xyz)) * 2.0);
    float4 _302 = float4(_300.x, _300.y, _300.z, _85.w) * _136;
    out.gl_Position = _302 * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_302.x, _302.y, _302.z, float4(0.0).w);
    return out;
}

