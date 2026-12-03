#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

struct SSDOConstants
{
    float4 screenSize;
    float4 nearFarClipDist;
    float4 viewSpaceParams;
    float4 ssdoParams;
    float4 hmaoParams;
};

struct type_CBSSDO
{
    SSDOConstants cbSSDO;
};

struct SSDO_Sampling_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SSDO_Sampling_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment SSDO_Sampling_PS_out SSDO_Sampling_PS(SSDO_Sampling_PS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBSSDO& CBSSDO [[buffer(1)]], texture2d<float> SSDOSamp_LinZ [[texture(0)]], texture2d<float> SSDOSamp_LinZSc [[texture(1)]], texture2d<float> SSDOSamp_Norms [[texture(2)]], texture2d<float> SSDOSamp_HMAODepth [[texture(3)]], texture2d<float> SSDOSamp_HMAO [[texture(4)]], sampler SSDOSamp_depthSS [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    SSDO_Sampling_PS_out out = {};
    float4 _114 = SSDOSamp_LinZ.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * CBSSDO.cbSSDO.screenSize.xy), 0).xy), 0);
    float _115 = _114.x;
    if (_115 == 1.0)
    {
        discard_fragment();
    }
    float3 _131 = (float3((in.in_var_TEXCOORD0.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _115) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float _143;
    if ((int(gl_FragCoord.x) & 1) != 0)
    {
        _143 = CBSSDO.cbSSDO.ssdoParams.w * 0.5;
    }
    else
    {
        _143 = CBSSDO.cbSSDO.ssdoParams.w;
    }
    float _152;
    if ((int(gl_FragCoord.y) & 1) != 0)
    {
        _152 = _143 * 0.5;
    }
    else
    {
        _152 = _143;
    }
    float2 _156 = float2(_115);
    float2 _160 = float2(CBSSDO.cbSSDO.ssdoParams.z);
    float2 _161 = float2(_152);
    float2 _162 = fast::clamp((CBSSDO.cbSSDO.ssdoParams.xy * 0.1500000059604644775390625) / _156, _160, _161);
    float2 _164 = fast::clamp(CBSSDO.cbSSDO.ssdoParams.xy / _156, _160, _161);
    float _168 = 6.283100128173828125 * dot(fract((gl_FragCoord.xy * 0.25).xy), float2(1.0, 0.25));
    float _169 = sin(_168);
    float _170 = cos(_168);
    float2x2 _174 = float2x2(float2(_170, _169), float2(-_169, _170));
    float3 _201 = fast::normalize((float4(fast::normalize((SSDOSamp_Norms.sample(SSDOSamp_depthSS, (gl_FragCoord.xy * CBSSDO.cbSSDO.screenSize.zw).xy).xyz * 2.0) - float3(1.0)), 0.0) * CBPerViewGlobal.CV_ViewMatr).xyz) * float3(1.0, -1.0, -1.0);
    float2 _202 = _162.xy;
    float2 _204 = in.in_var_TEXCOORD0.xy + ((_174 * float2(-0.14000000059604644775390625, -0.0199999995529651641845703125)) * _202);
    float2 _206 = in.in_var_TEXCOORD0.xy + ((_174 * float2(-0.039999999105930328369140625, 0.23999999463558197021484375)) * _202);
    float2 _208 = in.in_var_TEXCOORD0.xy + ((_174 * float2(0.36000001430511474609375, 0.07999999821186065673828125)) * _202);
    float2 _210 = in.in_var_TEXCOORD0.xy + ((_174 * float2(0.2599999904632568359375, -0.4000000059604644775390625)) * _202);
    float4 _243 = (float4(SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_204, 0.0, 0.0).xy, level(0.0)).w, SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_206, 0.0, 0.0).xy, level(0.0)).w, SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_208, 0.0, 0.0).xy, level(0.0)).w, SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_210, 0.0, 0.0).xy, level(0.0)).w) + float4(1.0000000116860974230803549289703e-07)) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float3 _276 = (float3((_204.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _243.x) - _131;
    float3 _277 = (float3((_206.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _243.y) - _131;
    float3 _278 = (float3((_208.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _243.z) - _131;
    float3 _279 = (float3((_210.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _243.w) - _131;
    float3 _285 = fast::normalize(_276);
    float3 _286 = fast::normalize(_277);
    float3 _287 = fast::normalize(_278);
    float3 _288 = fast::normalize(_279);
    float _294 = ((_162.x * _115) * CBSSDO.cbSSDO.viewSpaceParams.x) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float _297 = ((1.5707499980926513671875 * _294) * _294) * 0.25;
    float4 _307 = (fast::clamp(float4(dot(_201, _285), dot(_201, _286), dot(_201, _287), dot(_201, _288)), float4(0.0), float4(1.0)) * _297) / (float4(dot(_276, _276), dot(_277, _277), dot(_278, _278), dot(_279, _279)) + float4(_297));
    float3 _319 = (((_285 * _307.x) + (_286 * _307.y)) + (_287 * _307.z)) + (_288 * _307.w);
    float4 _320 = float4(_319.x, _319.y, _319.z, float4(0.0).w);
    float2 _321 = float2(_164.x, _164.y);
    float2 _323 = in.in_var_TEXCOORD0.xy + ((_174 * float2(-0.439999997615814208984375, -0.3400000035762786865234375)) * _321);
    float2 _325 = in.in_var_TEXCOORD0.xy + ((_174 * float2(-0.519999980926513671875, 0.4000000059604644775390625)) * _321);
    float2 _327 = in.in_var_TEXCOORD0.xy + ((_174 * float2(0.300000011920928955078125, 0.680000007152557373046875)) * _321);
    float2 _329 = in.in_var_TEXCOORD0.xy + ((_174 * float2(0.839999973773956298828125, -0.319999992847442626953125)) * _321);
    float4 _362 = (float4(SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_323, 0.0, 0.0).xy, level(0.0)).w, SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_325, 0.0, 0.0).xy, level(0.0)).w, SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_327, 0.0, 0.0).xy, level(0.0)).w, SSDOSamp_LinZSc.sample(SSDOSamp_depthSS, float4(_329, 0.0, 0.0).xy, level(0.0)).w) + float4(1.0000000116860974230803549289703e-07)) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float3 _395 = (float3((_323.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _362.x) - _131;
    float3 _396 = (float3((_325.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _362.y) - _131;
    float3 _397 = (float3((_327.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _362.z) - _131;
    float3 _398 = (float3((_329.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _362.w) - _131;
    float3 _404 = fast::normalize(_395);
    float3 _405 = fast::normalize(_396);
    float3 _406 = fast::normalize(_397);
    float3 _407 = fast::normalize(_398);
    float _411 = ((_164.x * _115) * CBSSDO.cbSSDO.viewSpaceParams.x) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float _414 = ((7.8537502288818359375 * _411) * _411) * 0.25;
    float4 _424 = (fast::clamp(float4(dot(_201, _404), dot(_201, _405), dot(_201, _406), dot(_201, _407)), float4(0.0), float4(1.0)) * _414) / (float4(dot(_395, _395), dot(_396, _396), dot(_397, _397), dot(_398, _398)) + float4(_414));
    _320.w = dot(_307, float4(1.0)) + dot(_424, float4(1.0));
    float4 _449 = float4((_320.xyz + ((((_404 * _424.x) + (_405 * _424.y)) + (_406 * _424.z)) + (_407 * _424.w))).xyz * float3(1.0, -1.0, -1.0), 0.0) * CBPerViewGlobal.CV_InvViewMatr;
    float4 _451 = float4(_449.x, _449.y, _449.z, _320.w) * 0.1500000059604644775390625;
    float2 _458 = (gl_FragCoord.xy * CBSSDO.cbSSDO.hmaoParams.z) * CBSSDO.cbSSDO.hmaoParams.xy;
    float4 _475 = float4(_115);
    float4 _479 = float4(1.0) / (abs(SSDOSamp_HMAODepth.gather(SSDOSamp_depthSS, _458, int2(0), component::x) - _475) + float4(9.9999997473787516355514526367188e-06));
    float4 _483 = float4(1.0) / (abs(SSDOSamp_HMAODepth.gather(SSDOSamp_depthSS, _458, int2(0), component::y) - _475) + float4(9.9999997473787516355514526367188e-06));
    float _490 = (dot(SSDOSamp_HMAO.gather(SSDOSamp_depthSS, _458, int2(0), component::x), _479) + dot(SSDOSamp_HMAO.gather(SSDOSamp_depthSS, _458, int2(0), component::y), _483)) / (dot(_479, float4(1.0)) + dot(_483, float4(1.0)));
    float3 _501 = (_451.xyz * 0.5) + float3(0.5);
    float4 _502 = float4(_501.x, _501.y, _501.z, float4(0.0).w);
    _502.w = 1.0 - (fast::clamp(1.0 - _451.w, 0.0, 1.0) * (0.699999988079071044921875 + ((0.300000011920928955078125 * _490) * _490)));
    out.out_var_SV_Target0 = _502;
    return out;
}

