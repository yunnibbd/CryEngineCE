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
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m7_pad[48];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _87 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> Bump2Tex [[texture(3)]], texturecube<float> Fwd_GlobalProbe [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> BlendTex [[texture(6)]], texture2d<float> smoothness2Tex [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _99 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _125;
    if (dot(_99, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _110 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _111 = _110.xyz;
        _125 = _99 * precise::max((_111 * powr(precise::max(dot(_111, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _110.w, float3(0.0)).xyz;
    }
    else
    {
        _125 = _99;
    }
    float4 _136 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _137 = float3(_136.y, _136.x, _87.z);
    float2 _138 = _136.yx;
    _137.z = sqrt(fast::clamp(1.0 + dot(_138, -_138), 0.0, 1.0));
    float _183 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _187 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _195 = float3(_183);
    float _202 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _187).x, _183);
    float3 _206 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _195);
    float4 _210 = Bump2Tex.sample(ssMaterialAnisoHigh, _187);
    float3 _211 = float3(_210.y, _210.x, _87.z);
    float2 _212 = _210.yx;
    _211.z = sqrt(fast::clamp(1.0 + dot(_212, -_212), 0.0, 1.0));
    float3 _222 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * mix(_137, _211, _195));
    float3 _230 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _232 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _234 = fast::clamp(dot(_222, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _236 = 1.0 - precise::min(_202, 1.0);
    float _237 = _236 * _236;
    float3 _239 = fast::normalize(_232 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _243 = abs(dot(_222, _232));
    float _244 = _243 + 9.9999997473787516355514526367188e-06;
    float3 _245 = float3(_234);
    float3 _247 = float3(fast::clamp(dot(_232, _239), 0.0, 1.0));
    float3 _255 = float3(0.5 * _237) + (((_247 * 2.0) * _247) * _237);
    float _256 = _255.x;
    float3 _257 = float3(1.0) - _245;
    float _258 = _257.x;
    float3 _264 = float3(1.0) - precise::max(float3(_244), float3(0.100000001490116119384765625));
    float _265 = _264.x;
    float _275 = 1.0 - _202;
    float _277 = precise::max(_275 * _275, 0.001000000047497451305389404296875);
    float _278 = _277 * _277;
    float _280 = fast::clamp(dot(_222, _239), 0.0, 1.0);
    float _284 = (((_280 * _278) - _280) * _280) + 1.0;
    float3 _356 = (((_230 * (_245 * ((mix(1.0, _256, (((_258 * _258) * _258) * _258) * _258) * mix(1.0, _256, (((_265 * _265) * _265) * _265) * _265)) * mix(1.0, 0.662251651287078857421875, _237))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _222, level(8.0)).xyz)) * (mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _187).xyz), _195) * fast::clamp(1.0 - dot(_206, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_206, float3(fast::clamp(dot(_206, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _239), 0.0, 1.0), 5.0))) * ((_278 / (_284 * _284)) * (0.5 / ((_234 * sqrt((((((-9.9999997473787516355514526367188e-06) - _243) * _278) + _244) * _244) + _278)) + (_244 * sqrt(((((-_234) * _278) + _234) * _234) + _278)))))) * _234) * _230) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_232, _222), level(6.0 - (_202 * 6.0))).xyz) * mix(_206, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_232, _222), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _202))))));
    float3 _357 = _356 + _125;
    float4 _358 = float4(_357.x, _357.y, _357.z, float4(0.0).w);
    _358.w = 1.0;
    out.out_var_SV_Target0 = float4(_358.x, _358.y, _358.z, _358.w);
    return out;
}

