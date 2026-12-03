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
    float out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct Common_SG_VS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassShadowGen& CBPerPassShadowGen [[buffer(1)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_SG_VS_out out = {};
    float4 _87 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _91 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _128;
    int4 _129;
    if (_91)
    {
        _128 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _129 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _128 = float4(0.0);
        _129 = int4(0);
    }
    float4x4 _135 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _135[0] = CBPerDraw.CD_WorldMatrix[0];
    _135[1] = CBPerDraw.CD_WorldMatrix[1];
    _135[2] = CBPerDraw.CD_WorldMatrix[2];
    _135[0].w = CBPerDraw.CD_WorldMatrix[0].w + CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _135[1].w = CBPerDraw.CD_WorldMatrix[1].w + CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _135[2].w = CBPerDraw.CD_WorldMatrix[2].w + CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _157 = _87.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _164 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _178 = float((dot(_164, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _180 = _164 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _178);
    float _196 = float((dot(_180, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _198 = _180 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _196);
    float _214 = float((dot(_198, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _216 = _198 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _214);
    float4 _221 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _178)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _196)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _214);
    float4 _288;
    float4 _289;
    if (_91)
    {
        float _232 = float((dot(_216, CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.x][0u]) < 0.0) ? (-1) : 1);
        float4 _234 = _216 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.x][0u] * _128.x) * _232);
        float _248 = float((dot(_234, CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.y][0u]) < 0.0) ? (-1) : 1);
        float4 _250 = _234 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.y][0u] * _128.y) * _248);
        float _264 = float((dot(_250, CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.z][0u]) < 0.0) ? (-1) : 1);
        float4 _266 = _250 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.z][0u] * _128.z) * _264);
        float _280 = float((dot(_266, CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.w][0u]) < 0.0) ? (-1) : 1);
        _288 = (((_221 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.x][1u] * _128.x) * _232)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.y][1u] * _128.y) * _248)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.z][1u] * _128.z) * _264)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.w][1u] * _128.w) * _280);
        _289 = _266 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_129.w][0u] * _128.w) * _280);
    }
    else
    {
        _288 = _221;
        _289 = _216;
    }
    float _291 = rsqrt(dot(_289, _289));
    float4 _292 = _289 * _291;
    float4 _293 = _288 * _291;
    float3 _294 = _292.xyz;
    float _296 = _292.w;
    float3 _314 = ((cross(_294, (_157 * _296) + cross(_294, _157)) * 2.0) + _157) + ((float3(((_293 * _296) - (_292 * _293.w)).xyz) + cross(_294, _293.xyz)) * 2.0);
    float4 _317 = (float4(_314.x, _314.y, _314.z, _87.w) * _135) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.gl_Position = _317;
    out.out_var_TEXCOORD0 = (_317.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    return out;
}

