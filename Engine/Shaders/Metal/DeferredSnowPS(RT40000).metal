#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_SnowVolumeParams;
    float4 g_SnowMultipliers;
    float4 PS_NearFarClipDist;
    float4 PS_ScreenSize;
    float4 g_fWaterLevel;
};

struct type_CBPerViewGlobal
{
    float4x4 CV_ViewProjZeroMatr;
    float4 CV_AnimGenParams;
    float4x4 CV_ViewProjMatr;
    float4x4 CV_ViewProjNearestMatr;
    float4x4 CV_InvViewProj;
    float4x4 CV_PrevViewProjMatr;
    float4x4 CV_PrevViewProjNearestMatr;
    float3x4 CV_ScreenToWorldBasis;
    float4 CV_TessInfo;
    float4 CV_WorldViewPosition;
    float4 CV_CameraRightVector;
    float4 CV_CameraFrontVector;
    float4 CV_CameraUpVector;
    float4 CV_ScreenSize;
    float4 CV_HPosScale;
    float4 CV_ProjRatio;
    float4 CV_NearestScaled;
    float4 CV_NearFarClipDist;
    float4 CV_SunLightDir;
    float4 CV_SunColor;
    float4 CV_SkyColor;
    float4 CV_FogColor;
    float4 CV_TerrainInfo;
    float4 CV_DecalZFightingRemedy;
    float4x4 CV_FrustumPlaneEquation;
    float4 CV_WindGridOffset;
    float4x4 CV_ViewMatr;
    float4x4 CV_InvViewMatr;
    float4x4 CV_ProjMatr;
    float4x4 CV_ProjMatrUnjittered;
};

constant float _127 = {};
constant float4 _128 = {};

struct DeferredSnowPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
    float4 out_var_SV_Target3 [[color(3)]];
};

