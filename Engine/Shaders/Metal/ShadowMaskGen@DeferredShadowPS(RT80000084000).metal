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

constant float _76 = {};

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
    float2 _143 = float2(CBShadowMask.c_ShadowMaskConstants.fKernelRadius.xy);
    float2 _155 = noiseTex.sample(ssShadowPointWrap, ((_110 * CBShadowMask.c_ShadowMaskConstants.NoiseProjection).xy * (CBShadowMask.c_ShadowMaskConstants.fKernelRadius.y * 15.0)), level(0.0)).xy * (float2(_143.x, _143.y) * CBShadowMask.c_ShadowMaskConstants.vInvShadowMapSize.xx);
    float _157 = _155.y;
    float4 _159 = float4(_155.x, -_157, _157, _155.x);
    float _161;
    _161 = 0.0;
    for (int _164 = 0; float(_164) < 8.0; )
    {
        float4 _173 = _159.zwxy;
        float4 _177 = _118.xyxy;
        float4 _178 = _177 + ((_159 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_164].xxww) + (_173 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_164].yyzz));
        float2 _191 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_178.xy, _135).xy, _135, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_178.zw, _135).xy, _135, level(0.0)));
        int _192 = _164 + 1;
        float4 _200 = _177 + ((_159 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_192].xxww) + (_173 * CBShadowMask.c_ShadowMaskConstants.irreg_kernel_2d[_192].yyzz));
        float2 _213 = float2(shadowDepthTex.sample_compare(ssShadowComparison, float3(_200.xy, _135).xy, _135, level(0.0)), shadowDepthTex.sample_compare(ssShadowComparison, float3(_200.zw, _135).xy, _135, level(0.0)));
        _161 += dot(float4(_191.x, _191.y, _213.x, _213.y), float4(0.0625));
        _164 += 2;
        continue;
    }
    float2 _220 = abs(_118.xy - float2(0.5)) * 2.0;
    uint2 _230 = uint2(int2(gl_FragCoord.xy));
    float4 _249 = float4(1.0 - (powr(_161, 2.0) * (1.0 - ((floor(sceneGBufferA.read(uint2(_230), 0u).w * 3.99609375) == 2.0) ? fast::clamp((sceneGBufferC.read(uint2(_230), 0u).z * 2.007874011993408203125) - 1.0, 0.0, 1.0) : 0.0)))) * fast::clamp(1.0 - (CBShadowMask.c_ShadowMaskConstants.fShadowFadingDist.x * powr(precise::max(_220.x, _220.y), 8.0)), 0.0, 1.0);
    float4 _294;
    if (CBShadowMask.c_ShadowMaskConstants.BlendTexGen[3u].w != 0.0)
    {
        float4 _263 = CBShadowMask.c_ShadowMaskConstants.BlendTexGen * float4(float3(gl_FragCoord.xy, 1.0) * _88, 1.0);
        float2 _281 = (fast::clamp(abs(((_263.xy / float2(_263.w)).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.z)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.w;
        _294 = _249 * fast::clamp(precise::max(precise::max(_281.x, _281.y), ((_263.z * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0);
    }
    else
    {
        _294 = _249;
    }
    float2 _308 = (fast::clamp(abs((((float4(_118, _121, _76).xy * CBShadowMask.c_ShadowMaskConstants.BlendTcNormalize.xy) + CBShadowMask.c_ShadowMaskConstants.BlendTcNormalize.zw).xy * 2.0) - float2(1.0)), float2(0.0), float2(1.0)).xy - float2(CBShadowMask.c_ShadowMaskConstants.BlendInfo.x)).xy * CBShadowMask.c_ShadowMaskConstants.BlendInfo.y;
    out.out_var_SV_Target0 = _294 * (1.00196075439453125 - fast::clamp(precise::max(precise::max(_308.x, _308.y), ((_121 * CBShadowMask.c_ShadowMaskConstants.fOneDivFarDist.y) - 0.97500002384185791015625) * 40.00003814697265625), 0.0, 1.0));
    return out;
}

