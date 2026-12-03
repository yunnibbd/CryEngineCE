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
    char _m4_pad[48];
    float _0CapOpacityFalloff_1_2_3;
    float4 TransmittanceColor;
    float2 _0NormalViewDependency_1BackDiffuseMultiplier_2_3;
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m8_pad[16];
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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> detailTex [[texture(0)]], texture2d<float> opacityTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float3 _109 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _112 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float _124 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _133 = PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float4 _154 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float _158 = _124 + (_124 * _154.w);
    float3 _170 = fast::normalize(fast::normalize(float3x3(_109, _112, cross(_109, _112) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * float3(_154.x, _154.y, float3(0.0, 0.0, 1.0).z)) - (fast::normalize(in.in_var_TEXCOORD1.xyz) * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float3 _183 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, 0.0, 1.0);
    float3 _190 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _192 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _193 = dot(_170, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _194 = fast::clamp(_193, 0.0, 1.0);
    float _195 = 1.0 - _158;
    float _197 = precise::max(_195 * _195, 0.001000000047497451305389404296875);
    float _198 = _197 * _197;
    float3 _200 = fast::normalize(_192 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _202 = fast::clamp(dot(_170, _200), 0.0, 1.0);
    float _206 = (((_202 * _198) - _202) * _202) + 1.0;
    float _210 = abs(dot(_170, _192));
    float _211 = _210 + 9.9999997473787516355514526367188e-06;
    float _242 = mix(0.0, 0.5, dot(_183, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _243 = 1.0 + _242;
    float _245 = 1.0 / (_243 * _243);
    float3 _297 = (((_190 * ((_183 * fast::clamp(((-_193) + _242) * _245, 0.0, 1.0)) + float3(fast::clamp((_193 + _242) * _245, 0.0, 1.0))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _170, level(8.0)).xyz)) * ((_133 + (_133 * _154.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _200), 0.0, 1.0), 5.0))) * ((_198 / (_206 * _206)) * (0.5 / ((_194 * sqrt((((((-9.9999997473787516355514526367188e-06) - _210) * _198) + _211) * _211) + _198)) + (_211 * sqrt(((((-_194) * _198) + _194) * _194) + _198)))))) * _194) * _190) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_192, _170), level(6.0 - (_158 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_192, _170), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _158))))));
    float4 _298 = float4(_297.x, _297.y, _297.z, float4(0.0).w);
    _298.w = 1.0;
    out.out_var_SV_Target0 = _298;
    return out;
}

