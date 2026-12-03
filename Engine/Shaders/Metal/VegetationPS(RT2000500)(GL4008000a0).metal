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

constant float3 _84 = {};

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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> detailTex [[texture(1)]], texture2d<float> opacityTex [[texture(2)]], texturecube<float> Fwd_GlobalProbe [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float3 _111 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _114 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _121 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _122 = float3(_121.y, _121.x, _84.z);
    float2 _123 = _121.yx;
    _122.z = sqrt(fast::clamp(1.0 + dot(_123, -_123), 0.0, 1.0));
    float _138 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _147 = PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float4 _168 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _171 = _122.xy + _168.xy;
    float _175 = _138 + (_138 * _168.w);
    float3 _187 = fast::normalize(fast::normalize(float3x3(_111, _114, cross(_111, _114) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * float3(_171.x, _171.y, _122.z)) - (fast::normalize(in.in_var_TEXCOORD1.xyz) * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float3 _200 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, 0.0, 1.0);
    float3 _207 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _209 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _210 = dot(_187, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _211 = fast::clamp(_210, 0.0, 1.0);
    float _212 = 1.0 - _175;
    float _214 = precise::max(_212 * _212, 0.001000000047497451305389404296875);
    float _215 = _214 * _214;
    float3 _217 = fast::normalize(_209 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _219 = fast::clamp(dot(_187, _217), 0.0, 1.0);
    float _223 = (((_219 * _215) - _219) * _219) + 1.0;
    float _227 = abs(dot(_187, _209));
    float _228 = _227 + 9.9999997473787516355514526367188e-06;
    float _259 = mix(0.0, 0.5, dot(_200, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _260 = 1.0 + _259;
    float _262 = 1.0 / (_260 * _260);
    float4 _294 = Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_209, _187), level(6.0 - (_175 * 6.0)));
    float3 _314 = (((_207 * ((_200 * fast::clamp(((-_210) + _259) * _262, 0.0, 1.0)) + float3(fast::clamp((_210 + _259) * _262, 0.0, 1.0))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _187, level(8.0)).xyz)) * ((_147 + (_147 * _168.z)) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _217), 0.0, 1.0), 5.0))) * ((_215 / (_223 * _223)) * (0.5 / ((_211 * sqrt((((((-9.9999997473787516355514526367188e-06) - _227) * _215) + _228) * _228) + _215)) + (_228 * sqrt(((((-_211) * _215) + _211) * _211) + _215)))))) * _211) * _207) + (float3(_294.xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_209, _187), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _175))))));
    float4 _315 = float4(_314.x, _314.y, _314.z, float4(0.0).w);
    _315.w = 1.0;
    out.out_var_SV_Target0 = _315;
    return out;
}

