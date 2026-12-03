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
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> DecalOpacityTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _93 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _119;
    if (dot(_93, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _104 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _105 = _104.xyz;
        _119 = _93 * precise::max((_105 * powr(precise::max(dot(_105, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _104.w, float3(0.0)).xyz;
    }
    else
    {
        _119 = _93;
    }
    float _135 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _150 = fast::normalize((cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) + float3(9.9999999747524270787835121154785e-07));
    float3 _158 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _160 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _162 = fast::clamp(dot(_150, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _164 = 1.0 - precise::min(_135, 1.0);
    float _165 = _164 * _164;
    float3 _167 = fast::normalize(_160 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _171 = abs(dot(_150, _160));
    float _172 = _171 + 9.9999997473787516355514526367188e-06;
    float3 _173 = float3(_162);
    float3 _175 = float3(fast::clamp(dot(_160, _167), 0.0, 1.0));
    float3 _183 = float3(0.5 * _165) + (((_175 * 2.0) * _175) * _165);
    float _184 = _183.x;
    float3 _185 = float3(1.0) - _173;
    float _186 = _185.x;
    float3 _192 = float3(1.0) - precise::max(float3(_172), float3(0.100000001490116119384765625));
    float _193 = _192.x;
    float _203 = 1.0 - _135;
    float _205 = precise::max(_203 * _203, 0.001000000047497451305389404296875);
    float _206 = _205 * _205;
    float _208 = fast::clamp(dot(_150, _167), 0.0, 1.0);
    float _212 = (((_208 * _206) - _208) * _208) + 1.0;
    float3 _284 = (((_158 * (_173 * ((mix(1.0, _184, (((_186 * _186) * _186) * _186) * _186) * mix(1.0, _184, (((_193 * _193) * _193) * _193) * _193)) * mix(1.0, 0.662251651287078857421875, _165))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _150, level(8.0)).xyz)) * (((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * in.in_var_COLOR0.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _167), 0.0, 1.0), 5.0))) * ((_206 / (_212 * _212)) * (0.5 / ((_162 * sqrt((((((-9.9999997473787516355514526367188e-06) - _171) * _206) + _172) * _172) + _206)) + (_172 * sqrt(((((-_162) * _206) + _162) * _162) + _206)))))) * _162) * _158) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_160, _150), level(6.0 - (_135 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_160, _150), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _135))))));
    float3 _285 = _284 + _119;
    float4 _286 = float4(_285.x, _285.y, _285.z, float4(0.0).w);
    _286.w = fast::clamp(powr((((PER_MATERIAL.MatDifColor.w * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w) * in.in_var_COLOR0.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_286.x, _286.y, _286.z, _286.w);
    return out;
}

