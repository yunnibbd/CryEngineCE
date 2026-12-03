#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float3 _0Melanin_1SSSIndex_2TranslucencyMultiplier_3;
    float2 _0_1WrinklesBlend_2_3;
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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
    float4 CD_SkinningInfo;
    float4 CD_WrinklesMask0;
    float4 CD_WrinklesMask1;
    float4 CD_WrinklesMask2;
};

constant float3 _102 = {};

struct SkinPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SkinPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment SkinPS_out SkinPS(SkinPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> customSecondaryTex [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texturecube<float> Fwd_GlobalProbe [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> customTex [[texture(5)]], texture2d<float> diffuseTex [[texture(6)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    SkinPS_out out = {};
    float4 _118 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _119 = float3(_118.y, _118.x, _102.z);
    float2 _120 = _118.yx;
    _119.z = sqrt(fast::clamp(1.0 + dot(_120, -_120), 0.0, 1.0));
    float4 _130 = customSecondaryTex.sample(ssPointClamp, in.in_var_TEXCOORD0.xy);
    float4 _131 = _130 * 3.400000095367431640625;
    float2 _165 = _119.xy + (customTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).yx * fast::clamp(((dot(fast::clamp(_131, float4(0.0), float4(1.0)) * float4(_130 < float4(0.3333333432674407958984375)), CBPerDraw.CD_WrinklesMask0) + dot(fast::clamp(_131 + float4(-1.26666676998138427734375), float4(0.0), float4(1.0)) * float4(_130 < float4(0.68627452850341796875)), CBPerDraw.CD_WrinklesMask1)) + dot(fast::clamp(_131 + float4(-2.400000095367431640625), float4(0.0), float4(1.0)), CBPerDraw.CD_WrinklesMask2)) * PER_MATERIAL._0_1WrinklesBlend_2_3.y, 0.0, 1.0));
    float3 _170 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * fast::normalize(float3(_165.x, _165.y, _119.z)));
    float _179 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _188 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * PER_MATERIAL.MatDifColor.xyz;
    float3 _203 = PER_MATERIAL.MatSpecColor.xyz * specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz;
    float3 _211 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _213 = fast::normalize(-in.in_var_TEXCOORD3.xyz);
    float _215 = fast::clamp(dot(_170, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _217 = 1.0 - precise::min(_179, 1.0);
    float _218 = _217 * _217;
    float3 _220 = fast::normalize(_213 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _224 = abs(dot(_170, _213));
    float _225 = _224 + 9.9999997473787516355514526367188e-06;
    float3 _226 = float3(_215);
    float3 _228 = float3(fast::clamp(dot(_213, _220), 0.0, 1.0));
    float3 _236 = float3(0.5 * _218) + (((_228 * 2.0) * _228) * _218);
    float _237 = _236.x;
    float3 _238 = float3(1.0) - _226;
    float _239 = _238.x;
    float3 _245 = float3(1.0) - precise::max(float3(_225), float3(0.100000001490116119384765625));
    float _246 = _245.x;
    float _256 = 1.0 - _179;
    float _258 = precise::max(_256 * _256, 0.001000000047497451305389404296875);
    float _259 = _258 * _258;
    float _261 = fast::clamp(dot(_170, _220), 0.0, 1.0);
    float _265 = (((_261 * _259) - _261) * _261) + 1.0;
    float3 _337 = (((_211 * (_226 * ((mix(1.0, _237, (((_239 * _239) * _239) * _239) * _239) * mix(1.0, _237, (((_246 * _246) * _246) * _246) * _246)) * mix(1.0, 0.662251651287078857421875, _218))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _170, level(8.0)).xyz)) * ((_188 * mix(float3(1.0), _188 * dot(_188, float3(0.3300000131130218505859375, 0.589999973773956298828125, 0.10999999940395355224609375)), float3(PER_MATERIAL._0Melanin_1SSSIndex_2TranslucencyMultiplier_3.x))) * fast::clamp(1.0 - dot(_203, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(_203, float3(fast::clamp(dot(_203, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _220), 0.0, 1.0), 5.0))) * ((_259 / (_265 * _265)) * (0.5 / ((_215 * sqrt((((((-9.9999997473787516355514526367188e-06) - _224) * _259) + _225) * _225) + _259)) + (_225 * sqrt(((((-_215) * _259) + _215) * _215) + _259)))))) * _215) * _211) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_213, _170), level(6.0 - (_179 * 6.0))).xyz) * mix(_203, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_213, _170), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _179))))));
    out.out_var_SV_Target0 = float4(_337.x, _337.y, _337.z, float4(0.0).w);
    return out;
}

