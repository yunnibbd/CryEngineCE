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

constant float4 _95 = {};

struct HairVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 gl_Position [[position]];
};

struct HairVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex HairVS_out HairVS(HairVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    HairVS_out out = {};
    float4 _104 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _111 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _148;
    int4 _149;
    if (_111)
    {
        _148 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _149 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _148 = float4(0.0);
        _149 = int4(0);
    }
    float4x4 _155 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _155[0] = CBPerDraw.CD_WorldMatrix[0];
    _155[1] = CBPerDraw.CD_WorldMatrix[1];
    _155[2] = CBPerDraw.CD_WorldMatrix[2];
    _155[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _169 = _155;
    _169[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _174 = _169;
    _174[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _177 = _104.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _184 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _198 = float((dot(_184, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _200 = _184 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _198);
    float _216 = float((dot(_200, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _218 = _200 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _216);
    float _234 = float((dot(_218, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _236 = _218 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _234);
    float4 _241 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _198)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _216)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _234);
    float4 _308;
    float4 _309;
    if (_111)
    {
        float _252 = float((dot(_236, CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.x][0u]) < 0.0) ? (-1) : 1);
        float4 _254 = _236 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.x][0u] * _148.x) * _252);
        float _268 = float((dot(_254, CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.y][0u]) < 0.0) ? (-1) : 1);
        float4 _270 = _254 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.y][0u] * _148.y) * _268);
        float _284 = float((dot(_270, CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.z][0u]) < 0.0) ? (-1) : 1);
        float4 _286 = _270 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.z][0u] * _148.z) * _284);
        float _300 = float((dot(_286, CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.w][0u]) < 0.0) ? (-1) : 1);
        _308 = (((_241 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.x][1u] * _148.x) * _252)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.y][1u] * _148.y) * _268)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.z][1u] * _148.z) * _284)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.w][1u] * _148.w) * _300);
        _309 = _286 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_149.w][0u] * _148.w) * _300);
    }
    else
    {
        _308 = _241;
        _309 = _236;
    }
    float _311 = rsqrt(dot(_309, _309));
    float4 _312 = _309 * _311;
    float4 _313 = _308 * _311;
    float3 _314 = _312.xyz;
    float _316 = _312.w;
    float3 _334 = ((cross(_314, (_177 * _316) + cross(_314, _177)) * 2.0) + _177) + ((float3(((_313 * _316) - (_312 * _313.w)).xyz) + cross(_314, _313.xyz)) * 2.0);
    float _339 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _341 = cross(_314, in.in_var_TANGENT.xyz);
    float4 _342 = float4(_341.x, _341.y, _341.z, _95.w);
    _342.w = -dot(_314, in.in_var_TANGENT.xyz);
    float4 _347 = (in.in_var_TANGENT * _316) + _342;
    float3 _355 = -float3(((_312 * in.in_var_TANGENT.w) + _347).xyz).xyz;
    float _357 = _355.x;
    float4 _360 = float4(_357, _355.yz, _347.w);
    float4 _361 = _360 + _360;
    float3 _363 = float3(-1.0, 0.0, 1.0) * _361.w;
    float3 _368 = _361.xyz;
    float4 _377 = float4(_334.x, _334.y, _334.z, _104.w) * _174;
    float4 _378 = _377 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float3x3 _385 = float3x3(_155[0].xyz, _169[1].xyz, _174[2].xyz);
    float3 _389 = fast::normalize(((_368 * _355.y) + ((_360.zwx * _363.zzx) + float3(0.0, -1.0, 0.0))) * _385);
    float4 _393 = float4(fast::normalize(((_368 * _357) + ((_360.wzy * _363.zxz) + float3(-1.0, 0.0, 0.0))) * _385), _339);
    float4 _394 = float4(_389.x, _389.y, _389.z, float4(0.0).w);
    float4 _395 = float4(_377.x, _377.y, _377.z, float4(0.0).w);
    float2 _407 = (((_378.xy * float2(1.0, -1.0)) + _378.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    _395.w = 1.0;
    _393.w = _339 * ((dot(fast::normalize(-_395.xyz), fast::normalize(cross(_393.xyz, _389.xyz)) * _339) * 0.800000011920928955078125) + 0.20000000298023223876953125);
    _394.w = 2.0;
    out.gl_Position = _378;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = _393;
    out.out_var_TEXCOORD2 = _394;
    out.out_var_TEXCOORD3 = _395;
    out.out_var_TEXCOORD4 = float4(_407.x, _407.y, _378.z, _378.w);
    return out;
}

