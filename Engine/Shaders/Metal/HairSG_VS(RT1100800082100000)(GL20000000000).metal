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
    float out_var_TEXCOORD1 [[user(locn1)]];
    float3 out_var_TEXCOORD2 [[user(locn2)]];
    float2 out_var_TEXCOORD3 [[user(locn3)]];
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
    float4 _93 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _97 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _134;
    int4 _135;
    if (_97)
    {
        _134 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _135 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _134 = float4(0.0);
        _135 = int4(0);
    }
    float4x4 _139 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _139[0] = CBPerDraw.CD_WorldMatrix[0];
    _139[1] = CBPerDraw.CD_WorldMatrix[1];
    _139[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _146 = _93.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _153 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _167 = float((dot(_153, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _169 = _153 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _167);
    float _185 = float((dot(_169, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _187 = _169 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _185);
    float _203 = float((dot(_187, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _205 = _187 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _203);
    float4 _210 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _167)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _185)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _203);
    float4 _277;
    float4 _278;
    if (_97)
    {
        float _221 = float((dot(_205, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.x][0u]) < 0.0) ? (-1) : 1);
        float4 _223 = _205 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.x][0u] * _134.x) * _221);
        float _237 = float((dot(_223, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.y][0u]) < 0.0) ? (-1) : 1);
        float4 _239 = _223 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.y][0u] * _134.y) * _237);
        float _253 = float((dot(_239, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.z][0u]) < 0.0) ? (-1) : 1);
        float4 _255 = _239 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.z][0u] * _134.z) * _253);
        float _269 = float((dot(_255, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.w][0u]) < 0.0) ? (-1) : 1);
        _277 = (((_210 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.x][1u] * _134.x) * _221)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.y][1u] * _134.y) * _237)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.z][1u] * _134.z) * _253)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.w][1u] * _134.w) * _269);
        _278 = _255 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.w][0u] * _134.w) * _269);
    }
    else
    {
        _277 = _210;
        _278 = _205;
    }
    float _280 = rsqrt(dot(_278, _278));
    float4 _281 = _278 * _280;
    float4 _282 = _277 * _280;
    float3 _283 = _281.xyz;
    float _285 = _281.w;
    float3 _303 = ((cross(_283, (_146 * _285) + cross(_283, _146)) * 2.0) + _146) + ((float3(((_282 * _285) - (_281 * _282.w)).xyz) + cross(_283, _282.xyz)) * 2.0);
    float4 _308 = (float4(_303.x, _303.y, _303.z, _93.w) * _139) * CBPerViewGlobal.CV_ViewProjMatr;
    out.gl_Position = _308;
    out.out_var_TEXCOORD0 = float2(0.0);
    out.out_var_TEXCOORD1 = (_308.z / CBPerPassShadowGen.CP_ShadowGen_FrustumInfo.y) + CBPerPassShadowGen.CP_ShadowGen_DepthTestBias.x;
    out.out_var_TEXCOORD2 = float3(0.0);
    out.out_var_TEXCOORD3 = float2(0.0);
    return out;
}

