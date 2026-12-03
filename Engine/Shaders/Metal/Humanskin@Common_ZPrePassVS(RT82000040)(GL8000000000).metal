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

struct Common_ZPrePassVS_out
{
    float4 gl_Position [[position]];
};

struct Common_ZPrePassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_ZPrePassVS_out Common_ZPrePassVS(Common_ZPrePassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_ZPrePassVS_out out = {};
    float4 _79 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _83 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _120;
    int4 _121;
    if (_83)
    {
        _120 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _121 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _120 = float4(0.0);
        _121 = int4(0);
    }
    float4x4 _127 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _127[0] = CBPerDraw.CD_WorldMatrix[0];
    _127[1] = CBPerDraw.CD_WorldMatrix[1];
    _127[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _134 = _79.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _141 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _155 = float((dot(_141, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _157 = _141 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _155);
    float _173 = float((dot(_157, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _175 = _157 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _173);
    float _191 = float((dot(_175, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _193 = _175 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _191);
    float4 _198 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _155)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _173)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _191);
    float4 _265;
    float4 _266;
    if (_83)
    {
        float _209 = float((dot(_193, CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.x][0u]) < 0.0) ? (-1) : 1);
        float4 _211 = _193 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.x][0u] * _120.x) * _209);
        float _225 = float((dot(_211, CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.y][0u]) < 0.0) ? (-1) : 1);
        float4 _227 = _211 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.y][0u] * _120.y) * _225);
        float _241 = float((dot(_227, CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.z][0u]) < 0.0) ? (-1) : 1);
        float4 _243 = _227 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.z][0u] * _120.z) * _241);
        float _257 = float((dot(_243, CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.w][0u]) < 0.0) ? (-1) : 1);
        _265 = (((_198 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.x][1u] * _120.x) * _209)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.y][1u] * _120.y) * _225)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.z][1u] * _120.z) * _241)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.w][1u] * _120.w) * _257);
        _266 = _243 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_121.w][0u] * _120.w) * _257);
    }
    else
    {
        _265 = _198;
        _266 = _193;
    }
    float _268 = rsqrt(dot(_266, _266));
    float4 _269 = _266 * _268;
    float4 _270 = _265 * _268;
    float3 _271 = _269.xyz;
    float _273 = _269.w;
    float3 _291 = ((cross(_271, (_134 * _273) + cross(_271, _134)) * 2.0) + _134) + ((float3(((_270 * _273) - (_269 * _270.w)).xyz) + cross(_271, _270.xyz)) * 2.0);
    out.gl_Position = (float4(_291.x, _291.y, _291.z, _79.w) * _127) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    return out;
}

