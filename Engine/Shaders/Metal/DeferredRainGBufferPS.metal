#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_RainVolumeParams;
    float4 PS_NearFarClipDist;
    float4 g_RainColorMultipliers;
    float4 PS_ScreenSize;
    float4 g_fWaterLevel;
    float4 g_RainPuddleParams1;
    float4 g_RainPuddleParams0;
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

constant float4 _106 = {};

struct DeferredRainGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct DeferredRainGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredRainGBufferPS_out DeferredRainGBufferPS(DeferredRainGBufferPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<uint> drStencilTex [[texture(0)]], texture2d<float> drSceneSpecularTex [[texture(1)]], texture2d<float> drPuddleMaskTex [[texture(2)]], texture2d<float> drSceneDiffuseTex [[texture(3)]], texture2d<float> drRainRipplesTex [[texture(4)]], texture2d<float> normalsFittingTex [[texture(5)]], texture2d<float> drSceneNormalTex [[texture(6)]], texture2d<float> drLinearDepthTex [[texture(7)]], sampler drTrilinearWrapSampler [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler drPointWrapSampler [[sampler(2)]], sampler drBilinearWrapSampler [[sampler(3)]], float4 gl_FragCoord [[position]])
{
    DeferredRainGBufferPS_out out = {};
    float4 _121 = drLinearDepthTex.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * PER_BATCH.PS_ScreenSize.xy), 0).xy), 0);
    float _122 = _121.x;
    float3 _132 = float4(float2(int2(gl_FragCoord.xy)) * _122, _122, 1.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float4 _136 = drSceneNormalTex.sample(drPointWrapSampler, in.in_var_TEXCOORD0.xy, level(0.0));
    float4 _140 = drSceneDiffuseTex.sample(drPointWrapSampler, in.in_var_TEXCOORD0.xy, level(0.0));
    float4 _144 = drSceneSpecularTex.sample(drPointWrapSampler, in.in_var_TEXCOORD0.xy, level(0.0));
    float _146 = _136.w * 3.99609375;
    int _148 = int(floor(_146));
    float3 _152 = fast::normalize((_136.xyz * 2.0) - float3(1.0));
    float3 _153 = _140.xyz;
    float _159 = (_144.z * 2.007874011993408203125) - 1.0;
    float _162 = (_144.w * 2.007874011993408203125) - 1.0;
    float3 _163 = float3(_144.y, _159, _162);
    float3 _168;
    if (!(_148 == 0))
    {
        _168 = float3(_163.x, float2(0.0).x, float2(0.0).y);
    }
    else
    {
        _168 = _163;
    }
    float3 _177 = float3(_168.x + (1.401999950408935546875 * _168.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _168), _168.x + (1.77199995517730712890625 * _168.y));
    float _179 = _144.x;
    float _180 = _140.w;
    bool _182 = _148 == 1;
    float3 _194;
    if (_182)
    {
        float _185 = fract(_146);
        float3 _192 = float3(_185 + (1.401999950408935546875 * _162), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), float3(_185, _159, _162)), _185 + (1.77199995517730712890625 * _159));
        _194 = _192 * _192;
    }
    else
    {
        _194 = float3(0.0);
    }
    bool _195 = _148 == 2;
    float _199;
    if (_195)
    {
        _199 = fast::clamp(_159, 0.0, 1.0);
    }
    else
    {
        _199 = 0.0;
    }
    float2 _204 = _132.xy;
    float4 _207 = drPuddleMaskTex.sample(drTrilinearWrapSampler, (_204 * 0.100000001490116119384765625));
    float _209 = precise::max(PER_BATCH.g_RainPuddleParams1.x, _207.x);
    float3 _216 = (PER_BATCH.g_RainVolumeParams.xyz - _132) * PER_BATCH.g_RainVolumeParams.w;
    float _234 = (fast::clamp(fast::clamp(1.0 + dot(_216, -_216), 0.0, 1.0), 0.0, 1.0) * fast::clamp(10.0 + (PER_BATCH.g_RainColorMultipliers.w * _122), 0.0, 1.0)) * fast::clamp(_132.z - (PER_BATCH.g_fWaterLevel.x - 0.5), 0.0, 1.0);
    float _242 = PER_BATCH.g_RainPuddleParams0.z * fast::clamp((_152.z * 5.0) - 4.0, 0.0, 1.0);
    float _246 = fast::clamp(_242 * ((_209 * 0.5) + 0.5), 0.0, 1.0);
    float2 _254 = (in.in_var_TEXCOORD0.xy / CBPerViewGlobal.CV_HPosScale.xy) * CBPerViewGlobal.CV_ScreenSize.xy;
    if ((_234 < 0.001000000047497451305389404296875) || (_242 < 0.001000000047497451305389404296875))
    {
        discard_fragment();
    }
    float _278 = (fast::clamp((_209 * 16.0) - 4.0, 0.0, 1.0) * _234) * (1.0 - float(int((drStencilTex.read(uint2(int3(int(_254.x), int(_254.y), 0).xy), 0).y & 128u) == 0u)));
    float2 _295 = mix(_152.xy, (drRainRipplesTex.sample(drBilinearWrapSampler, (_204 + PER_BATCH.g_RainPuddleParams0.xy)).yx * PER_BATCH.g_RainPuddleParams0.z) * PER_BATCH.g_RainPuddleParams1.y, float2(fast::clamp(_242 * _278, 0.0, 1.0)));
    float _299 = fast::clamp((0.5 - _179) * 3.3333332538604736328125, 0.0, 1.0);
    float _305 = _246 * _234;
    float3 _313 = (float3(_295.x, _295.y, _152.z) * 0.5) + float3(0.5);
    float4 _314 = float4(_313.x, _313.y, _313.z, float4(0.0).w);
    _314.w = 0.0;
    float3 _321 = fast::normalize(((_314.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _322 = abs(_321);
    float _323 = _322.z;
    float _325 = _322.y;
    float _327 = precise::max(_323, precise::max(_322.x, _325));
    float2 _336 = select(_322.xy, select(_322.xz, _322.yz, bool2(_325 < _327)), bool2(_323 < _327));
    float2 _342 = select(_336, _336.yx, bool2(_336.x < _336.y));
    _342.y = _342.y / _342.x;
    float4 _352 = normalsFittingTex.sample(ssPointClamp, _342);
    float3 _358 = (((_321 / float3(_327)).xyz * _352.w).xyz * 0.5) + float3(0.5);
    float4 _359 = float4(_358.x, _358.y, _358.z, _314.w);
    float3 _360 = sqrt((_153 * _153) * mix(1.0, mix(1.0, 0.20000000298023223876953125, fast::clamp(_299 * PER_BATCH.g_RainPuddleParams0.w, 0.0, 1.0)), _305));
    float4 _361 = float4(_360.x, _360.y, _360.z, float4(0.0).w);
    _361.w = 0.0;
    float4 _363;
    _363.x = mix(mix(_179, mix(0.85000002384185791015625, 0.60000002384185791015625, _299), _305), 0.930000007152557373046875, _278 * _246);
    float3 _364 = sqrt(_177 * _177);
    float3 _372 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _364), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _364) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _364) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _373 = float4(_363.x, _372.x, _372.y, _372.z);
    float4 _398;
    float4 _399;
    float4 _400;
    if (_182)
    {
        float4 _386 = _361;
        _386.w = (fract(_180 * 3.99609375) > 0.00999999977648258209228515625) ? _180 : 0.0;
        float3 _387 = sqrt(_194);
        float _388 = dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _387);
        float3 _395 = float3(_388, (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _387) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _387) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
        float4 _396 = _359;
        _396.w = _388;
        _398 = float4(_373.x, _373.y, _395.y, _395.z);
        _399 = _386;
        _400 = _396;
    }
    else
    {
        float4 _382;
        if (_195)
        {
            float4 _381 = _373;
            _381.z = (_199 * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _382 = _381;
        }
        else
        {
            _382 = _373;
        }
        _398 = _382;
        _399 = _361;
        _400 = _359;
    }
    float4 _406 = _400;
    _406.w = (float(_148) + (_400.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _406;
    out.out_var_SV_Target1 = _398;
    out.out_var_SV_Target2 = _399;
    return out;
}

