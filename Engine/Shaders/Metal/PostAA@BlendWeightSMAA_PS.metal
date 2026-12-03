#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 PS_ScreenSize;
};

constant float2 _72 = {};

struct BlendWeightSMAA_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct BlendWeightSMAA_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment BlendWeightSMAA_PS_out BlendWeightSMAA_PS(BlendWeightSMAA_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> BlndWgtSMAA_Area [[texture(0)]], texture2d<float> BlndWgtSMAA_Edge [[texture(1)]], texture2d<float> BlndWgtSMAA_Srch [[texture(2)]], sampler BlndWgtSMAA_EdSampler [[sampler(0)]], sampler BlndWgtSMAA_SrSampler [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    BlendWeightSMAA_PS_out out = {};
    float2 _80 = PER_BATCH.PS_ScreenSize.zw * 2.0;
    float4 _83 = _80.xyxy;
    float4 _85 = in.in_var_TEXCOORD0.xyxy + (float4(-0.25, -0.125, 1.25, -0.125) * _83);
    float4 _87 = in.in_var_TEXCOORD0.xyxy + (float4(-0.125, -0.25, -0.125, 1.25) * _83);
    float _88 = _85.x;
    float _90 = _87.y;
    float4 _96 = float4(_88, _85.z, _90, _87.w) + ((float4(-2.0, 2.0, -2.0, 2.0) * _80.xxyy) * 8.0);
    int2 _97 = int2(gl_FragCoord.xy);
    float4 _103 = BlndWgtSMAA_Edge.read(uint2(int3((_97.x), (_97.y), 0).xy), 0);
    float4 _300;
    if (_103.y > 0.0)
    {
        float _114 = _96.x;
        float2 _116;
        float2 _119;
        _116 = float2(0.0, 1.0);
        _119 = _85.xy;
        float _121;
        float _123;
        float _126;
        for (;;)
        {
            _121 = _119.x;
            _123 = _116.y;
            _126 = _116.x;
            if (((_121 > _114) && (_123 > 0.828100025653839111328125)) && (_126 == 0.0))
            {
                _116 = BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_121, _119.y, 0.0, 0.0).xy, level(0.0)).xy;
                _119 -= (float2(2.0, 0.0) * _80.xy);
                continue;
            }
            else
            {
                break;
            }
        }
        float _137 = _80.x;
        float _138 = 0.25 * _137;
        float _141 = 2.0 * _137;
        float _151 = (((_121 + _138) + _137) + _141) - (_137 * (255.0 * BlndWgtSMAA_Srch.sample(BlndWgtSMAA_SrSampler, float4(_126 * 0.5, _123, 0.0, 0.0).xy, level(0.0)).x));
        float2 _152 = float2(_151, _90);
        float _165 = _96.y;
        float2 _167;
        float2 _170;
        _167 = float2(0.0, 1.0);
        _170 = _85.zw;
        float _172;
        float _174;
        float _177;
        for (;;)
        {
            _172 = _170.x;
            _174 = _167.y;
            _177 = _167.x;
            if (((_172 < _165) && (_174 > 0.828100025653839111328125)) && (_177 == 0.0))
            {
                _167 = BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_172, _170.y, 0.0, 0.0).xy, level(0.0)).xy;
                _170 += (float2(2.0, 0.0) * _80.xy);
                continue;
            }
            else
            {
                break;
            }
        }
        float _200 = (((_172 - _138) - _137) - _141) + (_137 * (255.0 * BlndWgtSMAA_Srch.sample(BlndWgtSMAA_SrSampler, float4(0.5 + (_177 * 0.5), _174, 0.0, 0.0).xy, level(0.0)).x));
        _152.x = _200;
        float2 _207 = (float2(_151, _200) / float2(_137)) - float2(gl_FragCoord.x);
        float2 _212 = _80.xy;
        float2 _239 = BlndWgtSMAA_Area.sample(BlndWgtSMAA_EdSampler, float4((float2(0.0062500000931322574615478515625, 0.001785714295692741870880126953125) * ((rint(float2(BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_151, _90, 0.0, 0.0).xy, level(0.0)).x, BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_152 + (float2(1.0, 0.0) * _212), 0.0, 0.0).xy, level(0.0)).x) * 4.0) * 16.0) + sqrt(abs(_207)))) + float2(0.00312500004656612873077392578125, 0.0008928571478463709354400634765625), 0.0, 0.0).xy, level(0.0)).xy;
        float _240 = _207.x;
        float _241 = _207.y;
        float4 _18 = fma(float4(_240, 0.0, _241, 0.0), _83, in.in_var_TEXCOORD0.xyxy);
        float2 _244 = _18.xy;
        bool _256 = abs(_240) < abs(_241);
        float2 _272;
        if (_256)
        {
            _272 = _239 * fast::clamp(float2(1.0) - float2(BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_244 + (float2(0.0, 1.0) * _212), 0.0, 0.0).xy, level(0.0)).x, BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_244 + (float2(0.0, -2.0) * _212), 0.0, 0.0).xy, level(0.0)).x), float2(0.0), float2(1.0));
        }
        else
        {
            _272 = _239;
        }
        float2 _273 = _18.zw;
        float2 _298;
        if (!_256)
        {
            _298 = _272 * fast::clamp(float2(1.0) - float2(BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_273 + _212, 0.0, 0.0).xy, level(0.0)).x, BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_273 + (float2(1.0, -2.0) * _212), 0.0, 0.0).xy, level(0.0)).x), float2(0.0), float2(1.0));
        }
        else
        {
            _298 = _272;
        }
        _300 = float4(_298.x, _298.y, float4(0.0).z, float4(0.0).w);
    }
    else
    {
        _300 = float4(0.0);
    }
    float4 _496;
    if (_103.x > 0.0)
    {
        float _310 = _96.z;
        float2 _312;
        float2 _315;
        _312 = float2(1.0, 0.0);
        _315 = _87.xy;
        float _317;
        float _319;
        float _322;
        for (;;)
        {
            _317 = _315.y;
            _319 = _312.x;
            _322 = _312.y;
            if (((_317 > _310) && (_319 > 0.828100025653839111328125)) && (_322 == 0.0))
            {
                _312 = BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_315.x, _317, 0.0, 0.0).xy, level(0.0)).xy;
                _315 -= (float2(0.0, 2.0) * _80.xy);
                continue;
            }
            else
            {
                break;
            }
        }
        float _333 = _80.y;
        float _334 = 0.25 * _333;
        float _337 = 2.0 * _333;
        float _347 = (((_317 + _334) + _333) + _337) - (_333 * (255.0 * BlndWgtSMAA_Srch.sample(BlndWgtSMAA_SrSampler, float4(_322 * 0.5, _319, 0.0, 0.0).xy, level(0.0)).x));
        float2 _348 = float2(_88, _347);
        float _361 = _96.w;
        float2 _363;
        float2 _366;
        _363 = float2(1.0, 0.0);
        _366 = _87.zw;
        float _368;
        float _370;
        float _373;
        for (;;)
        {
            _368 = _366.y;
            _370 = _363.x;
            _373 = _363.y;
            if (((_368 < _361) && (_370 > 0.828100025653839111328125)) && (_373 == 0.0))
            {
                _363 = BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_366.x, _368, 0.0, 0.0).xy, level(0.0)).xy;
                _366 += (float2(0.0, 2.0) * _80.xy);
                continue;
            }
            else
            {
                break;
            }
        }
        float _396 = (((_368 - _334) - _333) - _337) + (_333 * (255.0 * BlndWgtSMAA_Srch.sample(BlndWgtSMAA_SrSampler, float4(0.5 + (_373 * 0.5), _370, 0.0, 0.0).xy, level(0.0)).x));
        _348.y = _396;
        float2 _403 = (float2(_347, _396) / float2(_333)) - float2(gl_FragCoord.y);
        float2 _408 = _80.xy;
        float2 _435 = BlndWgtSMAA_Area.sample(BlndWgtSMAA_EdSampler, float4((float2(0.0062500000931322574615478515625, 0.001785714295692741870880126953125) * ((rint(float2(BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_88, _347, 0.0, 0.0).xy, level(0.0)).y, BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_348 + (float2(0.0, 1.0) * _408), 0.0, 0.0).xy, level(0.0)).y) * 4.0) * 16.0) + sqrt(abs(_403)))) + float2(0.00312500004656612873077392578125, 0.0008928571478463709354400634765625), 0.0, 0.0).xy, level(0.0)).xy;
        float _436 = _403.x;
        float _437 = _403.y;
        float4 _19 = fma(float4(0.0, _436, 0.0, _437), _83, in.in_var_TEXCOORD0.xyxy);
        float2 _440 = _19.xy;
        bool _452 = abs(_436) < abs(_437);
        float2 _468;
        if (_452)
        {
            _468 = _435 * fast::clamp(float2(1.0) - float2(BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_440 + (float2(1.0, 0.0) * _408), 0.0, 0.0).xy, level(0.0)).y, BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_440 + (float2(-2.0, 0.0) * _408), 0.0, 0.0).xy, level(0.0)).y), float2(0.0), float2(1.0));
        }
        else
        {
            _468 = _435;
        }
        float2 _469 = _19.zw;
        float2 _494;
        if (!_452)
        {
            _494 = _468 * fast::clamp(float2(1.0) - float2(BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_469 + _408, 0.0, 0.0).xy, level(0.0)).y, BlndWgtSMAA_Edge.sample(BlndWgtSMAA_EdSampler, float4(_469 + (float2(-2.0, 1.0) * _408), 0.0, 0.0).xy, level(0.0)).y), float2(0.0), float2(1.0));
        }
        else
        {
            _494 = _468;
        }
        _496 = float4(_300.x, _300.y, _494.x, _494.y);
    }
    else
    {
        _496 = _300;
    }
    out.out_var_SV_Target0 = _496;
    return out;
}

