#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 CloudShadowEdgeTurbulenceParams;
    float4 CloudShadowNoiseParams;
    float4 CloudShadowTexParams;
    float4 vcCloudBlockerPos[4];
    float4 CloudShadowDensityParams;
    float4 vcCloudBlockerParam[4];
    float4 CloudShadowBaseScaleParams;
    float4 CloudShadowBaseOffsetParams;
    float4 CloudShadowGenParams;
    float4 CloudShadowTilingParams;
    float4 CloudShadowEdgeNoiseScaleParams;
    float4 CloudShadowSunLightDirection;
    float4 CloudShadowAnimParams;
};

kernel void CloudShadowGenCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture3d<float> CloudShadowNoiseTex [[texture(0)]], texture3d<float> CloudShadowEdgeNoiseTex [[texture(1)]], texture3d<float, access::write> VolShadowRW [[texture(2)]], sampler CloudShadowTrilinearWrapSState [[sampler(0)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    float3 _98 = PER_BATCH.CloudShadowTexParams.xyz * (float3(gl_GlobalInvocationID) + float3(0.5));
    float2 _101 = _98.xy - (PER_BATCH.CloudShadowTilingParams.xy * 0.5);
    float3 _102 = float3(_101.x, _101.y, _98.z);
    _102.z = _98.z + PER_BATCH.CloudShadowGenParams.x;
    float2 _107 = _102.xy + PER_BATCH.CloudShadowAnimParams.xy;
    float3 _108 = float3(_107.x, _107.y, _102.z);
    float _123 = PER_BATCH.CloudShadowGenParams.x + PER_BATCH.CloudShadowGenParams.y;
    float3 _125 = float4(0.0, 0.0, 1.0, PER_BATCH.CloudShadowGenParams.x).xyz;
    float _127 = PER_BATCH.CloudShadowGenParams.x - dot(_125, _108);
    float _129 = _127 / dot(_125, PER_BATCH.CloudShadowSunLightDirection.xyz);
    float3 _130 = float4(0.0, 0.0, 1.0, _123).xyz;
    float _132 = _123 - dot(_130, _108);
    float _134 = _132 / dot(_130, PER_BATCH.CloudShadowSunLightDirection.xyz);
    float _136 = precise::min(4000.0, precise::max(_129, _134));
    float _138 = precise::max(precise::min(_129, _134), 0.0);
    float _140 = (_138 >= _136) ? 0.0 : 6.0;
    float _142;
    _142 = 0.0;
    float _143;
    float _146;
    for (float _145 = 0.0; _145 < _140; _142 = _143, _145 = _146)
    {
        float _150 = _136 - _138;
        float _152 = 1.0 / (_140 - 1.0);
        float _157 = (_150 * powr(fast::clamp(_145 * _152, 0.0, 1.0), 2.0)) + _138;
        _146 = _145 + 1.0;
        float3 _166 = ((PER_BATCH.CloudShadowSunLightDirection.xyz * _157) + _108) + PER_BATCH.CloudShadowBaseOffsetParams.xyz;
        bool _173 = PER_BATCH.CloudShadowEdgeTurbulenceParams.w > 0.0;
        float3 _176;
        float _181;
        float _183;
        _176 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_166 * PER_BATCH.CloudShadowNoiseParams.xyz);
        _181 = 0.0;
        _183 = 0.0;
        for (float _179 = 1.0, _185 = 0.0; _185 < 2.0; )
        {
            float4 _190 = CloudShadowNoiseTex.sample(CloudShadowTrilinearWrapSState, _176, level(0.0));
            float _195 = _179 * (((_190.w * 2.0) - 1.0) * 1.65999996662139892578125);
            float _184 = _183 + _179;
            _176 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _176) * 2.7128574848175048828125;
            _179 *= 0.5;
            _181 += _195;
            _183 = _184;
            _185 += 1.0;
            continue;
        }
        float _200 = _166.z;
        bool _201 = _200 > (PER_BATCH.CloudShadowGenParams.y * 0.5);
        float _207 = fast::clamp(_181 / _183, 0.0, 1.0) * smoothstep(_201 ? PER_BATCH.CloudShadowGenParams.y : 0.0, _201 ? (PER_BATCH.CloudShadowGenParams.y * 0.699999988079071044921875) : (PER_BATCH.CloudShadowGenParams.y * 0.300000011920928955078125), _200);
        float3 _211;
        float _216;
        float _218;
        _211 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_166 * PER_BATCH.CloudShadowEdgeNoiseScaleParams.xyz);
        _216 = 0.0;
        _218 = 0.0;
        float3 _212;
        float _215;
        float _219;
        float _217;
        for (float _214 = 1.0, _220 = 0.0; _220 < 1.0; _211 = _212, _214 = _215, _216 = _217, _218 = _219, _220 += 1.0)
        {
            if (_173)
            {
                _217 = _216 + (_214 * abs(((CloudShadowEdgeNoiseTex.sample(CloudShadowTrilinearWrapSState, _211, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            else
            {
                _217 = _216 + (_214 * (((CloudShadowEdgeNoiseTex.sample(CloudShadowTrilinearWrapSState, _211, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            _219 = _218 + _214;
            _215 = _214 * 0.5;
            _212 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _211) * 2.3128573894500732421875;
        }
        float _248 = fast::clamp(_207 / PER_BATCH.CloudShadowEdgeTurbulenceParams.y, 0.0, 1.0);
        _143 = _142 + ((PER_BATCH.CloudShadowGenParams.w * ((fast::clamp(_207 + (fast::clamp(_216 / _218, 0.0, 1.0) * ((PER_BATCH.CloudShadowEdgeTurbulenceParams.z > 0.0) ? ((_248 - 1.0) * PER_BATCH.CloudShadowEdgeTurbulenceParams.x) : (_248 * PER_BATCH.CloudShadowEdgeTurbulenceParams.x))), 0.0, 1.0) * (PER_BATCH.CloudShadowGenParams.z * PER_BATCH.CloudShadowGenParams.z)) * PER_BATCH.CloudShadowDensityParams.x)) * (((_150 * powr(fast::clamp(_146 * _152, 0.0, 1.0), 2.0)) + _138) - _157));
    }
    float _263 = precise::min(4000.0, precise::max(_127, _132));
    float _265 = precise::max(precise::min(_127, _132), 0.0);
    float _267 = (_265 >= _263) ? 0.0 : 6.0;
    float _269;
    _269 = 0.0;
    float _270;
    float _273;
    for (float _272 = 0.0; _272 < _267; _269 = _270, _272 = _273)
    {
        float _277 = _263 - _265;
        float _279 = 1.0 / (_267 - 1.0);
        float _284 = (_277 * powr(fast::clamp(_272 * _279, 0.0, 1.0), 2.0)) + _265;
        _273 = _272 + 1.0;
        float3 _293 = ((float3(0.0, 0.0, 1.0) * _284) + _108) + PER_BATCH.CloudShadowBaseOffsetParams.xyz;
        bool _300 = PER_BATCH.CloudShadowEdgeTurbulenceParams.w > 0.0;
        float3 _303;
        float _308;
        float _310;
        _303 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_293 * PER_BATCH.CloudShadowNoiseParams.xyz);
        _308 = 0.0;
        _310 = 0.0;
        for (float _306 = 1.0, _312 = 0.0; _312 < 2.0; )
        {
            float4 _317 = CloudShadowNoiseTex.sample(CloudShadowTrilinearWrapSState, _303, level(0.0));
            float _322 = _306 * (((_317.w * 2.0) - 1.0) * 1.65999996662139892578125);
            float _311 = _310 + _306;
            _303 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _303) * 2.7128574848175048828125;
            _306 *= 0.5;
            _308 += _322;
            _310 = _311;
            _312 += 1.0;
            continue;
        }
        float _327 = _293.z;
        bool _328 = _327 > (PER_BATCH.CloudShadowGenParams.y * 0.5);
        float _334 = fast::clamp(_308 / _310, 0.0, 1.0) * smoothstep(_328 ? PER_BATCH.CloudShadowGenParams.y : 0.0, _328 ? (PER_BATCH.CloudShadowGenParams.y * 0.699999988079071044921875) : (PER_BATCH.CloudShadowGenParams.y * 0.300000011920928955078125), _327);
        float3 _338;
        float _343;
        float _345;
        _338 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_293 * PER_BATCH.CloudShadowEdgeNoiseScaleParams.xyz);
        _343 = 0.0;
        _345 = 0.0;
        float3 _339;
        float _342;
        float _346;
        float _344;
        for (float _341 = 1.0, _347 = 0.0; _347 < 1.0; _338 = _339, _341 = _342, _343 = _344, _345 = _346, _347 += 1.0)
        {
            if (_300)
            {
                _344 = _343 + (_341 * abs(((CloudShadowEdgeNoiseTex.sample(CloudShadowTrilinearWrapSState, _338, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            else
            {
                _344 = _343 + (_341 * (((CloudShadowEdgeNoiseTex.sample(CloudShadowTrilinearWrapSState, _338, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            _346 = _345 + _341;
            _342 = _341 * 0.5;
            _339 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _338) * 2.3128573894500732421875;
        }
        float _375 = fast::clamp(_334 / PER_BATCH.CloudShadowEdgeTurbulenceParams.y, 0.0, 1.0);
        _270 = _269 + ((PER_BATCH.CloudShadowGenParams.w * ((fast::clamp(_334 + (fast::clamp(_343 / _345, 0.0, 1.0) * ((PER_BATCH.CloudShadowEdgeTurbulenceParams.z > 0.0) ? ((_375 - 1.0) * PER_BATCH.CloudShadowEdgeTurbulenceParams.x) : (_375 * PER_BATCH.CloudShadowEdgeTurbulenceParams.x))), 0.0, 1.0) * (PER_BATCH.CloudShadowGenParams.z * PER_BATCH.CloudShadowGenParams.z)) * PER_BATCH.CloudShadowDensityParams.x)) * (((_277 * powr(fast::clamp(_273 * _279, 0.0, 1.0), 2.0)) + _265) - _284));
    }
    float _390 = _127 / dot(_125, float3(0.0, 0.0, -1.0));
    float _392 = _132 / dot(_130, float3(0.0, 0.0, -1.0));
    float _394 = precise::min(4000.0, precise::max(_390, _392));
    float _396 = precise::max(precise::min(_390, _392), 0.0);
    float _398 = (_396 >= _394) ? 0.0 : 6.0;
    float _400;
    _400 = 0.0;
    float _401;
    float _404;
    for (float _403 = 0.0; _403 < _398; _400 = _401, _403 = _404)
    {
        float _408 = _394 - _396;
        float _410 = 1.0 / (_398 - 1.0);
        float _415 = (_408 * powr(fast::clamp(_403 * _410, 0.0, 1.0), 2.0)) + _396;
        _404 = _403 + 1.0;
        float3 _424 = ((float3(0.0, 0.0, -1.0) * _415) + _108) + PER_BATCH.CloudShadowBaseOffsetParams.xyz;
        bool _431 = PER_BATCH.CloudShadowEdgeTurbulenceParams.w > 0.0;
        float3 _434;
        float _439;
        float _441;
        _434 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_424 * PER_BATCH.CloudShadowNoiseParams.xyz);
        _439 = 0.0;
        _441 = 0.0;
        for (float _437 = 1.0, _443 = 0.0; _443 < 2.0; )
        {
            float4 _448 = CloudShadowNoiseTex.sample(CloudShadowTrilinearWrapSState, _434, level(0.0));
            float _453 = _437 * (((_448.w * 2.0) - 1.0) * 1.65999996662139892578125);
            float _442 = _441 + _437;
            _434 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _434) * 2.7128574848175048828125;
            _437 *= 0.5;
            _439 += _453;
            _441 = _442;
            _443 += 1.0;
            continue;
        }
        float _458 = _424.z;
        bool _459 = _458 > (PER_BATCH.CloudShadowGenParams.y * 0.5);
        float _465 = fast::clamp(_439 / _441, 0.0, 1.0) * smoothstep(_459 ? PER_BATCH.CloudShadowGenParams.y : 0.0, _459 ? (PER_BATCH.CloudShadowGenParams.y * 0.699999988079071044921875) : (PER_BATCH.CloudShadowGenParams.y * 0.300000011920928955078125), _458);
        float3 _469;
        float _474;
        float _476;
        _469 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_424 * PER_BATCH.CloudShadowEdgeNoiseScaleParams.xyz);
        _474 = 0.0;
        _476 = 0.0;
        float3 _470;
        float _473;
        float _477;
        float _475;
        for (float _472 = 1.0, _478 = 0.0; _478 < 1.0; _469 = _470, _472 = _473, _474 = _475, _476 = _477, _478 += 1.0)
        {
            if (_431)
            {
                _475 = _474 + (_472 * abs(((CloudShadowEdgeNoiseTex.sample(CloudShadowTrilinearWrapSState, _469, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            else
            {
                _475 = _474 + (_472 * (((CloudShadowEdgeNoiseTex.sample(CloudShadowTrilinearWrapSState, _469, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            _477 = _476 + _472;
            _473 = _472 * 0.5;
            _470 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _469) * 2.3128573894500732421875;
        }
        float _506 = fast::clamp(_465 / PER_BATCH.CloudShadowEdgeTurbulenceParams.y, 0.0, 1.0);
        _401 = _400 + ((PER_BATCH.CloudShadowGenParams.w * ((fast::clamp(_465 + (fast::clamp(_474 / _476, 0.0, 1.0) * ((PER_BATCH.CloudShadowEdgeTurbulenceParams.z > 0.0) ? ((_506 - 1.0) * PER_BATCH.CloudShadowEdgeTurbulenceParams.x) : (_506 * PER_BATCH.CloudShadowEdgeTurbulenceParams.x))), 0.0, 1.0) * (PER_BATCH.CloudShadowGenParams.z * PER_BATCH.CloudShadowGenParams.z)) * PER_BATCH.CloudShadowDensityParams.x)) * (((_408 * powr(fast::clamp(_404 * _410, 0.0, 1.0), 2.0)) + _396) - _415));
    }
    VolShadowRW.write(float4(_142, _269, _400, 0.0), uint3(gl_GlobalInvocationID));
}

