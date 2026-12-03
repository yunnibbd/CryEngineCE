#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PS_NearFarClipDist;
};

struct HMAO_Blur_PS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct HMAO_Blur_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment HMAO_Blur_PS_out HMAO_Blur_PS(HMAO_Blur_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> BlurSrcTex [[texture(0)]], texture2d<float> DepthTex [[texture(1)]])
{
    HMAO_Blur_PS_out out = {};
    float2 out_var_SV_Target = {};
    float2 _42 = DepthTex.read(uint2(int3(int(in.in_var_TEXCOORD0.z), int(in.in_var_TEXCOORD0.w), 0).xy), 0).xy;
    float2 _46;
    float2 _49;
    int _51;
    _46 = float2(0.0);
    _49 = float2(0.0);
    _51 = -2;
    float2 _47;
    float2 _50;
    for (; _51 <= 2; _46 = _47, _49 = _50, _51++)
    {
        _50 = _49;
        _47 = _46;
        for (int _60 = -2; _60 <= 2; )
        {
            int2 _71 = int3(int2(in.in_var_TEXCOORD0.zw + float2(int2(_60, _51))), 0).xy;
            float2 _82 = exp2(abs(DepthTex.read(uint2(_71), 0).xy - _42) * (PER_BATCH.PS_NearFarClipDist.y * (-0.5)));
            _50 += _82;
            _47 += (BlurSrcTex.read(uint2(_71), 0).xy * _82);
            _60++;
            continue;
        }
    }
    out_var_SV_Target = _46 / _49;
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

