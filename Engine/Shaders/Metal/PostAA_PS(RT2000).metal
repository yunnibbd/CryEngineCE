#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct TemporalAAConstants
{
    float4x4 matReprojection;
    float4 params;
    float4 screenSize;
};

struct type_CBPostAA
{
    TemporalAAConstants cbPostAA;
};

struct PostAA_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct PostAA_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment PostAA_PS_out PostAA_PS(PostAA_PS_in in [[stage_in]], constant type_CBPostAA& CBPostAA [[buffer(0)]], texture2d<float> PostAA_VelObj [[texture(0)]], texture2d<float> PostAA_DepthTex [[texture(1)]], texture2d<float> PostAA_PrvNatTarg [[texture(2)]], texture2d<float> PostAA_LDRNatTarg [[texture(3)]], sampler PostAA_LVSS [[sampler(0)]], sampler PostAA_CPSS [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    PostAA_PS_out out = {};
    int2 _68 = int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy;
    float4 _77 = CBPostAA.cbPostAA.matReprojection * float4(in.in_var_TEXCOORD0.xy, PostAA_DepthTex.read(uint2(_68), 0).x, 1.0);
    float4 _87 = PostAA_VelObj.sample(PostAA_LVSS, in.in_var_TEXCOORD0.xy, level(0.0));
    float _88 = _87.x;
    float2 _102;
    if (_88 != 0.0)
    {
        float2 _95 = (float2(_88, _87.y) - float2(0.4980392158031463623046875)) * 2.0;
        _102 = (in.in_var_TEXCOORD0.xy + ((_95 * _95) * select(float2(-1.0), float2(1.0), _95 > float2(0.0)))) - in.in_var_TEXCOORD0.xy;
    }
    else
    {
        _102 = (_77.xy / float2(_77.w)).xy - in.in_var_TEXCOORD0.xy;
    }
    float3 _126 = float3(PostAA_LDRNatTarg.read(uint2(_68) + uint2(int2(-1)), 0).xyz);
    float3 _132 = float3(PostAA_LDRNatTarg.read(uint2(_68) + uint2(int2(1, -1)), 0).xyz);
    float3 _138 = float3(PostAA_LDRNatTarg.read(uint2(_68) + uint2(int2(-1, 1)), 0).xyz);
    float3 _144 = float3(PostAA_LDRNatTarg.read(uint2(_68) + uint2(int2(1)), 0).xyz);
    float3 _148 = (((_126 + _132) + _138) + _144) * 0.25;
    float3 _153 = fast::clamp(mix(_148, float3(PostAA_LDRNatTarg.read(uint2(_68), 0).xyz), float3(CBPostAA.cbPostAA.params.x)), float3(0.0), float3(1.0));
    float4 _192;
    if (!(precise::max(abs(((in.in_var_TEXCOORD0.x + _102.x) * 2.0) - 1.0), abs(((in.in_var_TEXCOORD0.y + _102.y) * 2.0) - 1.0)) >= 1.0))
    {
        float3 _184 = fast::clamp(float3(1.0) / mix(float3(CBPostAA.cbPostAA.params.z), float3(CBPostAA.cbPostAA.params.w), sqrt(abs(_148 - _153))), float3(0.0), float3(1.0));
        float _185 = _184.x;
        float3 _188 = mix(fast::clamp(PostAA_PrvNatTarg.sample(PostAA_CPSS, (in.in_var_TEXCOORD0.xy + _102), level(0.0)).xyz, precise::min(precise::min(precise::min(precise::min(_126, _132), _138), _144), _153), precise::max(precise::max(precise::max(precise::max(_126, _132), _138), _144), _153)).xyz, _153, float3(_185));
        float4 _189 = float4(_188.x, _188.y, _188.z, float4(0.0).w);
        _189.w = 1.0 - _185;
        _192 = _189;
    }
    else
    {
        _192 = float4(_153.x, _153.y, _153.z, float4(0.0).w);
    }
    out.out_var_SV_Target0 = _192;
    return out;
}

