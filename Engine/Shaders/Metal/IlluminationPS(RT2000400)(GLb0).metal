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
    char _m7_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _90 = {};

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
    float4 in_var_COLOR0 [[user(locn5)]];
};

fragment IlluminationPS_out IlluminationPS(IlluminationPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> emittanceTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> detailTex [[texture(3)]], texture2d<float> Bump2Tex [[texture(4)]], texturecube<float> Fwd_GlobalProbe [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> BlendTex [[texture(7)]], texture2d<float> smoothness2Tex [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialTrilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    IlluminationPS_out out = {};
    float3 _102 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _128;
    if (dot(_102, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _113 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _114 = _113.xyz;
        _128 = _102 * precise::max((_114 * powr(precise::max(dot(_114, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0EmittanceMapGamma_1_2_3 - 1.0)).xyz * _113.w, float3(0.0)).xyz;
    }
    else
    {
        _128 = _102;
    }
    float4 _139 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _140 = float3(_139.y, _139.x, _90.z);
    float2 _141 = _139.yx;
    _140.z = sqrt(fast::clamp(1.0 + dot(_141, -_141), 0.0, 1.0));
    float _186 = fast::clamp(powr((in.in_var_COLOR0.w * BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x)).x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _190 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float3 _198 = float3(_186);
    float3 _199 = mix(PER_MATERIAL.MatDifColor.xyz * diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, float3(Diffuse2Tex.sample(ssMaterialAnisoHigh, _190).xyz), _198);
    float _205 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _190).x, _186);
    float3 _209 = mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _198);
    float4 _213 = Bump2Tex.sample(ssMaterialAnisoHigh, _190);
    float3 _214 = float3(_213.y, _213.x, _90.z);
    float2 _215 = _213.yx;
    _214.z = sqrt(fast::clamp(1.0 + dot(_215, -_215), 0.0, 1.0));
    float3 _222 = mix(_140, _214, _198);
    float4 _242 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _245 = _222.xy + _242.xy;
    float _249 = _205 + (_205 * _242.w);
    float3 _255 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * float3(_245.x, _245.y, _222.z));
    float3 _263 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _265 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _267 = fast::clamp(dot(_255, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _269 = 1.0 - precise::min(_249, 1.0);
    float _270 = _269 * _269;
    float3 _272 = fast::normalize(_265 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _276 = abs(dot(_255, _265));
    float _277 = _276 + 9.9999997473787516355514526367188e-06;
    float3 _278 = float3(_267);
    float3 _280 = float3(fast::clamp(dot(_265, _272), 0.0, 1.0));
    float3 _288 = float3(0.5 * _270) + (((_280 * 2.0) * _280) * _270);
    float _289 = _288.x;
    float3 _290 = float3(1.0) - _278;
    float _291 = _290.x;
    float3 _297 = float3(1.0) - precise::max(float3(_277), float3(0.100000001490116119384765625));
    float _298 = _297.x;
    float _308 = 1.0 - _249;
    float _310 = precise::max(_308 * _308, 0.001000000047497451305389404296875);
    float _311 = _310 * _310;
    float _313 = fast::clamp(dot(_255, _272), 0.0, 1.0);
    float _317 = (((_313 * _311) - _313) * _313) + 1.0;
    float4 _369 = Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_265, _255), level(6.0 - (_249 * 6.0)));
    float3 _390 = ((((_263 * (_278 * ((mix(1.0, _289, (((_291 * _291) * _291) * _291) * _291) * mix(1.0, _289, (((_298 * _298) * _298) * _298) * _298)) * mix(1.0, 0.662251651287078857421875, _270))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _255, level(8.0)).xyz)) * ((_199 + (_199 * _242.z)) * fast::clamp(1.0 - dot(_209, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_209, float3(fast::clamp(dot(_209, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _272), 0.0, 1.0), 5.0))) * ((_311 / (_317 * _317)) * (0.5 / ((_267 * sqrt((((((-9.9999997473787516355514526367188e-06) - _276) * _311) + _277) * _277) + _311)) + (_277 * sqrt(((((-_267) * _311) + _267) * _267) + _311)))))) * _267) * _263) + (float3(_369.xyz) * mix(_209, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_265, _255), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _249))))))) + _128;
    float4 _391 = float4(_390.x, _390.y, _390.z, float4(0.0).w);
    _391.w = 1.0;
    out.out_var_SV_Target0 = float4(_391.x, _391.y, _391.z, _391.w);
    return out;
}

