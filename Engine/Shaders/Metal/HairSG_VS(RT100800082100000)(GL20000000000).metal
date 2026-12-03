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
    float out_var_TEXCOORD0 [[user(locn0)]];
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
    float4 _85 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _89 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _126;
    int4 _127;
    if (_89)
    {
        _126 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _127 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _126 = float4(0.0);
        _127 = int4(0);
    }
    float4x4 _131 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _131[0] = CBPerDraw.CD_WorldMatrix[0];
    _131[1] = CBPerDraw.CD_WorldMatrix[1];
    _131[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _138 = _85.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _145 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _159 = float((dot(_145, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _161 = _145 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _159);
    float _177 = float((dot(_161, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _179 = _161 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _177);
    float _195 = float((dot(_179, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _197 = _179 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _195);
    float4 _202 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _159)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _177)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _195);
    float4 _269;
    float4 _270;
    if (_89)
    {
        float _213 = float((dot(_197, CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.x][0u]) < 0.0) ? (-1) : 1);
        float4 _215 = _197 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.x][0u] * _126.x) * _213);
        float _229 = float((dot(_215, CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.y][0u]) < 0.0) ? (-1) : 1);
        float4 _231 = _215 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.y][0u] * _126.y) * _229);
        float _245 = float((dot(_231, CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.z][0u]) < 0.0) ? (-1) : 1);
        float4 _247 = _231 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.z][0u] * _126.z) * _245);
        float _261 = float((dot(_247, CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.w][0u]) < 0.0) ? (-1) : 1);
        _269 = (((_202 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.x][1u] * _126.x) * _213)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.y][1u] * _126.y) * _229)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.z][1u] * _126.z) * _245)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.w][1u] * _126.w) * _261);
        _270 = _247 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_127.w][0u] * _126.w) * _261);
    }
    else
    {
        _269 = _202;
        _270 = _197;
    }
    float _272 = rsqrt(dot(_270, _270));
    float4 _273 = _270 * _272;
    float4 _274 = _269 * _272;
    float3 _275 = _273.xyz;
    float _277 = _273.w;
    float3 _295 = ((cross(_275, (_138 * _277) + cross(_275, _138)) * 2.0) + _138) + ((float3(((_274 * _277) - (_273 * _274.w)).xyz) + cross(_275, _274.xyz)) * 2.0);
    float4 _300 = (float4(_295.x, _295.y, _295.z, _85.w) * _131) * CBPerViewGlobal.CV_ViewProjMatr;
    out.gl_Position = _300;
    out.out_var_TEXCOORD0 = (_300.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    return out;
}

