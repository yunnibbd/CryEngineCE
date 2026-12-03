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
    char _m7_pad[40];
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

constant float3 _80 = {};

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

fragment VegetationPS_out VegetationPS(VegetationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> opacityTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    VegetationPS_out out = {};
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float3 _106 = fast::normalize(in.in_var_TEXCOORD4.xyz + float3(9.9999999747524270787835121154785e-07));
    float3 _109 = fast::normalize(in.in_var_TEXCOORD5.xyz + float3(9.9999999747524270787835121154785e-07));
    float4 _116 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _117 = float3(_116.y, _116.x, _80.z);
    float2 _118 = _116.yx;
    _117.z = sqrt(fast::clamp(1.0 + dot(_118, -_118), 0.0, 1.0));
    float _133 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _153 = fast::normalize(fast::normalize(float3x3(_106, _109, cross(_106, _109) * (in.in_var_TEXCOORD4.w * float(gl_FrontFacing ? 1 : (-1)))) * _117) - (fast::normalize(in.in_var_TEXCOORD1.xyz) * PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.x));
    float3 _166 = PER_MATERIAL.TransmittanceColor.xyz * fast::clamp(PER_MATERIAL._0NormalViewDependency_1BackDiffuseMultiplier_2_3.y * opacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, 0.0, 1.0);
    float3 _173 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _175 = fast::normalize(-in.in_var_TEXCOORD1.xyz);
    float _176 = dot(_153, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _177 = fast::clamp(_176, 0.0, 1.0);
    float _178 = 1.0 - _133;
    float _180 = precise::max(_178 * _178, 0.001000000047497451305389404296875);
    float _181 = _180 * _180;
    float3 _183 = fast::normalize(_175 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _185 = fast::clamp(dot(_153, _183), 0.0, 1.0);
    float _189 = (((_185 * _181) - _185) * _185) + 1.0;
    float _193 = abs(dot(_153, _175));
    float _194 = _193 + 9.9999997473787516355514526367188e-06;
    float _225 = mix(0.0, 0.5, dot(_166, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
    float _226 = 1.0 + _225;
    float _228 = 1.0 / (_226 * _226);
    float3 _280 = (((_173 * ((_166 * fast::clamp(((-_176) + _225) * _228, 0.0, 1.0)) + float3(fast::clamp((_176 + _225) * _228, 0.0, 1.0))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _153, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _183), 0.0, 1.0), 5.0))) * ((_181 / (_189 * _189)) * (0.5 / ((_177 * sqrt((((((-9.9999997473787516355514526367188e-06) - _193) * _181) + _194) * _194) + _181)) + (_194 * sqrt(((((-_177) * _181) + _177) * _177) + _181)))))) * _177) * _173) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_175, _153), level(6.0 - (_133 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_175, _153), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _133))))));
    float4 _281 = float4(_280.x, _280.y, _280.z, float4(0.0).w);
    _281.w = 1.0;
    out.out_var_SV_Target0 = _281;
    return out;
}

