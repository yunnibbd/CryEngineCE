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

constant float4 _96 = {};

struct SkinZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float3 out_var_TEXCOORD3 [[user(locn3)]];
    float4 gl_Position [[position]];
};

struct SkinZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex SkinZPassVS_out SkinZPassVS(SkinZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CB_SkinQuat_Prev& CB_SkinQuat_Prev [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    SkinZPassVS_out out = {};
    float4 _105 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _112 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _149;
    int4 _150;
    if (_112)
    {
        _149 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _150 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _149 = float4(0.0);
        _150 = int4(0);
    }
    float4x4 _156 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _156[0] = CBPerDraw.CD_WorldMatrix[0];
    _156[1] = CBPerDraw.CD_WorldMatrix[1];
    _156[2] = CBPerDraw.CD_WorldMatrix[2];
    _156[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _170 = _156;
    _170[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _175 = _170;
    _175[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _178 = _105.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _185 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _199 = float((dot(_185, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _201 = _185 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _199);
    float _217 = float((dot(_201, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _219 = _201 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _217);
    float _235 = float((dot(_219, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _237 = _219 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _235);
    float4 _242 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _199)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _217)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _235);
    float4 _309;
    float4 _310;
    if (_112)
    {
        float _253 = float((dot(_237, CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.x][0u]) < 0.0) ? (-1) : 1);
        float4 _255 = _237 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.x][0u] * _149.x) * _253);
        float _269 = float((dot(_255, CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.y][0u]) < 0.0) ? (-1) : 1);
        float4 _271 = _255 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.y][0u] * _149.y) * _269);
        float _285 = float((dot(_271, CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.z][0u]) < 0.0) ? (-1) : 1);
        float4 _287 = _271 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.z][0u] * _149.z) * _285);
        float _301 = float((dot(_287, CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.w][0u]) < 0.0) ? (-1) : 1);
        _309 = (((_242 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.x][1u] * _149.x) * _253)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.y][1u] * _149.y) * _269)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.z][1u] * _149.z) * _285)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.w][1u] * _149.w) * _301);
        _310 = _287 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_150.w][0u] * _149.w) * _301);
    }
    else
    {
        _309 = _242;
        _310 = _237;
    }
    float _312 = rsqrt(dot(_310, _310));
    float4 _313 = _310 * _312;
    float4 _314 = _309 * _312;
    float3 _315 = _313.xyz;
    float _317 = _313.w;
    float3 _335 = ((cross(_315, (_178 * _317) + cross(_315, _178)) * 2.0) + _178) + ((float3(((_314 * _317) - (_313 * _314.w)).xyz) + cross(_315, _314.xyz)) * 2.0);
    float3 _342 = cross(_315, in.in_var_TANGENT.xyz);
    float4 _343 = float4(_342.x, _342.y, _342.z, _96.w);
    _343.w = -dot(_315, in.in_var_TANGENT.xyz);
    float4 _348 = (in.in_var_TANGENT * _317) + _343;
    float3 _356 = -float3(((_313 * in.in_var_TANGENT.w) + _348).xyz).xyz;
    float _358 = _356.x;
    float4 _361 = float4(_358, _356.yz, _348.w);
    float4 _362 = _361 + _361;
    float3 _364 = float3(-1.0, 0.0, 1.0) * _362.w;
    float3 _369 = _362.xyz;
    float4 _392 = CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _402 = float((dot(_392, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _404 = _392 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _402);
    float _416 = float((dot(_404, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _418 = _404 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _416);
    float _430 = float((dot(_418, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _432 = _418 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _430);
    float4 _437 = (((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _402)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _416)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _430);
    float4 _504;
    float4 _505;
    if (_112)
    {
        float _448 = float((dot(_432, CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.x][0u]) < 0.0) ? (-1) : 1);
        float4 _450 = _432 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.x][0u] * _149.x) * _448);
        float _464 = float((dot(_450, CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.y][0u]) < 0.0) ? (-1) : 1);
        float4 _466 = _450 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.y][0u] * _149.y) * _464);
        float _480 = float((dot(_466, CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.z][0u]) < 0.0) ? (-1) : 1);
        float4 _482 = _466 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.z][0u] * _149.z) * _480);
        float _496 = float((dot(_482, CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.w][0u]) < 0.0) ? (-1) : 1);
        _504 = (((_437 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.x][1u] * _149.x) * _448)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.y][1u] * _149.y) * _464)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.z][1u] * _149.z) * _480)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.w][1u] * _149.w) * _496);
        _505 = _482 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_150.w][0u] * _149.w) * _496);
    }
    else
    {
        _504 = _437;
        _505 = _432;
    }
    float _507 = rsqrt(dot(_505, _505));
    float4 _508 = _505 * _507;
    float4 _509 = _504 * _507;
    float3 _510 = _508.xyz;
    float _512 = _508.w;
    float3 _530 = ((cross(_510, (_178 * _512) + cross(_510, _178)) * 2.0) + _178) + ((float3(((_509 * _512) - (_508 * _509.w)).xyz) + cross(_510, _509.xyz)) * 2.0);
    float4 _533 = (float4(_530.x, _530.y, _530.z, _105.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjMatr);
    float2 _545 = (((_533.xy * float2(1.0, -1.0)) + _533.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3x3 _554 = float3x3(_156[0].xyz, _170[1].xyz, _175[2].xyz);
    float3 _558 = fast::normalize(((_369 * _356.y) + ((_361.zwx * _364.zzx) + float3(0.0, -1.0, 0.0))) * _554);
    out.gl_Position = (float4(_335.x, _335.y, _335.z, _105.w) * _175) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(((_369 * _358) + ((_361.wzy * _364.zxz) + float3(-1.0, 0.0, 0.0))) * _554), float(int(sign(in.in_var_TANGENT.w))));
    out.out_var_TEXCOORD2 = float4(_558.x, _558.y, _558.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_545.x, _545.y, _533.z, _533.w).xyw;
    return out;
}

