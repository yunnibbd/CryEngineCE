#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4x4 ReprojectionMatrix;
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfDistributionParams;
    float4 vfSamplingParams;
    float3 vfColGradDelta;
    float4 vfRampParams;
    float4 ReprojectionParam;
    float4 vfColGradRadial;
    float4 vfGlobalEnvProbeParams1;
    float4 vfColGradParams;
    float4 vfHeightDensityParams;
    float4 volFogShadowDarkeningSunAmb;
    float4 PS_ScreenSize;
    float3 vfColGradBase;
    float4 vfDistanceParams;
    float4 vfParams;
    float4 vfTimeParams;
    float4 volFogShadowDarkening;
    float4 vfScatteringSecondaryColor;
    float4 vfSunDir;
};

struct ReprojectCloudsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ReprojectCloudsPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment ReprojectCloudsPS_out ReprojectCloudsPS(ReprojectCloudsPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> currDepthBuffer [[texture(0)]], texture2d<float> currCloudDepthBuffer [[texture(1)]], texture2d<float> currCloud [[texture(2)]], texture2d<float> prevDepthBuffer [[texture(3)]], texture2d<float> prevCloud [[texture(4)]], sampler vcTemporalReprojectionSState [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    ReprojectCloudsPS_out out = {};
    int2 _74 = int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy;
    float4 _79 = currCloud.read(uint2(_74), 0);
    float2 _83 = (PER_BATCH.PS_ScreenSize.zw * 2.0).xy;
    float2 _84 = gl_FragCoord.xy * _83;
    float4 _90 = currCloud.sample(vcTemporalReprojectionSState, (_84 + (_83 * float2(-1.5, -0.5))), level(0.0));
    float4 _96 = currCloud.sample(vcTemporalReprojectionSState, (_84 + (_83 * float2(0.5, -1.5))), level(0.0));
    float4 _102 = currCloud.sample(vcTemporalReprojectionSState, (_84 + (_83 * float2(-0.5, 1.5))), level(0.0));
    float4 _108 = currCloud.sample(vcTemporalReprojectionSState, (_84 + (_83 * float2(1.5, 0.5))), level(0.0));
    float4 _117 = PER_BATCH.ReprojectionMatrix * float4(in.in_var_TEXCOORD0.xy, (PER_BATCH.ReprojectionParam.y / precise::max(1.0, currCloudDepthBuffer.read(uint2(_74), 0).x)) + PER_BATCH.ReprojectionParam.x, 1.0);
    float2 _121 = _117.xy * (1.0 / _117.w);
    float4 _139 = fast::clamp(prevCloud.sample(vcTemporalReprojectionSState, _121, level(0.0)), precise::min(precise::min(precise::min(precise::min(_90, _96), _102), _108), _79), precise::max(precise::max(precise::max(precise::max(_90, _96), _102), _108), _79));
    out.out_var_SV_Target0 = mix(_79, select(_79, _139, bool4(all((as_type<uint4>(_139) & uint4(2139095040u)) != uint4(2139095040u)))), float4(0.949999988079071044921875 * exp2((-40.0) * abs(prevDepthBuffer.sample(vcTemporalReprojectionSState, _121, level(0.0)).y - currDepthBuffer.read(uint2(_74), 0).y))));
    return out;
}

