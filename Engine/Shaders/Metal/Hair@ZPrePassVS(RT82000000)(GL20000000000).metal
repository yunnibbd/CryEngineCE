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

struct ZPrePassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct ZPrePassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex ZPrePassVS_out ZPrePassVS(ZPrePassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    ZPrePassVS_out out = {};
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
    float4x4 _131 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _131[0] = CBPerDraw.CD_WorldMatrix[0];
    _131[1] = CBPerDraw.CD_WorldMatrix[1];
    _131[2] = CBPerDraw.CD_WorldMatrix[2];
    _131[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _131[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _131[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _153 = _83.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _160 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _174 = float((dot(_160, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _176 = _160 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _174);
    float _192 = float((dot(_176, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _194 = _176 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _192);
    float _210 = float((dot(_194, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _212 = _194 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _210);
    float4 _217 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _174)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _192)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _210);
    float4 _284;
    float4 _285;
    if (_87)
    {
        float _228 = float((dot(_212, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.x][0u]) < 0.0) ? (-1) : 1);
        float4 _230 = _212 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.x][0u] * _124.x) * _228);
        float _244 = float((dot(_230, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.y][0u]) < 0.0) ? (-1) : 1);
        float4 _246 = _230 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.y][0u] * _124.y) * _244);
        float _260 = float((dot(_246, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.z][0u]) < 0.0) ? (-1) : 1);
        float4 _262 = _246 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.z][0u] * _124.z) * _260);
        float _276 = float((dot(_262, CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.w][0u]) < 0.0) ? (-1) : 1);
        _284 = (((_217 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.x][1u] * _124.x) * _228)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.y][1u] * _124.y) * _244)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.z][1u] * _124.z) * _260)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.w][1u] * _124.w) * _276);
        _285 = _262 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_125.w][0u] * _124.w) * _276);
    }
    else
    {
        _284 = _217;
        _285 = _212;
    }
    float _287 = rsqrt(dot(_285, _285));
    float4 _288 = _285 * _287;
    float4 _289 = _284 * _287;
    float3 _290 = _288.xyz;
    float _292 = _288.w;
    float3 _310 = ((cross(_290, (_153 * _292) + cross(_290, _153)) * 2.0) + _153) + ((float3(((_289 * _292) - (_288 * _289.w)).xyz) + cross(_290, _289.xyz)) * 2.0);
    out.gl_Position = (float4(_310.x, _310.y, _310.z, _83.w) * _131) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(0.0);
    return out;
}

