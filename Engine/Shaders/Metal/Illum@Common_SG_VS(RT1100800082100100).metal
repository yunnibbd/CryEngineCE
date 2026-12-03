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
    float out_var_TEXCOORD1 [[user(locn1)]];
    float3 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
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
    float4 _99 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _103 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _140;
    int4 _141;
    if (_103)
    {
        _140 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _141 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _140 = float4(0.0);
        _141 = int4(0);
    }
    float4x4 _147 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _147[0] = CBPerDraw.CD_WorldMatrix[0];
    _147[1] = CBPerDraw.CD_WorldMatrix[1];
    _147[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _154 = _99.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _161 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _175 = float((dot(_161, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _177 = _161 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _175);
    float _193 = float((dot(_177, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _195 = _177 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _193);
    float _211 = float((dot(_195, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _213 = _195 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _211);
    float4 _218 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _175)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _193)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _211);
    float4 _285;
    float4 _286;
    if (_103)
    {
        float _229 = float((dot(_213, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.x][0u]) < 0.0) ? (-1) : 1);
        float4 _231 = _213 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.x][0u] * _140.x) * _229);
        float _245 = float((dot(_231, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.y][0u]) < 0.0) ? (-1) : 1);
        float4 _247 = _231 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.y][0u] * _140.y) * _245);
        float _261 = float((dot(_247, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.z][0u]) < 0.0) ? (-1) : 1);
        float4 _263 = _247 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.z][0u] * _140.z) * _261);
        float _277 = float((dot(_263, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.w][0u]) < 0.0) ? (-1) : 1);
        _285 = (((_218 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.x][1u] * _140.x) * _229)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.y][1u] * _140.y) * _245)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.z][1u] * _140.z) * _261)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.w][1u] * _140.w) * _277);
        _286 = _263 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.w][0u] * _140.w) * _277);
    }
    else
    {
        _285 = _218;
        _286 = _213;
    }
    float _288 = rsqrt(dot(_286, _286));
    float4 _289 = _286 * _288;
    float4 _290 = _285 * _288;
    float3 _291 = _289.xyz;
    float _293 = _289.w;
    float3 _311 = ((cross(_291, (_154 * _293) + cross(_291, _154)) * 2.0) + _154) + ((float3(((_290 * _293) - (_289 * _290.w)).xyz) + cross(_291, _290.xyz)) * 2.0);
    float4 _318 = (float4(_311.x, _311.y, _311.z, _99.w) * _147) * CBPerViewGlobal.CV_ViewProjMatr;
    out.gl_Position = _318;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_TEXCOORD1 = (_318.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    out.out_var_TEXCOORD2 = (cross(in.in_var_TANGENT.xyz, float3(1.0)) * float(int(sign(in.in_var_TANGENT.w)))) * float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

