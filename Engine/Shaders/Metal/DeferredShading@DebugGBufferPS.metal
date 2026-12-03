#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 DebugViewMode;
};

struct DebugGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DebugGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DebugGBufferPS_out DebugGBufferPS(DebugGBufferPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> GBufDBG_Spec [[texture(0)]], texture2d<float> GBufDBG_Norms [[texture(1)]], texture2d<float> GBufDBG_Diff [[texture(2)]], sampler GBufDBG_Sampler [[sampler(0)]])
{
    DebugGBufferPS_out out = {};
    float4 _91 = GBufDBG_Norms.sample(GBufDBG_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _95 = GBufDBG_Diff.sample(GBufDBG_Sampler, in.in_var_TEXCOORD0.xy);
    float4 _99 = GBufDBG_Spec.sample(GBufDBG_Sampler, in.in_var_TEXCOORD0.xy);
    float _101 = _91.w * 3.99609375;
    int _103 = int(floor(_101));
    float3 _108 = _95.xyz;
    float3 _109 = _108 * _108;
    bool _110 = _103 == 0;
    float _114 = (_99.z * 2.007874011993408203125) - 1.0;
    float _117 = (_99.w * 2.007874011993408203125) - 1.0;
    float3 _118 = float3(_99.y, _114, _117);
    float3 _123;
    if (!_110)
    {
        _123 = float3(_118.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _123 = _118;
    }
    float3 _132 = float3(_123.x + (1.401999950408935546875 * _123.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _123), _123.x + (1.77199995517730712890625 * _123.y));
    float3 _133 = _132 * _132;
    float _136 = _95.w * 3.99609375;
    bool _137 = _103 == 1;
    float3 _149;
    if (_137)
    {
        float _140 = fract(_101);
        float3 _147 = float3(_140 + (1.401999950408935546875 * _117), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), float3(_140, _114, _117)), _140 + (1.77199995517730712890625 * _114));
        _149 = _147 * _147;
    }
    else
    {
        _149 = float3(0.0);
    }
    bool _150 = _103 == 2;
    float _154;
    if (_150)
    {
        _154 = fast::clamp(_114, 0.0, 1.0);
    }
    else
    {
        _154 = 0.0;
    }
    float4 _298;
    if (PER_BATCH.DebugViewMode.x == 1.0)
    {
        float3 _296 = (fast::normalize((_91.xyz * 2.0) - float3(1.0)) * 0.5) + float3(0.5);
        _298 = float4(_296.x, _296.y, _296.z, float4(0.0, 0.0, 0.0, 1.0).w);
    }
    else
    {
        float4 _294;
        if (PER_BATCH.DebugViewMode.x == 2.0)
        {
            float3 _292 = float3(_99.x);
            _294 = float4(_292.x, _292.y, _292.z, float4(0.0, 0.0, 0.0, 1.0).w);
        }
        else
        {
            float4 _291;
            if (PER_BATCH.DebugViewMode.x == 3.0)
            {
                float3 _289 = select((powr(_133, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _133 * 12.9200000762939453125, _133 < float3(0.003130800090730190277099609375));
                _291 = float4(_289.x, _289.y, _289.z, float4(0.0, 0.0, 0.0, 1.0).w);
            }
            else
            {
                float4 _283;
                if (PER_BATCH.DebugViewMode.x == 4.0)
                {
                    float3 _281 = select((powr(_109, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _109 * 12.9200000762939453125, _109 < float3(0.003130800090730190277099609375));
                    _283 = float4(_281.x, _281.y, _281.z, float4(0.0, 0.0, 0.0, 1.0).w);
                }
                else
                {
                    float4 _275;
                    if (PER_BATCH.DebugViewMode.x == 5.0)
                    {
                        float4 _274;
                        if (_110)
                        {
                            _274 = float4(0.5, 0.5, 0.5, 1.0);
                        }
                        else
                        {
                            float4 _273;
                            if (_137)
                            {
                                _273 = float4(1.0, 1.0, 0.0, 1.0);
                            }
                            else
                            {
                                _273 = select(float4(0.0, 0.0, 0.0, 1.0), float4(0.0, 0.0, 1.0, 1.0), bool4(_150));
                            }
                            _274 = _273;
                        }
                        _275 = _274;
                    }
                    else
                    {
                        float4 _264;
                        if (PER_BATCH.DebugViewMode.x == 6.0)
                        {
                            float3 _262 = select((powr(_149, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _149 * 12.9200000762939453125, _149 < float3(0.003130800090730190277099609375));
                            _264 = float4(_262.x, _262.y, _262.z, float4(0.0, 0.0, 0.0, 1.0).w);
                        }
                        else
                        {
                            float4 _256;
                            if (PER_BATCH.DebugViewMode.x == 7.0)
                            {
                                float3 _254 = float3(1.0 - _154);
                                _256 = float4(_254.x, _254.y, _254.z, float4(0.0, 0.0, 0.0, 1.0).w);
                            }
                            else
                            {
                                float4 _252;
                                if (PER_BATCH.DebugViewMode.x == 8.0)
                                {
                                    float4 _251;
                                    if (_136 > 0.0)
                                    {
                                        float _222 = floor(_136);
                                        float _223 = fract(_136);
                                        float4 _250;
                                        if (_222 == 0.0)
                                        {
                                            float3 _248 = float3(1.0, 1.0, 0.0) * _223;
                                            _250 = float4(_248.x, _248.y, _248.z, float4(0.0, 0.0, 0.0, 1.0).w);
                                        }
                                        else
                                        {
                                            float4 _247;
                                            if (_222 == 1.0)
                                            {
                                                float3 _245 = float3(1.0, 0.0, 0.0) * _223;
                                                _247 = float4(_245.x, _245.y, _245.z, float4(0.0, 0.0, 0.0, 1.0).w);
                                            }
                                            else
                                            {
                                                float4 _244;
                                                if (_222 == 2.0)
                                                {
                                                    float3 _242 = float3(0.0, 1.0, 0.0) * _223;
                                                    _244 = float4(_242.x, _242.y, _242.z, float4(0.0, 0.0, 0.0, 1.0).w);
                                                }
                                                else
                                                {
                                                    float4 _241;
                                                    if (_222 == 3.0)
                                                    {
                                                        float3 _239 = float3(0.0, 0.0, 1.0) * _223;
                                                        _241 = float4(_239.x, _239.y, _239.z, float4(0.0, 0.0, 0.0, 1.0).w);
                                                    }
                                                    else
                                                    {
                                                        _241 = float4(0.0, 0.0, 0.0, 1.0);
                                                    }
                                                    _244 = _241;
                                                }
                                                _247 = _244;
                                            }
                                            _250 = _247;
                                        }
                                        _251 = _250;
                                    }
                                    else
                                    {
                                        _251 = float4(0.0, 0.0, 0.0, 1.0);
                                    }
                                    _252 = _251;
                                }
                                else
                                {
                                    float4 _218;
                                    if (PER_BATCH.DebugViewMode.x == 9.0)
                                    {
                                        float _192 = _133.x;
                                        float _193 = _133.y;
                                        float _195 = _133.z;
                                        float _198 = precise::max(precise::max(_192, _193), _195);
                                        float4 _217;
                                        if (_198 < 0.01899999938905239105224609375)
                                        {
                                            _217 = float4(0.0, 0.0, 1.0, 0.5);
                                        }
                                        else
                                        {
                                            float4 _216;
                                            if ((_198 > 0.0500000007450580596923828125) && (dot(_133, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) < 0.5))
                                            {
                                                _216 = float4(1.0, 0.5, 0.0, 0.5);
                                            }
                                            else
                                            {
                                                _216 = select(float4(0.100000001490116119384765625, 0.100000001490116119384765625, 0.100000001490116119384765625, 0.800000011920928955078125), float4(1.0, 0.0, 0.5, 0.5), bool4((_198 <= 0.0500000007450580596923828125) && ((_198 - precise::min(precise::min(_192, _193), _195)) > 0.004999999888241291046142578125)));
                                            }
                                            _217 = _216;
                                        }
                                        _218 = _217;
                                    }
                                    else
                                    {
                                        _218 = float4(0.0, 0.0, 0.0, 1.0);
                                    }
                                    _252 = _218;
                                }
                                _256 = _252;
                            }
                            _264 = _256;
                        }
                        _275 = _264;
                    }
                    _283 = _275;
                }
                _291 = _283;
            }
            _294 = _291;
        }
        _298 = _294;
    }
    out.out_var_SV_Target0 = _298;
    return out;
}

