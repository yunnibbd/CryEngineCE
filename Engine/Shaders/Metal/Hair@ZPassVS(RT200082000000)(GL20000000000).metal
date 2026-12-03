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

constant float4 _89 = {};

struct ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex ZPassVS_out ZPassVS(ZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    ZPassVS_out out = {};
    float4 _98 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _105 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _142;
    int4 _143;
    if (_105)
    {
        _142 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _143 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _142 = float4(0.0);
        _143 = int4(0);
    }
    float4x4 _149 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _149[0] = CBPerDraw.CD_WorldMatrix[0];
    _149[1] = CBPerDraw.CD_WorldMatrix[1];
    _149[2] = CBPerDraw.CD_WorldMatrix[2];
    _149[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _163 = _149;
    _163[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _168 = _163;
    _168[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _171 = _98.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _178 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _192 = float((dot(_178, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _194 = _178 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _192);
    float _210 = float((dot(_194, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _212 = _194 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _210);
    float _228 = float((dot(_212, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _230 = _212 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _228);
    float4 _235 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _192)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _210)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _228);
    float4 _302;
    float4 _303;
    if (_105)
    {
        float _246 = float((dot(_230, CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.x][0u]) < 0.0) ? (-1) : 1);
        float4 _248 = _230 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.x][0u] * _142.x) * _246);
        float _262 = float((dot(_248, CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.y][0u]) < 0.0) ? (-1) : 1);
        float4 _264 = _248 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.y][0u] * _142.y) * _262);
        float _278 = float((dot(_264, CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.z][0u]) < 0.0) ? (-1) : 1);
        float4 _280 = _264 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.z][0u] * _142.z) * _278);
        float _294 = float((dot(_280, CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.w][0u]) < 0.0) ? (-1) : 1);
        _302 = (((_235 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.x][1u] * _142.x) * _246)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.y][1u] * _142.y) * _262)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.z][1u] * _142.z) * _278)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.w][1u] * _142.w) * _294);
        _303 = _280 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_143.w][0u] * _142.w) * _294);
    }
    else
    {
        _302 = _235;
        _303 = _230;
    }
    float _305 = rsqrt(dot(_303, _303));
    float4 _306 = _303 * _305;
    float4 _307 = _302 * _305;
    float3 _308 = _306.xyz;
    float _310 = _306.w;
    float3 _328 = ((cross(_308, (_171 * _310) + cross(_308, _171)) * 2.0) + _171) + ((float3(((_307 * _310) - (_306 * _307.w)).xyz) + cross(_308, _307.xyz)) * 2.0);
    float _333 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _335 = cross(_308, in.in_var_TANGENT.xyz);
    float4 _336 = float4(_335.x, _335.y, _335.z, _89.w);
    _336.w = -dot(_308, in.in_var_TANGENT.xyz);
    float4 _341 = (in.in_var_TANGENT * _310) + _336;
    float3 _349 = -float3(((_306 * in.in_var_TANGENT.w) + _341).xyz).xyz;
    float _351 = _349.x;
    float4 _354 = float4(_351, _349.yz, _341.w);
    float4 _355 = _354 + _354;
    float3 _357 = float3(-1.0, 0.0, 1.0) * _355.w;
    float3 _362 = _355.xyz;
    float3 _364 = (_362 * _351) + ((_354.wzy * _357.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _370 = (_362 * _349.y) + ((_354.zwx * _357.zzx) + float3(0.0, -1.0, 0.0));
    float4 _373 = float4(_328.x, _328.y, _328.z, _98.w) * _168;
    float3x3 _381 = float3x3(_149[0].xyz, _163[1].xyz, _168[2].xyz);
    float3 _385 = fast::normalize(_370 * _381);
    out.gl_Position = _373 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_364 * _381), _333 * precise::min(dot(fast::normalize(-_373.xyz), fast::normalize((cross(_364, _370) * _333) * _381)) + 0.100000001490116119384765625, 1.0));
    out.out_var_TEXCOORD2 = float4(_385.x, _385.y, _385.z, float4(0.0).w);
    return out;
}

