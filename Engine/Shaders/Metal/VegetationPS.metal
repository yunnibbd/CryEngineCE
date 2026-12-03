#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[96];
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[128];
    float _0VertexAlphaBlendFactor_1_2_3;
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

struct VegetationPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct VegetationPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d_array<float> Fwd_SunShadowMask [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float _104 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _116 = fast::normalize(cross(fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07)), fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07))) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1))));
    float2 _126 = (in.in_var_TEXCOORD2.xy / float2(in.in_var_TEXCOORD2.w)) * CBPerViewGlobal.CV_ScreenSize.xy;
    int3 _132 = int4(int(_126.x), int(_126.y), 0, 0).xyz;
    float3 _143 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_132.xy), uint(_132.z), 0).x);
    float3 _145 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _147 = fast::clamp(dot(_116, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _148 = 1.0 - _104;
    float _150 = precise::max(_148 * _148, 0.001000000047497451305389404296875);
    float _151 = _150 * _150;
    float3 _153 = fast::normalize(_145 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _155 = fast::clamp(dot(_116, _153), 0.0, 1.0);
    float _159 = (((_155 * _151) - _155) * _155) + 1.0;
    float _163 = abs(dot(_116, _145));
    float _164 = _163 + 9.9999997473787516355514526367188e-06;
    float _195 = 1.0 - precise::min(_104, 1.0);
    float _196 = _195 * _195;
    float3 _199 = float3(_147);
    float3 _201 = float3(fast::clamp(dot(_145, _153), 0.0, 1.0));
    float3 _209 = float3(0.5 * _196) + (((_201 * 2.0) * _201) * _196);
    float _210 = _209.x;
    float3 _211 = float3(1.0) - _199;
    float _212 = _211.x;
    float3 _218 = float3(1.0) - precise::max(float3(_164), float3(0.100000001490116119384765625));
    float _219 = _218.x;
    float3 _236 = ((_143 * (_199 * ((mix(1.0, _210, (((_212 * _212) * _212) * _212) * _212) * mix(1.0, _210, (((_219 * _219) * _219) * _219) * _219)) * mix(1.0, 0.662251651287078857421875, _196))).x) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + (((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _153), 0.0, 1.0), 5.0))) * ((_151 / (_159 * _159)) * (0.5 / ((_147 * sqrt((((((-9.9999997473787516355514526367188e-06) - _163) * _151) + _164) * _164) + _151)) + (_164 * sqrt(((((-_147) * _151) + _147) * _147) + _151)))))) * _147) * _143);
    float4 _237 = float4(_236.x, _236.y, _236.z, float4(0.0).w);
    _237.w = 1.0;
    out.out_var_SV_Target0 = _237;
    return out;
}

