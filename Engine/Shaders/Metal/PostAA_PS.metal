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
    int2 _78 = int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy;
    float4 _103 = CBPostAA.cbPostAA.matReprojection * float4(in.in_var_TEXCOORD0.xy, precise::max(precise::max(precise::max(precise::max(PostAA_DepthTex.read(uint2(_78) + uint2(int2(-1)), 0).x, PostAA_DepthTex.read(uint2(_78) + uint2(int2(1, -1)), 0).x), PostAA_DepthTex.read(uint2(_78) + uint2(int2(-1, 1)), 0).x), PostAA_DepthTex.read(uint2(_78) + uint2(int2(1)), 0).x), PostAA_DepthTex.read(uint2(_78), 0).x), 1.0);
    float4 _113 = PostAA_VelObj.sample(PostAA_LVSS, in.in_var_TEXCOORD0.xy, level(0.0));
    float _114 = _113.x;
    float2 _128;
    if (_114 != 0.0)
    {
        float2 _121 = (float2(_114, _113.y) - float2(0.4980392158031463623046875)) * 2.0;
        _128 = (in.in_var_TEXCOORD0.xy + ((_121 * _121) * select(float2(-1.0), float2(1.0), _121 > float2(0.0)))) - in.in_var_TEXCOORD0.xy;
    }
    else
    {
        _128 = (_103.xy / float2(_103.w)).xy - in.in_var_TEXCOORD0.xy;
    }
    float3 _146 = float3(PostAA_LDRNatTarg.read(uint2(_78), 0).xyz);
    float3 _152 = float3(PostAA_LDRNatTarg.read(uint2(_78) + uint2(int2(-1)), 0).xyz);
    float3 _158 = float3(PostAA_LDRNatTarg.read(uint2(_78) + uint2(int2(1, -1)), 0).xyz);
    float3 _164 = float3(PostAA_LDRNatTarg.read(uint2(_78) + uint2(int2(-1, 1)), 0).xyz);
    float3 _170 = float3(PostAA_LDRNatTarg.read(uint2(_78) + uint2(int2(1)), 0).xyz);
    float4 _304;
    if (!(precise::max(abs(((in.in_var_TEXCOORD0.x + _128.x) * 2.0) - 1.0), abs(((in.in_var_TEXCOORD0.y + _128.y) * 2.0) - 1.0)) >= 1.0))
    {
        float2 _177 = in.in_var_TEXCOORD0.xy + _128;
        float3 _183 = precise::min(precise::min(precise::min(precise::min(_152, _158), _164), _170), _146);
        float3 _187 = precise::max(precise::max(precise::max(precise::max(_152, _158), _164), _170), _146);
        float3 _188 = PostAA_PrvNatTarg.sample(PostAA_CPSS, _177, level(0.0)).xyz;
        float3 _190 = (_187 + _183) * 0.5;
        float3 _191 = _187 - _190;
        float3 _192 = _146 - _188;
        float3 _193 = _188 - _190;
        float _217;
        do
        {
            if (length(_192) < 9.9999999747524270787835121154785e-07)
            {
                _217 = 1.0;
                break;
            }
            float3 _200 = float3(1.0) / _192;
            float3 _202 = (_191 - _193) * _200;
            float3 _205 = ((-_191) - _193) * _200;
            _217 = precise::max(precise::max(precise::min(_202.x, _205.x), precise::min(_202.y, _205.y)), precise::min(_202.z, _205.z));
            break;
        } while(false);
        float3 _232 = float3(PostAA_PrvNatTarg.sample(PostAA_CPSS, float4(_177 + (CBPostAA.cbPostAA.screenSize.zw * float2(-1.0)), 0.0, 0.0).xy, level(0.0)).xyz);
        float3 _246 = float3(PostAA_PrvNatTarg.sample(PostAA_CPSS, float4(_177 + (CBPostAA.cbPostAA.screenSize.zw * float2(1.0, -1.0)), 0.0, 0.0).xy, level(0.0)).xyz);
        float3 _260 = float3(PostAA_PrvNatTarg.sample(PostAA_CPSS, float4(_177 + (CBPostAA.cbPostAA.screenSize.zw * float2(-1.0, 1.0)), 0.0, 0.0).xy, level(0.0)).xyz);
        float3 _273 = float3(PostAA_PrvNatTarg.sample(PostAA_CPSS, float4(_177 + CBPostAA.cbPostAA.screenSize.zw, 0.0, 0.0).xy, level(0.0)).xyz);
        float3 _293 = mix(_188, _146, float3(((((length(fast::clamp(_232, _183, _187) - _232) + length(fast::clamp(_246, _183, _187) - _246)) + length(fast::clamp(_260, _183, _187) - _260)) + length(fast::clamp(_273, _183, _187) - _273)) < 0.0199999995529651641845703125) ? 0.0 : fast::clamp(_217, 0.0, 1.0))).xyz;
        float3 _301 = mix(_293, _146, float3(1.0 / mix(2.5, 5.0, fast::clamp(length(_293 - _146) * 10.0, 0.0, 1.0))));
        float4 _302 = float4(_301.x, _301.y, _301.z, float4(0.0).w);
        _302.w = 0.0;
        _304 = _302;
    }
    else
    {
        _304 = float4(_146.x, _146.y, _146.z, float4(0.0).w);
    }
    out.out_var_SV_Target0 = _304;
    return out;
}

