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

constant float2 _72 = {};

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
    float2 _136 = noiseTex.sample(ssShadowPointWrap, ((_107 * CBShadowMask.c_ShadowMaskConstants.NoiseProjection).xy * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625).xy * CBShadowMask.c_ShadowMaskConstants.vInvShadowMapSize.xx);
    float _138 = _136.y;
    float4 _140 = float4(_136.x, -_138, _138, _136.x);
    float _142;
    _142 = 0.0;
    for (int _145 = 0; float(_145) < 2.0; )
    {
        float4 _154 = _140.zwxy;
        float4 _158 = _115.xyxy;
        float4 _159 = _158 + ((_140 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_145].xxww) + (_154 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_145].yyzz));
        float2 _172 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_159.xy, _122).xy, _122, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_159.zw, _122).xy, _122, level(0.0)));
        int _173 = _145 + 1;
        float4 _181 = _158 + ((_140 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_173].xxww) + (_154 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_173].yyzz));
        float2 _194 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_181.xy, _122).xy, _122, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_181.zw, _122).xy, _122, level(0.0)));
        _142 += dot(float4(_172.x, _172.y, _194.x, _194.y), float4(0.25));
        _145 += 2;
        continue;
    }
    float2 _201 = abs(_115.xy - float2(0.5)) * 2.0;
    uint2 _211 = uint2(int2(gl_FragCoord.xy));
    float4 _230 = float4(1.0 - (powr(_142, 2.0) * (1.0 - ((floor(sceneGBufferA.read(uint2(_211), 0u).w * 3.99609375) == 2.0) ? fast::clamp((sceneGBufferC.read(uint2(_211), 0u).z * 2.007874011993408203125) - 1.0, 0.0, 1.0) : 0.0)))) * fast::clamp(1.0 - (CBShadowMask.c_ShadowMaskConstants.fShadowFadingDist.x * powr(precise::max(_201.x, _201.y), 8.0)), 0.0, 1.0);
    float4 _275;
    if (CBShadowMask.c_ShadowMaskConstants.BlendTexGen[3u].w != 0.0)
    {
        float4 _244 = CBShadowMask.c_ShadowMaskConstants.BlendTexGen * float4(float3(gl_FragCoord.xy, 1.0) * _85, 1.0);
        float2 _262 = (fast::clamp(abs(((_244.xy / float2(_244.w)).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.z)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.w;
        _275 = _230 * fast::clamp(precise::max(precise::max(_262.x, _262.y), ((_244.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0);
    }
    else
    {
        _275 = _230;
    }
    out.out_var_SV_Target0 = _275;
    return out;
}

