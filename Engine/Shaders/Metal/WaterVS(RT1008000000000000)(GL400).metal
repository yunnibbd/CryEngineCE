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

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassWater& CBPerPassWater [[buffer(2)]], constant type_CBWater& CBWater [[buffer(3)]])
{
    WaterVS_out out = {};
    float2 _100 = ((in.in_var_POSITION.xy * 2.0) - float2(1.0)).xy * 1.0499999523162841796875;
    float4 _101 = float4(_100.x, _100.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    _101.z = 1.0;
    float4 _105 = _101 * CBPerViewGlobal.CV_InvViewProj;
    float4 _108 = _105 / float4(_105.w);
    float3 _115 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _125 = (_115.zz - float2(_108.z, CBWater.cbWater.OceanParams1.w)) * float(int(sign(CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w - CBWater.cbWater.OceanParams1.w)));
    float _132 = _125.y / precise::max(_125, float2(CBPerViewGlobal.CV_NearFarClipDist.w)).x;
    float2 _134 = _115.xy;
    float2 _137 = _134 + ((_108.xy - _134) * _132);
    float4 _138 = float4(_137.x, _137.y, _101.z, _101.w);
    float _142 = CBWater.cbWater.OceanParams1.w + (_132 / CBPerViewGlobal.CV_NearFarClipDist.y);
    _138.z = _142;
    float2 _150 = (_138.xy * CBPerPassWater.cbPerPassWater.waterRippleLookup.x) + CBPerPassWater.cbPerPassWater.waterRippleLookup.zw;
    float4 _151 = float4(_150.x, _150.y, float4(1.0).z, float4(1.0).w);
    float2 _158 = fast::clamp((float2(CBPerPassWater.cbPerPassWater.waterRippleLookup.y) - abs(_138.xy - _134)) * 0.100000001490116119384765625, float2(0.0), float2(1.0));
    _151.w = precise::min(_158.x, _158.y);
    float4 _168 = float4(_137, _142, 1.0);
    float4 _169 = _168 * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _171 = _115 - _138.xyz;
    float4 _172 = float4(_171.x, _171.y, _171.z, float4(1.0).w);
    float _173 = _171.z;
    _172.w = float(int(sign(_173)));
    float4 _189;
    if (dot(_172.xyz, _172.xyz) < 4.0)
    {
        float4 _188 = _169;
        _188.z = (abs(_173) > 0.20000000298023223876953125) ? _169.z : _169.w;
        _189 = _188;
    }
    else
    {
        _189 = _169;
    }
    float2 _201 = (((_189.xy * float2(1.0, -1.0)) + _189.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float4 _202 = float4(_201.x, _201.y, _189.z, _189.w);
    float4 _203 = float4(_202.x, _202.y, float4(1.0).z, _202.w);
    _203.z = fast::clamp(1.0 - (0.1500000059604644775390625 * sqrt(fast::clamp(_189.w, 0.0, 1.0))), 0.0, 1.0);
    float3 _232 = (float3(PER_MATERIAL.MatSpecColor.xyz) * CBPerViewGlobal.CV_SunColor.xyz) * CBPerViewGlobal.CV_SunColor.w;
    float4 _249 = (((_138.xy * 0.004999999888241291046142578125).xyxy * float4(1.0, 1.0, 2.0, 2.0)) * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.z) + ((CBWater.cbWater.OceanParams1.yz * ((CBPerViewGlobal.CV_AnimGenParams.z * CBWater.cbWater.OceanParams0.y) * 0.0024999999441206455230712890625)).xyxy * float4(1.0, 1.0, 2.0, 2.0));
    float2 _253 = _249.zw * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.w;
    float4 _255 = _138;
    _255.w = in.in_var_POSITION.z;
    out.gl_Position = _189;
    out.out_var_TEXCOORD0 = _172;
    out.out_var_TEXCOORD1 = _255;
    out.out_var_TEXCOORD2 = float4(_249.x, _249.y, _253.y, _253.x);
    out.out_var_TEXCOORD3 = _203;
    out.out_var_TEXCOORD4 = _168 * CBWater.cbWater.mReflProj;
    out.out_var_TEXCOORD5 = float4(PER_MATERIAL.MatSpecColor.w * 1020.0, PER_MATERIAL.MatSpecColor.w * 127.5, (PER_MATERIAL.MatSpecColor.w * 162.3380889892578125) + 0.3183099925518035888671875, (PER_MATERIAL.MatSpecColor.w * 20.2922611236572265625) + 0.3183099925518035888671875);
    out.out_var_TEXCOORD6 = float4(_232.x, _232.y, _232.z, float4(1.0).w);
    out.out_var_TEXCOORD7 = _151;
    out.out_var_TEXCOORD8 = float4(1.0);
    return out;
}

