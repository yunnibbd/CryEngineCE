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
    char _m6_pad[88];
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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _89 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _115;
    if (dot(_89, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _100 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _101 = _100.xyz;
        _115 = _89 * precise::max((_101 * powr(precise::max(dot(_101, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _100.w, float3(0.0)).xyz;
    }
    else
    {
        _115 = _89;
    }
    float _131 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _144 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
    float3 _152 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _154 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _156 = fast::clamp(dot(_144, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _158 = 1.0 - precise::min(_131, 1.0);
    float _159 = _158 * _158;
    float3 _161 = fast::normalize(_154 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _165 = abs(dot(_144, _154));
    float _166 = _165 + 9.9999997473787516355514526367188e-06;
    float3 _167 = float3(_156);
    float3 _169 = float3(fast::clamp(dot(_154, _161), 0.0, 1.0));
    float3 _177 = float3(0.5 * _159) + (((_169 * 2.0) * _169) * _159);
    float _178 = _177.x;
    float3 _179 = float3(1.0) - _167;
    float _180 = _179.x;
    float3 _186 = float3(1.0) - precise::max(float3(_166), float3(0.100000001490116119384765625));
    float _187 = _186.x;
    float _197 = 1.0 - _131;
    float _199 = precise::max(_197 * _197, 0.001000000047497451305389404296875);
    float _200 = _199 * _199;
    float _202 = fast::clamp(dot(_144, _161), 0.0, 1.0);
    float _206 = (((_202 * _200) - _202) * _202) + 1.0;
    float3 _278 = (((_152 * (_167 * ((mix(1.0, _178, (((_180 * _180) * _180) * _180) * _180) * mix(1.0, _178, (((_187 * _187) * _187) * _187) * _187)) * mix(1.0, 0.662251651287078857421875, _159))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _144, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _161), 0.0, 1.0), 5.0))) * ((_200 / (_206 * _206)) * (0.5 / ((_156 * sqrt((((((-9.9999997473787516355514526367188e-06) - _165) * _200) + _166) * _166) + _200)) + (_166 * sqrt(((((-_156) * _200) + _156) * _156) + _200)))))) * _156) * _152) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_154, _144), level(6.0 - (_131 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_154, _144), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _131))))));
    float3 _279 = _278 + _115;
    float4 _280 = float4(_279.x, _279.y, _279.z, float4(0.0).w);
    _280.w = PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w;
    out.out_var_SV_Target0 = float4(_280.x, _280.y, _280.z, _280.w);
    return out;
}

