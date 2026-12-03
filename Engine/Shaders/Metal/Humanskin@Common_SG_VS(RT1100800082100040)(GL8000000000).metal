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
    float4 _101 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _108 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _145;
    int4 _146;
    if (_108)
    {
        _145 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _146 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _145 = float4(0.0);
        _146 = int4(0);
    }
    float4x4 _152 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _152[0] = CBPerDraw.CD_WorldMatrix[0];
    _152[1] = CBPerDraw.CD_WorldMatrix[1];
    _152[2] = CBPerDraw.CD_WorldMatrix[2];
    _152[0].w = CBPerDraw.CD_WorldMatrix[0].w + CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _166 = _152;
    _166[1].w = CBPerDraw.CD_WorldMatrix[1].w + CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _171 = _166;
    _171[2].w = CBPerDraw.CD_WorldMatrix[2].w + CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _174 = _101.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _181 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _195 = float((dot(_181, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _197 = _181 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _195);
    float _213 = float((dot(_197, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _215 = _197 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _213);
    float _231 = float((dot(_215, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _233 = _215 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _231);
    float4 _238 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _195)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _213)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _231);
    float4 _305;
    float4 _306;
    if (_108)
    {
        float _249 = float((dot(_233, CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.x][0u]) < 0.0) ? (-1) : 1);
        float4 _251 = _233 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.x][0u] * _145.x) * _249);
        float _265 = float((dot(_251, CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.y][0u]) < 0.0) ? (-1) : 1);
        float4 _267 = _251 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.y][0u] * _145.y) * _265);
        float _281 = float((dot(_267, CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.z][0u]) < 0.0) ? (-1) : 1);
        float4 _283 = _267 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.z][0u] * _145.z) * _281);
        float _297 = float((dot(_283, CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.w][0u]) < 0.0) ? (-1) : 1);
        _305 = (((_238 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.x][1u] * _145.x) * _249)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.y][1u] * _145.y) * _265)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.z][1u] * _145.z) * _281)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.w][1u] * _145.w) * _297);
        _306 = _283 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_146.w][0u] * _145.w) * _297);
    }
    else
    {
        _305 = _238;
        _306 = _233;
    }
    float _308 = rsqrt(dot(_306, _306));
    float4 _309 = _306 * _308;
    float4 _310 = _305 * _308;
    float3 _311 = _309.xyz;
    float _313 = _309.w;
    float3 _331 = ((cross(_311, (_174 * _313) + cross(_311, _174)) * 2.0) + _174) + ((float3(((_310 * _313) - (_309 * _310.w)).xyz) + cross(_311, _310.xyz)) * 2.0);
    float4 _338 = (float4(_331.x, _331.y, _331.z, _101.w) * _171) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.gl_Position = _338;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0).xy;
    out.out_var_TEXCOORD1 = (_338.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    out.out_var_TEXCOORD2 = (cross(in.in_var_TANGENT.xyz, float3(1.0)) * float(int(sign(in.in_var_TANGENT.w)))) * float3x3(_152[0].xyz, _166[1].xyz, _171[2].xyz);
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

