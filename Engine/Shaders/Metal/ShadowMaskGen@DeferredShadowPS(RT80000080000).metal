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
    float4 _84 = sceneDepthTexture.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _85 = _84.x;
    float3 _95 = float3(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].x, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].y, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].z) * _85;
    float2 _97 = _95.xy * gl_FragCoord.xy;
    float4 _107 = CBShadowMask.c_ShadowMaskConstants.vCamPos + (float3x4(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[0], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[1], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[2]) * float3(_97.x, _97.y, _95.z));
    float2 _115 = _107.xy / float2(_107.w);
    float _122 = (_107.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.x) - CBShadowMask.c_ShadowMaskConstants.fDepthTestBias.x;
    float2 _130 = float2(CBShadowMask.c_ShadowMaskConstants.fKernelRadius.xy);
    float2 _142 = noiseTex.sample(ssShadowPointWrap, ((_107 * CBShadowMask.c_ShadowMaskConstants.NoiseProjection).xy * (CBShadowMask.c_ShadowMaskConstants.fKernelRadius.y * 15.0)), level(0.0)).xy * (float2(_130.x, _130.y) * CBShadowMask.c_ShadowMaskConstants.vInvShadowMapSize.xx);
    float _144 = _142.y;
    float4 _146 = float4(_142.x, -_144, _144, _142.x);
    float _148;
    _148 = 0.0;
    for (int _151 = 0; float(_151) < 8.0; )
    {
        float4 _160 = _146.zwxy;
        float4 _164 = _115.xyxy;
        float4 _165 = _164 + ((_146 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_151].xxww) + (_160 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_151].yyzz));
        float2 _178 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_165.xy, _122).xy, _122, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_165.zw, _122).xy, _122, level(0.0)));
        int _179 = _151 + 1;
        float4 _187 = _164 + ((_146 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_179].xxww) + (_160 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_179].yyzz));
        float2 _200 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_187.xy, _122).xy, _122, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_187.zw, _122).xy, _122, level(0.0)));
        _148 += dot(float4(_178.x, _178.y, _200.x, _200.y), float4(0.0625));
        _151 += 2;
        continue;
    }
    float2 _207 = abs(_115.xy - float2(0.5)) * 2.0;
    uint2 _217 = uint2(int2(gl_FragCoord.xy));
    float4 _236 = float4(1.0 - (powr(_148, 2.0) * (1.0 - ((floor(sceneGBufferA.read(uint2(_217), 0u).w * 3.99609375) == 2.0) ? fast::clamp((sceneGBufferC.read(uint2(_217), 0u).z * 2.007874011993408203125) - 1.0, 0.0, 1.0) : 0.0)))) * fast::clamp(1.0 - (CBShadowMask.c_ShadowMaskConstants.fShadowFadingDist.x * powr(precise::max(_207.x, _207.y), 8.0)), 0.0, 1.0);
    float4 _281;
    if (CBShadowMask.c_ShadowMaskConstants.BlendTexGen[3u].w != 0.0)
    {
        float4 _250 = CBShadowMask.c_ShadowMaskConstants.BlendTexGen * float4(float3(gl_FragCoord.xy, 1.0) * _85, 1.0);
        float2 _268 = (fast::clamp(abs(((_250.xy / float2(_250.w)).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.z)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.w;
        _281 = _236 * fast::clamp(precise::max(precise::max(_268.x, _268.y), ((_250.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0);
    }
    else
    {
        _281 = _236;
    }
    out.out_var_SV_Target0 = _281;
    return out;
}

