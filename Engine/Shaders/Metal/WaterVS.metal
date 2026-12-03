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

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBWater& CBWater [[buffer(2)]])
{
    WaterVS_out out = {};
    float2 _87 = ((in.in_var_POSITION.xy * 2.0) - float2(1.0)).xy * 1.0499999523162841796875;
    float4 _91 = float4(_87.x, _87.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y) * CBPerViewGlobal.CV_InvViewProj;
    float4 _94 = _91 / float4(_91.w);
    float3 _101 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _111 = (_101.zz - float2(_94.z, CBWater.cbWater.OceanParams1.w)) * float(int(sign(CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w - CBWater.cbWater.OceanParams1.w)));
    float _118 = _111.y / precise::max(_111, float2(CBPerViewGlobal.CV_NearFarClipDist.w)).x;
    float2 _120 = _101.xy;
    float2 _123 = _120 + ((_94.xy - _120) * _118);
    float4 _124 = float4(_123.x, _123.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    float _128 = CBWater.cbWater.OceanParams1.w + (_118 / CBPerViewGlobal.CV_NearFarClipDist.y);
    _124.z = _128;
    float4 _135 = float4(_123, _128, 1.0);
    float4 _136 = _135 * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _138 = _101 - _124.xyz;
    float4 _139 = float4(_138.x, _138.y, _138.z, float4(1.0).w);
    float _140 = _138.z;
    _139.w = float(int(sign(_140)));
    float4 _157;
    if (dot(_139.xyz, _139.xyz) < 4.0)
    {
        float4 _156 = _136;
        _156.z = _136.z * fast::clamp(float(abs(_140) > 0.20000000298023223876953125), 0.0, 1.0);
        _157 = _156;
    }
    else
    {
        _157 = _136;
    }
    float2 _169 = (((_157.xy * float2(1.0, -1.0)) + _157.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float4 _170 = float4(_169.x, _169.y, _157.z, _157.w);
    float4 _171 = float4(_170.x, _170.y, float4(1.0).z, _170.w);
    _171.z = fast::clamp(1.0 - (0.1500000059604644775390625 * sqrt(fast::clamp(_157.w, 0.0, 1.0))), 0.0, 1.0);
    float3 _200 = (float3(PER_MATERIAL.MatSpecColor.xyz) * CBPerViewGlobal.CV_SunColor.xyz) * CBPerViewGlobal.CV_SunColor.w;
    float4 _218 = (((_124.xy * 0.004999999888241291046142578125).xyxy * float4(1.0, 1.0, 2.0, 2.0)) * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.z) + ((CBWater.cbWater.OceanParams1.yz * ((CBPerViewGlobal.CV_AnimGenParams.z * CBWater.cbWater.OceanParams0.y) * 0.0024999999441206455230712890625)).xyxy * float4(1.0, 1.0, 2.0, 2.0));
    float2 _222 = _218.zw * PER_MATERIAL._0SoftIntersectionFactor_1_2Tilling_3DetailTilling.w;
    float4 _224 = _124;
    _224.w = in.in_var_POSITION.z;
    out.gl_Position = _157;
    out.out_var_TEXCOORD0 = _139;
    out.out_var_TEXCOORD1 = _224;
    out.out_var_TEXCOORD2 = float4(_218.x, _218.y, _222.y, _222.x);
    out.out_var_TEXCOORD3 = _171;
    out.out_var_TEXCOORD4 = _135 * CBWater.cbWater.mReflProj;
    out.out_var_TEXCOORD5 = float4(PER_MATERIAL.MatSpecColor.w * 1020.0, PER_MATERIAL.MatSpecColor.w * 127.5, (PER_MATERIAL.MatSpecColor.w * 162.3380889892578125) + 0.3183099925518035888671875, (PER_MATERIAL.MatSpecColor.w * 20.2922611236572265625) + 0.3183099925518035888671875);
    out.out_var_TEXCOORD6 = float4(_200.x, _200.y, _200.z, float4(1.0).w);
    out.out_var_TEXCOORD7 = float4(1.0);
    return out;
}

