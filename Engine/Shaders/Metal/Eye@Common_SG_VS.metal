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

struct type_CBPerPassShadowGen
{
    float4 CP_ShadowGen_LightPos;
    float4 CP_ShadowGen_ViewPos;
    float4 CP_ShadowGen_DepthTestBias;
    float4 CP_ShadowGen_FrustumInfo;
    float4 CP_ShadowGen_VegetationAlphaClamp;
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

struct Common_SG_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_SG_VS_out out = {};
    float4 _97 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _104 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _141;
    int4 _142;
    if (_104)
    {
        _141 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _142 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _141 = float4(0.0);
        _142 = int4(0);
    }
    float4x4 _148 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _148[0] = CBPerDraw.CD_WorldMatrix[0];
    _148[1] = CBPerDraw.CD_WorldMatrix[1];
    _148[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _155 = _97.xyz + CBPerDraw.CD_SkinningInfo.xyz;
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
    if (_104)
    {
        float _230 = float((dot(_214, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.x][0u]) < 0.0) ? (-1) : 1);
        float4 _232 = _214 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.x][0u] * _141.x) * _230);
        float _246 = float((dot(_232, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.y][0u]) < 0.0) ? (-1) : 1);
        float4 _248 = _232 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.y][0u] * _141.y) * _246);
        float _262 = float((dot(_248, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.z][0u]) < 0.0) ? (-1) : 1);
        float4 _264 = _248 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.z][0u] * _141.z) * _262);
        float _278 = float((dot(_264, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.w][0u]) < 0.0) ? (-1) : 1);
        _286 = (((_219 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.x][1u] * _141.x) * _230)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.y][1u] * _141.y) * _246)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.z][1u] * _141.z) * _262)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.w][1u] * _141.w) * _278);
        _287 = _264 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.w][0u] * _141.w) * _278);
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
    float4 _319 = (float4(_312.x, _312.y, _312.z, _97.w) * _148) * CBPerViewGlobal.CV_ViewProjMatr;
    _319.z = (_319.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _319.w;
    out.gl_Position = _319;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0).xy;
    out.out_var_TEXCOORD1 = (cross(in.in_var_TANGENT.xyz, float3(1.0)) * float(int(sign(in.in_var_TANGENT.w)))) * float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    out.out_var_TEXCOORD2 = float2(0.0);
    return out;
}

