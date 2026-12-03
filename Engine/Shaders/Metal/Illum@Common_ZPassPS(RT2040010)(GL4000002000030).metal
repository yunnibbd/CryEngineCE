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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[48];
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

constant float3 _120 = {};
constant float4 _122 = {};

constant spvUnsafeArray<float, 4> _109 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _110 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _111 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _112 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _113 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Height2Tex [[texture(2)]], texture2d<float> Bump2Tex [[texture(3)]], texture2d<float> normalsFittingTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> BlendTex [[texture(6)]], texture2d<float> smoothness2Tex [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], texture2d<float> heightTex [[texture(9)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float3x3 _143 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float4 _161 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _167 = fast::clamp(powr((in.in_var_COLOR0.w * _161.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float3 _168 = -fast::normalize(in.in_var_TEXCOORD4 * _143);
    float _169 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _174;
    _174 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _177 = 0; _177 < 2; )
    {
        float2 _186 = normalsTex.sample(ssMaterialAnisoHigh, _174.xy).yx;
        float _191 = sqrt(fast::clamp(1.0 + dot(_186, -_186), 0.0, 1.0));
        float4 _195 = heightTex.sample(ssMaterialTrilinear, _174.xy);
        float _196 = _195.x;
        float2 _197 = _174.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float2 _202 = Bump2Tex.sample(ssMaterialAnisoHigh, _197).yx;
        _174 += (_168 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y * ((_196 + ((Height2Tex.sample(ssMaterialTrilinear, _197) - float4(_196)) * _167).x) + _169)) - _174.z) * (_191 + (_167 * (sqrt(fast::clamp(1.0 + dot(_202, -_202), 0.0, 1.0)) - _191)))));
        _177++;
        continue;
    }
    int2 _229 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_113[_229.y & 3][_229.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _249 = normalsTex.sample(ssMaterialAnisoHigh, _174.xy);
    float3 _250 = float3(_249.y, _249.x, _120.z);
    float2 _251 = _249.yx;
    _250.z = sqrt(fast::clamp(1.0 + dot(_251, -_251), 0.0, 1.0));
    float2 _259 = _174.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _262 = Bump2Tex.sample(ssMaterialAnisoHigh, _259);
    float3 _263 = float3(_262.y, _262.x, _120.z);
    float2 _264 = _262.yx;
    _263.z = sqrt(fast::clamp(1.0 + dot(_264, -_264), 0.0, 1.0));
    float3 _271 = float3(_167);
    float2 _323 = float2(fast::normalize(CBPerViewGlobal.CV_SunLightDir.xyz * _143).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y;
    float4 _327 = heightTex.sample(ssMaterialTrilinear, _174.xy);
    float _328 = _327.x;
    float4 _332 = Height2Tex.sample(ssMaterialTrilinear, _259);
    float _336 = _328 + (_167 * (_332.x - _328));
    float2 _338 = _174.xy + (_323 * 1.0);
    float4 _342 = heightTex.sample(ssMaterialTrilinear, _338);
    float _343 = _342.x;
    float4 _348 = Height2Tex.sample(ssMaterialTrilinear, (_338 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y));
    float2 _355 = _174.xy + (_323 * 0.66600000858306884765625);
    float4 _359 = heightTex.sample(ssMaterialTrilinear, _355);
    float _360 = _359.x;
    float4 _365 = Height2Tex.sample(ssMaterialTrilinear, (_355 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y));
    float2 _372 = _174.xy + (_323 * 0.333000004291534423828125);
    float4 _376 = heightTex.sample(ssMaterialTrilinear, _372);
    float _377 = _376.x;
    float4 _382 = Height2Tex.sample(ssMaterialTrilinear, (_372 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y));
    int _392 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _394 = (fast::normalize(_143 * mix(_250, _263, _271)) * 0.5) + float3(0.5);
    float4 _395 = float4(_394.x, _394.y, _394.z, float4(0.0).w);
    _395.w = 0.0;
    float3 _402 = fast::normalize(((_395.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _403 = abs(_402);
    float _404 = _403.z;
    float _406 = _403.y;
    float _408 = precise::max(_404, precise::max(_403.x, _406));
    float2 _417 = select(_403.xy, select(_403.xz, _403.yz, bool2(_406 < _408)), bool2(_404 < _408));
    float2 _423 = select(_417, _417.yx, bool2(_417.x < _417.y));
    float _424 = _423.x;
    float3 _440 = (((_402 / float3(_408)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_424, _423.y / _424, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _441 = float4(_440.x, _440.y, _440.z, _395.w);
    float3 _442 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, _174.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _259).xyz, _271) * PER_MATERIAL.MatDifColor.xyz);
    float4 _443 = float4(_442.x, _442.y, _442.z, float4(0.0).w);
    _443.w = 0.0;
    float4 _445;
    _445.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _174.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _259).x, _167);
    float3 _446 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _271));
    float3 _454 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _446), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _446) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _446) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _455 = float4(_445.x, _454.x, _454.y, _454.z);
    float4 _474;
    float4 _475;
    float4 _476;
    if (_392 == 1)
    {
        float4 _471 = _443;
        _471.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _472 = _441;
        _472.w = 0.0;
        _474 = _471;
        _475 = float4(_455.x, _455.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _476 = _472;
    }
    else
    {
        float4 _466;
        if (_392 == 2)
        {
            float4 _465 = _455;
            _465.z = (fast::clamp((precise::max(precise::max(precise::max(_336, _343 + (_167 * (_348.x - _343))), _360 + (_167 * (_365.x - _360))), _377 + (_167 * (_382.x - _377))) - _336) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _466 = _465;
        }
        else
        {
            _466 = _455;
        }
        _474 = _443;
        _475 = _466;
        _476 = _441;
    }
    float4 _482 = _476;
    _482.w = (float(_392) + (_476.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _482;
    out.out_var_SV_Target1 = _474;
    out.out_var_SV_Target2 = _475;
    return out;
}

