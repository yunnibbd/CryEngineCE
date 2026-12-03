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

constant float4 _100 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_COLOR0 [[user(locn4)]];
    float3 out_var_TEXCOORD4 [[user(locn5)]];
    float3 out_var_TEXCOORD5 [[user(locn6)]];
    float4 gl_Position [[position]];
};

struct Common_ZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CB_SkinQuat_Prev& CB_SkinQuat_Prev [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_ZPassVS_out out = {};
    float4 _112 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _120 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _157;
    int4 _158;
    if (_120)
    {
        _157 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _158 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _157 = float4(0.0);
        _158 = int4(0);
    }
    float4x4 _164 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _164[0] = CBPerDraw.CD_WorldMatrix[0];
    _164[1] = CBPerDraw.CD_WorldMatrix[1];
    _164[2] = CBPerDraw.CD_WorldMatrix[2];
    _164[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _178 = _164;
    _178[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _183 = _178;
    _183[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _186 = _112.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _193 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _207 = float((dot(_193, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _209 = _193 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _207);
    float _225 = float((dot(_209, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _227 = _209 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _225);
    float _243 = float((dot(_227, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _245 = _227 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _243);
    float4 _250 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _207)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _225)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _243);
    float4 _317;
    float4 _318;
    if (_120)
    {
        float _261 = float((dot(_245, CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.x][0u]) < 0.0) ? (-1) : 1);
        float4 _263 = _245 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.x][0u] * _157.x) * _261);
        float _277 = float((dot(_263, CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.y][0u]) < 0.0) ? (-1) : 1);
        float4 _279 = _263 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.y][0u] * _157.y) * _277);
        float _293 = float((dot(_279, CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.z][0u]) < 0.0) ? (-1) : 1);
        float4 _295 = _279 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.z][0u] * _157.z) * _293);
        float _309 = float((dot(_295, CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.w][0u]) < 0.0) ? (-1) : 1);
        _317 = (((_250 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.x][1u] * _157.x) * _261)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.y][1u] * _157.y) * _277)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.z][1u] * _157.z) * _293)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.w][1u] * _157.w) * _309);
        _318 = _295 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_158.w][0u] * _157.w) * _309);
    }
    else
    {
        _317 = _250;
        _318 = _245;
    }
    float _320 = rsqrt(dot(_318, _318));
    float4 _321 = _318 * _320;
    float4 _322 = _317 * _320;
    float3 _323 = _321.xyz;
    float _325 = _321.w;
    float3 _343 = ((cross(_323, (_186 * _325) + cross(_323, _186)) * 2.0) + _186) + ((float3(((_322 * _325) - (_321 * _322.w)).xyz) + cross(_323, _322.xyz)) * 2.0);
    float _348 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _350 = cross(_323, in.in_var_TANGENT.xyz);
    float4 _351 = float4(_350.x, _350.y, _350.z, _100.w);
    _351.w = -dot(_323, in.in_var_TANGENT.xyz);
    float4 _356 = (in.in_var_TANGENT * _325) + _351;
    float3 _364 = -float3(((_321 * in.in_var_TANGENT.w) + _356).xyz).xyz;
    float _366 = _364.x;
    float4 _369 = float4(_366, _364.yz, _356.w);
    float4 _370 = _369 + _369;
    float3 _372 = float3(-1.0, 0.0, 1.0) * _370.w;
    float3 _377 = _370.xyz;
    float3 _379 = (_377 * _366) + ((_369.wzy * _372.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _385 = (_377 * _364.y) + ((_369.zwx * _372.zzx) + float3(0.0, -1.0, 0.0));
    float4 _388 = float4(_343.x, _343.y, _343.z, _112.w) * _183;
    float4 _402 = CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _412 = float((dot(_402, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _414 = _402 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _412);
    float _426 = float((dot(_414, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _428 = _414 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _426);
    float _440 = float((dot(_428, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _442 = _428 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _440);
    float4 _447 = (((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _412)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _426)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _440);
    float4 _514;
    float4 _515;
    if (_120)
    {
        float _458 = float((dot(_442, CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.x][0u]) < 0.0) ? (-1) : 1);
        float4 _460 = _442 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.x][0u] * _157.x) * _458);
        float _474 = float((dot(_460, CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.y][0u]) < 0.0) ? (-1) : 1);
        float4 _476 = _460 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.y][0u] * _157.y) * _474);
        float _490 = float((dot(_476, CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.z][0u]) < 0.0) ? (-1) : 1);
        float4 _492 = _476 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.z][0u] * _157.z) * _490);
        float _506 = float((dot(_492, CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.w][0u]) < 0.0) ? (-1) : 1);
        _514 = (((_447 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.x][1u] * _157.x) * _458)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.y][1u] * _157.y) * _474)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.z][1u] * _157.z) * _490)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.w][1u] * _157.w) * _506);
        _515 = _492 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_158.w][0u] * _157.w) * _506);
    }
    else
    {
        _514 = _447;
        _515 = _442;
    }
    float _517 = rsqrt(dot(_515, _515));
    float4 _518 = _515 * _517;
    float4 _519 = _514 * _517;
    float3 _520 = _518.xyz;
    float _522 = _518.w;
    float3 _540 = ((cross(_520, (_186 * _522) + cross(_520, _186)) * 2.0) + _186) + ((float3(((_519 * _522) - (_518 * _519.w)).xyz) + cross(_520, _519.xyz)) * 2.0);
    float4 _543 = (float4(_540.x, _540.y, _540.z, _112.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjMatr);
    float2 _555 = (((_543.xy * float2(1.0, -1.0)) + _543.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _559 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3x3 _567 = float3x3(_164[0].xyz, _178[1].xyz, _183[2].xyz);
    float3 _569 = _385 * _567;
    float3 _570 = (cross(_379, _385) * _348) * _567;
    out.gl_Position = _388 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_379 * _567, _348);
    out.out_var_TEXCOORD2 = float4(_569.x, _569.y, _569.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_570.x, _570.y, _570.z, float4(0.0).w);
    out.out_var_COLOR0 = in.in_var_COLOR.zyxw;
    out.out_var_TEXCOORD4 = (_388.xyz + _559) - _559;
    out.out_var_TEXCOORD5 = float4(_555.x, _555.y, _543.z, _543.w).xyw;
    return out;
}

