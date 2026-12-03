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

struct SceneRainOccAccumulatePS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct SceneRainOccAccumulatePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float3 in_var_TEXCOORD1 [[user(locn1)]];
    float3 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment SceneRainOccAccumulatePS_out SceneRainOccAccumulatePS(SceneRainOccAccumulatePS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], texture2d<float> roDepthTex [[texture(0)]], texture2d<float> roNoiseTex [[texture(1)]], texture2d<float> roRainOcclusionTex [[texture(2)]], sampler roTrilinearWrapSampler [[sampler(0)]], sampler roPointClampSampler [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    SceneRainOccAccumulatePS_out out = {};
    float out_var_SV_Target = {};
    float _65 = CBPerViewGlobal.CV_NearFarClipDist.y * roDepthTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0).y;
    float _72 = roNoiseTex.sample(roTrilinearWrapSampler, in.in_var_TEXCOORD0.zw, level(0.0)).x * 0.0599999986588954925537109375;
    float _79;
    _79 = 0.0;
    float _74 = 1.0;
    float _77 = _72;
    int _81 = 0;
    for (; _81 < 40; )
    {
        float3 _85 = float3(_77);
        float3 _86 = mix(in.in_var_TEXCOORD1, in.in_var_TEXCOORD2, _85);
        float4 _91 = roRainOcclusionTex.sample(roPointClampSampler, _86.xy, level(0.0));
        float _92 = _91.x;
        float _95 = _86.z;
        float _100 = _65 - _74;
        _74 += 1.5750000476837158203125;
        _77 += 0.02500000037252902984619140625;
        _79 += (precise::max((_92 == 1.0) ? 12.0 : fast::clamp(((_92 + 0.00390625) - _95) * 12.0, 0.0, 1.0), step(1.0, _95)) * fast::clamp(_100, 0.0, 1.0));
        _81++;
        continue;
    }
    out_var_SV_Target = _79 * 0.89999997615814208984375;
    out.out_var_SV_Target.x = out_var_SV_Target;
    return out;
}

