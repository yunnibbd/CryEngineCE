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

constant float3 _97 = {};

kernel void RenderCloudCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> VolCloudMiePhaseTex [[texture(0)]], texture3d<float> VolCloudShadow [[texture(1)]], texture3d<float> VolCloudDensity [[texture(2)]], texture2d<float> linearDepthBuffer [[texture(3)]], texture2d<float, access::write> VolCloudColorOUT [[texture(4)]], texture2d<float, access::write> cloudMinDepthColorOutput [[texture(5)]], texture2d<float, access::write> cloudDepthOutput [[texture(6)]], sampler VolCloudTrilinearClampSState [[sampler(0)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    float3 _113 = PER_BATCH.PS_WorldViewPos.xyz;
    float _166 = precise::max(PER_BATCH.g_WaterLevel.x, PER_BATCH.vcCloudRaymarchParams.w);
    int _171 = int(gl_GlobalInvocationID.x);
    int _172 = int(gl_GlobalInvocationID.y);
    float4 _176 = linearDepthBuffer.read(uint2(int3(_171, _172, 0).xy), 0);
    float2 _180 = float3(gl_GlobalInvocationID).xy;
    float2 _183 = (_180 + float2(0.5)) * PER_BATCH.ScreenSize.zw;
    float _185 = _183.x;
    float _187 = _183.y;
    float3 _195 = (PER_BATCH.FrustumTL.xyz * ((1.0 - _185) - _187)) + ((PER_BATCH.FrustumTR.xyz * _185) + (PER_BATCH.FrustumBL.xyz * _187));
    float3 _196 = fast::normalize(_195);
    float _197 = dot(_196, PER_BATCH.vcSunLightDirection.xyz);
    float _222 = 1.0 - (PER_BATCH.vcSunScatteringParams.z * _197);
    float3 _229 = (PER_BATCH.ShadeColorFromSun * float3(((VolCloudMiePhaseTex.sample(VolCloudTrilinearClampSState, float2((sqrt(1.0 - _197) * (1.57079637050628662109375 + (_197 * ((-0.21330098807811737060546875) + (_197 * (0.077980481088161468505859375 + (_197 * (-0.02164095081388950347900390625)))))))) * 0.3183099925518035888671875, 0.0), level(0.0)) * PER_BATCH.vcSunScatteringParams.x) * 0.07867820560932159423828125).xyz)) + (PER_BATCH.ShadeColorFromSun * (PER_BATCH.vcSunScatteringParams.y * ((1.0 - (PER_BATCH.vcSunScatteringParams.z * PER_BATCH.vcSunScatteringParams.z)) / ((12.5659999847412109375 * _222) * _222))));
    float3 _231 = PER_BATCH.ShadeColorFromSun * (PER_BATCH.vcSunScatteringParams.w * 0.079577498137950897216796875);
    float3 _238 = (((PER_BATCH.ShadeColorFromSun * fast::clamp(PER_BATCH.vcSunLightDirection.z, 0.0, 1.0)) + PER_BATCH.vcSkylightRayleighInScatter.xyz) * (PER_BATCH.vcGroundLightingParams.w * 0.079577498137950897216796875)) * PER_BATCH.vcGroundLightingParams.xyz;
    float3 _240 = PER_BATCH.vcSkylightRayleighInScatter.xyz * (PER_BATCH.vcSkylightRayleighInScatter.w * 0.079577498137950897216796875);
    float3 _242 = _113;
    _242.z = -PER_BATCH.vcCloudTilingParams.w;
    float3 _245 = (_195 * (PER_BATCH.PS_NearFarClipDist.x / PER_BATCH.PS_NearFarClipDist.y)) + _113;
    float2 _99 = float2(PER_BATCH.vcCloudGenParams.x, PER_BATCH.vcCloudGenParams.x + PER_BATCH.vcCloudGenParams.y);
    float2 _100;
    float2 _101;
    for (int _249 = 0; _249 < 2; _249++)
    {
        uint _255 = uint(_249);
        float _258 = PER_BATCH.vcCloudTilingParams.w + _99[_255];
        float3 _259 = _245 - _242;
        float _260 = dot(_259, _196);
        float _263 = dot(_259, _259) - (_258 * _258);
        float _265 = (_260 * _260) - _263;
        float _266 = sqrt(_265);
        float _267 = -_260;
        if (((_263 > 0.0) && (_260 > 0.0)) || (_265 < 0.0))
        {
            _100[_255] = 0.0;
            _101[_255] = 0.0;
        }
        else
        {
            _100[_255] = precise::max(0.0, _267 - _266);
            _101[_255] = precise::max(0.0, _267 + _266);
        }
    }
    float _311;
    float _312;
    if ((_100.x > 0.0) && (_101.x > 0.0))
    {
        _311 = _100.x;
        _312 = _100.y;
    }
    else
    {
        float _306;
        float _307;
        if (_101.x > 0.0)
        {
            _306 = _101.x;
            _307 = _101.y;
        }
        else
        {
            _306 = _100.y;
            _307 = _101.y;
        }
        _311 = _306;
        _312 = _307;
    }
    float _314 = dot(-PER_BATCH.vcCameraFrontVector.xyz, _196);
    float _315 = 1.0 / _314;
    float _317 = (_315 * _176.x) * PER_BATCH.PS_NearFarClipDist.y;
    float _318 = _315 * PER_BATCH.PS_NearFarClipDist.y;
    float _319 = _315 * PER_BATCH.PS_NearFarClipDist.x;
    float _321 = (_315 * _176.y) * PER_BATCH.PS_NearFarClipDist.y;
    float _323 = precise::min(PER_BATCH.vcCloudRaymarchParams.x, precise::max(_311, _312));
    float _325 = precise::max(precise::min(_311, _312), _319);
    float _329 = ((_323 - _325) > PER_BATCH.vcCloudRaymarchParams.y) ? (PER_BATCH.vcCloudRaymarchParams.y + _325) : _323;
    float _333 = ((_317 < _329) && (_318 > _317)) ? _317 : _329;
    float3 _335 = float4(0.0, 0.0, 1.0, _166).xyz;
    float _339 = (_166 - dot(_335, _245)) / dot(_335, _196);
    float _340 = _196.z;
    float _345 = (_340 >= 0.0) ? _333 : ((_339 >= 0.0) ? precise::min(_339, _333) : _333);
    float _350 = ((_245.z <= _166) && (_340 <= 0.0)) ? _345 : _325;
    float _352 = (_321 == _318) ? _345 : _321;
    float _354 = (_350 >= _345) ? 0.0 : PER_BATCH.vcCloudRaymarchParams.z;
    float _362 = fract(52.98291778564453125 * fract(dot(float2(uint2(_180)) + float2(PER_BATCH.vcCloudNoiseParams.w), float2(0.067110560834407806396484375, 0.005837149918079376220703125))));
    float _369 = (PER_BATCH.vcCloudAtmosphericParams.w * 0.0596848614513874053955078125) * (1.0 + (_197 * _197));
    float _373 = ((_354 > 0.0) && (_350 > _319)) ? 4.0 : 0.0;
    float _374 = _350 * 0.25;
    float3 _375 = _196 * _374;
    float3 _377;
    float _380;
    float3 _382;
    _377 = _113;
    _380 = 0.0;
    _382 = float3(0.0);
    for (float _384 = 0.0; _384 < _373; )
    {
        float _390 = _377.z + _375.z;
        float3 _378;
        _378.z = _390;
        float _395 = exp(_390 * (-0.00012500000593718141317367553710938)) * _374;
        float _381 = _380 + _395;
        _377 = _378;
        _380 = _381;
        _382 += ((exp(-(PER_BATCH.vcCloudAtmosphericParams.xyz * _381)) * 1.0) * (PER_BATCH.vcCloudAtmosphericParams.xyz * (_395 * _369)));
        _384 += 1.0;
        continue;
    }
    float _409;
    float3 _411;
    float4 _415;
    _409 = 1.0;
    _411 = _382;
    _415 = float4(0.0, 0.0, 0.0, 1.0);
    float _408;
    float _414;
    float _405;
    float _410;
    float3 _412;
    float4 _416;
    float4 _525;
    float _404 = 0.0;
    float _407 = _380;
    float _413 = 0.0;
    for (;;)
    {
        if (_413 < _354)
        {
            float _421 = _345 - _350;
            float _423 = 1.0 / (_354 - 1.0);
            float _428 = (_421 * powr(fast::clamp((_413 + _362) * _423, 0.0, 1.0), 2.0)) + _350;
            if (_352 >= _428)
            {
                _416 = float4(_411, _409);
            }
            else
            {
                _416 = _415;
            }
            if (_409 < 0.00999999977648258209228515625)
            {
                _525 = _416;
                break;
            }
            int3 _446 = int4(_171, _172, int(_413), 0).xyz;
            float4 _448 = VolCloudDensity.read(uint3(_446), 0);
            float _449 = _448.x;
            _414 = _413 + 1.0;
            float _456 = ((_421 * powr(fast::clamp((_414 + _362) * _423, 0.0, 1.0), 2.0)) + _350) - _428;
            float _461 = exp((length(((_196 * _428) + _113) - _242) - PER_BATCH.vcCloudTilingParams.w) * (-0.00012500000593718141317367553710938)) * _456;
            _408 = _407 + _461;
            float3 _469 = _411 + ((exp(-(PER_BATCH.vcCloudAtmosphericParams.xyz * _408)) * _409) * (PER_BATCH.vcCloudAtmosphericParams.xyz * (_461 * _369)));
            if (_449 > 0.0)
            {
                float4 _480 = VolCloudShadow.read(uint3(_446), 0);
                float _494 = PER_BATCH.vcCloudRenderParams.y * _449;
                float _496 = _404 + (_494 * _456);
                float _501 = PER_BATCH.vcCloudRenderParams.x * _449;
                float _504 = _501 * mix(PER_BATCH.vcMultiScatteringParams.y, 0.0, exp((-_480.y) * PER_BATCH.vcMultiScatteringParams.x));
                float3 _512 = ((((_229 * (_501 * exp(-_480.x))) + (_231 * _504)) + (_240 * _504)) + (_238 * (_501 * mix(PER_BATCH.vcMultiScatteringParams.y, 0.0, exp((-_480.z) * PER_BATCH.vcMultiScatteringParams.x))))) * (1.0 - exp((-_496) * PER_BATCH.vcCloudRenderParams.z));
                float _513 = precise::max(9.999999717180685365747194737196e-10, _494);
                float _516 = exp((-_513) * _456);
                _405 = _496;
                _410 = _409 * _516;
                _412 = _469 + (((((-_512) * _516) + _512) / float3(_513)) * _409);
            }
            else
            {
                _405 = _404;
                _410 = _409;
                _412 = _469;
            }
            _404 = _405;
            _407 = _408;
            _409 = _410;
            _411 = _412;
            _413 = _414;
            _415 = _416;
            continue;
        }
        else
        {
            _525 = _415;
            break;
        }
    }
    cloudDepthOutput.write(float4(((_354 == 0.0) ? 0.0 : (_314 * _350)) * PER_BATCH.PS_NearFarClipDist.w), uint2(gl_GlobalInvocationID.xy));
    cloudMinDepthColorOutput.write(_525, uint2(gl_GlobalInvocationID.xy));
    VolCloudColorOUT.write(float4(_411, _409), uint2(gl_GlobalInvocationID.xy));
}

