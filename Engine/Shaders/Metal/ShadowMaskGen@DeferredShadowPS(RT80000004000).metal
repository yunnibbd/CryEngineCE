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

constant float _74 = {};
constant float2 _75 = {};

struct DeferredShadowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DeferredShadowPS_out DeferredShadowPS(constant type_CBShadowMask& CBShadowMask [[buffer(0)]], texture2d<float> sceneDepthTexture [[texture(0)]], depth2d<float> shadowDepthTex [[texture(1)]], texture2d<float> sceneGBufferA [[texture(2)]], texture2d<float> noiseTex [[texture(3)]], texture2d<float> sceneGBufferC [[texture(4)]], sampler ssShadowComparison [[sampler(0)]], sampler ssShadowPointWrap [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    DeferredShadowPS_out out = {};
    float4 _87 = sceneDepthTexture.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _88 = _87.x;
    float3 _98 = float3(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].x, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].y, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].z) * _88;
    float2 _100 = _98.xy * gl_FragCoord.xy;
    float4 _110 = CBShadowMask.c_ShadowMaskConstants.vCamPos + (float3x4(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[0], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[1], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[2]) * float3(_100.x, _100.y, _98.z));
    float2 _118 = _110.xy / float2(_110.w);
    float _121 = _110.z;
    float _135 = (_121 * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.x) - CBShadowMask.c_ShadowMaskConstants.fDepthTestBias.x;
    float2 _149 = noiseTex.sample(ssShadowPointWrap, ((_110 * CBShadowMask.c_ShadowMaskConstants.NoiseProjection).xy * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625).xy * CBShadowMask.c_ShadowMaskConstants.vInvShadowMapSize.xx);
    float _151 = _149.y;
    float4 _153 = float4(_149.x, -_151, _151, _149.x);
    float _155;
    _155 = 0.0;
    for (int _158 = 0; float(_158) < 2.0; )
    {
        float4 _167 = _153.zwxy;
        float4 _171 = _118.xyxy;
        float4 _172 = _171 + ((_153 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_158].xxww) + (_167 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_158].yyzz));
        float2 _185 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_172.xy, _135).xy, _135, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_172.zw, _135).xy, _135, level(0.0)));
        int _186 = _158 + 1;
        float4 _194 = _171 + ((_153 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_186].xxww) + (_167 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_186].yyzz));
        float2 _207 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_194.xy, _135).xy, _135, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_194.zw, _135).xy, _135, level(0.0)));
        _155 += dot(float4(_185.x, _185.y, _207.x, _207.y), float4(0.25));
        _158 += 2;
        continue;
    }
    float2 _214 = abs(_118.xy - float2(0.5)) * 2.0;
    uint2 _224 = uint2(int2(gl_FragCoord.xy));
    float4 _243 = float4(1.0 - (powr(_155, 2.0) * (1.0 - ((floor(sceneGBufferA.read(uint2(_224), 0u).w * 3.99609375) == 2.0) ? fast::clamp((sceneGBufferC.read(uint2(_224), 0u).z * 2.007874011993408203125) - 1.0, 0.0, 1.0) : 0.0)))) * fast::clamp(1.0 - (CBShadowMask.c_ShadowMaskConstants.fShadowFadingDist.x * powr(precise::max(_214.x, _214.y), 8.0)), 0.0, 1.0);
    float4 _288;
    if (CBShadowMask.c_ShadowMaskConstants.BlendTexGen[3u].w != 0.0)
    {
        float4 _257 = CBShadowMask.c_ShadowMaskConstants.BlendTexGen * float4(float3(gl_FragCoord.xy, 1.0) * _88, 1.0);
        float2 _275 = (fast::clamp(abs(((_257.xy / float2(_257.w)).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.z)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.w;
        _288 = _243 * fast::clamp(precise::max(precise::max(_275.x, _275.y), ((_257.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0);
    }
    else
    {
        _288 = _243;
    }
    float2 _302 = (fast::clamp(abs((((float4(_118, _121, _74).xy * CBShadowMask.c_ShadowMaskConstants.BlendTcNormalize.xy) + CBShadowMask.c_ShadowMaskConstants.BlendTcNormalize.zw).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.x)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.y;
    out.out_var_SV_Target0 = _288 * (1.00196075439453125 - fast::clamp(precise::max(precise::max(_302.x, _302.y), ((_121 * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0));
    return out;
}

