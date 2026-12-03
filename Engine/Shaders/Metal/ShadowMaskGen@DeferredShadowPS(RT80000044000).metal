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

constant float _77 = {};

struct DeferredShadowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DeferredShadowPS_out DeferredShadowPS(constant type_CBShadowMask& CBShadowMask [[buffer(0)]], texture2d<float> sceneDepthTexture [[texture(0)]], depth2d<float> shadowDepthTex [[texture(1)]], texture2d<float> sceneGBufferA [[texture(2)]], texture2d<float> noiseTex [[texture(3)]], texture2d<float> sceneGBufferC [[texture(4)]], sampler ssShadowComparison [[sampler(0)]], sampler ssShadowPointWrap [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    DeferredShadowPS_out out = {};
    float4 _88 = sceneDepthTexture.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _89 = _88.x;
    float3 _99 = float3(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].x, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].y, CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[3].z) * _89;
    float2 _101 = _99.xy * gl_FragCoord.xy;
    float4 _111 = CBShadowMask.c_ShadowMaskConstants.vCamPos + (float3x4(CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[0], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[1], CBShadowMask.c_ShadowMaskConstants.ScreenToShadowBasis[2]) * float3(_101.x, _101.y, _99.z));
    float2 _119 = _111.xy / float2(_111.w);
    float _122 = _111.z;
    float _136 = (_122 * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.x) - CBShadowMask.c_ShadowMaskConstants.fDepthTestBias.x;
    float2 _144 = float2(CBShadowMask.c_ShadowMaskConstants.fKernelRadius.xy);
    float2 _156 = noiseTex.sample(ssShadowPointWrap, ((_111 * CBShadowMask.c_ShadowMaskConstants.NoiseProjection).xy * (CBShadowMask.c_ShadowMaskConstants.fKernelRadius.y * 15.0)), level(0.0)).xy * (float2(_144.x, _144.y) * CBShadowMask.c_ShadowMaskConstants.vInvShadowMapSize.xx);
    float _158 = _156.y;
    float4 _160 = float4(_156.x, -_158, _158, _156.x);
    float _162;
    _162 = 0.0;
    for (int _165 = 0; float(_165) < 4.0; )
    {
        float4 _174 = _160.zwxy;
        float4 _178 = _119.xyxy;
        float4 _179 = _178 + ((_160 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_165].xxww) + (_174 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_165].yyzz));
        float2 _192 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_179.xy, _136).xy, _136, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_179.zw, _136).xy, _136, level(0.0)));
        int _193 = _165 + 1;
        float4 _201 = _178 + ((_160 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_193].xxww) + (_174 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_193].yyzz));
        float2 _214 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_201.xy, _136).xy, _136, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_201.zw, _136).xy, _136, level(0.0)));
        _162 += dot(float4(_192.x, _192.y, _214.x, _214.y), float4(0.125));
        _165 += 2;
        continue;
    }
    float2 _221 = abs(_119.xy - float2(0.5)) * 2.0;
    uint2 _231 = uint2(int2(gl_FragCoord.xy));
    float4 _250 = float4(1.0 - (powr(_162, 2.0) * (1.0 - ((floor(sceneGBufferA.read(uint2(_231), 0u).w * 3.99609375) == 2.0) ? fast::clamp((sceneGBufferC.read(uint2(_231), 0u).z * 2.007874011993408203125) - 1.0, 0.0, 1.0) : 0.0)))) * fast::clamp(1.0 - (CBShadowMask.c_ShadowMaskConstants.fShadowFadingDist.x * powr(precise::max(_221.x, _221.y), 8.0)), 0.0, 1.0);
    float4 _295;
    if (CBShadowMask.c_ShadowMaskConstants.BlendTexGen[3u].w != 0.0)
    {
        float4 _264 = CBShadowMask.c_ShadowMaskConstants.BlendTexGen * float4(float3(gl_FragCoord.xy, 1.0) * _89, 1.0);
        float2 _282 = (fast::clamp(abs(((_264.xy / float2(_264.w)).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.z)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.w;
        _295 = _250 * fast::clamp(precise::max(precise::max(_282.x, _282.y), ((_264.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0);
    }
    else
    {
        _295 = _250;
    }
    float2 _309 = (fast::clamp(abs((((float4(_119, _122, _77).xy * CBShadowMask.c_ShadowMaskConstants.BlendTcNormalize.xy) + CBShadowMask.c_ShadowMaskConstants.BlendTcNormalize.zw).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.x)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.y;
    out.out_var_SV_Target0 = _295 * (1.00196075439453125 - fast::clamp(precise::max(precise::max(_309.x, _309.y), ((_122 * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0));
    return out;
}

