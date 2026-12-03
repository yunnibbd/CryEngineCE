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

struct HairSG_VS_out
{
    float2 out_var_TEXCOORD0 [[user(locn0)]];
    float3 out_var_TEXCOORD1 [[user(locn1)]];
    float2 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct HairSG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex HairSG_VS_out HairSG_VS(HairSG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    HairSG_VS_out out = {};
    float4 _91 = float4(in.in_var_POSITION.xyz, 1.0);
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
    float4x4 _137 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _137[0] = CBPerDraw.CD_WorldMatrix[0];
    _137[1] = CBPerDraw.CD_WorldMatrix[1];
    _137[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _144 = _91.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _151 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _165 = float((dot(_151, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _167 = _151 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _165);
    float _183 = float((dot(_167, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _185 = _167 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _183);
    float _201 = float((dot(_185, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _203 = _185 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _201);
    float4 _208 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _165)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _183)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _201);
    float4 _275;
    float4 _276;
    if (_95)
    {
        float _219 = float((dot(_203, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.x][0u]) < 0.0) ? (-1) : 1);
        float4 _221 = _203 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.x][0u] * _132.x) * _219);
        float _235 = float((dot(_221, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.y][0u]) < 0.0) ? (-1) : 1);
        float4 _237 = _221 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.y][0u] * _132.y) * _235);
        float _251 = float((dot(_237, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.z][0u]) < 0.0) ? (-1) : 1);
        float4 _253 = _237 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.z][0u] * _132.z) * _251);
        float _267 = float((dot(_253, CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.w][0u]) < 0.0) ? (-1) : 1);
        _275 = (((_208 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.x][1u] * _132.x) * _219)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.y][1u] * _132.y) * _235)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.z][1u] * _132.z) * _251)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.w][1u] * _132.w) * _267);
        _276 = _253 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_133.w][0u] * _132.w) * _267);
    }
    else
    {
        _275 = _208;
        _276 = _203;
    }
    float _278 = rsqrt(dot(_276, _276));
    float4 _279 = _276 * _278;
    float4 _280 = _275 * _278;
    float3 _281 = _279.xyz;
    float _283 = _279.w;
    float3 _301 = ((cross(_281, (_144 * _283) + cross(_281, _144)) * 2.0) + _144) + ((float3(((_280 * _283) - (_279 * _280.w)).xyz) + cross(_281, _280.xyz)) * 2.0);
    float4 _306 = (float4(_301.x, _301.y, _301.z, _91.w) * _137) * CBPerViewGlobal.CV_ViewProjMatr;
    _306.z = (_306.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _306.w;
    out.gl_Position = _306;
    out.out_var_TEXCOORD0 = float2(0.0);
    out.out_var_TEXCOORD1 = float3(0.0);
    out.out_var_TEXCOORD2 = float2(0.0);
    return out;
}

