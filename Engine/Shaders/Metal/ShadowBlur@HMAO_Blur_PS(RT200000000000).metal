#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HMAO_ClipVolumeData[63];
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

fragment HMAO_Blur_PS_out HMAO_Blur_PS(HMAO_Blur_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> BlurSrcTex [[texture(0)]], texture2d<float> ClipVolumeIdTex [[texture(1)]], texture2d<float> DepthTex [[texture(2)]], sampler ClipVolumeIdSS [[sampler(0)]])
{
    HMAO_Blur_PS_out out = {};
    float2 out_var_SV_Target = {};
    float2 _65 = DepthTex.read(uint2(int3(int(in.in_var_TEXCOORD0.z), int(in.in_var_TEXCOORD0.w), 0).xy), 0).xy;
    float2 _69;
    float2 _72;
    int _74;
    _69 = float2(0.0);
    _72 = float2(0.0);
    _74 = -2;
    float2 _70;
    float2 _73;
    for (; _74 <= 2; _69 = _70, _72 = _73, _74++)
    {
        _73 = _72;
        _70 = _69;
        for (int _83 = -2; _83 <= 2; )
        {
            int2 _94 = int3(int2(in.in_var_TEXCOORD0.zw + float2(int2(_83, _74))), 0).xy;
            float2 _105 = exp2(abs(DepthTex.read(uint2(_94), 0).xy - _65) * (PER_BATCH.PS_NearFarClipDist.y * (-0.5)));
            _73 += _105;
            _70 += (BlurSrcTex.read(uint2(_94), 0).xy * _105);
            _83++;
            continue;
        }
    }
    uint4 _115 = uint4(ClipVolumeIdTex.gather(ClipVolumeIdSS, in.in_var_TEXCOORD0.xy, int2(0), component::x) * 255.0) & uint4(63u);
    out_var_SV_Target = float2(1.0) - ((float2(1.0) - (_69 / _72)) * (1.0 - dot(float4((uint4(as_type<uint>(PER_BATCH.HMAO_ClipVolumeData[_115.x].w), as_type<uint>(PER_BATCH.HMAO_ClipVolumeData[_115.y].w), as_type<uint>(PER_BATCH.HMAO_ClipVolumeData[_115.z].w), as_type<uint>(PER_BATCH.HMAO_ClipVolumeData[_115.w].w)) & uint4(32u)) != uint4(0u)), float4(0.25))));
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

