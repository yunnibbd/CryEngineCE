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

constant float _116 = {};
constant float3 _117 = {};

constant spvUnsafeArray<float, 4> _107 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _108 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _109 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _110 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _111 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texture2d<float> heightTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _138 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _140 = float(_138.x);
    float _142 = float(_138.y);
    float2 _143 = float2(_140, _142);
    float3x3 _150 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _153 = fast::normalize((in.in_var_TEXCOORD4 * _150) * float3((float2(1.0) / _143) * precise::min(_140, _142), 1.0));
    float2 _155 = in.in_var_TEXCOORD0.xy * _143;
    float2 _160 = abs(dfdx(_155)) + abs(dfdy(_155));
    float2 _172 = (float2(_153.xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z) / float2(_153.z * (-15.0));
    float2 _176 = in.in_var_TEXCOORD0.xy - (_172 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _182 = _176 + _172;
    float4 _192;
    float _195;
    float _197;
    float _197_copy;
    float _201;
    _192 = float4(_182, 0.0, log2(precise::max(_160.x, _160.y)));
    _195 = 0.933333337306976318359375;
    _197 = heightTex.sample(ssMaterialTrilinear, _182).x;
    _201 = heightTex.sample(ssMaterialTrilinear, _176).x;
    float4 _193;
    float _196;
    float _198;
    for (int _199 = 0; _199 < 15; _192 = _193, _195 = _196, _197_copy = _197, _197 = _198, _199++, _201 = _197_copy)
    {
        if (_197 >= _195)
        {
            break;
        }
        _196 = _195 - 0.066666670143604278564453125;
        float2 _209 = _192.xy + _172;
        _193 = float4(_209.x, _209.y, _192.z, _192.w);
        _198 = heightTex.sample(ssMaterialTrilinear, _209.xy, level(_192.w)).x;
    }
    float _216 = _195 + 0.066666670143604278564453125;
    float _217 = _195 - _197;
    float _218 = _216 - _201;
    float2 _219 = _172 * 15.0;
    float4 _225 = float4(_219, _219 + _176);
    float4 _227;
    _227 = _192;
    float4 _228;
    float _231;
    float _233;
    float _235;
    float _237;
    float _239;
    float _230 = _195;
    float _232 = _216;
    float _234 = _218;
    float _236 = _217;
    float _238 = 1.0;
    int _240 = 0;
    for (; _240 < 10; _227 = _228, _230 = _231, _232 = _233, _234 = _235, _236 = _237, _238 = _239, _240++)
    {
        if (abs(_238) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _253 = ((_232 * _236) - (_230 * _234)) / (_236 - _234);
        float2 _258 = (_225.xy * (-_253)) + _225.zw;
        _228 = float4(_258.x, _258.y, _227.z, _227.w);
        _239 = _253 - heightTex.sample(ssMaterialTrilinear, _258.xy, level(_227.w)).x;
        bool _266 = _239 < 0.0;
        _231 = _266 ? _253 : _230;
        _233 = _266 ? _232 : _253;
        _235 = _266 ? _234 : _239;
        _237 = _266 ? _239 : _236;
    }
    int2 _273 = int2(gl_FragCoord.xy);
    int _274 = _273.y;
    int _276 = _273.x;
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_111[_274 & 3][_276 & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float2 _290 = float3(_227.xy, _116).xy;
    float4 _293 = normalsTex.sample(ssMaterialAnisoHigh, _290);
    float3 _294 = float3(_293.y, _293.x, _117.z);
    float2 _295 = _293.yx;
    _294.z = sqrt(fast::clamp(1.0 + dot(_295, -_295), 0.0, 1.0));
    float3 _335 = fast::normalize(_150 * _294) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _342 = (_335.xy * rsqrt((8.0 * _335.z) + 8.0)) + float2(0.5);
    bool _345 = (_276 & 1) == (_274 & 1);
    float3 _346 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _290).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float3 _354 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _346), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _346) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _346) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _358 = select(_354.xz, _354.xy, bool2(_345));
    float4 _359 = float4(_358.x, _358.y, float4(0.0).z, float4(0.0).w);
    _359.z = _345 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _290).x) : _342.x;
    _359.w = _345 ? dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _342.y;
    out.out_var_SV_Target0 = _359;
    return out;
}

