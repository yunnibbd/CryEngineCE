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
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texturecube<float> Fwd_GlobalProbe [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    float _106 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _118 = fast::normalize(cross(fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07)), fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07))) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1))));
    float3 _126 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _128 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _130 = fast::clamp(dot(_118, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _131 = 1.0 - _106;
    float _133 = fast::max(_131 * _131, 0.001000000047497451305389404296875);
    float _134 = _133 * _133;
    float3 _136 = fast::normalize(_128 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _138 = fast::clamp(dot(_118, _136), 0.0, 1.0);
    float _142 = (((_138 * _134) - _138) * _138) + 1.0;
    float _146 = abs(dot(_118, _128));
    float _147 = _146 + 9.9999997473787516355514526367188e-06;
    float _178 = 1.0 - fast::min(_106, 1.0);
    float _179 = _178 * _178;
    float3 _182 = float3(_130);
    float3 _184 = float3(fast::clamp(dot(_128, _136), 0.0, 1.0));
    float3 _192 = float3(0.5 * _179) + (((_184 * 2.0) * _184) * _179);
    float _193 = _192.x;
    float3 _194 = float3(1.0) - _182;
    float _195 = _194.x;
    float3 _201 = float3(1.0) - fast::max(float3(_147), float3(0.100000001490116119384765625));
    float _202 = _201.x;
    float3 _250 = (((_126 * (_182 * ((mix(1.0, _193, (((_195 * _195) * _195) * _195) * _195) * mix(1.0, _193, (((_202 * _202) * _202) * _202) * _202)) * mix(1.0, 0.662251651287078857421875, _179))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _118, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _136), 0.0, 1.0), 5.0))) * ((_134 / (_142 * _142)) * (0.5 / ((_130 * sqrt((((((-9.9999997473787516355514526367188e-06) - _146) * _134) + _147) * _147) + _134)) + (_147 * sqrt(((((-_130) * _134) + _130) * _130) + _134)))))) * _130) * _126) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_128, _118), level(6.0 - (_106 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_128, _118), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _106))))));
    float4 _251 = float4(_250.x, _250.y, _250.z, float4(0.0).w);
    _251.w = 1.0;
    out.out_var_SV_Target0 = _251;
    return out;
}

