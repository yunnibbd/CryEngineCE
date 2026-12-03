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

struct ZPrePassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct ZPrePassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex ZPrePassVS_out ZPrePassVS(ZPrePassVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(2)]], constant type_CBPerDraw& CBPerDraw [[buffer(3)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(4)]], uint gl_VertexIndex [[vertex_id]])
{
    ZPrePassVS_out out = {};
    float4 _90 = float4(in.in_var_POSITION.xyz, 1.0);
    float4 _93 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    bool _97 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _134;
    int4 _135;
    if (_97)
    {
        _134 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _135 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _134 = float4(0.0);
        _135 = int4(0);
    }
    float4x4 _141 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _141[0] = CBPerDraw.CD_WorldMatrix[0];
    _141[1] = CBPerDraw.CD_WorldMatrix[1];
    _141[2] = CBPerDraw.CD_WorldMatrix[2];
    _141[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _141[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _141[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _163 = _90.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _170 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _184 = float((dot(_170, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _186 = _170 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _184);
    float _202 = float((dot(_186, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _204 = _186 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _202);
    float _220 = float((dot(_204, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _222 = _204 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _220);
    float4 _227 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _184)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _202)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _220);
    float4 _294;
    float4 _295;
    if (_97)
    {
        float _238 = float((dot(_222, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.x][0u]) < 0.0) ? (-1) : 1);
        float4 _240 = _222 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.x][0u] * _134.x) * _238);
        float _254 = float((dot(_240, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.y][0u]) < 0.0) ? (-1) : 1);
        float4 _256 = _240 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.y][0u] * _134.y) * _254);
        float _270 = float((dot(_256, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.z][0u]) < 0.0) ? (-1) : 1);
        float4 _272 = _256 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.z][0u] * _134.z) * _270);
        float _286 = float((dot(_272, CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.w][0u]) < 0.0) ? (-1) : 1);
        _294 = (((_227 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.x][1u] * _134.x) * _238)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.y][1u] * _134.y) * _254)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.z][1u] * _134.z) * _270)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.w][1u] * _134.w) * _286);
        _295 = _272 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_135.w][0u] * _134.w) * _286);
    }
    else
    {
        _294 = _227;
        _295 = _222;
    }
    float _297 = rsqrt(dot(_295, _295));
    float4 _298 = _295 * _297;
    float4 _299 = _294 * _297;
    float3 _300 = _298.xyz;
    float _302 = _298.w;
    float3 _320 = ((cross(_300, (_163 * _302) + cross(_300, _163)) * 2.0) + _163) + ((float3(((_299 * _302) - (_298 * _299.w)).xyz) + cross(_300, _299.xyz)) * 2.0);
    float2 _328 = float2(PER_MATERIAL.CM_DetailTilingAndAlphaRef.z, CBPerDraw.CD_CustomData.w);
    out.gl_Position = (float4(_320.x, _320.y, _320.z, _90.w) * _141) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(_93.x, _93.y, _328.y, _328.x);
    return out;
}

