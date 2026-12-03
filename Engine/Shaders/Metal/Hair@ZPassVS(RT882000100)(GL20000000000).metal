#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[496];
    float4x4 CM_MatrixTCM;
    float4 CM_DeformWave;
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float4 _0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount;
    float4 SecondaryHighlightColor;
    float4 _0ShiftVariation_1DiffuseWrap_2_3ThinHairThreshold;
};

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

constant float4 _100 = {};

struct ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float3 out_var_TEXCOORD3 [[user(locn3)]];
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

vertex ZPassVS_out ZPassVS(ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(2)]], constant type_CB_SkinQuat_Prev& CB_SkinQuat_Prev [[buffer(3)]], constant type_CBPerDraw& CBPerDraw [[buffer(4)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(5)]], uint gl_VertexIndex [[vertex_id]])
{
    ZPassVS_out out = {};
    float4 _109 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _112 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    bool _116 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _153;
    int4 _154;
    if (_116)
    {
        _153 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _154 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _153 = float4(0.0);
        _154 = int4(0);
    }
    float4x4 _160 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _160[0] = CBPerDraw.CD_WorldMatrix[0];
    _160[1] = CBPerDraw.CD_WorldMatrix[1];
    _160[2] = CBPerDraw.CD_WorldMatrix[2];
    _160[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _174 = _160;
    _174[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _179 = _174;
    _179[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _182 = _109.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _189 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _203 = float((dot(_189, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _205 = _189 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _203);
    float _221 = float((dot(_205, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _223 = _205 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _221);
    float _239 = float((dot(_223, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _241 = _223 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _239);
    float4 _246 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _203)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _221)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _239);
    float4 _313;
    float4 _314;
    if (_116)
    {
        float _257 = float((dot(_241, CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.x][0u]) < 0.0) ? (-1) : 1);
        float4 _259 = _241 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.x][0u] * _153.x) * _257);
        float _273 = float((dot(_259, CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.y][0u]) < 0.0) ? (-1) : 1);
        float4 _275 = _259 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.y][0u] * _153.y) * _273);
        float _289 = float((dot(_275, CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.z][0u]) < 0.0) ? (-1) : 1);
        float4 _291 = _275 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.z][0u] * _153.z) * _289);
        float _305 = float((dot(_291, CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.w][0u]) < 0.0) ? (-1) : 1);
        _313 = (((_246 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.x][1u] * _153.x) * _257)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.y][1u] * _153.y) * _273)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.z][1u] * _153.z) * _289)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.w][1u] * _153.w) * _305);
        _314 = _291 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_154.w][0u] * _153.w) * _305);
    }
    else
    {
        _313 = _246;
        _314 = _241;
    }
    float _316 = rsqrt(dot(_314, _314));
    float4 _317 = _314 * _316;
    float4 _318 = _313 * _316;
    float3 _319 = _317.xyz;
    float _321 = _317.w;
    float3 _339 = ((cross(_319, (_182 * _321) + cross(_319, _182)) * 2.0) + _182) + ((float3(((_318 * _321) - (_317 * _318.w)).xyz) + cross(_319, _318.xyz)) * 2.0);
    float _344 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _346 = cross(_319, in.in_var_TANGENT.xyz);
    float4 _347 = float4(_346.x, _346.y, _346.z, _100.w);
    _347.w = -dot(_319, in.in_var_TANGENT.xyz);
    float4 _352 = (in.in_var_TANGENT * _321) + _347;
    float3 _360 = -float3(((_317 * in.in_var_TANGENT.w) + _352).xyz).xyz;
    float _362 = _360.x;
    float4 _365 = float4(_362, _360.yz, _352.w);
    float4 _366 = _365 + _365;
    float3 _368 = float3(-1.0, 0.0, 1.0) * _366.w;
    float3 _373 = _366.xyz;
    float3 _375 = (_373 * _362) + ((_365.wzy * _368.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _381 = (_373 * _360.y) + ((_365.zwx * _368.zzx) + float3(0.0, -1.0, 0.0));
    float4 _384 = float4(_339.x, _339.y, _339.z, _109.w) * _179;
    float4 _398 = CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _408 = float((dot(_398, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _410 = _398 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _408);
    float _422 = float((dot(_410, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _424 = _410 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _422);
    float _436 = float((dot(_424, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _438 = _424 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _436);
    float4 _443 = (((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _408)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _422)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _436);
    float4 _510;
    float4 _511;
    if (_116)
    {
        float _454 = float((dot(_438, CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.x][0u]) < 0.0) ? (-1) : 1);
        float4 _456 = _438 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.x][0u] * _153.x) * _454);
        float _470 = float((dot(_456, CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.y][0u]) < 0.0) ? (-1) : 1);
        float4 _472 = _456 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.y][0u] * _153.y) * _470);
        float _486 = float((dot(_472, CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.z][0u]) < 0.0) ? (-1) : 1);
        float4 _488 = _472 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.z][0u] * _153.z) * _486);
        float _502 = float((dot(_488, CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.w][0u]) < 0.0) ? (-1) : 1);
        _510 = (((_443 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.x][1u] * _153.x) * _454)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.y][1u] * _153.y) * _470)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.z][1u] * _153.z) * _486)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.w][1u] * _153.w) * _502);
        _511 = _488 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_154.w][0u] * _153.w) * _502);
    }
    else
    {
        _510 = _443;
        _511 = _438;
    }
    float _513 = rsqrt(dot(_511, _511));
    float4 _514 = _511 * _513;
    float4 _515 = _510 * _513;
    float3 _516 = _514.xyz;
    float _518 = _514.w;
    float3 _536 = ((cross(_516, (_182 * _518) + cross(_516, _182)) * 2.0) + _182) + ((float3(((_515 * _518) - (_514 * _515.w)).xyz) + cross(_516, _515.xyz)) * 2.0);
    float4 _539 = (float4(_536.x, _536.y, _536.z, _109.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjMatr);
    float2 _551 = (((_539.xy * float2(1.0, -1.0)) + _539.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3x3 _560 = float3x3(_160[0].xyz, _174[1].xyz, _179[2].xyz);
    float3 _564 = fast::normalize(_381 * _560);
    float2 _583 = float2(PER_MATERIAL.CM_DetailTilingAndAlphaRef.z, CBPerDraw.CD_CustomData.w);
    out.gl_Position = _384 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(_112.x, _112.y, _583.y, _583.x);
    out.out_var_TEXCOORD1 = float4(fast::normalize(_375 * _560), _344 * precise::min(dot(fast::normalize(-_384.xyz), fast::normalize((cross(_375, _381) * _344) * _560)) + 0.100000001490116119384765625, 1.0));
    out.out_var_TEXCOORD2 = float4(_564.x, _564.y, _564.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_551.x, _551.y, _539.z, _539.w).xyw;
    return out;
}

