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

struct ShadowMaskConstants
{
    float4x4 unitMeshTransform;
    float4 lightVolumeSphereAdjust;
    float4x4 lightShadowProj;
    float4 params;
    float4 irreg_kernel_2d[8];
    float4 vLightPos;
};

struct type_CBShadowMask
{
    ShadowMaskConstants cbShadowMaskConstants;
};

struct ShadowMaskGenPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment ShadowMaskGenPS_out ShadowMaskGenPS(constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBShadowMask& CBShadowMask [[buffer(1)]], texture2d<float> shadowNoiseTex [[texture(0)]], texture2d<float> sceneDepthTex [[texture(1)]], depth2d<float> ShadowMap [[texture(2)]], sampler ssShadowComparison [[sampler(0)]], sampler ssShadowPointWrap [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    ShadowMaskGenPS_out out = {};
    float4 _68 = sceneDepthTex.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _69 = _68.x;
    float4 _86 = float4(float4(float2(int2(gl_FragCoord.xy)) * _69, _69, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis, 1.0) * CBShadowMask.cbShadowMaskConstants.lightShadowProj;
    float3 _90 = _86.xyz / float3(_86.w);
    float _94 = _90.z - CBShadowMask.cbShadowMaskConstants.params.w;
    float2 _100 = float2(CBShadowMask.cbShadowMaskConstants.params.x);
    float2 _109 = shadowNoiseTex.sample(ssShadowPointWrap, ((_90.xy * _100) * 1000.0), level(0.0)).xy * (_100 * float2(0.001953125));
    float _111 = _109.y;
    float4 _113 = float4(_109.x, -_111, _111, _109.x);
    float _115;
    _115 = 0.0;
    for (int _118 = 0; float(_118) < 8.0; )
    {
        float4 _127 = _113.zwxy;
        float4 _131 = _90.xyxy;
        float4 _132 = _131 + ((_113 * CBShadowMask.cbShadowMaskConstants.irreg_kernel_2d[_118].xxww) + (_127 * CBShadowMask.cbShadowMaskConstants.irreg_kernel_2d[_118].yyzz));
        float2 _145 = float2(ShadowMap.sample_compare(ssShadowComparison, float3(_132.xy, _94).xy, _94, level(0.0)), ShadowMap.sample_compare(ssShadowComparison, float3(_132.zw, _94).xy, _94, level(0.0)));
        int _146 = _118 + 1;
        float4 _154 = _131 + ((_113 * CBShadowMask.cbShadowMaskConstants.irreg_kernel_2d[_146].xxww) + (_127 * CBShadowMask.cbShadowMaskConstants.irreg_kernel_2d[_146].yyzz));
        float2 _167 = float2(ShadowMap.sample_compare(ssShadowComparison, float3(_154.xy, _94).xy, _94, level(0.0)), ShadowMap.sample_compare(ssShadowComparison, float3(_154.zw, _94).xy, _94, level(0.0)));
        _115 += dot(float4(_145.x, _145.y, _167.x, _167.y), float4(0.0625));
        _118 += 2;
        continue;
    }
    out.out_var_SV_Target0 = float4(1.0 - _115);
    return out;
}

