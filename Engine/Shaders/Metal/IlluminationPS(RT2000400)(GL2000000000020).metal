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

constant float3 _81 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texturecube<float> Fwd_GlobalProbe [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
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
    float4 _130 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _131 = float3(_130.y, _130.x, _81.z);
    float2 _132 = _130.yx;
    _131.z = sqrt(fast::clamp(1.0 + dot(_132, -_132), 0.0, 1.0));
    float _147 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _164 = PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float3 _167 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _131);
    float3 _175 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _177 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _179 = fast::clamp(dot(_167, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _181 = 1.0 - precise::min(_147, 1.0);
    float _182 = _181 * _181;
    float3 _184 = fast::normalize(_177 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _188 = abs(dot(_167, _177));
    float _189 = _188 + 9.9999997473787516355514526367188e-06;
    float3 _190 = float3(_179);
    float3 _192 = float3(fast::clamp(dot(_177, _184), 0.0, 1.0));
    float3 _200 = float3(0.5 * _182) + (((_192 * 2.0) * _192) * _182);
    float _201 = _200.x;
    float3 _202 = float3(1.0) - _190;
    float _203 = _202.x;
    float3 _209 = float3(1.0) - precise::max(float3(_189), float3(0.100000001490116119384765625));
    float _210 = _209.x;
    float _220 = 1.0 - _147;
    float _222 = precise::max(_220 * _220, 0.001000000047497451305389404296875);
    float _223 = _222 * _222;
    float _225 = fast::clamp(dot(_167, _184), 0.0, 1.0);
    float _229 = (((_225 * _223) - _225) * _225) + 1.0;
    float3 _301 = (((_175 * (_190 * ((mix(1.0, _201, (((_203 * _203) * _203) * _203) * _203) * mix(1.0, _201, (((_210 * _210) * _210) * _210) * _210)) * mix(1.0, 0.662251651287078857421875, _182))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _167, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(_164, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_164, float3(fast::clamp(dot(_164, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _184), 0.0, 1.0), 5.0))) * ((_223 / (_229 * _229)) * (0.5 / ((_179 * sqrt((((((-9.9999997473787516355514526367188e-06) - _188) * _223) + _189) * _189) + _223)) + (_189 * sqrt(((((-_179) * _223) + _179) * _179) + _223)))))) * _179) * _175) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_177, _167), level(6.0 - (_147 * 6.0))).xyz) * mix(_164, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_177, _167), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _147))))));
    float3 _302 = _301 + _119;
    float4 _303 = float4(_302.x, _302.y, _302.z, float4(0.0).w);
    _303.w = 1.0;
    out.out_var_SV_Target0 = float4(_303.x, _303.y, _303.z, _303.w);
    return out;
}

