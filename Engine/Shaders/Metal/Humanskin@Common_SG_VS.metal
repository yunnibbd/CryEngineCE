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

vertex Common_SG_VS_out Common_SG_VS(Common_SG_VS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_SG_VS_out out = {};
    float4 _96 = float4(in.in_var_POSITION.xyz, 1.0);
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
    _147[0].w = CBPerDraw.CD_WorldMatrix[0].w + CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _161 = _147;
    _161[1].w = CBPerDraw.CD_WorldMatrix[1].w + CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _166 = _161;
    _166[2].w = CBPerDraw.CD_WorldMatrix[2].w + CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _169 = _96.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _176 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _190 = float((dot(_176, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _192 = _176 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _190);
    float _208 = float((dot(_192, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _210 = _192 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _208);
    float _226 = float((dot(_210, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _228 = _210 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _226);
    float4 _233 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _190)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _208)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _226);
    float4 _300;
    float4 _301;
    if (_103)
    {
        float _244 = float((dot(_228, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.x][0u]) < 0.0) ? (-1) : 1);
        float4 _246 = _228 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.x][0u] * _140.x) * _244);
        float _260 = float((dot(_246, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.y][0u]) < 0.0) ? (-1) : 1);
        float4 _262 = _246 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.y][0u] * _140.y) * _260);
        float _276 = float((dot(_262, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.z][0u]) < 0.0) ? (-1) : 1);
        float4 _278 = _262 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.z][0u] * _140.z) * _276);
        float _292 = float((dot(_278, CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.w][0u]) < 0.0) ? (-1) : 1);
        _300 = (((_233 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.x][1u] * _140.x) * _244)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.y][1u] * _140.y) * _260)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.z][1u] * _140.z) * _276)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.w][1u] * _140.w) * _292);
        _301 = _278 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_141.w][0u] * _140.w) * _292);
    }
    else
    {
        _300 = _233;
        _301 = _228;
    }
    float _303 = rsqrt(dot(_301, _301));
    float4 _304 = _301 * _303;
    float4 _305 = _300 * _303;
    float3 _306 = _304.xyz;
    float _308 = _304.w;
    float3 _326 = ((cross(_306, (_169 * _308) + cross(_306, _169)) * 2.0) + _169) + ((float3(((_305 * _308) - (_304 * _305.w)).xyz) + cross(_306, _305.xyz)) * 2.0);
    out.gl_Position = (float4(_326.x, _326.y, _326.z, _96.w) * _166) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0).xy;
    out.out_var_TEXCOORD1 = (cross(in.in_var_TANGENT.xyz, float3(1.0)) * float(int(sign(in.in_var_TANGENT.w)))) * float3x3(_147[0].xyz, _161[1].xyz, _166[2].xyz);
    out.out_var_TEXCOORD2 = float2(0.0);
    return out;
}

