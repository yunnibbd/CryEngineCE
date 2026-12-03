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

struct anon_cbWaterVolume
{
    float4x4 WorldMatrix;
    float4 OceanParams0;
    float4 OceanParams1;
    float4 vBBoxMin;
    float4 vBBoxMax;
    float4 cFogColorDensity;
    float4 cViewerColorToWaterPlane;
    float4 cFogPlane;
    float4 cPerpDist;
    float4 cFogColorShallowWaterLevel;
    float4 cUnderWaterInScatterConst;
    float4 volFogShadowRange;
    float4 vCausticParams;
};

struct type_CBWaterVolume
{
    anon_cbWaterVolume cbWaterVolume;
};

constant float _50 = {};

struct OceanOutofPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct OceanOutofPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment OceanOutofPS_out OceanOutofPS(OceanOutofPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]], float4 gl_FragCoord [[position]])
{
    OceanOutofPS_out out = {};
    float3 _73 = float4(float2(int2(gl_FragCoord.xy)) * 1.0, 1.0, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float3 _74 = fast::normalize(_73);
    float3 _78 = -CBPerViewGlobal.CV_CameraFrontVector.xyz;
    float _80 = 1.0 / dot(_74, _78);
    float _83 = dot(_73, CBWaterVolume.cbWaterVolume.cFogPlane.xyz);
    float3 _91;
    if ((CBWaterVolume.cbWaterVolume.cPerpDist.x + _83) > 0.0)
    {
        _91 = _73 * ((-CBWaterVolume.cbWaterVolume.cPerpDist.x) / _83);
    }
    else
    {
        _91 = _73;
    }
    float2 _95 = in.in_var_TEXCOORD0 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _107 = linearDepthTex.read(uint2(int3(int(_95.x), int(_95.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _111 = precise::max(precise::min(dot(_91, _78), _107) * _80, 0.0);
    float _125 = CBWaterVolume.cbWaterVolume.cFogColorDensity.w * (_74.z - 1.0);
    float _138 = exp2((-CBWaterVolume.cbWaterVolume.cFogColorDensity.w) * (_111 + precise::max(CBWaterVolume.cbWaterVolume.cFogColorShallowWaterLevel.w - (float3(_50, _50, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w) + ((_74 * _107) * _80)).z, 0.0)));
    out.out_var_SV_Target0 = float4(((CBWaterVolume.cbWaterVolume.cFogColorDensity.xyz * (CBWaterVolume.cbWaterVolume.cUnderWaterInScatterConst.x * ((exp2(_125 * _111) - 1.0) / _125))) + ((CBWaterVolume.cbWaterVolume.cFogColorShallowWaterLevel.xyz * _138) * fast::clamp(0.100000001490116119384765625 * _111, 0.0, 1.0))) * 1.0, _138);
    return out;
}

