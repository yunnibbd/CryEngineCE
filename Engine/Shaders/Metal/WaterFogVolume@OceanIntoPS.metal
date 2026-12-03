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

constant float _53 = {};

struct OceanIntoPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct OceanIntoPS_in
{
    float3 in_var_TEXCOORD0_centroid [[user(locn0)]];
};

fragment OceanIntoPS_out OceanIntoPS(OceanIntoPS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBWaterVolume& CBWaterVolume [[buffer(1)]], texture2d<float> linearDepthTex [[texture(0)]], texture2d<float> oceanMaskTex [[texture(1)]], sampler ssPointClamp [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    OceanIntoPS_out out = {};
    float2 _62 = (gl_FragCoord.xy * CBPerViewGlobal.CV_ScreenSize.zw) * 2.0;
    if (oceanMaskTex.sample(ssPointClamp, _62, level(0.0)).x > 0.0)
    {
        discard_fragment();
    }
    float3 _75 = fast::normalize(in.in_var_TEXCOORD0_centroid);
    float3 _79 = -CBPerViewGlobal.CV_CameraFrontVector.xyz;
    float _81 = 1.0 / dot(_75, _79);
    float2 _83 = _62 * CBPerViewGlobal.CV_ScreenSize.xy;
    float _95 = linearDepthTex.read(uint2(int3(int(_83.x), int(_83.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y;
    float _99 = precise::max(_95 - dot(in.in_var_TEXCOORD0_centroid, _79), 0.0) * _81;
    float3 _106 = float3(_53, _53, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float _111 = -CBWaterVolume.cbWaterVolume.cFogColorDensity.w;
    float _118 = CBWaterVolume.cbWaterVolume.cFogColorDensity.w * (_75.z - 1.0);
    float _130 = exp2(_111 * (_99 + precise::max(0.0, CBWaterVolume.cbWaterVolume.cFogColorShallowWaterLevel.w - (_106 + ((_75 * _95) * _81)).z)));
    out.out_var_SV_Target0 = float4(((CBWaterVolume.cbWaterVolume.cFogColorDensity.xyz * (exp2(_111 * (CBWaterVolume.cbWaterVolume.cFogColorShallowWaterLevel.w - (_106 + in.in_var_TEXCOORD0_centroid).z)) * ((exp2(_118 * _99) - 1.0) / _118))) + ((CBWaterVolume.cbWaterVolume.cFogColorShallowWaterLevel.xyz * _130) * fast::clamp(0.100000001490116119384765625 * _99, 0.0, 1.0))) * 1.0, _130);
    return out;
}

