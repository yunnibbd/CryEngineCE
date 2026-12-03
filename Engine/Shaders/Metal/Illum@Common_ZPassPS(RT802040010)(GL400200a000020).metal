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

constant float3 _123 = {};
constant float4 _125 = {};

constant spvUnsafeArray<float, 4> _113 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _114 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _115 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _116 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _117 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
    float4 out_var_SV_Target3 [[color(3)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
    float3 in_var_TEXCOORD4 [[user(locn5)]];
    float3 in_var_TEXCOORD5 [[user(locn6)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    uint2 _149 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _151 = float(_149.x);
    float _153 = float(_149.y);
    float3 _160 = float3((float2(1.0) / float2(_151, _153)) * precise::min(_151, _153), 1.0);
    float3x3 _161 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _165 = -fast::normalize((in.in_var_TEXCOORD4 * _161) * _160);
    float _166 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _171;
    _171 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _174 = 0; _174 < 2; )
    {
        float2 _183 = normalsTex.sample(ssMaterialAnisoHigh, _171.xy).yx;
        _171 += (_165 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y * (heightTex.sample(ssMaterialTrilinear, _171.xy).x + _166)) - _171.z) * sqrt(fast::clamp(1.0 + dot(_183, -_183), 0.0, 1.0))));
        _174++;
        continue;
    }
    int2 _203 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_117[_203.y & 3][_203.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _223 = normalsTex.sample(ssMaterialAnisoHigh, _171.xy);
    float3 _224 = float3(_223.y, _223.x, _123.z);
    float2 _225 = _223.yx;
    _224.z = sqrt(fast::clamp(1.0 + dot(_225, -_225), 0.0, 1.0));
    float2 _269 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _161) * _160).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y;
    float4 _273 = heightTex.sample(ssMaterialTrilinear, _171.xy);
    float _274 = _273.x;
    float4 _280 = heightTex.sample(ssMaterialTrilinear, (_171.xy + (_269 * 1.0)));
    float4 _288 = heightTex.sample(ssMaterialTrilinear, (_171.xy + (_269 * 0.66600000858306884765625)));
    float4 _296 = heightTex.sample(ssMaterialTrilinear, (_171.xy + (_269 * 0.333000004291534423828125)));
    int _303 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _305 = (fast::normalize(_161 * _224) * 0.5) + float3(0.5);
    float4 _306 = float4(_305.x, _305.y, _305.z, float4(0.0).w);
    _306.w = 0.0;
    float3 _313 = fast::normalize(((_306.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _314 = abs(_313);
    float _315 = _314.z;
    float _317 = _314.y;
    float _319 = precise::max(_315, precise::max(_314.x, _317));
    float2 _328 = select(_314.xy, select(_314.xz, _314.yz, bool2(_317 < _319)), bool2(_315 < _319));
    float2 _334 = select(_328, _328.yx, bool2(_328.x < _328.y));
    float _335 = _334.x;
    float3 _351 = (((_313 / float3(_319)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_335, _334.y / _335, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _352 = float4(_351.x, _351.y, _351.z, _306.w);
    float3 _353 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _171.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _354 = float4(_353.x, _353.y, _353.z, float4(0.0).w);
    _354.w = 0.0;
    float4 _356;
    _356.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _171.xy).x;
    float3 _357 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _365 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _357), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _357) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _357) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _366 = float4(_356.x, _365.x, _365.y, _365.z);
    float4 _385;
    float4 _386;
    float4 _387;
    if (_303 == 1)
    {
        float4 _382 = _354;
        _382.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _383 = _352;
        _383.w = 0.0;
        _385 = _382;
        _386 = float4(_366.x, _366.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _387 = _383;
    }
    else
    {
        float4 _377;
        if (_303 == 2)
        {
            float4 _376 = _366;
            _376.z = (fast::clamp((precise::max(precise::max(precise::max(_274, _280.x), _288.x), _296.x) - _274) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _377 = _376;
        }
        else
        {
            _377 = _366;
        }
        _385 = _354;
        _386 = _377;
        _387 = _352;
    }
    float4 _393 = _387;
    _393.w = (float(_303) + (_387.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _405 = ((in.in_var_TEXCOORD5.xy / float2(in.in_var_TEXCOORD5.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _393;
    out.out_var_SV_Target1 = _385;
    out.out_var_SV_Target2 = _386;
    out_var_SV_Target3 = ((sqrt(abs(_405)) * select(float2(-1.0), float2(1.0), _405 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

