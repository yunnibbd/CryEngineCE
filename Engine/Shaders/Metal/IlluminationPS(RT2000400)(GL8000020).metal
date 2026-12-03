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
    float4 _129 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _130 = float3(_129.y, _129.x, _80.z);
    float2 _131 = _129.yx;
    _130.z = sqrt(fast::clamp(1.0 + dot(_131, -_131), 0.0, 1.0));
    float _146 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _160 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _130);
    float3 _168 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _170 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _172 = fast::clamp(dot(_160, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _174 = 1.0 - precise::min(_146, 1.0);
    float _175 = _174 * _174;
    float3 _177 = fast::normalize(_170 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _181 = abs(dot(_160, _170));
    float _182 = _181 + 9.9999997473787516355514526367188e-06;
    float3 _183 = float3(_172);
    float3 _185 = float3(fast::clamp(dot(_170, _177), 0.0, 1.0));
    float3 _193 = float3(0.5 * _175) + (((_185 * 2.0) * _185) * _175);
    float _194 = _193.x;
    float3 _195 = float3(1.0) - _183;
    float _196 = _195.x;
    float3 _202 = float3(1.0) - precise::max(float3(_182), float3(0.100000001490116119384765625));
    float _203 = _202.x;
    float _213 = 1.0 - _146;
    float _215 = precise::max(_213 * _213, 0.001000000047497451305389404296875);
    float _216 = _215 * _215;
    float _218 = fast::clamp(dot(_160, _177), 0.0, 1.0);
    float _222 = (((_218 * _216) - _218) * _218) + 1.0;
    float3 _294 = (((_168 * (_183 * ((mix(1.0, _194, (((_196 * _196) * _196) * _196) * _196) * mix(1.0, _194, (((_203 * _203) * _203) * _203) * _203)) * mix(1.0, 0.662251651287078857421875, _175))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _160, level(8.0)).xyz)) * ((PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _177), 0.0, 1.0), 5.0))) * ((_216 / (_222 * _222)) * (0.5 / ((_172 * sqrt((((((-9.9999997473787516355514526367188e-06) - _181) * _216) + _182) * _182) + _216)) + (_182 * sqrt(((((-_172) * _216) + _172) * _172) + _216)))))) * _172) * _168) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_170, _160), level(6.0 - (_146 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_170, _160), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _146))))));
    float3 _295 = _294 + _118;
    float4 _296 = float4(_295.x, _295.y, _295.z, float4(0.0).w);
    _296.w = 1.0;
    out.out_var_SV_Target0 = float4(_296.x, _296.y, _296.z, _296.w);
    return out;
}

