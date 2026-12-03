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

constant float4 _94 = {};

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
    float4 _103 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _110 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _147;
    int4 _148;
    if (_110)
    {
        _147 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _148 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _147 = float4(0.0);
        _148 = int4(0);
    }
    float4x4 _154 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _154[0] = CBPerDraw.CD_WorldMatrix[0];
    _154[1] = CBPerDraw.CD_WorldMatrix[1];
    _154[2] = CBPerDraw.CD_WorldMatrix[2];
    float3 _161 = _103.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _168 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _182 = float((dot(_168, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _184 = _168 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _182);
    float _200 = float((dot(_184, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _202 = _184 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _200);
    float _218 = float((dot(_202, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _220 = _202 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _218);
    float4 _225 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _182)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _200)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _218);
    float4 _292;
    float4 _293;
    if (_110)
    {
        float _236 = float((dot(_220, CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.x][0u]) < 0.0) ? (-1) : 1);
        float4 _238 = _220 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.x][0u] * _147.x) * _236);
        float _252 = float((dot(_238, CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.y][0u]) < 0.0) ? (-1) : 1);
        float4 _254 = _238 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.y][0u] * _147.y) * _252);
        float _268 = float((dot(_254, CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.z][0u]) < 0.0) ? (-1) : 1);
        float4 _270 = _254 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.z][0u] * _147.z) * _268);
        float _284 = float((dot(_270, CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.w][0u]) < 0.0) ? (-1) : 1);
        _292 = (((_225 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.x][1u] * _147.x) * _236)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.y][1u] * _147.y) * _252)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.z][1u] * _147.z) * _268)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.w][1u] * _147.w) * _284);
        _293 = _270 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_148.w][0u] * _147.w) * _284);
    }
    else
    {
        _292 = _225;
        _293 = _220;
    }
    float _295 = rsqrt(dot(_293, _293));
    float4 _296 = _293 * _295;
    float4 _297 = _292 * _295;
    float3 _298 = _296.xyz;
    float _300 = _296.w;
    float3 _318 = ((cross(_298, (_161 * _300) + cross(_298, _161)) * 2.0) + _161) + ((float3(((_297 * _300) - (_296 * _297.w)).xyz) + cross(_298, _297.xyz)) * 2.0);
    float3 _325 = cross(_298, in.in_var_TANGENT.xyz);
    float4 _326 = float4(_325.x, _325.y, _325.z, _94.w);
    _326.w = -dot(_298, in.in_var_TANGENT.xyz);
    float4 _331 = (in.in_var_TANGENT * _300) + _326;
    float3 _339 = -float3(((_296 * in.in_var_TANGENT.w) + _331).xyz).xyz;
    float _341 = _339.x;
    float4 _344 = float4(_341, _339.yz, _331.w);
    float4 _345 = _344 + _344;
    float3 _347 = float3(-1.0, 0.0, 1.0) * _345.w;
    float3 _352 = _345.xyz;
    float4 _375 = CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _385 = float((dot(_375, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _387 = _375 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _385);
    float _399 = float((dot(_387, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _401 = _387 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _399);
    float _413 = float((dot(_401, CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _415 = _401 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _413);
    float4 _420 = (((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _385)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _399)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _413);
    float4 _487;
    float4 _488;
    if (_110)
    {
        float _431 = float((dot(_415, CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.x][0u]) < 0.0) ? (-1) : 1);
        float4 _433 = _415 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.x][0u] * _147.x) * _431);
        float _447 = float((dot(_433, CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.y][0u]) < 0.0) ? (-1) : 1);
        float4 _449 = _433 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.y][0u] * _147.y) * _447);
        float _463 = float((dot(_449, CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.z][0u]) < 0.0) ? (-1) : 1);
        float4 _465 = _449 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.z][0u] * _147.z) * _463);
        float _479 = float((dot(_465, CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.w][0u]) < 0.0) ? (-1) : 1);
        _487 = (((_420 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.x][1u] * _147.x) * _431)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.y][1u] * _147.y) * _447)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.z][1u] * _147.z) * _463)) + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.w][1u] * _147.w) * _479);
        _488 = _465 + ((CB_SkinQuat_Prev._g_SkinQuat_Prev[_148.w][0u] * _147.w) * _479);
    }
    else
    {
        _487 = _420;
        _488 = _415;
    }
    float _490 = rsqrt(dot(_488, _488));
    float4 _491 = _488 * _490;
    float4 _492 = _487 * _490;
    float3 _493 = _491.xyz;
    float _495 = _491.w;
    float3 _513 = ((cross(_493, (_161 * _495) + cross(_493, _161)) * 2.0) + _161) + ((float3(((_492 * _495) - (_491 * _492.w)).xyz) + cross(_493, _492.xyz)) * 2.0);
    float4 _516 = (float4(_513.x, _513.y, _513.z, _103.w) * float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0))) * (float4x4(CBPerDraw.CD_PrevWorldMatrix[0u], CBPerDraw.CD_PrevWorldMatrix[1u], CBPerDraw.CD_PrevWorldMatrix[2u], float4(0.0, 0.0, 0.0, 1.0)) * CBPerViewGlobal.CV_PrevViewProjNearestMatr);
    float2 _528 = (((_516.xy * float2(1.0, -1.0)) + _516.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3x3 _534 = float3x3(CBPerDraw.CD_WorldMatrix[0].xyz, CBPerDraw.CD_WorldMatrix[1].xyz, CBPerDraw.CD_WorldMatrix[2].xyz);
    float3 _538 = fast::normalize(((_352 * _339.y) + ((_344.zwx * _347.zzx) + float3(0.0, -1.0, 0.0))) * _534);
    out.gl_Position = (float4(_318.x, _318.y, _318.z, _103.w) * _154) * CBPerViewGlobal.CV_ViewProjNearestMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(((_352 * _341) + ((_344.wzy * _347.zxz) + float3(-1.0, 0.0, 0.0))) * _534), float(int(sign(in.in_var_TANGENT.w))));
    out.out_var_TEXCOORD2 = float4(_538.x, _538.y, _538.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_528.x, _528.y, _516.z, _516.w).xyw;
    return out;
}

