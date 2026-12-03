#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vcSkylightRayleighInScatter;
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
    float4 vcGroundLightingParams;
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
    float4 vcSunScatteringParams;
    float4 volFogShadowDarkeningSunAmb;
    float4 PS_ScreenSize;
    float3 vfColGradBase;
    float4 vcSunLightDirection;
    float4 vfDistanceParams;
    float4 vcCloudRaymarchParams;
    float4 FrustumTR;
    float4 vfParams;
    float3 ShadeColorFromSun;
    float4 vfTimeParams;
    float4 ScreenSize;
    float4 volFogShadowDarkening;
    float4 CloudShadowAnimParams;
    float4 vcCloudRenderParams;
    float4 vfScatteringSecondaryColor;
    float4 g_WaterLevel;
    float4 vfSunDir;
    float4 vfViewPos;
};

constant float3 _134 = {};

kernel void RenderCloudMonolithicCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> VolCloudMiePhaseTex [[texture(0)]], texture3d<float> VolCloudEdgeNoiseTex [[texture(1)]], texture3d<float> VolCloudGlobalShadowTex [[texture(2)]], texture2d<float> linearDepthBuffer [[texture(3)]], texture3d<float> VolCloudNoiseTex [[texture(4)]], texture2d<float, access::write> VolCloudColorOUT [[texture(5)]], texture2d<float, access::write> cloudMinDepthColorOutput [[texture(6)]], texture2d<float, access::write> cloudDepthOutput [[texture(7)]], sampler VolCloudGlobalShadowSState [[sampler(0)]], sampler VolCloudTrilinearWrapSState [[sampler(1)]], sampler VolCloudTrilinearClampSState [[sampler(2)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    float3 _150 = PER_BATCH.PS_WorldViewPos.xyz;
    float _218 = precise::max(PER_BATCH.g_WaterLevel.x, PER_BATCH.vcCloudRaymarchParams.w);
    float4 _235 = linearDepthBuffer.read(uint2(int3(int(gl_GlobalInvocationID.x), int(gl_GlobalInvocationID.y), 0).xy), 0);
    float2 _239 = float3(gl_GlobalInvocationID).xy;
    float2 _242 = (_239 + float2(0.5)) * PER_BATCH.ScreenSize.zw;
    float _244 = _242.x;
    float _246 = _242.y;
    float3 _254 = (PER_BATCH.FrustumTL.xyz * ((1.0 - _244) - _246)) + ((PER_BATCH.FrustumTR.xyz * _244) + (PER_BATCH.FrustumBL.xyz * _246));
    float3 _255 = fast::normalize(_254);
    float _256 = dot(_255, PER_BATCH.vcSunLightDirection.xyz);
    float _281 = 1.0 - (PER_BATCH.vcSunScatteringParams.z * _256);
    float3 _288 = (PER_BATCH.ShadeColorFromSun * float3(((VolCloudMiePhaseTex.sample(VolCloudTrilinearClampSState, float2((sqrt(1.0 - _256) * (1.57079637050628662109375 + (_256 * ((-0.21330098807811737060546875) + (_256 * (0.077980481088161468505859375 + (_256 * (-0.02164095081388950347900390625)))))))) * 0.3183099925518035888671875, 0.0), level(0.0)) * PER_BATCH.vcSunScatteringParams.x) * 0.07867820560932159423828125).xyz)) + (PER_BATCH.ShadeColorFromSun * (PER_BATCH.vcSunScatteringParams.y * ((1.0 - (PER_BATCH.vcSunScatteringParams.z * PER_BATCH.vcSunScatteringParams.z)) / ((12.5659999847412109375 * _281) * _281))));
    float3 _290 = PER_BATCH.ShadeColorFromSun * (PER_BATCH.vcSunScatteringParams.w * 0.079577498137950897216796875);
    float3 _297 = (((PER_BATCH.ShadeColorFromSun * fast::clamp(PER_BATCH.vcSunLightDirection.z, 0.0, 1.0)) + PER_BATCH.vcSkylightRayleighInScatter.xyz) * (PER_BATCH.vcGroundLightingParams.w * 0.079577498137950897216796875)) * PER_BATCH.vcGroundLightingParams.xyz;
    float3 _299 = PER_BATCH.vcSkylightRayleighInScatter.xyz * (PER_BATCH.vcSkylightRayleighInScatter.w * 0.079577498137950897216796875);
    float3 _301 = _150;
    _301.z = -PER_BATCH.vcCloudTilingParams.w;
    float3 _304 = (_254 * (PER_BATCH.PS_NearFarClipDist.x / PER_BATCH.PS_NearFarClipDist.y)) + _150;
    float _305 = PER_BATCH.vcCloudGenParams.x + PER_BATCH.vcCloudGenParams.y;
    float2 _136 = float2(PER_BATCH.vcCloudGenParams.x, _305);
    float2 _137;
    float2 _138;
    for (int _308 = 0; _308 < 2; _308++)
    {
        uint _314 = uint(_308);
        float _317 = PER_BATCH.vcCloudTilingParams.w + _136[_314];
        float3 _318 = _304 - _301;
        float _319 = dot(_318, _255);
        float _322 = dot(_318, _318) - (_317 * _317);
        float _324 = (_319 * _319) - _322;
        float _325 = sqrt(_324);
        float _326 = -_319;
        if (((_322 > 0.0) && (_319 > 0.0)) || (_324 < 0.0))
        {
            _137[_314] = 0.0;
            _138[_314] = 0.0;
        }
        else
        {
            _137[_314] = precise::max(0.0, _326 - _325);
            _138[_314] = precise::max(0.0, _326 + _325);
        }
    }
    float _370;
    float _371;
    if ((_137.x > 0.0) && (_138.x > 0.0))
    {
        _370 = _137.x;
        _371 = _137.y;
    }
    else
    {
        float _365;
        float _366;
        if (_138.x > 0.0)
        {
            _365 = _138.x;
            _366 = _138.y;
        }
        else
        {
            _365 = _137.y;
            _366 = _138.y;
        }
        _370 = _365;
        _371 = _366;
    }
    float _373 = dot(-PER_BATCH.vcCameraFrontVector.xyz, _255);
    float _374 = 1.0 / _373;
    float _376 = (_374 * _235.x) * PER_BATCH.PS_NearFarClipDist.y;
    float _377 = _374 * PER_BATCH.PS_NearFarClipDist.y;
    float _378 = _374 * PER_BATCH.PS_NearFarClipDist.x;
    float _380 = (_374 * _235.y) * PER_BATCH.PS_NearFarClipDist.y;
    float _382 = precise::min(PER_BATCH.vcCloudRaymarchParams.x, precise::max(_370, _371));
    float _384 = precise::max(precise::min(_370, _371), _378);
    float _388 = ((_382 - _384) > PER_BATCH.vcCloudRaymarchParams.y) ? (PER_BATCH.vcCloudRaymarchParams.y + _384) : _382;
    float _392 = ((_376 < _388) && (_377 > _376)) ? _376 : _388;
    float3 _394 = float4(0.0, 0.0, 1.0, _218).xyz;
    float _398 = (_218 - dot(_394, _304)) / dot(_394, _255);
    float _399 = _255.z;
    float _404 = (_399 >= 0.0) ? _392 : ((_398 >= 0.0) ? precise::min(_398, _392) : _392);
    float _409 = ((_304.z <= _218) && (_399 <= 0.0)) ? _404 : _384;
    float _411 = (_380 == _377) ? _404 : _380;
    float _413 = (_409 >= _404) ? 0.0 : PER_BATCH.vcCloudRaymarchParams.z;
    float _426 = fract(52.98291778564453125 * fract(dot(float2(uint2(_239)) + float2(PER_BATCH.vcCloudNoiseParams.w), float2(0.067110560834407806396484375, 0.005837149918079376220703125))));
    float _433 = (PER_BATCH.vcCloudAtmosphericParams.w * 0.0596848614513874053955078125) * (1.0 + (_256 * _256));
    float _437 = ((_413 > 0.0) && (_409 > _378)) ? 4.0 : 0.0;
    float _438 = _409 * 0.25;
    float3 _439 = _255 * _438;
    float3 _441;
    float _444;
    float3 _446;
    _441 = _150;
    _444 = 0.0;
    _446 = float3(0.0);
    for (float _448 = 0.0; _448 < _437; )
    {
        float _454 = _441.z + _439.z;
        float3 _442;
        _442.z = _454;
        float _459 = exp(_454 * (-0.00012500000593718141317367553710938)) * _438;
        float _445 = _444 + _459;
        _441 = _442;
        _444 = _445;
        _446 += ((exp(-(PER_BATCH.vcCloudAtmosphericParams.xyz * _445)) * 1.0) * (PER_BATCH.vcCloudAtmosphericParams.xyz * (_459 * _433)));
        _448 += 1.0;
        continue;
    }
    float _473;
    float3 _475;
    float4 _479;
    _473 = 1.0;
    _475 = _446;
    _479 = float4(0.0, 0.0, 0.0, 1.0);
    float _472;
    float _478;
    float _469;
    float _474;
    float3 _476;
    float4 _480;
    float4 _974;
    float _468 = 0.0;
    float _471 = _444;
    float _477 = 0.0;
    for (;;)
    {
        if (_477 < _413)
        {
            float _485 = _404 - _409;
            float _487 = 1.0 / (_413 - 1.0);
            float _492 = (_485 * powr(fast::clamp((_477 + _426) * _487, 0.0, 1.0), 2.0)) + _409;
            if (_411 >= _492)
            {
                _480 = float4(_475, _473);
            }
            else
            {
                _480 = _479;
            }
            if (_473 < 0.00999999977648258209228515625)
            {
                _974 = _480;
                break;
            }
            float3 _504 = (_255 * _492) + _150;
            float _507 = length(_504 - _301) - PER_BATCH.vcCloudTilingParams.w;
            float3 _508;
            _508.z = _507;
            float3 _510 = float3(_504.x, _504.y, _508.z) + PER_BATCH.vcCloudBaseOffsetParams.xyz;
            bool _515 = PER_BATCH.vcEdgeTurbulenceParams.z > 0.0;
            bool _517 = PER_BATCH.vcEdgeTurbulenceParams.w > 0.0;
            float3 _518 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_510 * PER_BATCH.vcCloudNoiseParams.xyz);
            float3 _520;
            float _525;
            float _527;
            _520 = _518;
            _525 = 0.0;
            _527 = 0.0;
            for (float _523 = 1.0, _529 = 0.0; _529 < 2.0; )
            {
                float4 _534 = VolCloudNoiseTex.sample(VolCloudTrilinearWrapSState, _520, level(0.0));
                float _539 = _523 * (((_534.w * 2.0) - 1.0) * 1.65999996662139892578125);
                float _528 = _527 + _523;
                _520 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _520) * 2.7128574848175048828125;
                _523 *= 0.5;
                _525 += _539;
                _527 = _528;
                _529 += 1.0;
                continue;
            }
            float _543 = PER_BATCH.vcCloudGenParams.y * 0.5;
            float _544 = _510.z;
            bool _545 = _544 > _543;
            float _547 = PER_BATCH.vcCloudGenParams.y * 0.699999988079071044921875;
            float _548 = PER_BATCH.vcCloudGenParams.y * 0.300000011920928955078125;
            float _550 = smoothstep(_545 ? PER_BATCH.vcCloudGenParams.y : 0.0, _545 ? _547 : _548, _544);
            float _551 = fast::clamp(_525 / _527, 0.0, 1.0) * _550;
            float3 _553 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_510 * PER_BATCH.vcEdgeNoiseScaleParams.xyz);
            float3 _555;
            float _560;
            float _562;
            _555 = _553;
            _560 = 0.0;
            _562 = 0.0;
            float3 _556;
            float _559;
            float _563;
            float _561;
            for (float _558 = 1.0, _564 = 0.0; _564 < 1.0; _555 = _556, _558 = _559, _560 = _561, _562 = _563, _564 += 1.0)
            {
                if (_517)
                {
                    _561 = _560 + (_558 * abs(((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _555, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                }
                else
                {
                    _561 = _560 + (_558 * (((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _555, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                }
                _563 = _562 + _558;
                _559 = _558 * 0.5;
                _556 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _555) * 2.3128573894500732421875;
            }
            float _592 = fast::clamp(_551 / PER_BATCH.vcEdgeTurbulenceParams.y, 0.0, 1.0);
            float _601 = PER_BATCH.vcCloudGenParams.z * PER_BATCH.vcCloudGenParams.z;
            float _603 = (fast::clamp(_551 + (fast::clamp(_560 / _562, 0.0, 1.0) * (_515 ? ((_592 - 1.0) * PER_BATCH.vcEdgeTurbulenceParams.x) : (_592 * PER_BATCH.vcEdgeTurbulenceParams.x))), 0.0, 1.0) * _601) * PER_BATCH.vcDensityParams.x;
            _478 = _477 + 1.0;
            float _610 = ((_485 * powr(fast::clamp((_478 + _426) * _487, 0.0, 1.0), 2.0)) + _409) - _492;
            float _615 = exp(_507 * (-0.00012500000593718141317367553710938)) * _610;
            _472 = _471 + _615;
            float3 _623 = _475 + ((exp(-(PER_BATCH.vcCloudAtmosphericParams.xyz * _472)) * _473) * (PER_BATCH.vcCloudAtmosphericParams.xyz * (_615 * _433)));
            if (_603 > 0.0)
            {
                float3 _639 = (float3(_504.x, _504.y, _508.z) - float3(PER_BATCH.CloudShadowAnimParams.xy, PER_BATCH.vcCloudGenParams.x)) * PER_BATCH.vcCloudTilingParams.xyz;
                float2 _641 = _639.xy + float2(0.5);
                float3 _642 = float3(_641.x, _641.y, _639.z);
                bool _648 = (((_473 <= PER_BATCH.vcCloudRenderParams.w) ? true : false) && all(_642 >= float3(0.0))) && all(_642 <= float3(1.0));
                float3 _654;
                if (_648)
                {
                    _654 = VolCloudGlobalShadowTex.sample(VolCloudGlobalShadowSState, _642, level(0.0)).xyz;
                }
                else
                {
                    _654 = float3(0.0);
                }
                float3 _929;
                if (_648 ? false : true)
                {
                    float2 _658 = _641.xy;
                    bool _664 = (all(_658 >= float2(0.0)) && all(_658 <= float2(1.0))) ? true : false;
                    float3 _667 = float4(0.0, 0.0, 1.0, PER_BATCH.vcCloudGenParams.x).xyz;
                    float _669 = PER_BATCH.vcCloudGenParams.x - dot(_667, float3(_504.x, _504.y, _508.z));
                    float _671 = _669 / dot(_667, PER_BATCH.vcSunLightDirection.xyz);
                    float3 _672 = float4(0.0, 0.0, 1.0, _305).xyz;
                    float _674 = _305 - dot(_672, float3(_504.x, _504.y, _508.z));
                    float _676 = _674 / dot(_672, PER_BATCH.vcSunLightDirection.xyz);
                    float _678 = precise::min(4000.0, precise::max(_671, _676));
                    float _680 = precise::max(precise::min(_671, _676), 0.0);
                    float _683 = (_680 >= _678) ? 0.0 : (_664 ? 6.0 : 3.0);
                    float _684 = precise::min(4000.0, _674);
                    float _687 = precise::min(4000.0, _669 / dot(_667, float3(0.0, 0.0, -1.0)));
                    float3 _689;
                    float _694;
                    float _696;
                    _689 = _518;
                    _694 = 0.0;
                    _696 = 0.0;
                    for (float _692 = 1.0, _698 = 0.0; _698 < 2.0; )
                    {
                        float4 _703 = VolCloudNoiseTex.sample(VolCloudTrilinearWrapSState, _689, level(0.0));
                        float _708 = _692 * (((_703.w * 2.0) - 1.0) * 1.65999996662139892578125);
                        float _697 = _696 + _692;
                        _689 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _689) * 2.7128574848175048828125;
                        _692 *= 0.5;
                        _694 += _708;
                        _696 = _697;
                        _698 += 1.0;
                        continue;
                    }
                    float _712 = fast::clamp(_694 / _696, 0.0, 1.0) * _550;
                    float3 _714;
                    float _719;
                    float _721;
                    _714 = _553;
                    _719 = 0.0;
                    _721 = 0.0;
                    float3 _715;
                    float _718;
                    float _722;
                    float _720;
                    for (float _717 = 1.0, _723 = 0.0; _723 < 1.0; _714 = _715, _717 = _718, _719 = _720, _721 = _722, _723 += 1.0)
                    {
                        if (_517)
                        {
                            _720 = _719 + (_717 * abs(((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _714, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                        }
                        else
                        {
                            _720 = _719 + (_717 * (((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _714, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                        }
                        _722 = _721 + _717;
                        _718 = _717 * 0.5;
                        _715 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _714) * 2.3128573894500732421875;
                    }
                    float _751 = fast::clamp(_712 / PER_BATCH.vcEdgeTurbulenceParams.y, 0.0, 1.0);
                    float _761 = (fast::clamp(_712 + (fast::clamp(_719 / _721, 0.0, 1.0) * (_515 ? ((_751 - 1.0) * PER_BATCH.vcEdgeTurbulenceParams.x) : (_751 * PER_BATCH.vcEdgeTurbulenceParams.x))), 0.0, 1.0) * _601) * PER_BATCH.vcDensityParams.x;
                    float3 _778;
                    if (_683 > 0.0)
                    {
                        float3 _777 = _654;
                        _777.x = _654.x + ((PER_BATCH.vcCloudRenderParams.y * _761) * ((((_678 - _680) * powr(fast::clamp(1.0 / (_683 - 1.0), 0.0, 1.0), 2.0)) + _680) - _680));
                        _778 = _777;
                    }
                    else
                    {
                        _778 = _654;
                    }
                    float3 _815;
                    if (_664)
                    {
                        float _791 = _684 * 0.25;
                        float _794 = _639.z;
                        float3 _796 = _642;
                        _796.z = _794 + (PER_BATCH.vcCloudTilingParams.xyz * _791).x;
                        float _800 = _687 * 0.25;
                        float3 _804 = _642;
                        _804.z = _794 - (PER_BATCH.vcCloudTilingParams.xyz * _800).x;
                        float _808 = PER_BATCH.vcCloudRenderParams.y * _761;
                        float3 _811 = _778;
                        _811.y = VolCloudGlobalShadowTex.sample(VolCloudGlobalShadowSState, _796, level(0.0)).y + (_808 * _791);
                        _811.z = VolCloudGlobalShadowTex.sample(VolCloudGlobalShadowSState, _804, level(0.0)).z + (_808 * _800);
                        _815 = _811;
                    }
                    else
                    {
                        float _782 = PER_BATCH.vcCloudRenderParams.y * _761;
                        float3 _786 = _778;
                        _786.y = _778.y + (_782 * _684);
                        _786.z = _778.z + (_782 * _687);
                        _815 = _786;
                    }
                    float3 _817;
                    _817 = _815;
                    float3 _818;
                    float _821;
                    for (float _820 = 1.0; _820 < _683; _817 = _818, _820 = _821)
                    {
                        float _825 = _678 - _680;
                        float _827 = 1.0 / (_683 - 1.0);
                        float _832 = (_825 * powr(fast::clamp(_820 * _827, 0.0, 1.0), 2.0)) + _680;
                        _821 = _820 + 1.0;
                        float3 _841 = ((PER_BATCH.vcSunLightDirection.xyz * _832) + float3(_504.x, _504.y, _508.z)) + PER_BATCH.vcCloudBaseOffsetParams.xyz;
                        float3 _845;
                        float _850;
                        float _852;
                        _845 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_841 * PER_BATCH.vcCloudNoiseParams.xyz);
                        _850 = 0.0;
                        _852 = 0.0;
                        for (float _848 = 1.0, _854 = 0.0; _854 < 2.0; )
                        {
                            float4 _859 = VolCloudNoiseTex.sample(VolCloudTrilinearWrapSState, _845, level(0.0));
                            float _864 = _848 * (((_859.w * 2.0) - 1.0) * 1.65999996662139892578125);
                            float _853 = _852 + _848;
                            _845 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _845) * 2.7128574848175048828125;
                            _848 *= 0.5;
                            _850 += _864;
                            _852 = _853;
                            _854 += 1.0;
                            continue;
                        }
                        float _868 = _841.z;
                        bool _869 = _868 > _543;
                        float _873 = fast::clamp(_850 / _852, 0.0, 1.0) * smoothstep(_869 ? PER_BATCH.vcCloudGenParams.y : 0.0, _869 ? _547 : _548, _868);
                        float3 _877;
                        float _882;
                        float _884;
                        _877 = float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * (_841 * PER_BATCH.vcEdgeNoiseScaleParams.xyz);
                        _882 = 0.0;
                        _884 = 0.0;
                        float3 _878;
                        float _881;
                        float _885;
                        float _883;
                        for (float _880 = 1.0, _886 = 0.0; _886 < 1.0; _877 = _878, _880 = _881, _882 = _883, _884 = _885, _886 += 1.0)
                        {
                            if (_517)
                            {
                                _883 = _882 + (_880 * abs(((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _877, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                            }
                            else
                            {
                                _883 = _882 + (_880 * (((VolCloudEdgeNoiseTex.sample(VolCloudTrilinearWrapSState, _877, level(0.0)).w * 2.0) - 1.0) * 1.65999996662139892578125));
                            }
                            _885 = _884 + _880;
                            _881 = _880 * 0.5;
                            _878 = (float3x3(float3(0.0, 0.800000011920928955078125, 0.60000002384185791015625), float3(-0.800000011920928955078125, 0.36000001430511474609375, -0.4799999892711639404296875), float3(-0.60000002384185791015625, -0.4799999892711639404296875, 0.63999998569488525390625)) * _877) * 2.3128573894500732421875;
                        }
                        float _914 = fast::clamp(_873 / PER_BATCH.vcEdgeTurbulenceParams.y, 0.0, 1.0);
                        _818 = _817;
                        _818.x = _817.x + ((PER_BATCH.vcCloudRenderParams.y * ((fast::clamp(_873 + (fast::clamp(_882 / _884, 0.0, 1.0) * (_515 ? ((_914 - 1.0) * PER_BATCH.vcEdgeTurbulenceParams.x) : (_914 * PER_BATCH.vcEdgeTurbulenceParams.x))), 0.0, 1.0) * _601) * PER_BATCH.vcDensityParams.x)) * (((_825 * powr(fast::clamp(_821 * _827, 0.0, 1.0), 2.0)) + _680) - _832));
                    }
                    _929 = _817;
                }
                else
                {
                    _929 = _654;
                }
                float _943 = PER_BATCH.vcCloudRenderParams.y * _603;
                float _945 = _468 + (_943 * _610);
                float _950 = PER_BATCH.vcCloudRenderParams.x * _603;
                float _953 = _950 * mix(PER_BATCH.vcMultiScatteringParams.y, 0.0, exp((-_929.y) * PER_BATCH.vcMultiScatteringParams.x));
                float3 _961 = ((((_288 * (_950 * exp(-_929.x))) + (_290 * _953)) + (_299 * _953)) + (_297 * (_950 * mix(PER_BATCH.vcMultiScatteringParams.y, 0.0, exp((-_929.z) * PER_BATCH.vcMultiScatteringParams.x))))) * (1.0 - exp((-_945) * PER_BATCH.vcCloudRenderParams.z));
                float _962 = precise::max(9.999999717180685365747194737196e-10, _943);
                float _965 = exp((-_962) * _610);
                _469 = _945;
                _474 = _473 * _965;
                _476 = _623 + (((((-_961) * _965) + _961) / float3(_962)) * _473);
            }
            else
            {
                _469 = _468;
                _474 = _473;
                _476 = _623;
            }
            _468 = _469;
            _471 = _472;
            _473 = _474;
            _475 = _476;
            _477 = _478;
            _479 = _480;
            continue;
        }
        else
        {
            _974 = _479;
            break;
        }
    }
    cloudDepthOutput.write(float4(((_413 == 0.0) ? 0.0 : (_373 * _409)) * PER_BATCH.PS_NearFarClipDist.w), uint2(gl_GlobalInvocationID.xy));
    cloudMinDepthColorOutput.write(_974, uint2(gl_GlobalInvocationID.xy));
    VolCloudColorOUT.write(float4(_475, _473), uint2(gl_GlobalInvocationID.xy));
}

