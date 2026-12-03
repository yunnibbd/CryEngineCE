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
    float3 _0Melanin_1SSSIndex_2TranslucencyMultiplier_3;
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

struct SkinPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SkinPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment SkinPS_out SkinPS(SkinPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]])
{
    SkinPS_out out = {};
    float3 _86 = fast::normalize(cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w);
    float _95 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _104 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    float2 _123 = (in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) * CBPerViewGlobal.CV_ScreenSize.xy;
    int3 _129 = int4(int(_123.x), int(_123.y), 0, 0).xyz;
    float3 _140 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_129.xy), uint(_129.z), 0).x);
    float3 _142 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _144 = fast::clamp(dot(_86, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _146 = 1.0 - precise::min(_95, 1.0);
    float _147 = _146 * _146;
    float3 _149 = fast::normalize(_142 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _153 = abs(dot(_86, _142));
    float _154 = _153 + 9.9999997473787516355514526367188e-06;
    float3 _155 = float3(_144);
    float3 _157 = float3(fast::clamp(dot(_142, _149), 0.0, 1.0));
    float3 _165 = float3(0.5 * _147) + (((_157 * 2.0) * _157) * _147);
    float _166 = _165.x;
    float3 _167 = float3(1.0) - _155;
    float _168 = _167.x;
    float3 _174 = float3(1.0) - precise::max(float3(_154), float3(0.100000001490116119384765625));
    float _175 = _174.x;
    float _185 = 1.0 - _95;
    float _187 = precise::max(_185 * _185, 0.001000000047497451305389404296875);
    float _188 = _187 * _187;
    float _190 = fast::clamp(dot(_86, _149), 0.0, 1.0);
    float _194 = (((_190 * _188) - _190) * _190) + 1.0;
    float3 _233 = ((_140 * (_155 * ((mix(1.0, _166, (((_168 * _168) * _168) * _168) * _168) * mix(1.0, _166, (((_175 * _175) * _175) * _175) * _175)) * mix(1.0, 0.662251651287078857421875, _147))).x) * ((_104 * mix(float3(1.0), _104 * dot(_104, float3(0.3300000131130218505859375, 0.589999973773956298828125, 0.10999999940395355224609375)), float3(PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.x))) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + (((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _149), 0.0, 1.0), 5.0))) * ((_188 / (_194 * _194)) * (0.5 / ((_144 * sqrt((((((-9.9999997473787516355514526367188e-06) - _153) * _188) + _154) * _154) + _188)) + (_154 * sqrt(((((-_144) * _188) + _144) * _144) + _188)))))) * _144) * _140);
    out.out_var_SV_Target0 = float4(_233.x, _233.y, _233.z, float4(0.0).w);
    return out;
}

