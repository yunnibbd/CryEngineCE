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
    char _m7_pad[64];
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

constant float3 _80 = {};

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

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texturecube<float> Fwd_GlobalProbe [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _92 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _118;
    if (dot(_92, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _103 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _104 = _103.xyz;
        _118 = _92 * precise::max((_104 * powr(precise::max(dot(_104, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.x - 1.0)).xyz * _103.w, float3(0.0)).xyz;
    }
    else
    {
        _118 = _92;
    }
    if ((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).w - PER_MATERIAL.CM_DetailTilingAndAlphaRef.z) < 0.0)
    {
        discard_fragment();
    }
    float4 _140 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _141 = float3(_140.y, _140.x, _80.z);
    float2 _142 = _140.yx;
    _141.z = sqrt(fast::clamp(1.0 + dot(_142, -_142), 0.0, 1.0));
    float _157 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _171 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _141);
    float3 _179 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _181 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _183 = fast::clamp(dot(_171, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _185 = 1.0 - precise::min(_157, 1.0);
    float _186 = _185 * _185;
    float3 _188 = fast::normalize(_181 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _192 = abs(dot(_171, _181));
    float _193 = _192 + 9.9999997473787516355514526367188e-06;
    float3 _194 = float3(_183);
    float3 _196 = float3(fast::clamp(dot(_181, _188), 0.0, 1.0));
    float3 _204 = float3(0.5 * _186) + (((_196 * 2.0) * _196) * _186);
    float _205 = _204.x;
    float3 _206 = float3(1.0) - _194;
    float _207 = _206.x;
    float3 _213 = float3(1.0) - precise::max(float3(_193), float3(0.100000001490116119384765625));
    float _214 = _213.x;
    float _224 = 1.0 - _157;
    float _226 = precise::max(_224 * _224, 0.001000000047497451305389404296875);
    float _227 = _226 * _226;
    float _229 = fast::clamp(dot(_171, _188), 0.0, 1.0);
    float _233 = (((_229 * _227) - _229) * _229) + 1.0;
    float3 _305 = (((_179 * (_194 * ((mix(1.0, _205, (((_207 * _207) * _207) * _207) * _207) * mix(1.0, _205, (((_214 * _214) * _214) * _214) * _214)) * mix(1.0, 0.662251651287078857421875, _186))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _171, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _188), 0.0, 1.0), 5.0))) * ((_227 / (_233 * _233)) * (0.5 / ((_183 * sqrt((((((-9.9999997473787516355514526367188e-06) - _192) * _227) + _193) * _193) + _227)) + (_193 * sqrt(((((-_183) * _227) + _183) * _183) + _227)))))) * _183) * _179) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_181, _171), level(6.0 - (_157 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_181, _171), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _157))))));
    float3 _306 = _305 + _118;
    float4 _307 = float4(_306.x, _306.y, _306.z, float4(0.0).w);
    _307.w = 1.0;
    out.out_var_SV_Target0 = float4(_307.x, _307.y, _307.z, _307.w);
    return out;
}

