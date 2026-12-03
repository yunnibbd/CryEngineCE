#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[464];
    float4 MatSpecColor;
    char _m1_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float4 _0SoftIntersectionFactor_1_2Tilling_3DetailTilling;
    float4 _0RainTilling_1FresnelGloss_2ReflectionScale_3SubSurfaceScatteringScale;
    float4 _0ReflectionBumpScale_1RefractionBumpScale_2DetailNormalsScale_3NormalsScale;
    float4 _0GradientScale_1HeightScale_2FoamSoftIntersectionFactor_3FoamAmount;
    float3 _0FoamCrestAmount_1FoamTilling_2RipplesNormalsScale_3;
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

struct anon_cbPerPassWater
{
    float4x4 viewProjPrev;
    float4x4 reprojectToPrev;
    float4x4 causticViewProjMatr;
    float4 waterRippleLookup;
    float4 ssrParams;
};

struct anon_cbFog
{
    float4 vfParams;
    float4 vfRampParams;
    float4 vfSunDir;
    packed_float3 vfColGradBase;
    float padding0;
    packed_float3 vfColGradDelta;
    float padding1;
    float4 vfColGradParams;
    float4 vfColGradRadial;
};

struct anon_cbVolFogShadow
{
    float4 volFogShadowDarkening;
    float4 volFogShadowDarkeningSunAmb;
};

struct anon_cbVoxVolFog
{
    float4 vfSamplingParams;
    float4 vfDistributionParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfScatteringSecondaryColor;
    float4 vfHeightDensityParams;
    float4 vfHeightDensityRampParams;
    float4 vfDistanceParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfGlobalEnvProbeParams1;
};

struct anon_cbShadowSampling
{
    float4x4 TexGen0;
    float4x4 TexGen1;
    float4x4 TexGen2;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 fDepthTestBias;
    float4 fOneDivFarDist;
    float4 fKernelRadius;
    float4 CloudShadowParams;
    float4 CloudShadowAnimParams;
    float4 irreg_kernel_2d[8];
};

struct type_CBPerPassWater
{
    anon_cbPerPassWater cbPerPassWater;
    anon_cbFog cbFog;
    anon_cbVolFogShadow cbVolFogShadow;
    anon_cbVoxVolFog cbVoxVolFog;
    anon_cbShadowSampling cbShadowSampling;
};

struct anon_cbWater
{
    float4x4 mReflProj;
    float4 OceanParams0;
    float4 OceanParams1;
    float4 cOceanFogColorDensity;
};

struct type_CBWater
{
    anon_cbWater cbWater;
};

struct WaterVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6 [[user(locn6)]];
    float4 out_var_TEXCOORD7 [[user(locn7)]];
    float4 out_var_TEXCOORD8 [[user(locn8)]];
    float4 gl_Position [[position]];
};

