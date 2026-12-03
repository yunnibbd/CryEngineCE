#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vcCloudBaseOffsetParams;
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfGlobalEnvProbeParams0;
    float4 FrustumTL;
    float4 vfScatteringBlendParams;
    float4 PS_WorldViewPos;
    float4 vcCloudBlockerPos[4];
    float4x4 vcLeftToRightReprojMatrix;
    float4 FrustumBL;
    float4 vfScatteringColor;
    float4 vcCloudNoiseParams;
    float4 vcCloudAtmosphericParams;
    float4 vfDistributionParams;
    float4 vcDensityParams;
    float4 vfSamplingParams;
    float4 vcCameraFrontVector;
    float4 vcEdgeNoiseScaleParams;
    float4 vcCloudGenParams;
    float3 vfColGradDelta;
    float4 vfRampParams;
    float4 vcCloudBlockerParam[4];
    float4 vcCloudBaseScaleParams;
    float4 vfColGradRadial;
    float4 vfGlobalEnvProbeParams1;
    float4 vcMultiScatteringParams;
    float4 PS_NearFarClipDist;
    float4 vfColGradParams;
    float4 vcEdgeTurbulenceParams;
    float4 vcCloudTilingParams;
    float4 vfHeightDensityParams;
    float4 volFogShadowDarkeningSunAmb;
    float3 vfColGradBase;
    float4 vcSunLightDirection;
    float4 vfDistanceParams;
    float4 vcCloudRaymarchParams;
    float4 FrustumTR;
    float4 vfParams;
    float4 vfTimeParams;
    float4 ScreenSize;
    float4 volFogShadowDarkening;
    float4 CloudShadowAnimParams;
    float4 vcCloudRenderParams;
    float4 vfScatteringSecondaryColor;
    float4 g_WaterLevel;
    float4 vfSunDir;
};

constant float3 _112 = {};

kernel void InjectCloudDensityAndShadowCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture3d<float> VolCloudEdgeNoiseTex [[texture(0)]], texture3d<float> VolCloudGlobalShadowTex [[texture(1)]], texture2d<float> linearDepthBuffer [[texture(2)]], texture3d<float> VolCloudNoiseTex [[texture(3)]], texture3d<float, access::write> VolCloudShadowOUT [[texture(4)]], texture3d<float, access::write> VolCloudDensityOUT [[texture(5)]], sampler VolCloudGlobalShadowSState [[sampler(0)]], sampler VolCloudTrilinearWrapSState [[sampler(1)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    float3 _124 = PER_BATCH.PS_WorldViewPos.xyz;
    float _172 = precise::max(PER_BATCH.g_WaterLevel.x, PER_BATCH.vcCloudRaymarchParams.w);
    int _184 = int(gl_GlobalInvocationID.x);
    int _185 = int(gl_GlobalInvocationID.y);
    float2 _192 = float3(gl_GlobalInvocationID).xy;
    float2 _195 = (_192 + float2(0.5)) * PER_BATCH.ScreenSize.zw;
    float _197 = _195.x;
    float _199 = _195.y;
    float3 _207 = (PER_BATCH.FrustumTL.xyz * ((1.0 - _197) - _199)) + ((PER_BATCH.FrustumTR.xyz * _197) + (PER_BATCH.FrustumBL.xyz * _199));
    float3 _208 = fast::normalize(_207);
    float3 _210 = _124;
    _210.z = -PER_BATCH.vcCloudTilingParams.w;
    float3 _213 = (_207 * (PER_BATCH.PS_NearFarClipDist.x / PER_BATCH.PS_NearFarClipDist.y)) + _124;
    float _214 = PER_BATCH.vcCloudGenParams.x + PER_BATCH.vcCloudGenParams.y;
    float2 _114 = float2(PER_BATCH.vcCloudGenParams.x, _214);
    float2 _115;
    float2 _116;
    for (int _217 = 0; _217 < 2; _217++)
    {
        uint _223 = uint(_217);
        float _226 = PER_BATCH.vcCloudTilingParams.w + _114[_223];
        float3 _227 = _213 - _210;
        float _228 = dot(_227, _208);
        float _231 = dot(_227, _227) - (_226 * _226);
        float _233 = (_228 * _228) - _231;
        float _234 = sqrt(_233);
        float _235 = -_228;
        if (((_231 > 0.0) && (_228 > 0.0)) || (_233 < 0.0))
        {
            _115[_223] = 0.0;
            _116[_223] = 0.0;
        }
        else
        {
            _115[_223] = precise::max(0.0, _235 - _234);
            _116[_223] = precise::max(0.0, _235 + _234);
        }
    }
    float _279;
    float _280;
    if ((_115.x > 0.0) && (_116.x > 0.0))
    {
        _279 = _115.x;
        _280 = _115.y;
    }
    else
    {
        float _274;
        float _275;
        if (_116.x > 0.0)
        {
            _274 = _116.x;
            _275 = _116.y;
        }
        else
        {
            _274 = _115.y;
            _275 = _116.y;
        }
        _279 = _274;
        _280 = _275;
    }
    float _283 = 1.0 / dot(-PER_BATCH.vcCameraFrontVector.xyz, _208);
    float _285 = (_283 * linearDepthBuffer.read(uint2(int3(_184, _185, 0).xy), 0).x) * PER_BATCH.PS_NearFarClipDist.y;
    float _289 = precise::min(PER_BATCH.vcCloudRaymarchParams.x, precise::max(_279, _280));
    float _291 = precise::max(precise::min(_279, _280), _283 * PER_BATCH.PS_NearFarClipDist.x);
    float _295 = ((_289 - _291) > PER_BATCH.vcCloudRaymarchParams.y) ? (PER_BATCH.vcCloudRaymarchParams.y + _291) : _289;
    float _299 = ((_285 < _295) && ((_283 * PER_BATCH.PS_NearFarClipDist.y) > _285)) ? _285 : _295;
    float3 _301 = float4(0.0, 0.0, 1.0, _172).xyz;
    float _305 = (_172 - dot(_301, _213)) / dot(_301, _208);
    float _306 = _208.z;
    float _311 = (_306 >= 0.0) ? _299 : ((_305 >= 0.0) ? precise::min(_305, _299) : _299);
    float _316 = ((_213.z <= _172) && (_306 <= 0.0)) ? _311 : _291;
    float _318 = (_316 >= _311) ? 0.0 : PER_BATCH.vcCloudRaymarchParams.z;
    float _331 = fract(52.98291778564453125 * fract(dot(float2(uint2(_192)) + float2(PER_BATCH.vcCloudNoiseParams.w), float2(0.067110560834407806396484375, 0.005837149918079376220703125))));
    float _337;
    float _334;
    for (float _333 = 1.0, _336 = 0.0; _336 < _318; _333 = _334, _336 = _337)
    {
        if (_333 < 0.00999999977648258209228515625)
        {
            break;
        }
        float _345 = _311 - _316;
        float _347 = 1.0 / (_318 - 1.0);
        float _352 = (_345 * powr(fast::clamp((_336 + _331) * _347, 0.0, 1.0), 2.0)) + _316;
        float3 _354 = (_208 * _352) + _124;
        float3 _358;
        _358.z = length(_354 - _210) - PER_BATCH.vcCloudTilingParams.w;
        float3 _360 = float3(_354.x, _354.y, _358.z) + PER_BATCH.vcCloudBaseOffsetParams.xyz;
        bool _365 = PER_BATCH.vcEdgeTurbulenceParams.z > 0.0;
        bool _367 = PER_BATCH.vcEdgeTurbulenceParams.w > 0.0;
        float3 _368 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_360 * PER_BATCH.vcCloudNoiseParams.xyz);
        float3 _370;
        float _375;
        float _377;
        _370 = _368;
        _375 = 0.0;
        _377 = 0.0;
        for (float _373 = 1.0, _379 = 0.0; _379 < 2.0; )
        {
            float4 _384 = VolCloudNoiseTex.sample(VolCloudTrilinearWrapSState, _370, level(0.0));
            float _389 = _373 * (((_384.w * 2.0) - 1.0) * 1.65999996662139892578125);
            float _378 = _377 + _373;
            _370 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _370) * 2.7128574848175048828125;
            _373 *= 0.5;
            _375 += _389;
            _377 = _378;
            _379 += 1.0;
            continue;
        }
        float _393 = PER_BATCH.vcCloudGenParams.y * 0.5;
        float _394 = _360.z;
        bool _395 = _394 > _393;
        float _397 = PER_BATCH.vcCloudGenParams.y * 0.699999988079071044921875;
        float _398 = PER_BATCH.vcCloudGenParams.y * 0.300000011920928955078125;
        float _400 = smoothstep(_395 ? PER_BATCH.vcCloudGenParams.y : 0.0, _395 ? _397 : _398, _394);
        float _401 = fast::clamp(_375 / _377, 0.0, 1.0) * _400;
        float3 _403 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_360 * PER_BATCH.vcEdgeNoiseScaleParams.xyz);
        float3 _405;
        float _410;
        float _412;
        _405 = _403;
        _410 = 0.0;
        _412 = 0.0;
        float3 _406;
        float _409;
        float _413;
        float _411;
        for (float _408 = 1.0, _414 = 0.0; _414 < 1.0; _405 = _406, _408 = _409, _410 = _411, _412 = _413, _414 += 1.0)
        {
            if (_367)
            {
                _411 = _410 + (_408 * abs(((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _405, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            else
            {
                _411 = _410 + (_408 * (((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _405, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
            }
            _413 = _412 + _408;
            _409 = _408 * 0.5;
            _406 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _405) * 2.3128573894500732421875;
        }
        float _442 = fast::clamp(_401 / PER_BATCH.vcEdgeTurbulenceParams.y, 0.0, 1.0);
        float _451 = PER_BATCH.vcCloudGenParams.z * PER_BATCH.vcCloudGenParams.z;
        float _453 = (fast::clamp(_401 + (fast::clamp(_410 / _412, 0.0, 1.0) * (_365 ? ((_442 - 1.0) * PER_BATCH.vcEdgeTurbulenceParams.x) : (_442 * PER_BATCH.vcEdgeTurbulenceParams.x))), 0.0, 1.0) * _451) * PER_BATCH.vcDensityParams.x;
        uint3 _456 = uint3(int3(_184, _185, int(_336)));
        VolCloudDensityOUT.write(float4(_453), uint3(_456));
        _337 = _336 + 1.0;
        float3 _771;
        if (_453 > 0.0)
        {
            float3 _474 = (float3(_354.x, _354.y, _358.z) - float3(PER_BATCH.CloudShadowAnimParams.xy, PER_BATCH.vcCloudGenParams.x)) * PER_BATCH.vcCloudTilingParams.xyz;
            float2 _476 = _474.xy + float2(0.5);
            float3 _477 = float3(_476.x, _476.y, _474.z);
            bool _483 = (((_333 <= PER_BATCH.vcCloudRenderParams.w) ? true : false) && all(_477 >= float3(0.0))) && all(_477 <= float3(1.0));
            float3 _489;
            if (_483)
            {
                _489 = VolCloudGlobalShadowTex.sample(VolCloudGlobalShadowSState, _477, level(0.0)).xyz;
            }
            else
            {
                _489 = float3(0.0);
            }
            float3 _764;
            if (_483 ? false : true)
            {
                float2 _493 = _476.xy;
                bool _499 = (all(_493 >= float2(0.0)) && all(_493 <= float2(1.0))) ? true : false;
                float3 _502 = float4(0.0, 0.0, 1.0, PER_BATCH.vcCloudGenParams.x).xyz;
                float _504 = PER_BATCH.vcCloudGenParams.x - dot(_502, float3(_354.x, _354.y, _358.z));
                float _506 = _504 / dot(_502, PER_BATCH.vcSunLightDirection.xyz);
                float3 _507 = float4(0.0, 0.0, 1.0, _214).xyz;
                float _509 = _214 - dot(_507, float3(_354.x, _354.y, _358.z));
                float _511 = _509 / dot(_507, PER_BATCH.vcSunLightDirection.xyz);
                float _513 = precise::min(4000.0, precise::max(_506, _511));
                float _515 = precise::max(precise::min(_506, _511), 0.0);
                float _518 = (_515 >= _513) ? 0.0 : (_499 ? 6.0 : 3.0);
                float _519 = precise::min(4000.0, _509);
                float _522 = precise::min(4000.0, _504 / dot(_502, float3(0.0, 0.0, -1.0)));
                float3 _524;
                float _529;
                float _531;
                _524 = _368;
                _529 = 0.0;
                _531 = 0.0;
                for (float _527 = 1.0, _533 = 0.0; _533 < 2.0; )
                {
                    float4 _538 = VolCloudNoiseTex.sample(VolCloudTrilinearWrapSState, _524, level(0.0));
                    float _543 = _527 * (((_538.w * 2.0) - 1.0) * 1.65999996662139892578125);
                    float _532 = _531 + _527;
                    _524 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _524) * 2.7128574848175048828125;
                    _527 *= 0.5;
                    _529 += _543;
                    _531 = _532;
                    _533 += 1.0;
                    continue;
                }
                float _547 = fast::clamp(_529 / _531, 0.0, 1.0) * _400;
                float3 _549;
                float _554;
                float _556;
                _549 = _403;
                _554 = 0.0;
                _556 = 0.0;
                float3 _550;
                float _553;
                float _557;
                float _555;
                for (float _552 = 1.0, _558 = 0.0; _558 < 1.0; _549 = _550, _552 = _553, _554 = _555, _556 = _557, _558 += 1.0)
                {
                    if (_367)
                    {
                        _555 = _554 + (_552 * abs(((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _549, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                    }
                    else
                    {
                        _555 = _554 + (_552 * (((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _549, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                    }
                    _557 = _556 + _552;
                    _553 = _552 * 0.5;
                    _550 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _549) * 2.3128573894500732421875;
                }
                float _586 = fast::clamp(_547 / PER_BATCH.vcEdgeTurbulenceParams.y, 0.0, 1.0);
                float _596 = (fast::clamp(_547 + (fast::clamp(_554 / _556, 0.0, 1.0) * (_365 ? ((_586 - 1.0) * PER_BATCH.vcEdgeTurbulenceParams.x) : (_586 * PER_BATCH.vcEdgeTurbulenceParams.x))), 0.0, 1.0) * _451) * PER_BATCH.vcDensityParams.x;
                float3 _613;
                if (_518 > 0.0)
                {
                    float3 _612 = _489;
                    _612.x = _489.x + ((PER_BATCH.vcCloudRenderParams.y * _596) * ((((_513 - _515) * powr(fast::clamp(1.0 / (_518 - 1.0), 0.0, 1.0), 2.0)) + _515) - _515));
                    _613 = _612;
                }
                else
                {
                    _613 = _489;
                }
                float3 _650;
                if (_499)
                {
                    float _626 = _519 * 0.25;
                    float _629 = _474.z;
                    float3 _631 = _477;
                    _631.z = _629 + (PER_BATCH.vcCloudTilingParams.xyz * _626).x;
                    float _635 = _522 * 0.25;
                    float3 _639 = _477;
                    _639.z = _629 - (PER_BATCH.vcCloudTilingParams.xyz * _635).x;
                    float _643 = PER_BATCH.vcCloudRenderParams.y * _596;
                    float3 _646 = _613;
                    _646.y = VolCloudGlobalShadowTex.sample(VolCloudGlobalShadowSState, _631, level(0.0)).y + (_643 * _626);
                    _646.z = VolCloudGlobalShadowTex.sample(VolCloudGlobalShadowSState, _639, level(0.0)).z + (_643 * _635);
                    _650 = _646;
                }
                else
                {
                    float _617 = PER_BATCH.vcCloudRenderParams.y * _596;
                    float3 _621 = _613;
                    _621.y = _613.y + (_617 * _519);
                    _621.z = _613.z + (_617 * _522);
                    _650 = _621;
                }
                float3 _652;
                _652 = _650;
                float3 _653;
                float _656;
                for (float _655 = 1.0; _655 < _518; _652 = _653, _655 = _656)
                {
                    float _660 = _513 - _515;
                    float _662 = 1.0 / (_518 - 1.0);
                    float _667 = (_660 * powr(fast::clamp(_655 * _662, 0.0, 1.0), 2.0)) + _515;
                    _656 = _655 + 1.0;
                    float3 _676 = ((PER_BATCH.vcSunLightDirection.xyz * _667) + float3(_354.x, _354.y, _358.z)) + PER_BATCH.vcCloudBaseOffsetParams.xyz;
                    float3 _680;
                    float _685;
                    float _687;
                    _680 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_676 * PER_BATCH.vcCloudNoiseParams.xyz);
                    _685 = 0.0;
                    _687 = 0.0;
                    for (float _683 = 1.0, _689 = 0.0; _689 < 2.0; )
                    {
                        float4 _694 = VolCloudNoiseTex.sample(VolCloudTrilinearWrapSState, _680, level(0.0));
                        float _699 = _683 * (((_694.w * 2.0) - 1.0) * 1.65999996662139892578125);
                        float _688 = _687 + _683;
                        _680 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _680) * 2.7128574848175048828125;
                        _683 *= 0.5;
                        _685 += _699;
                        _687 = _688;
                        _689 += 1.0;
                        continue;
                    }
                    float _703 = _676.z;
                    bool _704 = _703 > _393;
                    float _708 = fast::clamp(_685 / _687, 0.0, 1.0) * smoothstep(_704 ? PER_BATCH.vcCloudGenParams.y : 0.0, _704 ? _397 : _398, _703);
                    float3 _712;
                    float _717;
                    float _719;
                    _712 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_676 * PER_BATCH.vcEdgeNoiseScaleParams.xyz);
                    _717 = 0.0;
                    _719 = 0.0;
                    float3 _713;
                    float _716;
                    float _720;
                    float _718;
                    for (float _715 = 1.0, _721 = 0.0; _721 < 1.0; _712 = _713, _715 = _716, _717 = _718, _719 = _720, _721 += 1.0)
                    {
                        if (_367)
                        {
                            _718 = _717 + (_715 * abs(((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _712, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                        }
                        else
                        {
                            _718 = _717 + (_715 * (((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _712, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                        }
                        _720 = _719 + _715;
                        _716 = _715 * 0.5;
                        _713 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _712) * 2.3128573894500732421875;
                    }
                    float _749 = fast::clamp(_708 / PER_BATCH.vcEdgeTurbulenceParams.y, 0.0, 1.0);
                    _653 = _652;
                    _653.x = _652.x + ((PER_BATCH.vcCloudRenderParams.y * ((fast::clamp(_708 + (fast::clamp(_717 / _719, 0.0, 1.0) * (_365 ? ((_749 - 1.0) * PER_BATCH.vcEdgeTurbulenceParams.x) : (_749 * PER_BATCH.vcEdgeTurbulenceParams.x))), 0.0, 1.0) * _451) * PER_BATCH.vcDensityParams.x)) * (((_660 * powr(fast::clamp(_656 * _662, 0.0, 1.0), 2.0)) + _515) - _667));
                }
                _764 = _652;
            }
            else
            {
                _764 = _489;
            }
            _334 = _333 * exp((-precise::max(9.999999717180685365747194737196e-10, PER_BATCH.vcCloudRenderParams.y * _453)) * (((_345 * powr(fast::clamp((_337 + _331) * _347, 0.0, 1.0), 2.0)) + _316) - _352));
            _771 = _764;
        }
        else
        {
            _334 = _333;
            _771 = float3(0.0);
        }
        VolCloudShadowOUT.write(float4(_771, 0.0), uint3(_456));
    }
}

