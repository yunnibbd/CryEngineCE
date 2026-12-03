#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_CBPerPassCustom
{
    float4 CP_Custom_ViewMode;
};

struct ParticlePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct ParticlePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment ParticlePS_out ParticlePS(ParticlePS_in in [[stage_in]], constant type_CBPerPassCustom& CBPerPassCustom [[buffer(0)]], texture2d<float> texelPerMeterTex [[texture(0)]], texture2d<float> diffuseTex [[texture(1)]], sampler ssMaterialBilinearClamp [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]])
{
    ParticlePS_out out = {};
    float4 _119;
    if (CBPerPassCustom.CP_Custom_ViewMode.x == 0.0)
    {
        _119 = in.in_var_TEXCOORD5;
    }
    else
    {
        float4 _118;
        if (CBPerPassCustom.CP_Custom_ViewMode.x == 1.0)
        {
            uint2 _57 = uint2(diffuseTex.get_width(), diffuseTex.get_height());
            float _59 = float(_57.x);
            float _61 = float(_57.y);
            float2 _86 = fract((in.in_var_TEXCOORD0.xy * float2(_59, _61)) * float2(0.0625));
            bool _90 = _86.y < 0.5;
            _118 = float4((float3((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy) * 9.9999997473787516355514526367188e-05).xyz) + float3(texelPerMeterTex.sample(ssMaterialBilinearClamp, float2(precise::max((((length(dfdx(in.in_var_TEXCOORD0.xy)) / length(dfdx(in.in_var_TEXCOORD2.xyz))) * _59) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y, (((length(dfdy(in.in_var_TEXCOORD0.xy)) / length(dfdy(in.in_var_TEXCOORD2.xyz))) * _61) * 0.5) / CBPerPassCustom.CP_Custom_ViewMode.y), 0.25)).xyz)) * ((_86.x < 0.5) ? (_90 ? 0.89999997615814208984375 : 1.0) : (_90 ? 1.0 : 0.89999997615814208984375)), 1.0);
        }
        else
        {
            _118 = float4(0.0);
        }
        _119 = _118;
    }
    out.out_var_SV_Target0 = _119;
    return out;
}