struct WaterVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(2)]], constant type_CBWater& CBWater [[buffer(3)]], texture2d<float> WaterDynRipplesTex [[texture(0)]], texture2d<float> WaterDisplMapSampler [[texture(1)]], sampler ssMaterialTrilinear [[sampler(0)]])
{
    WaterVS_out out = {};
    float2 _137 = (in.in_var_POSITION.xy * 0.7070000171661376953125) + (float2(-in.in_var_POSITION.y, in.in_var_POSITION.x) * 0.7070000171661376953125);
    float3x3 _147 = float3x3(CBPerViewGlobal.CV_CameraRightVector.xyz, CBPerViewGlobal.CV_CameraUpVector.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz);
    float3x3 _165;
    if (abs(CBPerViewGlobal.CV_CameraFrontVector.z) > 0.75)
    {
        float3x3 _158 = _147;
        _158[1] = float3(CBPerViewGlobal.CV_CameraFrontVector.xyz);
        _158[2] = float3((-CBPerViewGlobal.CV_CameraUpVector).xyz);
        _165 = _158;
    }
    else
    {
        _165 = _147;
    }
    float3 _180 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _181 = _180.xy;
    float2 _189 = ((float3(_137.x, 0.0, _137.y - 0.300000011920928955078125) * ((-100.0) / precise::min(CBWater.cbWater.OceanParams0.w, 2.0))) * transpose(_165)).xy;
    float _190 = length(_189);
    float2 _195 = fast::normalize(_189);
    float _196 = dot(fast::normalize(CBPerViewGlobal.CV_CameraFrontVector.xy), _195);
    float _197 = _196 + 1.0;
    float2 _221 = (_181 - select(float2(0.0), fract(_181 * float2(0.100000001490116119384765625)) * 10.0, bool2(in.in_var_POSITION.z < 0.980000019073486328125))) + (_195 * precise::min(16384.0, ((float(int(sign(-_196))) * in.in_var_POSITION.z) > 0.980000019073486328125) ? (CBPerViewGlobal.CV_NearFarClipDist.y * 2.0) : ((_190 * (_190 * 0.085000000894069671630859375)) * (1.0 + (((_197 * _197) * abs(CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w - CBWater.cbWater.OceanParams1.w)) * 0.0625)))));
    float4 _225 = float4(_221, CBWater.cbWater.OceanParams1.w + (4.5 * float(in.in_var_POSITION.z > 0.980000019073486328125)), 1.0);
    float2 _231 = ((_225.xy * 0.012500000186264514923095703125) * CBWater.cbWater.OceanParams0.w) * 1.25;
    float4 _235 = WaterDisplMapSampler.sample(ssMaterialTrilinear, _231, level(0.0));
    float3 _236 = _225.xyz;
    float _240 = fast::clamp(length(_236 - _180) * 0.5, 0.0, 1.0);
    float3 _248 = _236 + ((((_235.xyz * (_240 * _240)) * 0.0599999986588954925537109375) * CBWater.cbWater.OceanParams1.x) * float3(1.5, 1.5, 1.0));
    float4 _249 = float4(_248.x, _248.y, _248.z, _225.w);
    float _260 = _235.z;
    float2 _267 = _248.xy;
    float2 _271 = (_267 * CBPerPassWater.cbPerPassWater.waterRippleLookup.x) + CBPerPassWater.cbPerPassWater.waterRippleLookup.zw;
    float4 _272 = float4(_271.x, _271.y, float4(1.0).z, float4(1.0).w);
    float2 _279 = fast::clamp((float2(CBPerPassWater.cbPerPassWater.waterRippleLookup.y) - abs(_267 - _181)) * 0.100000001490116119384765625, float2(0.0), float2(1.0));
    float _282 = precise::min(_279.x, _279.y);
    _272.w = _282;
    float _292 = _248.z - (WaterDynRipplesTex.sample(ssMaterialTrilinear, _272.xy, level(0.0)).z * _282);
    _249.z = _292;
    float4 _299 = float4(_248.xy, _292, 1.0);
    float4 _300 = _299 * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _302 = _180 - _249.xyz;
    float4 _303 = float4(_302.x, _302.y, _302.z, float4(1.0).w);
    float _304 = _302.z;
    _303.w = float(int(sign(_304)));
    float4 _320;
    if (dot(_303.xyz, _303.xyz) < 4.0)
    {
        float4 _319 = _300;
        _319.z = (abs(_304) > 0.20000000298023223876953125) ? _300.z : _300.w;
        _320 = _319;
    }
    else
    {
        _320 = _300;
    }
    float2 _332 = (((_320.xy * float2(1.0, -1.0)) + _320.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float4 _333 = float4(_332.x, _332.y, _320.z, _320.w);
    float4 _334 = float4(_333.x, _333.y, float4(1.0).z, _333.w);
    _334.z = fast::clamp(1.0 - (0.1500000059604644775390625 * sqrt(fast::clamp(_320.w, 0.0, 1.0))), 0.0, 1.0);
    float3 _347 = mix(float3(0.0, 0.0, 1.0), fast::normalize(float3(_260 - WaterDisplMapSampler.sample(ssMaterialTrilinear, (_231 + float2(0.015625, 0.0)), level(0.0)).z, _260 - WaterDisplMapSampler.sample(ssMaterialTrilinear, (_231 + float2(0.0, 0.015625)), level(0.0)).z, 8.0)).xyz, float3(fast::clamp(1.0 - (0.00999999977648258209228515625 * _320.w), 0.0, 1.0)));
    float3 _370 = (float3(PER_MATERIAL.MatSpecColor.xyz) * CBPerViewGlobal.CV_SunColor.xyz) * CBPerViewGlobal.CV_SunColor.w;
    float4 _388 = (((_249.xy * 0.004999999888241291046142578125).xyxy * float4(1.0, 1.0, 2.0, 2.0)) * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.z) + ((CBWater.cbWater.OceanParams1.yz * ((CBPerViewGlobal.CV_AnimGenParams.z * CBWater.cbWater.OceanParams0.y) * 0.0024999999441206455230712890625)).xyxy * float4(1.0, 1.0, 2.0, 2.0));
    float2 _392 = _388.zw * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.w;
    float4 _394 = _249;
    _394.w = in.in_var_POSITION.z;
    out.gl_Position = _320;
    out.out_var_TEXCOORD0 = _303;
    out.out_var_TEXCOORD1 = _394;
    out.out_var_TEXCOORD2 = float4(_388.x, _388.y, _392.y, _392.x);
    out.out_var_TEXCOORD3 = _334;
    out.out_var_TEXCOORD4 = _299 * CBWater.cbWater.mReflProj;
    out.out_var_TEXCOORD5 = float4(PER_MATERIAL.MatSpecColor.w * 1020.0, PER_MATERIAL.MatSpecColor.w * 127.5, (PER_MATERIAL.MatSpecColor.w * 162.3380889892578125) + 0.3183099925518035888671875, (PER_MATERIAL.MatSpecColor.w * 20.2922611236572265625) + 0.3183099925518035888671875);
    out.out_var_TEXCOORD6 = float4(_370.x, _370.y, _370.z, float4(1.0).w);
    out.out_var_TEXCOORD7 = _272;
    out.out_var_TEXCOORD8 = float4(_347.x, _347.y, _347.z, float4(1.0).w);
    return out;
}

