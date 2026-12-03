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

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float3 _0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[64];
    float2 _0_1SSSIndex_2_3;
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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
};

constant float _119 = {};
constant float3 _120 = {};
constant float4 _122 = {};

constant spvUnsafeArray<float, 4> _108 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _109 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _110 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _111 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _112 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
    float3 in_var_TEXCOORD4 [[user(locn5)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _145 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _147 = float(_145.x);
    float _149 = float(_145.y);
    float2 _150 = float2(_147, _149);
    float3 _156 = float3((float2(1.0) / _150) * precise::min(_147, _149), 1.0);
    float3x3 _157 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _160 = fast::normalize((in.in_var_TEXCOORD4 * _157) * _156);
    float2 _162 = in.in_var_TEXCOORD0.xy * _150;
    float2 _167 = abs(dfdx(_162)) + abs(dfdy(_162));
    float2 _179 = (float2(_160.xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z) / float2(_160.z * (-15.0));
    float2 _183 = in.in_var_TEXCOORD0.xy - (_179 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _189 = _183 + _179;
    float4 _199;
    float _202;
    float _204;
    float _204_copy;
    float _208;
    _199 = float4(_189, 0.0, log2(precise::max(_167.x, _167.y)));
    _202 = 0.933333337306976318359375;
    _204 = heightTex.sample(ssMaterialTrilinear, _189).x;
    _208 = heightTex.sample(ssMaterialTrilinear, _183).x;
    float4 _200;
    float _203;
    float _205;
    for (int _206 = 0; _206 < 15; _199 = _200, _202 = _203, _204_copy = _204, _204 = _205, _206++, _208 = _204_copy)
    {
        if (_204 >= _202)
        {
            break;
        }
        _203 = _202 - 0.066666670143604278564453125;
        float2 _216 = _199.xy + _179;
        _200 = float4(_216.x, _216.y, _199.z, _199.w);
        _205 = heightTex.sample(ssMaterialTrilinear, _216.xy, level(_199.w)).x;
    }
    float _223 = _202 + 0.066666670143604278564453125;
    float _224 = _202 - _204;
    float _225 = _223 - _208;
    float2 _226 = _179 * 15.0;
    float4 _232 = float4(_226, _226 + _183);
    float4 _234;
    _234 = _199;
    float4 _235;
    float _238;
    float _240;
    float _242;
    float _244;
    float _246;
    float _237 = _202;
    float _239 = _223;
    float _241 = _225;
    float _243 = _224;
    float _245 = 1.0;
    int _247 = 0;
    for (; _247 < 10; _234 = _235, _237 = _238, _239 = _240, _241 = _242, _243 = _244, _245 = _246, _247++)
    {
        if (abs(_245) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _260 = ((_239 * _243) - (_237 * _241)) / (_243 - _241);
        float2 _265 = (_232.xy * (-_260)) + _232.zw;
        _235 = float4(_265.x, _265.y, _234.z, _234.w);
        _246 = _260 - heightTex.sample(ssMaterialTrilinear, _265.xy, level(_234.w)).x;
        bool _273 = _246 < 0.0;
        _238 = _273 ? _260 : _237;
        _240 = _273 ? _239 : _260;
        _242 = _273 ? _241 : _246;
        _244 = _273 ? _246 : _243;
    }
    int2 _280 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_112[_280.y & 3][_280.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float2 _297 = float3(_234.xy, _119).xy;
    float4 _300 = normalsTex.sample(ssMaterialAnisoHigh, _297);
    float3 _301 = float3(_300.y, _300.x, _120.z);
    float2 _302 = _300.yx;
    _301.z = sqrt(fast::clamp(1.0 + dot(_302, -_302), 0.0, 1.0));
    float2 _346 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _157) * _156).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z;
    float4 _350 = heightTex.sample(ssMaterialTrilinear, _297);
    float4 _357 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 1.0)));
    float4 _365 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 0.875)));
    float4 _373 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 0.75)));
    float4 _381 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 0.625)));
    float4 _389 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 0.5)));
    float4 _397 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 0.375)));
    float4 _405 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 0.25)));
    float4 _413 = heightTex.sample(ssMaterialTrilinear, (_297 + (_346 * 0.125)));
    int _420 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _422 = (fast::normalize(_157 * _301) * 0.5) + float3(0.5);
    float4 _423 = float4(_422.x, _422.y, _422.z, float4(0.0).w);
    _423.w = 0.0;
    float3 _430 = fast::normalize(((_423.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _431 = abs(_430);
    float _432 = _431.z;
    float _434 = _431.y;
    float _436 = precise::max(_432, precise::max(_431.x, _434));
    float2 _445 = select(_431.xy, select(_431.xz, _431.yz, bool2(_434 < _436)), bool2(_432 < _436));
    float2 _451 = select(_445, _445.yx, bool2(_445.x < _445.y));
    float _452 = _451.x;
    float3 _468 = (((_430 / float3(_436)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_452, _451.y / _452, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _469 = float4(_468.x, _468.y, _468.z, _423.w);
    float3 _470 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _297).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _471 = float4(_470.x, _470.y, _470.z, float4(0.0).w);
    _471.w = 0.0;
    float4 _473;
    _473.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _297).x;
    float3 _474 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _482 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _474), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _474) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _474) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _483 = float4(_473.x, _482.x, _482.y, _482.z);
    float4 _502;
    float4 _503;
    float4 _504;
    if (_420 == 1)
    {
        float4 _499 = _471;
        _499.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _500 = _469;
        _500.w = 0.0;
        _502 = _499;
        _503 = float4(_483.x, _483.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _504 = _500;
    }
    else
    {
        float4 _494;
        if (_420 == 2)
        {
            float4 _493 = _483;
            _493.z = (fast::clamp((precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _357.x), _365.x), _373.x), _381.x), _389.x), _397.x), _405.x), _413.x) - _350.x) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _494 = _493;
        }
        else
        {
            _494 = _483;
        }
        _502 = _471;
        _503 = _494;
        _504 = _469;
    }
    float4 _510 = _504;
    _510.w = (float(_420) + (_504.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _510;
    out.out_var_SV_Target1 = _502;
    out.out_var_SV_Target2 = _503;
    return out;
}

