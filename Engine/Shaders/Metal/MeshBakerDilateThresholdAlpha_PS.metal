#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float2 PIXSIZE;
    float4 MISSCOLOUR;
};

struct MeshBakerDilateThresholdAlpha_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MeshBakerDilateThresholdAlpha_PS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment MeshBakerDilateThresholdAlpha_PS_out MeshBakerDilateThresholdAlpha_PS(MeshBakerDilateThresholdAlpha_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> SrcTexture [[texture(0)]], sampler SrcSampler [[sampler(0)]])
{
    MeshBakerDilateThresholdAlpha_PS_out out = {};
    float _38 = (-1.0) * PER_BATCH.PIXSIZE.x;
    float _41 = (-1.0) * PER_BATCH.PIXSIZE.y;
    float4 _45 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(_38, _41)));
    float4 _51 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(0.0, _41)));
    float4 _57 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(PER_BATCH.PIXSIZE.x, _41)));
    float4 _63 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(_38, 0.0)));
    float4 _69 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(PER_BATCH.PIXSIZE.x, 0.0)));
    float4 _75 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(_38, PER_BATCH.PIXSIZE.y)));
    float4 _81 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(0.0, PER_BATCH.PIXSIZE.y)));
    float4 _87 = SrcTexture.sample(SrcSampler, (in.in_var_TEXCOORD0 + float2(PER_BATCH.PIXSIZE.x, PER_BATCH.PIXSIZE.y)));
    float4 _90 = _45 - PER_BATCH.MISSCOLOUR;
    bool _92 = dot(_90, _90) != 0.0;
    float4 _96;
    if (_92)
    {
        _96 = _45 * 0.7070000171661376953125;
    }
    else
    {
        _96 = float4(0.0);
    }
    float _97 = _92 ? 0.7070000171661376953125 : 0.0;
    float4 _98 = _51 - PER_BATCH.MISSCOLOUR;
    float4 _106;
    float _107;
    if (dot(_98, _98) != 0.0)
    {
        _106 = _96 + (_51 * 1.0);
        _107 = _97 + 1.0;
    }
    else
    {
        _106 = _96;
        _107 = _97;
    }
    float4 _108 = _57 - PER_BATCH.MISSCOLOUR;
    float4 _116;
    float _117;
    if (dot(_108, _108) != 0.0)
    {
        _116 = _106 + (_57 * 0.7070000171661376953125);
        _117 = _107 + 0.7070000171661376953125;
    }
    else
    {
        _116 = _106;
        _117 = _107;
    }
    float4 _118 = _63 - PER_BATCH.MISSCOLOUR;
    float4 _126;
    float _127;
    if (dot(_118, _118) != 0.0)
    {
        _126 = _116 + (_63 * 1.0);
        _127 = _117 + 1.0;
    }
    else
    {
        _126 = _116;
        _127 = _117;
    }
    float4 _128 = _69 - PER_BATCH.MISSCOLOUR;
    float4 _136;
    float _137;
    if (dot(_128, _128) != 0.0)
    {
        _136 = _126 + (_69 * 1.0);
        _137 = _127 + 1.0;
    }
    else
    {
        _136 = _126;
        _137 = _127;
    }
    float4 _138 = _75 - PER_BATCH.MISSCOLOUR;
    float4 _146;
    float _147;
    if (dot(_138, _138) != 0.0)
    {
        _146 = _136 + (_75 * 0.7070000171661376953125);
        _147 = _137 + 0.7070000171661376953125;
    }
    else
    {
        _146 = _136;
        _147 = _137;
    }
    float4 _148 = _81 - PER_BATCH.MISSCOLOUR;
    float4 _156;
    float _157;
    if (dot(_148, _148) != 0.0)
    {
        _156 = _146 + (_81 * 1.0);
        _157 = _147 + 1.0;
    }
    else
    {
        _156 = _146;
        _157 = _147;
    }
    float4 _158 = _87 - PER_BATCH.MISSCOLOUR;
    float4 _166;
    float _167;
    if (dot(_158, _158) != 0.0)
    {
        _166 = _156 + (_87 * 0.7070000171661376953125);
        _167 = _157 + 0.7070000171661376953125;
    }
    else
    {
        _166 = _156;
        _167 = _157;
    }
    if (_167 == 0.0)
    {
        discard_fragment();
    }
    float4 _172 = _166 / float4(_167);
    _172.w = SrcTexture.sample(SrcSampler, in.in_var_TEXCOORD0).w;
    out.out_var_SV_Target0 = _172;
    return out;
}

