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

constant float3 _115 = {};

constant spvUnsafeArray<float, 4> _106 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _107 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _108 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _109 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _110 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Height2Tex [[texture(2)]], texture2d<float> Bump2Tex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> BlendTex [[texture(5)]], texture2d<float> smoothness2Tex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], texture2d<float> heightTex [[texture(8)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float3x3 _134 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float4 _152 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _158 = fast::clamp(powr((in.in_var_COLOR0.w * _152.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float3 _159 = -fast::normalize(in.in_var_TEXCOORD4 * _134);
    float _160 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _165;
    _165 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _168 = 0; _168 < 2; )
    {
        float2 _177 = normalsTex.sample(ssMaterialAnisoHigh, _165.xy).yx;
        float _182 = sqrt(fast::clamp(1.0 + dot(_177, -_177), 0.0, 1.0));
        float4 _186 = heightTex.sample(ssMaterialTrilinear, _165.xy);
        float _187 = _186.x;
        float2 _188 = _165.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float2 _193 = Bump2Tex.sample(ssMaterialAnisoHigh, _188).yx;
        _165 += (_159 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y * ((_187 + ((Height2Tex.sample(ssMaterialTrilinear, _188) - float4(_187)) * _158).x) + _160)) - _165.z) * (_182 + (_158 * (sqrt(fast::clamp(1.0 + dot(_193, -_193), 0.0, 1.0)) - _182)))));
        _168++;
        continue;
    }
    int2 _220 = int2(gl_FragCoord.xy);
    int _221 = _220.y;
    int _223 = _220.x;
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_110[_221 & 3][_223 & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _240 = normalsTex.sample(ssMaterialAnisoHigh, _165.xy);
    float3 _241 = float3(_240.y, _240.x, _115.z);
    float2 _242 = _240.yx;
    _241.z = sqrt(fast::clamp(1.0 + dot(_242, -_242), 0.0, 1.0));
    float2 _250 = _165.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _253 = Bump2Tex.sample(ssMaterialAnisoHigh, _250);
    float3 _254 = float3(_253.y, _253.x, _115.z);
    float2 _255 = _253.yx;
    _254.z = sqrt(fast::clamp(1.0 + dot(_255, -_255), 0.0, 1.0));
    float3 _262 = float3(_158);
    float3 _311 = fast::normalize(_134 * mix(_241, _254, _262)) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _318 = (_311.xy * rsqrt((8.0 * _311.z) + 8.0)) + float2(0.5);
    bool _321 = (_223 & 1) == (_221 & 1);
    float3 _322 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, _165.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _250).xyz, _262) * PER_MATERIAL.MatDifColor.xyz);
    float3 _330 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _322), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _322) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _322) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _334 = select(_330.xz, _330.xy, bool2(_321));
    float4 _335 = float4(_334.x, _334.y, float4(0.0).z, float4(0.0).w);
    _335.z = _321 ? mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _165.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _250).x, _158) : _318.x;
    _335.w = _321 ? dot(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _262), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _318.y;
    out.out_var_SV_Target0 = _335;
    return out;
}

