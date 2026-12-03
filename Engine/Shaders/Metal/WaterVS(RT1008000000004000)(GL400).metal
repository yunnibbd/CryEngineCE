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

vertex WaterVS_out WaterVS(WaterVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBWater& CBWater [[buffer(1)]])
{
    WaterVS_out out = {};
    float2 _60 = ((in.in_var_POSITION.xy * 2.0) - float2(1.0)).xy * 1.0499999523162841796875;
    float4 _61 = float4(_60.x, _60.y, float2(0.0, 1.0).x, float2(0.0, 1.0).y);
    _61.z = 1.0;
    float4 _65 = _61 * CBPerViewGlobal.CV_InvViewProj;
    float4 _68 = _65 / float4(_65.w);
    float3 _75 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float2 _85 = (_75.zz - float2(_68.z, CBWater.cbWater.OceanParams1.w)) * float(int(sign(CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w - CBWater.cbWater.OceanParams1.w)));
    float _92 = _85.y / precise::max(_85, float2(CBPerViewGlobal.CV_NearFarClipDist.w)).x;
    float2 _94 = _75.xy;
    float2 _97 = _94 + ((_68.xy - _94) * _92);
    float4 _98 = float4(_97.x, _97.y, _61.z, _61.w);
    float _102 = CBWater.cbWater.OceanParams1.w + (_92 / CBPerViewGlobal.CV_NearFarClipDist.y);
    _98.z = _102;
    float4 _110 = float4(_97, _102, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
    float3 _111 = _75 - _98.xyz;
    float4 _112 = float4(_111.x, _111.y, _111.z, float4(1.0).w);
    float _113 = _111.z;
    _112.w = float(int(sign(_113)));
    float4 _129;
    if (dot(_112.xyz, _112.xyz) < 4.0)
    {
        float4 _128 = _110;
        _128.z = (abs(_113) > 0.20000000298023223876953125) ? _110.z : _110.w;
        _129 = _128;
    }
    else
    {
        _129 = _110;
    }
    _98.w = in.in_var_POSITION.z;
    out.gl_Position = _129;
    out.out_var_TEXCOORD0 = _112;
    out.out_var_TEXCOORD1 = _98;
    return out;
}

