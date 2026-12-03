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

constant float4 _97 = {};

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
    float4 _108 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _115 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _152;
    int4 _153;
    if (_115)
    {
        _152 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _153 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _152 = float4(0.0);
        _153 = int4(0);
    }
    float4x4 _159 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _159[0] = CBPerDraw.CD_WorldMatrix[0];
    _159[1] = CBPerDraw.CD_WorldMatrix[1];
    _159[2] = CBPerDraw.CD_WorldMatrix[2];
    _159[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _173 = _159;
    _173[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _178 = _173;
    _178[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _181 = _108.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _188 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _202 = float((dot(_188, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _204 = _188 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _202);
    float _220 = float((dot(_204, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _222 = _204 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _220);
    float _238 = float((dot(_222, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _240 = _222 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _238);
    float4 _245 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _202)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _220)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _238);
    float4 _312;
    float4 _313;
    if (_115)
    {
        float _256 = float((dot(_240, CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.x][0u]) < 0.0) ? (-1) : 1);
        float4 _258 = _240 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.x][0u] * _152.x) * _256);
        float _272 = float((dot(_258, CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.y][0u]) < 0.0) ? (-1) : 1);
        float4 _274 = _258 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.y][0u] * _152.y) * _272);
        float _288 = float((dot(_274, CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.z][0u]) < 0.0) ? (-1) : 1);
        float4 _290 = _274 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.z][0u] * _152.z) * _288);
        float _304 = float((dot(_290, CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.w][0u]) < 0.0) ? (-1) : 1);
        _312 = (((_245 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.x][1u] * _152.x) * _256)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.y][1u] * _152.y) * _272)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.z][1u] * _152.z) * _288)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.w][1u] * _152.w) * _304);
        _313 = _290 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_153.w][0u] * _152.w) * _304);
    }
    else
    {
        _312 = _245;
        _313 = _240;
    }
    float _315 = rsqrt(dot(_313, _313));
    float4 _316 = _313 * _315;
    float4 _317 = _312 * _315;
    float3 _318 = _316.xyz;
    float _320 = _316.w;
    float3 _338 = ((cross(_318, (_181 * _320) + cross(_318, _181)) * 2.0) + _181) + ((float3(((_317 * _320) - (_316 * _317.w)).xyz) + cross(_318, _317.xyz)) * 2.0);
    float _343 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _345 = cross(_318, in.in_var_TANGENT.xyz);
    float4 _346 = float4(_345.x, _345.y, _345.z, _97.w);
    _346.w = -dot(_318, in.in_var_TANGENT.xyz);
    float4 _351 = (in.in_var_TANGENT * _320) + _346;
    float3 _359 = -float3(((_316 * in.in_var_TANGENT.w) + _351).xyz).xyz;
    float _361 = _359.x;
    float4 _364 = float4(_361, _359.yz, _351.w);
    float4 _365 = _364 + _364;
    float3 _367 = float3(-1.0, 0.0, 1.0) * _365.w;
    float3 _372 = _365.xyz;
    float3 _374 = (_372 * _361) + ((_364.wzy * _367.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _380 = (_372 * _359.y) + ((_364.zwx * _367.zzx) + float3(0.0, -1.0, 0.0));
    float4 _397 = CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _407 = float((dot(_397, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _409 = _397 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _407);
    float _421 = float((dot(_409, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _423 = _409 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _421);
    float _435 = float((dot(_423, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _437 = _423 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _435);
    float4 _442 = (((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _407)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _421)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _435);
    float4 _509;
    float4 _510;
    if (_115)
    {
        float _453 = float((dot(_437, CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.x][0u]) < 0.0) ? (-1) : 1);
        float4 _455 = _437 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.x][0u] * _152.x) * _453);
        float _469 = float((dot(_455, CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.y][0u]) < 0.0) ? (-1) : 1);
        float4 _471 = _455 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.y][0u] * _152.y) * _469);
        float _485 = float((dot(_471, CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.z][0u]) < 0.0) ? (-1) : 1);
        float4 _487 = _471 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.z][0u] * _152.z) * _485);
        float _501 = float((dot(_487, CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.w][0u]) < 0.0) ? (-1) : 1);
        _509 = (((_442 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.x][1u] * _152.x) * _453)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.y][1u] * _152.y) * _469)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.z][1u] * _152.z) * _485)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.w][1u] * _152.w) * _501);
        _510 = _487 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_153.w][0u] * _152.w) * _501);
    }
    else
    {
        _509 = _442;
        _510 = _437;
    }
    float _512 = rsqrt(dot(_510, _510));
    float4 _513 = _510 * _512;
    float4 _514 = _509 * _512;
    float3 _515 = _513.xyz;
    float _517 = _513.w;
    float3 _535 = ((cross(_515, (_181 * _517) + cross(_515, _181)) * 2.0) + _181) + ((float3(((_514 * _517) - (_513 * _514.w)).xyz) + cross(_515, _514.xyz)) * 2.0);
    float4 _538 = (float4(_535.x, _535.y, _535.z, _108.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjMatr);
    float2 _550 = (((_538.xy * float2(1.0, -1.0)) + _538.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3x3 _559 = float3x3(_159[0].xyz, _173[1].xyz, _178[2].xyz);
    float3 _561 = _380 * _559;
    float3 _562 = (cross(_374, _380) * _343) * _559;
    out.gl_Position = (float4(_338.x, _338.y, _338.z, _108.w) * _178) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_374 * _559, _343);
    out.out_var_TEXCOORD2 = float4(_561.x, _561.y, _561.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_562.x, _562.y, _562.z, float4(0.0).w);
    out.out_var_TEXCOORD4 = float4(_550.x, _550.y, _538.z, _538.w).xyw;
    return out;
}

