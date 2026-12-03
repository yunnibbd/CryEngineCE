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
    float2 _0GradientScale_1HeightScale_2_3;
    float3 _0_1_2RipplesNormalsScale_3;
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
    float4 gl_Position [[position]];
};

struct WaterVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
};

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBWater& CBWater [[buffer(2)]], texture2d<float> WaterDisplMapSampler [[texture(0)]], sampler ssMaterialTrilinear [[sampler(0)]])
{
    WaterVS_out out = {};
    float2 _124 = (in.in_var_POSITION.xy * 0.7070000171661376953125) + (float2(-in.in_var_POSITION.y, in.in_var_POSITION.x) * 0.7070000171661376953125);
    float3x3 _134 = float3x3(CBPerViewGlobal.CV_CameraRightVector.xyz, CBPerViewGlobal.CV_CameraUpVector.xyz, CBPerViewGlobal.CV_CameraFrontVector.xyz);
    float3x3 _152;
    if (abs(CBPerViewGlobal.CV_CameraFrontVector.z) > 0.75)
    {
        float3x3 _145 = _134;
        _145[1] = float3(CBPerViewGlobal.CV_CameraFrontVector.xyz);
        _145[2] = float3((-CBPerViewGlobal.CV_CameraUpVector).xyz);
        _152 = _145;
    }
    else
    {
        _152 = _134;
    }
    float3 _167 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _168 = _167.xy;
    float2 _176 = ((float3(_124.x, 0.0, _124.y - 0.300000011920928955078125) * ((-100.0) / precise::min(CBWater.cbWater.OceanParams0.w, 2.0))) * transpose(_152)).xy;
    float _177 = length(_176);
    float2 _182 = fast::normalize(_176);
    float _183 = dot(fast::normalize(CBPerViewGlobal.CV_CameraFrontVector.xy), _182);
    float _184 = _183 + 1.0;
    float2 _208 = (_168 - select(float2(0.0), fract(_168 * float2(0.100000001490116119384765625)) * 10.0, bool2(in.in_var_POSITION.z < 0.980000019073486328125))) + (_182 * precise::min(16384.0, ((float(int(sign(-_183))) * in.in_var_POSITION.z) > 0.980000019073486328125) ? (CBPerViewGlobal.CV_NearFarClipDist.y * 2.0) : ((_177 * (_177 * 0.085000000894069671630859375)) * (1.0 + (((_184 * _184) * abs(CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w - CBWater.cbWater.OceanParams1.w)) * 0.0625)))));
    float4 _212 = float4(_208, CBWater.cbWater.OceanParams1.w + (4.5 * float(in.in_var_POSITION.z > 0.980000019073486328125)), 1.0);
    float2 _216 = ((_212.xy * 0.012500000186264514923095703125) * CBWater.cbWater.OceanParams0.w) * 1.25;
    float4 _220 = WaterDisplMapSampler.sample(ssMaterialTrilinear, _216, level(0.0));
    float3 _221 = _212.xyz;
    float _225 = fast::clamp(length(_221 - _167) * 0.5, 0.0, 1.0);
    float3 _233 = _221 + ((((_220.xyz * (_225 * _225)) * 0.0599999986588954925537109375) * CBWater.cbWater.OceanParams1.x) * float3(1.5, 1.5, 1.0));
    float4 _234 = float4(_233.x, _233.y, _233.z, _212.w);
    float _245 = _220.z;
    float4 _258 = float4(_233, 1.0);
    float4 _259 = _258 * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _261 = _167 - _233.xyz;
    float4 _262 = float4(_261.x, _261.y, _261.z, float4(1.0).w);
    float _263 = _261.z;
    _262.w = float(int(sign(_263)));
    float4 _280;
    if (dot(_262.xyz, _262.xyz) < 4.0)
    {
        float4 _279 = _259;
        _279.z = _259.z * fast::clamp(float(abs(_263) > 0.20000000298023223876953125), 0.0, 1.0);
        _280 = _279;
    }
    else
    {
        _280 = _259;
    }
    float2 _292 = (((_280.xy * float2(1.0, -1.0)) + _280.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float4 _293 = float4(_292.x, _292.y, _280.z, _280.w);
    float4 _294 = float4(_293.x, _293.y, float4(1.0).z, _293.w);
    _294.z = fast::clamp(1.0 - (0.1500000059604644775390625 * sqrt(fast::clamp(_280.w, 0.0, 1.0))), 0.0, 1.0);
    float3 _307 = mix(float3(0.0, 0.0, 1.0), fast::normalize(float3(_245 - WaterDisplMapSampler.sample(ssMaterialTrilinear, (_216 + float2(0.015625, 0.0)), level(0.0)).z, _245 - WaterDisplMapSampler.sample(ssMaterialTrilinear, (_216 + float2(0.0, 0.015625)), level(0.0)).z, 8.0)).xyz, float3(fast::clamp(1.0 - (0.00999999977648258209228515625 * _280.w), 0.0, 1.0)));
    float3 _330 = (float3(PER_MATERIAL.MatSpecColor.xyz) * CBPerViewGlobal.CV_SunColor.xyz) * CBPerViewGlobal.CV_SunColor.w;
    float4 _348 = (((_233.xy * 0.004999999888241291046142578125).xyxy * float4(1.0, 1.0, 2.0, 2.0)) * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.z) + ((CBWater.cbWater.OceanParams1.yz * ((CBPerViewGlobal.CV_AnimGenParams.z * CBWater.cbWater.OceanParams0.y) * 0.0024999999441206455230712890625)).xyxy * float4(1.0, 1.0, 2.0, 2.0));
    float2 _352 = _348.zw * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.w;
    _234.w = in.in_var_POSITION.z;
    out.gl_Position = _280;
    out.out_var_TEXCOORD0 = _262;
    out.out_var_TEXCOORD1 = _234;
    out.out_var_TEXCOORD2 = float4(_348.x, _348.y, _352.y, _352.x);
    out.out_var_TEXCOORD3 = _294;
    out.out_var_TEXCOORD4 = _258 * CBWater.cbWater.mReflProj;
    out.out_var_TEXCOORD5 = float4(PER_MATERIAL.MatSpecColor.w * 1020.0, PER_MATERIAL.MatSpecColor.w * 127.5, (PER_MATERIAL.MatSpecColor.w * 162.3380889892578125) + 0.3183099925518035888671875, (PER_MATERIAL.MatSpecColor.w * 20.2922611236572265625) + 0.3183099925518035888671875);
    out.out_var_TEXCOORD6 = float4(_330.x, _330.y, _330.z, float4(1.0).w);
    out.out_var_TEXCOORD7 = float4(_307.x, _307.y, _307.z, float4(1.0).w);
    return out;
}

