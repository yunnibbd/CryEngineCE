#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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
    float4 gl_Position [[position]];
};

struct WaterVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(1)]], constant type_CBWater& CBWater [[buffer(2)]], texture2d<float> WaterDynRipplesTex [[texture(0)]], texture2d<float> WaterDisplMapSampler [[texture(1)]], sampler ssMaterialTrilinear [[sampler(0)]])
{
    WaterVS_out out = {};
    float2 _106 = (in.in_var_POSITION.xy * 0.7070000171661376953125) + (float2(-in.in_var_POSITION.y, in.in_var_POSITION.x) * 0.7070000171661376953125);
    float3x3 _116 = float3x3(CBPerViewGlobal.CV_CameraRightVector.xyz, CBPerViewGlobal.CV_CameraUpVector.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz);
    float3x3 _134;
    if (abs(CBPerViewGlobal.CV_CameraFrontVector.z) > 0.75)
    {
        float3x3 _127 = _116;
        _127[1] = float3(CBPerViewGlobal.CV_CameraFrontVector.xyz);
        _127[2] = float3((-CBPerViewGlobal.CV_CameraUpVector).xyz);
        _134 = _127;
    }
    else
    {
        _134 = _116;
    }
    float3 _149 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _150 = _149.xy;
    float2 _158 = ((float3(_106.x, 0.0, _106.y - 0.300000011920928955078125) * ((-100.0) / precise::min(CBWater.cbWater.OceanParams0.w, 2.0))) * transpose(_134)).xy;
    float _159 = length(_158);
    float2 _164 = fast::normalize(_158);
    float _165 = dot(fast::normalize(CBPerViewGlobal.CV_CameraFrontVector.xy), _164);
    float _166 = _165 + 1.0;
    float2 _190 = (_150 - select(float2(0.0), fract(_150 * float2(0.100000001490116119384765625)) * 10.0, bool2(in.in_var_POSITION.z < 0.980000019073486328125))) + (_164 * precise::min(16384.0, ((float(int(sign(-_165))) * in.in_var_POSITION.z) > 0.980000019073486328125) ? (CBPerViewGlobal.CV_NearFarClipDist.y * 2.0) : ((_159 * (_159 * 0.085000000894069671630859375)) * (1.0 + (((_166 * _166) * abs(CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w - CBWater.cbWater.OceanParams1.w)) * 0.0625)))));
    float4 _194 = float4(_190, CBWater.cbWater.OceanParams1.w + (4.5 * float(in.in_var_POSITION.z > 0.980000019073486328125)), 1.0);
    float3 _205 = _194.xyz;
    float _209 = fast::clamp(length(_205 - _149) * 0.5, 0.0, 1.0);
    float3 _217 = _205 + ((((WaterDisplMapSampler.sample(ssMaterialTrilinear, (((_194.xy * 0.012500000186264514923095703125) * CBWater.cbWater.OceanParams0.w) * 1.25), level(0.0)).xyz * (_209 * _209)) * 0.0599999986588954925537109375) * CBWater.cbWater.OceanParams1.x) * float3(1.5, 1.5, 1.0));
    float4 _218 = float4(_217.x, _217.y, _217.z, _194.w);
    float2 _219 = _217.xy;
    float2 _230 = fast::clamp((float2(CBPerPassWater.cbPerPassWater.waterRippleLookup.y) - abs(_219 - _150)) * 0.100000001490116119384765625, float2(0.0), float2(1.0));
    float _242 = _217.z - (WaterDynRipplesTex.sample(ssMaterialTrilinear, ((_219 * CBPerPassWater.cbPerPassWater.waterRippleLookup.x) + CBPerPassWater.cbPerPassWater.waterRippleLookup.zw).xy, level(0.0)).z * precise::min(_230.x, _230.y));
    _218.z = _242;
    float4 _250 = float4(_217.xy, _242, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _251 = _149 - _218.xyz;
    float4 _252 = float4(_251.x, _251.y, _251.z, float4(1.0).w);
    float _253 = _251.z;
    _252.w = float(int(sign(_253)));
    float4 _269;
    if (dot(_252.xyz, _252.xyz) < 4.0)
    {
        float4 _268 = _250;
        _268.z = (abs(_253) > 0.20000000298023223876953125) ? _250.z : _250.w;
        _269 = _268;
    }
    else
    {
        _269 = _250;
    }
    _218.w = in.in_var_POSITION.z;
    out.gl_Position = _269;
    out.out_var_TEXCOORD0 = _252;
    out.out_var_TEXCOORD1 = _218;
    return out;
}

