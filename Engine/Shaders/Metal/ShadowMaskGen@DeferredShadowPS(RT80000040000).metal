#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_c_ShadowMaskConstants
{
    float4x4 unitMeshTransform;
    float4 vCamPos;
    float4x4 ScreenToShadowBasis;
    float4x4 NoiseProjection;
    float4 BlendTcNormalize;
    float4 fOneDivFarDist;
    float4 fDepthTestBias;
    float4 irreg_kernel_2d[8];
    float4 fKernelRadius;
    float4 vAdaption;
    float4 vInvShadowMapSize;
    float4 fShadowFadingDist;
    float4x4 BlendTexGen;
    float4 BlendInfo;
    float4 lightPos;
};

struct type_CBShadowMask
{
    anon_c_ShadowMaskConstants c_ShadowMaskConstants;
};

struct DeferredShadowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DeferredShadowPS_out DeferredShadowPS(constant type_CBShadowMask& CBShadowMask [[buffer(0)]], texture2d<float> sceneDepthTexture [[texture(0)]], depth2d<float> shadowDepthTex [[texture(1)]], texture2d<float> sceneGBufferA [[texture(2)]], texture2d<float> noiseTex [[texture(3)]], texture2d<float> sceneGBufferC [[texture(4)]], sampler ssShadowComparison [[sampler(0)]], sampler ssShadowPointWrap [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    DeferredShadowPS_out out = {};
    float4 _85 = sceneDepthTexture.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _86 = _85.x;
    float3 _96 = float3(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].x, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].y, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].z) * _86;
    float2 _98 = _96.xy * gl_FragCoord.xy;
    float4 _108 = CBShadowMask.c_ShadowMaskConstants.vCamPos + (float3x4(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[0], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[1], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[2]) * float3(_98.x, _98.y, _96.z));
    float2 _116 = _108.xy / float2(_108.w);
    float _123 = (_108.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.x) - CBShadowMask.c_ShadowMaskConstants.fDepthTestBias.x;
    float2 _131 = float2(CBShadowMask.c_ShadowMaskConstants.fKernelRadius.xy);
    float2 _143 = noiseTex.sample(ssShadowPointWrap, ((_108 * CBShadowMask.c_ShadowMaskConstants.NoiseProjection).xy * (CBShadowMask.c_ShadowMaskConstants.fKernelRadius.y * 15.0)), level(0.0)).xy * (float2(_131.x, _131.y) * CBShadowMask.c_ShadowMaskConstants.vInvShadowMapSize.xx);
    float _145 = _143.y;
    float4 _147 = float4(_143.x, -_145, _145, _143.x);
    float _149;
    _149 = 0.0;
    for (int _152 = 0; float(_152) < 4.0; )
    {
        float4 _161 = _147.zwxy;
        float4 _165 = _116.xyxy;
        float4 _166 = _165 + ((_147 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_152].xxww) + (_161 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_152].yyzz));
        float2 _179 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_166.xy, _123).xy, _123, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_166.zw, _123).xy, _123, level(0.0)));
        int _180 = _152 + 1;
        float4 _188 = _165 + ((_147 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_180].xxww) + (_161 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_180].yyzz));
        float2 _201 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_188.xy, _123).xy, _123, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_188.zw, _123).xy, _123, level(0.0)));
        _149 += dot(float4(_179.x, _179.y, _201.x, _201.y), float4(0.125));
        _152 += 2;
        continue;
    }
    float2 _208 = abs(_116.xy - float2(0.5)) * 2.0;
    uint2 _218 = uint2(int2(gl_FragCoord.xy));
    float4 _237 = float4(1.0 - (powr(_149, 2.0) * (1.0 - ((floor(sceneGBufferA.read(uint2(_218), 0u).w * 3.99609375) == 2.0) ? fast::clamp((sceneGBufferC.read(uint2(_218), 0u).z * 2.007874011993408203125) - 1.0, 0.0, 1.0) : 0.0)))) * fast::clamp(1.0 - (CBShadowMask.c_ShadowMaskConstants.fShadowFadingDist.x * powr(precise::max(_208.x, _208.y), 8.0)), 0.0, 1.0);
    float4 _282;
    if (CBShadowMask.c_ShadowMaskConstants.BlendTexGen[3u].w != 0.0)
    {
        float4 _251 = CBShadowMask.c_ShadowMaskConstants.BlendTexGen * float4(float3(gl_FragCoord.xy, 1.0) * _86, 1.0);
        float2 _269 = (fast::clamp(abs(((_251.xy / float2(_251.w)).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.z)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.w;
        _282 = _237 * fast::clamp(precise::max(precise::max(_269.x, _269.y), ((_251.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0);
    }
    else
    {
        _282 = _237;
    }
    out.out_var_SV_Target0 = _282;
    return out;
}