struct DeferredSnowPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredSnowPS_out DeferredSnowPS(DeferredSnowPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> depthTex [[texture(0)]], texture2d<float> sceneNormalTex [[texture(1)]], texture3d<float> volumeNoiseTex [[texture(2)]], texture2d<float> normalsFittingTex [[texture(3)]], texture2d<float> sceneDiffuseTex [[texture(4)]], texture2d<float> snowDerivativesTex [[texture(5)]], texture2d<float> frostBubblesBumpTex [[texture(6)]], texture2d<float> snowSpatterTex [[texture(7)]], texture2d<float> snowFrostBumpTex [[texture(8)]], texture2d<float> sceneSpecularTex [[texture(9)]], sampler pointClampSampler [[sampler(0)]], sampler bilinearWrapSampler [[sampler(1)]], sampler ssPointClamp [[sampler(2)]], sampler trilinearWrapSampler [[sampler(3)]], float4 gl_FragCoord [[position]])
{
    DeferredSnowPS_out out = {};
    float4 _136 = sceneDiffuseTex.sample(pointClampSampler, in.in_var_TEXCOORD0.xy);
    float4 _140 = sceneNormalTex.sample(pointClampSampler, in.in_var_TEXCOORD0.xy);
    float4 _144 = sceneSpecularTex.sample(pointClampSampler, in.in_var_TEXCOORD0.xy);
    float4 _155 = depthTex.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _156 = _155.x;
    float3 _166 = float4(float2(int2(gl_FragCoord.xy)) * _156, _156, 1.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float _177 = _140.w * 3.99609375;
    int _179 = int(floor(_177));
    float3 _183 = fast::normalize((_140.xyz * 2.0) - float3(1.0));
    float3 _184 = _136.xyz;
    float _190 = (_144.z * 2.007874011993408203125) - 1.0;
    float _193 = (_144.w * 2.007874011993408203125) - 1.0;
    float3 _194 = float3(_144.y, _190, _193);
    float3 _199;
    if (!(_179 == 0))
    {
        _199 = float3(_194.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _199 = _194;
    }
    float3 _208 = float3(_199.x + (1.401999950408935546875 * _199.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _199), _199.x + (1.77199995517730712890625 * _199.y));
    float _211 = _136.w;
    bool _213 = _179 == 1;
    float3 _225;
    if (_213)
    {
        float _216 = fract(_177);
        float3 _223 = float3(_216 + (1.401999950408935546875 * _193), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), float3(_216, _190, _193)), _216 + (1.77199995517730712890625 * _190));
        _225 = _223 * _223;
    }
    else
    {
        _225 = float3(0.0);
    }
    bool _226 = _179 == 2;
    float _230;
    if (_226)
    {
        _230 = fast::clamp(_190, 0.0, 1.0);
    }
    else
    {
        _230 = 0.0;
    }
    float3 _233 = fast::clamp(abs(_183) - float3(0.25), float3(0.0), float3(1.0));
    float3 _234 = dfdx(_166);
    float3 _235 = dfdy(_166);
    float3 _236 = cross(_235, _183);
    float _238 = dot(_234, _236);
    float3 _239 = _166 * 1.7000000476837158203125;
    float _247 = _233.z;
    float _259 = _233.x;
    float _272 = _233.y;
    float2 _278 = ((float2((((snowDerivativesTex.sample(trilinearWrapSampler, _239.xy) * 2.0) - float4(1.0)) * _247).xy) + float2((((snowDerivativesTex.sample(trilinearWrapSampler, _239.yz) * 2.0) - float4(1.0)) * _259).xy)) + float2((((snowDerivativesTex.sample(trilinearWrapSampler, _239.zx) * 2.0) - float4(1.0)) * _272).xy)) * 8.0;
    float3 _292 = (_183 * abs(_238)) - (((_236 * dot(_278, _234.xy)) + (cross(_183, _234) * dot(_278, _235.xy))) * float(int(sign(_238))));
    float3 _303 = (PER_BATCH.g_SnowVolumeParams.xyz - _166) * PER_BATCH.g_SnowVolumeParams.w;
    float _315 = fast::clamp(((_166.z - PER_BATCH.g_fWaterLevel.x) + 0.125) * 4.0, 0.0, 1.0);
    float _317 = fast::clamp(fast::clamp(1.0 + dot(_303, -_303), 0.0, 1.0), 0.0, 1.0) * (_315 * _315);
    float3 _318 = _166 * 10.0;
    float _341 = ((snowSpatterTex.sample(trilinearWrapSampler, _318.yz).x * _259) + (snowSpatterTex.sample(trilinearWrapSampler, _318.zx).x * _272)) + (snowSpatterTex.sample(trilinearWrapSampler, _318.xy).x * _247);
    float3 _349 = _166 * 0.5;
    float4 _354 = volumeNoiseTex.sample(trilinearWrapSampler, (_349 * 0.25), level(0.0));
    float _355 = _354.w;
    float _365 = _355 * (volumeNoiseTex.sample(trilinearWrapSampler, ((_349 * 0.5) + float3(_355)), level(0.0)).w * 2.0);
    float _380 = fast::clamp(((_365 * (volumeNoiseTex.sample(trilinearWrapSampler, ((_349 * 1.25) + float3(_365 - (((_341 * 0.100000001490116119384765625) * fast::clamp(1.0 - (PER_BATCH.g_SnowMultipliers.x * 0.100000001490116119384765625), 0.0, 1.0)) * _365))), level(0.0)).w * 4.0)) * 0.5) - 0.125, 0.0, 1.0);
    float3 _385 = (_166 * 2.5) + float2(_380 * 0.00999999977648258209228515625).xyx;
    float _413 = precise::min(10.0, PER_BATCH.g_SnowMultipliers.x) * _317;
    float3 _429 = (fast::normalize(float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w) - _166) * fast::clamp((dot(fast::normalize((((snowFrostBumpTex.sample(trilinearWrapSampler, _385.yz) * _259) + (snowFrostBumpTex.sample(trilinearWrapSampler, _385.zx) * _272)) + (snowFrostBumpTex.sample(trilinearWrapSampler, _385.xy) * _247)).xyz).xyz, float3(0.3300000131130218505859375)) * 2.0) - 1.0, 0.0, 1.0)) * 0.25;
    float3 _430 = _385 * 2.0;
    float2 _433 = _430.yz;
    float2 _435 = _429.yz;
    float2 _442 = _430.zx;
    float2 _444 = _429.zx;
    float2 _451 = _430.xy;
    float2 _453 = _429.xy;
    float3 _517 = powr(((float3((frostBubblesBumpTex.sample(bilinearWrapSampler, ((_433 + float2(0.25, 0.0)) + _435)).w + frostBubblesBumpTex.sample(bilinearWrapSampler, (_433 + (float2(0.0, 0.1500000059604644775390625) + (_435 * 2.0)))).w) + frostBubblesBumpTex.sample(bilinearWrapSampler, (_433 + (float2(0.3499999940395355224609375, 0.75) + (_435 * 3.0)))).w, (frostBubblesBumpTex.sample(bilinearWrapSampler, ((_442 + float2(0.25, 0.0)) + _444)).w + frostBubblesBumpTex.sample(bilinearWrapSampler, (_442 + (float2(0.0, 0.1500000059604644775390625) + (_444 * 2.0)))).w) + frostBubblesBumpTex.sample(bilinearWrapSampler, (_442 + (float2(0.3499999940395355224609375, 0.75) + (_444 * 3.0)))).w, (frostBubblesBumpTex.sample(bilinearWrapSampler, ((_451 + float2(0.25, 0.0)) + _453)).w + frostBubblesBumpTex.sample(bilinearWrapSampler, (_451 + (float2(0.0, 0.1500000059604644775390625) + (_453 * 2.0)))).w) + frostBubblesBumpTex.sample(bilinearWrapSampler, (_451 + (float2(0.3499999940395355224609375, 0.75) + (_453 * 3.0)))).w) * _233) * _380) * fast::clamp(PER_BATCH.g_SnowMultipliers.y * _317, 0.0, 1.0), float3(precise::max(0.5, (2.0 - precise::min(1.0, PER_BATCH.g_SnowMultipliers.y)) * _317)));
    float2 _521 = fast::clamp(float2(_127, dot(_517, float3(1.0))) - float2(0.25), float2(0.0), float2(1.0));
    float _526 = fast::clamp(_380 - fast::clamp(1.0 - (_413 * 0.100000001490116119384765625), 0.0, 1.0), 0.0, 1.0);
    float2 _530 = _521 * select(float2(1.0), float2(20.0), (_521 * 0.333000004291534423828125) > float2(0.20000000298023223876953125));
    float _533 = fast::clamp(1.0 - (0.4000000059604644775390625 * _526), 0.0, 1.0);
    float _534 = _183.z;
    float _539 = _521.y;
    float _543 = fast::clamp(((PER_BATCH.g_SnowMultipliers.z * _534) * _380) * _317, 0.0, 1.0);
    float _546 = fast::clamp((powr(_534, precise::max(9.9999999747524270787835121154785e-07, 10.0 / precise::max(9.9999999747524270787835121154785e-07, _413))) - 0.20000000298023223876953125) * 10.0, 0.0, 1.0) * fast::clamp(_526 * 8.0, 0.0, 1.0);
    float4 _547 = float4(_539, _533, _543, _546);
    float _552 = _539 + (_543 * fast::clamp(dot(_184, float3(1.0)) * 1.5, 0.0, 1.0));
    _547.x = _552;
    float3 _555 = float3(_546);
    float _562 = _530.y;
    float3 _570 = (mix(_183, _292 / float3(length(_292) + 9.9999999747524270787835121154785e-07), _555) * 0.5) + float3(0.5);
    float4 _571 = float4(_570.x, _570.y, _570.z, _140.w);
    _571.w = 0.0;
    float3 _578 = fast::normalize(((_571.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _579 = abs(_578);
    float _580 = _579.z;
    float _582 = _579.y;
    float _584 = precise::max(_580, precise::max(_579.x, _582));
    float2 _593 = select(_579.xy, select(_579.xz, _579.yz, bool2(_582 < _584)), bool2(_580 < _584));
    float2 _599 = select(_593, _593.yx, bool2(_593.x < _593.y));
    float _600 = _599.x;
    float3 _616 = (((_578 / float3(_584)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_600, _599.y / _600, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _617 = float4(_616.x, _616.y, _616.z, _571.w);
    float3 _618 = sqrt(mix(_184 * _184, float3(_533), _555) + float3(_552));
    float4 _619 = float4(_618.x, _618.y, _618.z, _136.w);
    _619.w = 0.0;
    float4 _621;
    _621.x = mix(_144.x, _341 * 0.4000000059604644775390625, _546) + _562;
    float3 _622 = sqrt(mix(_208 * _208, float3(_341 * 0.15686275064945220947265625), _555) + float3(_562));
    float3 _630 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _622), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _622) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _622) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _631 = float4(_621.x, _630.x, _630.y, _630.z);
    float4 _656;
    float4 _657;
    float4 _658;
    if (_213)
    {
        float4 _644 = _619;
        _644.w = (fract(_211 * 3.99609375) > 0.00999999977648258209228515625) ? _211 : 0.0;
        float3 _645 = sqrt(_225);
        float _646 = dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _645);
        float3 _653 = float3(_646, (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _645) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _645) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
        float4 _654 = _617;
        _654.w = _646;
        _656 = float4(_631.x, _631.y, _653.y, _653.z);
        _657 = _644;
        _658 = _654;
    }
    else
    {
        float4 _640;
        if (_226)
        {
            float4 _639 = _631;
            _639.z = (_230 * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _640 = _639;
        }
        else
        {
            _640 = _631;
        }
        _656 = _640;
        _657 = _619;
        _658 = _617;
    }
    float4 _664 = _658;
    _664.w = (float(_179) + (_658.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _664;
    out.out_var_SV_Target1 = _657;
    out.out_var_SV_Target2 = _656;
    out.out_var_SV_Target3 = _547;
    return out;
}

