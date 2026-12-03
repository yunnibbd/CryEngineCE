#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    float4 MatEmissiveColor;
    char _m3_pad[80];
    float4 CM_DetailTilingAndAlphaRef;
    char _m4_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m5_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m6_pad[80];
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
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

struct IlluminationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct IlluminationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> DecalOpacityTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _91 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _117;
    if (dot(_91, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _102 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _103 = _102.xyz;
        _117 = _91 * precise::max((_103 * powr(precise::max(dot(_103, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _102.w, float3(0.0)).xyz;
    }
    else
    {
        _117 = _91;
    }
    float _133 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _146 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
    float3 _154 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _156 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _158 = fast::clamp(dot(_146, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _160 = 1.0 - precise::min(_133, 1.0);
    float _161 = _160 * _160;
    float3 _163 = fast::normalize(_156 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _167 = abs(dot(_146, _156));
    float _168 = _167 + 9.9999997473787516355514526367188e-06;
    float3 _169 = float3(_158);
    float3 _171 = float3(fast::clamp(dot(_156, _163), 0.0, 1.0));
    float3 _179 = float3(0.5 * _161) + (((_171 * 2.0) * _171) * _161);
    float _180 = _179.x;
    float3 _181 = float3(1.0) - _169;
    float _182 = _181.x;
    float3 _188 = float3(1.0) - precise::max(float3(_168), float3(0.100000001490116119384765625));
    float _189 = _188.x;
    float _199 = 1.0 - _133;
    float _201 = precise::max(_199 * _199, 0.001000000047497451305389404296875);
    float _202 = _201 * _201;
    float _204 = fast::clamp(dot(_146, _163), 0.0, 1.0);
    float _208 = (((_204 * _202) - _204) * _204) + 1.0;
    float3 _280 = (((_154 * (_169 * ((mix(1.0, _180, (((_182 * _182) * _182) * _182) * _182) * mix(1.0, _180, (((_189 * _189) * _189) * _189) * _189)) * mix(1.0, 0.662251651287078857421875, _161))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _146, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _163), 0.0, 1.0), 5.0))) * ((_202 / (_208 * _208)) * (0.5 / ((_158 * sqrt((((((-9.9999997473787516355514526367188e-06) - _167) * _202) + _168) * _168) + _202)) + (_168 * sqrt(((((-_158) * _202) + _158) * _158) + _202)))))) * _158) * _154) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_156, _146), level(6.0 - (_133 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_156, _146), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _133))))));
    float3 _281 = _280 + _117;
    float4 _282 = float4(_281.x, _281.y, _281.z, float4(0.0).w);
    _282.w = fast::clamp(powr(((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_282.x, _282.y, _282.z, _282.w);
    return out;
}

