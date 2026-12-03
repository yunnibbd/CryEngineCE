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
    float _0EmittanceMapGamma_1_2_3;
    char _m4_pad[64];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _121 = {};
constant float4 _123 = {};

constant spvUnsafeArray<float, 4> _111 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _112 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _113 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _114 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _115 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Bump2Tex [[texture(2)]], texture2d<float> normalsFittingTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> BlendTex [[texture(5)]], texture2d<float> smoothness2Tex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    float4 _154 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _160 = fast::clamp(powr((in.in_var_COLOR0.w * _154.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    int2 _164 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_115[_164.y & 3][_164.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _183 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _184 = float3(_183.y, _183.x, _121.z);
    float2 _185 = _183.yx;
    _184.z = sqrt(fast::clamp(1.0 + dot(_185, -_185), 0.0, 1.0));
    float2 _193 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _196 = Bump2Tex.sample(ssMaterialAnisoHigh, _193);
    float3 _197 = float3(_196.y, _196.x, _121.z);
    float2 _198 = _196.yx;
    _197.z = sqrt(fast::clamp(1.0 + dot(_198, -_198), 0.0, 1.0));
    float3 _205 = float3(_160);
    int _251 = int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _253 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * mix(_184, _197, _205)) * 0.5) + float3(0.5);
    float4 _254 = float4(_253.x, _253.y, _253.z, float4(0.0).w);
    _254.w = 0.0;
    float3 _261 = fast::normalize(((_254.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _262 = abs(_261);
    float _263 = _262.z;
    float _265 = _262.y;
    float _267 = precise::max(_263, precise::max(_262.x, _265));
    float2 _276 = select(_262.xy, select(_262.xz, _262.yz, bool2(_265 < _267)), bool2(_263 < _267));
    float2 _282 = select(_276, _276.yx, bool2(_276.x < _276.y));
    float _283 = _282.x;
    float3 _299 = (((_261 / float3(_267)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_283, _282.y / _283, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _300 = float4(_299.x, _299.y, _299.z, _254.w);
    float3 _301 = sqrt((mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _193).xyz, _205) * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _302 = float4(_301.x, _301.y, _301.z, float4(0.0).w);
    _302.w = 0.0;
    float4 _304;
    _304.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _193).x, _160);
    float3 _305 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _205));
    float3 _313 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _305), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _305) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _305) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _314 = float4(_304.x, _313.x, _313.y, _313.z);
    float4 _331;
    float4 _332;
    float4 _333;
    if (_251 == 1)
    {
        float4 _328 = _302;
        _328.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _329 = _300;
        _329.w = 0.0;
        _331 = _328;
        _332 = float4(_314.x, _314.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _333 = _329;
    }
    else
    {
        float4 _323;
        if (_251 == 2)
        {
            float4 _322 = _314;
            _322.z = 0.4980392158031463623046875;
            _323 = _322;
        }
        else
        {
            _323 = _314;
        }
        _331 = _302;
        _332 = _323;
        _333 = _300;
    }
    float4 _339 = _333;
    _339.w = (float(_251) + (_333.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _351 = ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _339;
    out.out_var_SV_Target1 = _331;
    out.out_var_SV_Target2 = _332;
    out_var_SV_Target3 = ((sqrt(abs(_351)) * select(float2(-1.0), float2(1.0), _351 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

