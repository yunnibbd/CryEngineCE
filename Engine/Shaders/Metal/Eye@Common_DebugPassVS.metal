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
    float4 _88 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _95 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _132;
    int4 _133;
    if (_95)
    {
        _132 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _133 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _132 = float4(0.0);
        _133 = int4(0);
    }
    float4x4 _139 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _139[0] = CBPerDraw.CD_WorldMatrix[0];
    _139[1] = CBPerDraw.CD_WorldMatrix[1];
    _139[2] = CBPerDraw.CD_WorldMatrix[2];
    _139[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _139[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _139[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _161 = _88.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _168 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _182 = float((dot(_168, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _184 = _168 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _182);
    float _200 = float((dot(_184, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _202 = _184 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _200);
    float _218 = float((dot(_202, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _220 = _202 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _218);
    float4 _225 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _182)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _200)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _218);
    float4 _292;
    float4 _293;
    if (_95)
    {
        float _236 = float((dot(_220, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.x][0u]) < 0.0) ? (-1) : 1);
        float4 _238 = _220 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.x][0u] * _132.x) * _236);
        float _252 = float((dot(_238, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.y][0u]) < 0.0) ? (-1) : 1);
        float4 _254 = _238 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.y][0u] * _132.y) * _252);
        float _268 = float((dot(_254, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.z][0u]) < 0.0) ? (-1) : 1);
        float4 _270 = _254 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.z][0u] * _132.z) * _268);
        float _284 = float((dot(_270, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.w][0u]) < 0.0) ? (-1) : 1);
        _292 = (((_225 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.x][1u] * _132.x) * _236)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.y][1u] * _132.y) * _252)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.z][1u] * _132.z) * _268)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.w][1u] * _132.w) * _284);
        _293 = _270 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.w][0u] * _132.w) * _284);
    }
    else
    {
        _292 = _225;
        _293 = _220;
    }
    float _295 = rsqrt(dot(_293, _293));
    float4 _296 = _293 * _295;
    float4 _297 = _292 * _295;
    float3 _298 = _296.xyz;
    float _300 = _296.w;
    float3 _318 = ((cross(_298, (_161 * _300) + cross(_298, _161)) * 2.0) + _161) + ((float3(((_297 * _300) - (_296 * _297.w)).xyz) + cross(_298, _297.xyz)) * 2.0);
    float4 _320 = float4(_318.x, _318.y, _318.z, _88.w) * _139;
    out.gl_Position = _320 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_320.x, _320.y, _320.z, float4(0.0).w);
    return out;
}

