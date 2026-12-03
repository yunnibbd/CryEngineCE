#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbDebugRenderTarget
{
    float4 colorMultiplier;
    float4 showRTFlags;
    float4 transform;
};

struct type_CBDebugRenderTarget
{
    anon_cbDebugRenderTarget cbDebugRenderTarget;
};

struct Debug_RenderTargetPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Debug_RenderTargetPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment Debug_RenderTargetPS_out Debug_RenderTargetPS(Debug_RenderTargetPS_in in [[stage_in]], constant type_CBDebugRenderTarget& CBDebugRenderTarget [[buffer(0)]], texture2d<float> texBaseMap [[texture(0)]], sampler smpBaseMap [[sampler(0)]])
{
    Debug_RenderTargetPS_out out = {};
    float4 _52 = texBaseMap.sample(smpBaseMap, in.in_var_TEXCOORD0);
    float4 _78;
    if (CBDebugRenderTarget.cbDebugRenderTarget.showRTFlags.y > 0.5)
    {
        float3 _76 = _52.xyz * (_52.w * 32.0);
        _78 = float4(_76.x, _76.y, _76.z, _52.w);
    }
    else
    {
        float4 _72;
        if (CBDebugRenderTarget.cbDebugRenderTarget.showRTFlags.z > 0.5)
        {
            float3 _60 = _52.xyz;
            float3 _61 = floor(_60);
            float3 _62 = fract(_60);
            float3 _70 = select((float3(1.0) + _62) * exp2(_61), _62 * 2.0, _61 == float3(0.0)).xyz * 0.125;
            _72 = float4(_70.x, _70.y, _70.z, _52.w);
        }
        else
        {
            _72 = _52;
        }
        _78 = _72;
    }
    float4 _81 = _78 * CBDebugRenderTarget.cbDebugRenderTarget.colorMultiplier;
    out.out_var_SV_Target0 = mix(_81, _81.wwww, float4(CBDebugRenderTarget.cbDebugRenderTarget.showRTFlags.x));
    return out;
}

