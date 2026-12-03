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

struct type_CB_SkinQuat_Prev
{
    float2x4 _g_SkinQuat_Prev[768];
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

constant float4 _95 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float3 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CB_SkinQuat_Prev& CB_SkinQuat_Prev [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_ZPassVS_out out = {};
    float4 _106 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _113 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _150;
    int4 _151;
    if (_113)
    {
        _150 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _151 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _150 = float4(0.0);
        _151 = int4(0);
    }
    float4x4 _157 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _157[0] = CBPerDraw.CD_WorldMatrix[0];
    _157[1] = CBPerDraw.CD_WorldMatrix[1];
    _157[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _164 = _106.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _171 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _185 = float((dot(_171, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _187 = _171 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _185);
    float _203 = float((dot(_187, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _205 = _187 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _203);
    float _221 = float((dot(_205, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _223 = _205 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _221);
    float4 _228 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _185)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _203)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _221);
    float4 _295;
    float4 _296;
    if (_113)
    {
        float _239 = float((dot(_223, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.x][0u]) < 0.0) ? (-1) : 1);
        float4 _241 = _223 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.x][0u] * _150.x) * _239);
        float _255 = float((dot(_241, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.y][0u]) < 0.0) ? (-1) : 1);
        float4 _257 = _241 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.y][0u] * _150.y) * _255);
        float _271 = float((dot(_257, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.z][0u]) < 0.0) ? (-1) : 1);
        float4 _273 = _257 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.z][0u] * _150.z) * _271);
        float _287 = float((dot(_273, CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.w][0u]) < 0.0) ? (-1) : 1);
        _295 = (((_228 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.x][1u] * _150.x) * _239)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.y][1u] * _150.y) * _255)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.z][1u] * _150.z) * _271)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.w][1u] * _150.w) * _287);
        _296 = _273 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_151.w][0u] * _150.w) * _287);
    }
    else
    {
        _295 = _228;
        _296 = _223;
    }
    float _298 = rsqrt(dot(_296, _296));
    float4 _299 = _296 * _298;
    float4 _300 = _295 * _298;
    float3 _301 = _299.xyz;
    float _303 = _299.w;
    float3 _321 = ((cross(_301, (_164 * _303) + cross(_301, _164)) * 2.0) + _164) + ((float3(((_300 * _303) - (_299 * _300.w)).xyz) + cross(_301, _300.xyz)) * 2.0);
    float _326 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _328 = cross(_301, in.in_var_TANGENT.xyz);
    float4 _329 = float4(_328.x, _328.y, _328.z, _95.w);
    _329.w = -dot(_301, in.in_var_TANGENT.xyz);
    float4 _334 = (in.in_var_TANGENT * _303) + _329;
    float3 _342 = -float3(((_299 * in.in_var_TANGENT.w) + _334).xyz).xyz;
    float _344 = _342.x;
    float4 _347 = float4(_344, _342.yz, _334.w);
    float4 _348 = _347 + _347;
    float3 _350 = float3(-1.0, 0.0, 1.0) * _348.w;
    float3 _355 = _348.xyz;
    float3 _357 = (_355 * _344) + ((_347.wzy * _350.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _363 = (_355 * _342.y) + ((_347.zwx * _350.zzx) + float3(0.0, -1.0, 0.0));
    float4 _380 = CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _390 = float((dot(_380, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _392 = _380 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _390);
    float _404 = float((dot(_392, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _406 = _392 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _404);
    float _418 = float((dot(_406, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _420 = _406 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _418);
    float4 _425 = (((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _390)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _404)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _418);
    float4 _492;
    float4 _493;
    if (_113)
    {
        float _436 = float((dot(_420, CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.x][0u]) < 0.0) ? (-1) : 1);
        float4 _438 = _420 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.x][0u] * _150.x) * _436);
        float _452 = float((dot(_438, CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.y][0u]) < 0.0) ? (-1) : 1);
        float4 _454 = _438 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.y][0u] * _150.y) * _452);
        float _468 = float((dot(_454, CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.z][0u]) < 0.0) ? (-1) : 1);
        float4 _470 = _454 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.z][0u] * _150.z) * _468);
        float _484 = float((dot(_470, CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.w][0u]) < 0.0) ? (-1) : 1);
        _492 = (((_425 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.x][1u] * _150.x) * _436)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.y][1u] * _150.y) * _452)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.z][1u] * _150.z) * _468)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.w][1u] * _150.w) * _484);
        _493 = _470 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_151.w][0u] * _150.w) * _484);
    }
    else
    {
        _492 = _425;
        _493 = _420;
    }
    float _495 = rsqrt(dot(_493, _493));
    float4 _496 = _493 * _495;
    float4 _497 = _492 * _495;
    float3 _498 = _496.xyz;
    float _500 = _496.w;
    float3 _518 = ((cross(_498, (_164 * _500) + cross(_498, _164)) * 2.0) + _164) + ((float3(((_497 * _500) - (_496 * _497.w)).xyz) + cross(_498, _497.xyz)) * 2.0);
    float4 _521 = (float4(_518.x, _518.y, _518.z, _106.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjNearestMatr);
    float2 _533 = (((_521.xy * float2(1.0, -1.0)) + _521.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3x3 _539 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float3 _541 = _363 * _539;
    float3 _542 = (cross(_357, _363) * _326) * _539;
    out.gl_Position = (float4(_321.x, _321.y, _321.z, _106.w) * _157) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_357 * _539, _326);
    out.out_var_TEXCOORD2 = float4(_541.x, _541.y, _541.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_542.x, _542.y, _542.z, float4(0.0).w);
    out.out_var_TEXCOORD4 = float4(_533.x, _533.y, _521.z, _521.w).xyw;
    return out;
}

