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

fragment SSDO_Sampling_PS_out SSDO_Sampling_PS(SSDO_Sampling_PS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBSSDO& CBSSDO [[buffer(1)]], texture2d<float> SSDOSamp_LinZ [[texture(0)]], texture2d<float> SSDOSamp_Norms [[texture(1)]], sampler SSDOSamp_depthSS [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    SSDO_Sampling_PS_out out = {};
    float4 _105 = SSDOSamp_LinZ.read(uint2(int3(int2(in.in_var_TEXCOORD0.xy * CBSSDO.cbSSDO.screenSize.xy), 0).xy), 0);
    float _106 = _105.x;
    if (_106 == 1.0)
    {
        discard_fragment();
    }
    float3 _122 = (float3((in.in_var_TEXCOORD0.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _106) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float _134;
    if ((int(gl_FragCoord.x) & 1) != 0)
    {
        _134 = CBSSDO.cbSSDO.ssdoParams.w * 0.5;
    }
    else
    {
        _134 = CBSSDO.cbSSDO.ssdoParams.w;
    }
    float _143;
    if ((int(gl_FragCoord.y) & 1) != 0)
    {
        _143 = _134 * 0.5;
    }
    else
    {
        _143 = _134;
    }
    float2 _147 = float2(_106);
    float2 _151 = float2(CBSSDO.cbSSDO.ssdoParams.z);
    float2 _152 = float2(_143);
    float2 _153 = fast::clamp((CBSSDO.cbSSDO.ssdoParams.xy * 0.1500000059604644775390625) / _147, _151, _152);
    float2 _155 = fast::clamp(CBSSDO.cbSSDO.ssdoParams.xy / _147, _151, _152);
    float _159 = 6.283100128173828125 * dot(fract((gl_FragCoord.xy * 0.25).xy), float2(1.0, 0.25));
    float _160 = sin(_159);
    float _161 = cos(_159);
    float2x2 _165 = float2x2(float2(_161, _160), float2(-_160, _161));
    float3 _192 = fast::normalize((float4(fast::normalize((SSDOSamp_Norms.sample(SSDOSamp_depthSS, (gl_FragCoord.xy * CBSSDO.cbSSDO.screenSize.zw).xy).xyz * 2.0) - float3(1.0)), 0.0) * CBPerViewGlobal.CV_ViewMatr).xyz) * float3(1.0, -1.0, -1.0);
    float2 _193 = _153.xy;
    float2 _195 = in.in_var_TEXCOORD0.xy + ((_165 * float2(-0.14000000059604644775390625, -0.0199999995529651641845703125)) * _193);
    float2 _197 = in.in_var_TEXCOORD0.xy + ((_165 * float2(-0.039999999105930328369140625, 0.23999999463558197021484375)) * _193);
    float2 _199 = in.in_var_TEXCOORD0.xy + ((_165 * float2(0.36000001430511474609375, 0.07999999821186065673828125)) * _193);
    float2 _201 = in.in_var_TEXCOORD0.xy + ((_165 * float2(0.2599999904632568359375, -0.4000000059604644775390625)) * _193);
    float4 _233 = float4(SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_195, 0.0, 0.0).xy, level(0.0)).x, SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_197, 0.0, 0.0).xy, level(0.0)).x, SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_199, 0.0, 0.0).xy, level(0.0)).x, SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_201, 0.0, 0.0).xy, level(0.0)).x) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float3 _266 = (float3((_195.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _233.x) - _122;
    float3 _267 = (float3((_197.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _233.y) - _122;
    float3 _268 = (float3((_199.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _233.z) - _122;
    float3 _269 = (float3((_201.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _233.w) - _122;
    float3 _275 = fast::normalize(_266);
    float3 _276 = fast::normalize(_267);
    float3 _277 = fast::normalize(_268);
    float3 _278 = fast::normalize(_269);
    float _284 = ((_153.x * _106) * CBSSDO.cbSSDO.viewSpaceParams.x) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float _287 = ((1.5707499980926513671875 * _284) * _284) * 0.25;
    float4 _297 = (fast::clamp(float4(dot(_192, _275), dot(_192, _276), dot(_192, _277), dot(_192, _278)), float4(0.0), float4(1.0)) * _287) / (float4(dot(_266, _266), dot(_267, _267), dot(_268, _268), dot(_269, _269)) + float4(_287));
    float3 _309 = (((_275 * _297.x) + (_276 * _297.y)) + (_277 * _297.z)) + (_278 * _297.w);
    float4 _310 = float4(_309.x, _309.y, _309.z, float4(0.0).w);
    float2 _311 = float2(_155.x, _155.y);
    float2 _313 = in.in_var_TEXCOORD0.xy + ((_165 * float2(-0.439999997615814208984375, -0.3400000035762786865234375)) * _311);
    float2 _315 = in.in_var_TEXCOORD0.xy + ((_165 * float2(-0.519999980926513671875, 0.4000000059604644775390625)) * _311);
    float2 _317 = in.in_var_TEXCOORD0.xy + ((_165 * float2(0.300000011920928955078125, 0.680000007152557373046875)) * _311);
    float2 _319 = in.in_var_TEXCOORD0.xy + ((_165 * float2(0.839999973773956298828125, -0.319999992847442626953125)) * _311);
    float4 _351 = float4(SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_313, 0.0, 0.0).xy, level(0.0)).x, SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_315, 0.0, 0.0).xy, level(0.0)).x, SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_317, 0.0, 0.0).xy, level(0.0)).x, SSDOSamp_LinZ.sample(SSDOSamp_depthSS, float4(_319, 0.0, 0.0).xy, level(0.0)).x) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float3 _384 = (float3((_313.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _351.x) - _122;
    float3 _385 = (float3((_315.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _351.y) - _122;
    float3 _386 = (float3((_317.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _351.z) - _122;
    float3 _387 = (float3((_319.xy * CBSSDO.cbSSDO.viewSpaceParams.xy) + CBSSDO.cbSSDO.viewSpaceParams.zw, 1.0) * _351.w) - _122;
    float3 _393 = fast::normalize(_384);
    float3 _394 = fast::normalize(_385);
    float3 _395 = fast::normalize(_386);
    float3 _396 = fast::normalize(_387);
    float _400 = ((_155.x * _106) * CBSSDO.cbSSDO.viewSpaceParams.x) * CBSSDO.cbSSDO.nearFarClipDist.y;
    float _403 = ((7.8537502288818359375 * _400) * _400) * 0.25;
    float4 _413 = (fast::clamp(float4(dot(_192, _393), dot(_192, _394), dot(_192, _395), dot(_192, _396)), float4(0.0), float4(1.0)) * _403) / (float4(dot(_384, _384), dot(_385, _385), dot(_386, _386), dot(_387, _387)) + float4(_403));
    _310.w = dot(_297, float4(1.0)) + dot(_413, float4(1.0));
    float4 _438 = float4((_310.xyz + ((((_393 * _413.x) + (_394 * _413.y)) + (_395 * _413.z)) + (_396 * _413.w))).xyz * float3(1.0, -1.0, -1.0), 0.0) * CBPerViewGlobal.CV_InvViewMatr;
    float4 _440 = float4(_438.x, _438.y, _438.z, _310.w) * 0.1500000059604644775390625;
    float3 _443 = (_440.xyz * 0.5) + float3(0.5);
    float4 _444 = float4(_443.x, _443.y, _443.z, float4(0.0).w);
    _444.w = _440.w;
    out.out_var_SV_Target0 = _444;
    return out;
}

