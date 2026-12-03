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

constant float4 _92 = {};
constant float4 _93 = {};

struct Common_ZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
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

vertex Common_ZPassVS_out Common_ZPassVS(Common_ZPassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    Common_ZPassVS_out out = {};
    float4 _102 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _109 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _146;
    int4 _147;
    if (_109)
    {
        _146 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _147 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _146 = float4(0.0);
        _147 = int4(0);
    }
    float4x4 _153 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _153[0] = CBPerDraw.CD_WorldMatrix[0];
    _153[1] = CBPerDraw.CD_WorldMatrix[1];
    _153[2] = CBPerDraw.CD_WorldMatrix[2];
    _153[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _167 = _153;
    _167[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _172 = _167;
    _172[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _175 = _102.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _182 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _196 = float((dot(_182, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _198 = _182 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _196);
    float _214 = float((dot(_198, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _216 = _198 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _214);
    float _232 = float((dot(_216, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _234 = _216 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _232);
    float4 _239 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _196)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _214)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _232);
    float4 _306;
    float4 _307;
    if (_109)
    {
        float _250 = float((dot(_234, CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.x][0u]) < 0.0) ? (-1) : 1);
        float4 _252 = _234 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.x][0u] * _146.x) * _250);
        float _266 = float((dot(_252, CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.y][0u]) < 0.0) ? (-1) : 1);
        float4 _268 = _252 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.y][0u] * _146.y) * _266);
        float _282 = float((dot(_268, CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.z][0u]) < 0.0) ? (-1) : 1);
        float4 _284 = _268 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.z][0u] * _146.z) * _282);
        float _298 = float((dot(_284, CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.w][0u]) < 0.0) ? (-1) : 1);
        _306 = (((_239 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.x][1u] * _146.x) * _250)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.y][1u] * _146.y) * _266)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.z][1u] * _146.z) * _282)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.w][1u] * _146.w) * _298);
        _307 = _284 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_147.w][0u] * _146.w) * _298);
    }
    else
    {
        _306 = _239;
        _307 = _234;
    }
    float _309 = rsqrt(dot(_307, _307));
    float4 _310 = _307 * _309;
    float4 _311 = _306 * _309;
    float3 _312 = _310.xyz;
    float _314 = _310.w;
    float3 _332 = ((cross(_312, (_175 * _314) + cross(_312, _175)) * 2.0) + _175) + ((float3(((_311 * _314) - (_310 * _311.w)).xyz) + cross(_312, _311.xyz)) * 2.0);
    float _337 = float(int(sign(in.in_var_TANGENT.w)));
    float3 _339 = cross(_312, in.in_var_TANGENT.xyz);
    float4 _340 = float4(_339.x, _339.y, _339.z, _92.w);
    _340.w = -dot(_312, in.in_var_TANGENT.xyz);
    float4 _345 = (in.in_var_TANGENT * _314) + _340;
    float3 _353 = -float3(((_310 * in.in_var_TANGENT.w) + _345).xyz).xyz;
    float _355 = _353.x;
    float4 _358 = float4(_355, _353.yz, _345.w);
    float4 _359 = _358 + _358;
    float3 _361 = float3(-1.0, 0.0, 1.0) * _359.w;
    float3 _366 = _359.xyz;
    float3 _368 = (_366 * _355) + ((_358.wzy * _361.zxz) + float3(-1.0, 0.0, 0.0));
    float3 _374 = (_366 * _353.y) + ((_358.zwx * _361.zzx) + float3(0.0, -1.0, 0.0));
    float3x3 _385 = float3x3(_153[0].xyz, _167[1].xyz, _172[2].xyz);
    float3 _387 = _374 * _385;
    float3 _388 = (cross(_368, _374) * _337) * _385;
    float4 _391;
    _391.w = PER_MATERIAL.CM_DetailTilingAndAlphaRef.z;
    out.gl_Position = (float4(_332.x, _332.y, _332.z, _102.w) * _172) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(_368 * _385, _337);
    out.out_var_TEXCOORD2 = float4(_387.x, _387.y, _387.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = float4(_388.x, _388.y, _388.z, _391.w);
    return out;
}

