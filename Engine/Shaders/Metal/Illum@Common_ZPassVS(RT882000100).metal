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
    float _0EmittanceMapGamma_1_2_3;
    char _m5_pad[88];
    float2 _0_1SSSIndex_2_3;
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
constant float4 _101 = {};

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

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(2)]], constant type_CB_SkinQuat_Prev& CB_SkinQuat_Prev [[buffer(3)]], constant type_CBPerDraw& CBPerDraw [[buffer(4)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(5)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_ZPassVS_out out = {};
    float4 _110 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _117 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _154;
    int4 _155;
    if (_117)
    {
        _154 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _155 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _154 = float4(0.0);
        _155 = int4(0);
    }
    float4x4 _161 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _161[0] = CBPerDraw.CD_WorldMatrix[0];
    _161[1] = CBPerDraw.CD_WorldMatrix[1];
    _161[2] = CBPerDraw.CD_WorldMatrix[2];
    _161[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _175 = _161;
    _175[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _180 = _175;
    _180[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _183 = _110.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _190 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _204 = float((dot(_190, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _206 = _190 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _204);
    float _222 = float((dot(_206, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _224 = _206 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _222);
    float _240 = float((dot(_224, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _242 = _224 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _240);
    float4 _247 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _204)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _222)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _240);
    float4 _314;
    float4 _315;
    if (_117)
    {
        float _258 = float((dot(_242, CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.x][0u]) < 0.0) ? (-1) : 1);
        float4 _260 = _242 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.x][0u] * _154.x) * _258);
        float _274 = float((dot(_260, CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.y][0u]) < 0.0) ? (-1) : 1);
        float4 _276 = _260 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.y][0u] * _154.y) * _274);
        float _290 = float((dot(_276, CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.z][0u]) < 0.0) ? (-1) : 1);
        float4 _292 = _276 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.z][0u] * _154.z) * _290);
        float _306 = float((dot(_292, CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.w][0u]) < 0.0) ? (-1) : 1);
        _314 = (((_247 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.x][1u] * _154.x) * _258)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.y][1u] * _154.y) * _274)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.z][1u] * _154.z) * _290)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.w][1u] * _154.w) * _306);
        _315 = _292 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_155.w][0u] * _154.w) * _306);
    }
    else
    {
        _314 = _247;
        _315 = _242;
    }
    float _317 = rsqrt(dot(_315, _315));
    float4 _318 = _315 * _317;
    float4 _319 = _314 * _317;
    float3 _320 = _318.xyz;
    float _322 = _318.w;
    float3 _340 = ((cross(_320, (_183 * _322) + cross(_320, _183)) * 2.0) + _183) + ((float3(((_319 * _322) - (_318 * _319.w)).xyz) + cross(_320, _319.xyz)) * 2.0);
    float _345 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _347 = cross(_320, in.in_var_TANGENT.xyz);
    float4 _348 = float4(_347.x, _347.y, _347.z, _100.w);
    _348.w = -dot(_320, in.in_var_TANGENT.xyz);
    float4 _353 = (in.in_var_TANGENT * _322) + _348;
    float3 _361 = -float3(((_318 * in.in_var_TANGENT.w) + _353).xyz).xyz;
    float _363 = _361.x;
    float4 _366 = float4(_363, _361.yz, _353.w);
    float4 _367 = _366 + _366;
    float3 _369 = float3(-1.0, 0.0, 1.0) * _367.w;
    float3 _374 = _367.xyz;
    float3 _376 = (_374 * _363) + ((_366.wzy * _369.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _382 = (_374 * _361.y) + ((_366.zwx * _369.zzx) + float3(0.0, -1.0, 0.0));
    float4 _399 = CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _409 = float((dot(_399, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _411 = _399 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _409);
    float _423 = float((dot(_411, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _425 = _411 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _423);
    float _437 = float((dot(_425, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _439 = _425 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _437);
    float4 _444 = (((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _409)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _423)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _437);
    float4 _511;
    float4 _512;
    if (_117)
    {
        float _455 = float((dot(_439, CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.x][0u]) < 0.0) ? (-1) : 1);
        float4 _457 = _439 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.x][0u] * _154.x) * _455);
        float _471 = float((dot(_457, CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.y][0u]) < 0.0) ? (-1) : 1);
        float4 _473 = _457 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.y][0u] * _154.y) * _471);
        float _487 = float((dot(_473, CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.z][0u]) < 0.0) ? (-1) : 1);
        float4 _489 = _473 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.z][0u] * _154.z) * _487);
        float _503 = float((dot(_489, CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.w][0u]) < 0.0) ? (-1) : 1);
        _511 = (((_444 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.x][1u] * _154.x) * _455)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.y][1u] * _154.y) * _471)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.z][1u] * _154.z) * _487)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.w][1u] * _154.w) * _503);
        _512 = _489 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_155.w][0u] * _154.w) * _503);
    }
    else
    {
        _511 = _444;
        _512 = _439;
    }
    float _514 = rsqrt(dot(_512, _512));
    float4 _515 = _512 * _514;
    float4 _516 = _511 * _514;
    float3 _517 = _515.xyz;
    float _519 = _515.w;
    float3 _537 = ((cross(_517, (_183 * _519) + cross(_517, _183)) * 2.0) + _183) + ((float3(((_516 * _519) - (_515 * _516.w)).xyz) + cross(_517, _516.xyz)) * 2.0);
    float4 _540 = (float4(_537.x, _537.y, _537.z, _110.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjMatr);
    float2 _552 = (((_540.xy * float2(1.0, -1.0)) + _540.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3x3 _561 = float3x3(_161[0].xyz, _175[1].xyz, _180[2].xyz);
    float3 _563 = _382 * _561;
    float3 _564 = (cross(_376, _382) * _345) * _561;
    float4 _567;
    _567.w = PER_MATERIAL.CM_DetailTilingAndAlphaRef.z;
    out.gl_Position = (float4(_340.x, _340.y, _340.z, _110.w) * _180) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_376 * _561, _345);
    out.out_var_TEXCOORD2 = float4(_563.x, _563.y, _563.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_564.x, _564.y, _564.z, _567.w);
    out.out_var_TEXCOORD4 = float4(_552.x, _552.y, _540.z, _540.w).xyw;
    return out;
}

