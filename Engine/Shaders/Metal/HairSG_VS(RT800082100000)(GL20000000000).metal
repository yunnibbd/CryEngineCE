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
    float4 _83 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _87 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _124;
    int4 _125;
    if (_87)
    {
        _124 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _125 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _124 = float4(0.0);
        _125 = int4(0);
    }
    float4x4 _129 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _129[0] = CBPerDraw.CD_WorldMatrix[0];
    _129[1] = CBPerDraw.CD_WorldMatrix[1];
    _129[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _136 = _83.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _143 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _157 = float((dot(_143, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _159 = _143 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _157);
    float _175 = float((dot(_159, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _177 = _159 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _175);
    float _193 = float((dot(_177, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _195 = _177 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _193);
    float4 _200 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _157)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _175)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _193);
    float4 _267;
    float4 _268;
    if (_87)
    {
        float _211 = float((dot(_195, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.x][0u]) < 0.0) ? (-1) : 1);
        float4 _213 = _195 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.x][0u] * _124.x) * _211);
        float _227 = float((dot(_213, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.y][0u]) < 0.0) ? (-1) : 1);
        float4 _229 = _213 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.y][0u] * _124.y) * _227);
        float _243 = float((dot(_229, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.z][0u]) < 0.0) ? (-1) : 1);
        float4 _245 = _229 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.z][0u] * _124.z) * _243);
        float _259 = float((dot(_245, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.w][0u]) < 0.0) ? (-1) : 1);
        _267 = (((_200 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.x][1u] * _124.x) * _211)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.y][1u] * _124.y) * _227)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.z][1u] * _124.z) * _243)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.w][1u] * _124.w) * _259);
        _268 = _245 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.w][0u] * _124.w) * _259);
    }
    else
    {
        _267 = _200;
        _268 = _195;
    }
    float _270 = rsqrt(dot(_268, _268));
    float4 _271 = _268 * _270;
    float4 _272 = _267 * _270;
    float3 _273 = _271.xyz;
    float _275 = _271.w;
    float3 _293 = ((cross(_273, (_136 * _275) + cross(_273, _136)) * 2.0) + _136) + ((float3(((_272 * _275) - (_271 * _272.w)).xyz) + cross(_273, _272.xyz)) * 2.0);
    float4 _298 = (float4(_293.x, _293.y, _293.z, _83.w) * _129) * CBPerViewGlobal.CV_ViewProjMatr;
    _298.z = (_298.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) * _298.w;
    out.gl_Position = _298;
    return out;
}

