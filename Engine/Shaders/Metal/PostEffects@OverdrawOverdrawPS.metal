#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

struct type_PER_BATCH
{
    float4 overdrawViewMode;
    float4 overdrawViewParm;
};

struct type_RWStructuredBuffer_uint
{
    uint _m0[1];
};

constant spvUnsafeArray<float4, 10> _72 = spvUnsafeArray<float4, 10>({ float4(0.0, 0.0, 0.0, 255.0), float4(2.0, 25.0, 147.0, 255.0), float4(0.0, 149.0, 255.0, 255.0), float4(0.0, 253.0, 255.0, 255.0), float4(142.0, 250.0, 0.0, 255.0), float4(255.0, 251.0, 0.0, 255.0), float4(255.0, 147.0, 0.0, 255.0), float4(255.0, 38.0, 0.0, 255.0), float4(148.0, 17.0, 0.0, 255.0), float4(255.0, 0.0, 255.0, 255.0) });

struct OverdrawOverdrawPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment OverdrawOverdrawPS_out OverdrawOverdrawPS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], device type_RWStructuredBuffer_uint& CounterTarget [[buffer(1)]], device type_RWStructuredBuffer_uint& StatsTarget [[buffer(2)]], device type_RWStructuredBuffer_uint& HistogramTarget [[buffer(3)]], float4 gl_FragCoord [[position]])
{
    OverdrawOverdrawPS_out out = {};
    float _117 = (PER_BATCH.overdrawViewParm.y - 1.0) / PER_BATCH.overdrawViewParm.x;
    float _121 = log(PER_BATCH.overdrawViewParm.y);
    float _123 = (log(1.0 + (float(CounterTarget._m0[uint((gl_FragCoord.y * PER_BATCH.overdrawViewMode.z) + gl_FragCoord.x)]) * _117)) / _121) / PER_BATCH.overdrawViewParm.z;
    uint _124 = uint(_123);
    float _126 = _123 - float(_124);
    float4 _130 = _72[min(_124, 9u)] * float4(0.0039215688593685626983642578125);
    float4 _135 = _72[min((_124 + 1u), 9u)] * float4(0.0039215688593685626983642578125);
    float3 _136 = _130.xyz;
    float3 _139 = _135.xyz;
    float _142 = 1.0 - _126;
    float4 _145 = (_130 * _142) + (_135 * _126);
    float3 _150 = _145.xyz;
    int _157 = int(PER_BATCH.overdrawViewMode.z * 0.6150000095367431640625);
    int _161 = int(PER_BATCH.overdrawViewMode.w * 0.9700000286102294921875);
    int _163 = int(PER_BATCH.overdrawViewMode.z * 0.319999992847442626953125);
    float _166 = float(_157);
    bool _171 = (gl_FragCoord.x >= _166) && (gl_FragCoord.x <= float(_157 + _163));
    float4 _225;
    if ((_171 && (gl_FragCoord.y >= float(_161))) && (gl_FragCoord.y <= float(_161 + int(PER_BATCH.overdrawViewMode.w * 0.00999999977648258209228515625))))
    {
        float _192 = (log(1.0 + (((256.0 * float(uint(gl_FragCoord.x - _166))) / float(uint(_163))) * _117)) / _121) / PER_BATCH.overdrawViewParm.z;
        uint _193 = uint(_192);
        float _195 = _192 - float(_193);
        float4 _199 = _72[min(_193, 9u)] * float4(0.0039215688593685626983642578125);
        float4 _204 = _72[min((_193 + 1u), 9u)] * float4(0.0039215688593685626983642578125);
        float3 _205 = _199.xyz;
        float3 _208 = _204.xyz;
        float _211 = 1.0 - _195;
        float4 _214 = (_199 * _211) + (_204 * _195);
        float3 _219 = _214.xyz;
        _225 = _214 * (float4((sqrt(dot(_205, _205)) * _211) + (sqrt(dot(_208, _208)) * _195)) / float4(sqrt(dot(_219, _219))));
    }
    else
    {
        _225 = _145 * (float4((sqrt(dot(_136, _136)) * _142) + (sqrt(dot(_139, _139)) * _126)) / float4(sqrt(dot(_150, _150))));
    }
    int _227 = int(PER_BATCH.overdrawViewMode.w * 0.87000000476837158203125);
    int _229 = int(PER_BATCH.overdrawViewMode.w * 0.100000001490116119384765625);
    float _230 = float(_227);
    float4 _331;
    if ((_171 && (gl_FragCoord.y >= _230)) && (gl_FragCoord.y <= float(_227 + _229)))
    {
        float _248 = (256.0 * float(uint(gl_FragCoord.x - _166))) / float(uint(_163));
        float _251 = float(uint(gl_FragCoord.y - _230)) / float(uint(_229));
        uint _254 = -HistogramTarget._m0[0u];
        float4 _330;
        if (_254 != 0u)
        {
            uint _258 = uint(_248);
            float _260 = _248 - float(_258);
            float _268 = float(_254);
            uint _270 = _258 + 1u;
            float _282 = ((float(HistogramTarget._m0[min(_258, 255u)] + ((_258 == 0u) ? _254 : 0u)) / _268) * (1.0 - _260)) + ((float(HistogramTarget._m0[min(_270, 255u)] + ((_270 == 0u) ? _254 : 0u)) / _268) * _260);
            float4 _329;
            if (((16.0 * _282) >= (1.0 - _251)) || ((_282 != 0.0) && (_251 >= 0.99500000476837158203125)))
            {
                float _296 = (log(1.0 + (_248 * _117)) / _121) / PER_BATCH.overdrawViewParm.z;
                uint _297 = uint(_296);
                float _299 = _296 - float(_297);
                float4 _303 = _72[min(_297, 9u)] * float4(0.0039215688593685626983642578125);
                float4 _308 = _72[min((_297 + 1u), 9u)] * float4(0.0039215688593685626983642578125);
                float3 _309 = _303.xyz;
                float3 _312 = _308.xyz;
                float _315 = 1.0 - _299;
                float4 _318 = (_303 * _315) + (_308 * _299);
                float3 _323 = _318.xyz;
                _329 = _318 * (float4((sqrt(dot(_309, _309)) * _315) + (sqrt(dot(_312, _312)) * _299)) / float4(sqrt(dot(_323, _323))));
            }
            else
            {
                _329 = _225;
            }
            _330 = _329;
        }
        else
        {
            _330 = _225;
        }
        _331 = _330;
    }
    else
    {
        _331 = _225;
    }
    int _337 = int(PER_BATCH.overdrawViewMode.z * 0.039999999105930328369140625);
    int _339 = int(PER_BATCH.overdrawViewMode.w * 0.053333334624767303466796875);
    float _351 = float(StatsTarget._m0[3u] / 4u);
    float _356 = float(StatsTarget._m0[2u] / 3u) + _351;
    float _361 = float(StatsTarget._m0[1u] / 2u) + _356;
    float _365 = float(StatsTarget._m0[0u]) + _361;
    float2 _366 = gl_FragCoord.xy - float2(float(int(PER_BATCH.overdrawViewMode.z * 0.854999959468841552734375) + _337), float(int(PER_BATCH.overdrawViewMode.w * 0.85333335399627685546875) + _339));
    float _368 = _366.x;
    float _370 = _366.y;
    float4 _401;
    if ((_365 != 0.0) && (((_368 * _368) + (_370 * _370)) < (float(_337) * float(_339))))
    {
        float _382 = _365 * ((precise::atan2(_370, _368 + 9.9999997473787516355514526367188e-05) * 0.15915493667125701904296875) + 0.5);
        float4 _400;
        if (_382 <= _351)
        {
            _400 = float4(0.007843137718737125396728515625, 0.098039217293262481689453125, 0.5764706134796142578125, 1.0);
        }
        else
        {
            float4 _399;
            if (_382 <= _356)
            {
                _399 = float4(0.0, 0.99215686321258544921875, 1.0, 1.0);
            }
            else
            {
                float4 _398;
                if (_382 <= _361)
                {
                    _398 = float4(1.0, 0.9843137264251708984375, 0.0, 1.0);
                }
                else
                {
                    _398 = select(_331, float4(0.580392181873321533203125, 0.066666670143604278564453125, 0.0, 1.0), bool4(_382 <= _365));
                }
                _399 = _398;
            }
            _400 = _399;
        }
        _401 = _400;
    }
    else
    {
        _401 = _331;
    }
    out.out_var_SV_Target0 = _401;
    return out;
}

