#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float4 _0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias;
    float _0SelfShadowStrength_1_2_3;
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

constant float3 _84 = {};

struct TerrainGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> terrainBaseTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    TerrainGBufferPS_out out = {};
    uint2 _108 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _110 = float(_108.x);
    float _112 = float(_108.y);
    float3x3 _120 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float _124 = PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.y * in.in_var_TEXCOORD5.w;
    float3 _125 = -fast::normalize((float3(in.in_var_TEXCOORD2.xyz) * _120) * float3((float2(1.0) / float2(_110, _112)) * precise::min(_110, _112), 1.0));
    float _126 = -PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w;
    float3 _131;
    _131 = float3(in.in_var_TEXCOORD3.xy, 0.0);
    for (int _134 = 0; _134 < 2; )
    {
        float2 _143 = normalsTex.sample(ssMaterialAnisoHigh, _131.xy).yx;
        _131 += (_125 * (((_124 * (heightTex.sample(ssMaterialTrilinear, _131.xy).x + _126)) - _131.z) * sqrt(fast::clamp(1.0 + dot(_143, -_143), 0.0, 1.0))));
        _134++;
        continue;
    }
    float3 _189 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _201 = fast::clamp(_189 + ((diffuseTex.sample(ssMaterialAnisoHigh, _131.xy).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(_131.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _189)), float3(0.0), float3(1.0));
    float4 _210 = normalsTex.sample(ssMaterialAnisoHigh, _131.xy);
    float3 _211 = float3(_210.y, _210.x, _84.z);
    float2 _212 = _210.yx;
    _211.z = sqrt(fast::clamp(1.0 + dot(_212, -_212), 0.0, 1.0));
    int2 _234 = int2(gl_FragCoord.xy);
    float3 _244 = fast::normalize(_120 * mix(float3(0.0, 0.0, 1.0), _211, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z))) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    bool _256 = (_234.x & 1) == (_234.y & 1);
    float3 _257 = sqrt((_201 * _201) * PER_MATERIAL.MatDifColor.xyz);
    float3 _265 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _257), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _257) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _257) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _269 = select(_265.xz, _265.xy, bool2(_256));
    float4 _270 = float4(_269.x, _269.y, float4(0.0).z, float4(0.0).w);
    _270.z = _256 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _131.xy).x) : ((_244.xy * rsqrt((8.0 * _244.z) + 8.0)) + float2(0.5)).x;
    float4 _276 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _277 = _276.x;
    _270.w = fast::clamp(powr((_277 * fast::clamp(fast::clamp((_277 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = _270;
    return out;
}

