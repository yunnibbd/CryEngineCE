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
    char _m6_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m7_pad[48];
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

constant float3 _83 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> detailTex [[texture(2)]], texturecube<float> Fwd_GlobalProbe [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _95 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _121;
    if (dot(_95, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _106 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _107 = _106.xyz;
        _121 = _95 * precise::max((_107 * powr(precise::max(dot(_107, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _106.w, float3(0.0)).xyz;
    }
    else
    {
        _121 = _95;
    }
    float4 _132 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _133 = float3(_132.y, _132.x, _83.z);
    float2 _134 = _132.yx;
    _133.z = sqrt(fast::clamp(1.0 + dot(_134, -_134), 0.0, 1.0));
    float _149 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _158 = PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float4 _180 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _183 = _133.xy + _180.xy;
    float _187 = _149 + (_149 * _180.w);
    float3 _193 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_183.x, _183.y, _133.z));
    float3 _201 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _203 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _205 = fast::clamp(dot(_193, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _207 = 1.0 - precise::min(_187, 1.0);
    float _208 = _207 * _207;
    float3 _210 = fast::normalize(_203 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _214 = abs(dot(_193, _203));
    float _215 = _214 + 9.9999997473787516355514526367188e-06;
    float3 _216 = float3(_205);
    float3 _218 = float3(fast::clamp(dot(_203, _210), 0.0, 1.0));
    float3 _226 = float3(0.5 * _208) + (((_218 * 2.0) * _218) * _208);
    float _227 = _226.x;
    float3 _228 = float3(1.0) - _216;
    float _229 = _228.x;
    float3 _235 = float3(1.0) - precise::max(float3(_215), float3(0.100000001490116119384765625));
    float _236 = _235.x;
    float _246 = 1.0 - _187;
    float _248 = precise::max(_246 * _246, 0.001000000047497451305389404296875);
    float _249 = _248 * _248;
    float _251 = fast::clamp(dot(_193, _210), 0.0, 1.0);
    float _255 = (((_251 * _249) - _251) * _251) + 1.0;
    float3 _327 = (((_201 * (_216 * ((mix(1.0, _227, (((_229 * _229) * _229) * _229) * _229) * mix(1.0, _227, (((_236 * _236) * _236) * _236) * _236)) * mix(1.0, 0.662251651287078857421875, _208))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _193, level(8.0)).xyz)) * ((_158 + (_158 * _180.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _210), 0.0, 1.0), 5.0))) * ((_249 / (_255 * _255)) * (0.5 / ((_205 * sqrt((((((-9.9999997473787516355514526367188e-06) - _214) * _249) + _215) * _215) + _249)) + (_215 * sqrt(((((-_205) * _249) + _205) * _205) + _249)))))) * _205) * _201) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_203, _193), level(6.0 - (_187 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_203, _193), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _187))))));
    float3 _328 = _327 + _121;
    float4 _329 = float4(_328.x, _328.y, _328.z, float4(0.0).w);
    _329.w = 1.0;
    out.out_var_SV_Target0 = float4(_329.x, _329.y, _329.z, _329.w);
    return out;
}

