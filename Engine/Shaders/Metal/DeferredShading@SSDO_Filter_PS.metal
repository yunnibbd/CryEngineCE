#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 SSDO_SourceTexSize;
    float4 SSDO_BlurKernel;
    float4 SSDO_BlurOffset;
};

struct SSDO_Filter_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SSDO_Filter_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SSDO_Filter_PS_out SSDO_Filter_PS(SSDO_Filter_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> SSDOFiltSSpec [[texture(0)]], texture2d<float> SSDOFiltLDpth [[texture(1)]], sampler SSDOFiltSamplerSSpec [[sampler(0)]], sampler SSDOFiltSamplerLDpth [[sampler(1)]])
{
    SSDO_Filter_PS_out out = {};
    float2 _50 = floor(in.in_var_TEXCOORD0.xy * PER_BATCH.SSDO_SourceTexSize.xy) * PER_BATCH.SSDO_BlurOffset.zw;
    float2 _54 = _50 + PER_BATCH.SSDO_BlurKernel.xy;
    float2 _56 = _50 + PER_BATCH.SSDO_BlurKernel.yz;
    float2 _57 = _56 + PER_BATCH.SSDO_BlurKernel.xy;
    float4 _61 = SSDOFiltSSpec.sample(SSDOFiltSamplerSSpec, _50);
    float4 _65 = SSDOFiltSSpec.sample(SSDOFiltSamplerSSpec, _54);
    float4 _69 = SSDOFiltSSpec.sample(SSDOFiltSamplerSSpec, _56);
    float4 _73 = SSDOFiltSSpec.sample(SSDOFiltSamplerSSpec, _57);
    float4 _75 = float4(1.0, 1.0, -1.0, -1.0) * PER_BATCH.SSDO_BlurOffset.xyxy;
    float4 _81 = SSDOFiltLDpth.sample(SSDOFiltSamplerLDpth, (_50 + _75.zw));
    float4 _88 = SSDOFiltLDpth.sample(SSDOFiltSamplerLDpth, (_54 + _75.xw));
    float4 _95 = SSDOFiltLDpth.sample(SSDOFiltSamplerLDpth, (_56 + _75.zy));
    float4 _102 = SSDOFiltLDpth.sample(SSDOFiltSamplerLDpth, (_57 + _75.xy));
    float4 _111 = SSDOFiltLDpth.sample(SSDOFiltSamplerLDpth, float2(in.in_var_TEXCOORD0.xy));
    float4 _119 = fast::clamp(float4(1.0) - (abs((float4(_81.x, _88.x, _95.x, _102.x) / float4(_111.x)) - float4(1.0)) * 35.0), float4(0.0), float4(1.0));
    float _120 = dot(_119, float4(1.0));
    float4 _122 = _119 / float4(_120);
    float4 _141;
    if (_120 > 0.00999999977648258209228515625)
    {
        _141 = (((_61 * _122.x) + (_65 * _122.y)) + (_69 * _122.z)) + (_73 * _122.w);
    }
    else
    {
        _141 = (((_61 + _65) + _69) + _73) * 0.25;
    }
    out.out_var_SV_Target0 = _141;
    return out;
}

