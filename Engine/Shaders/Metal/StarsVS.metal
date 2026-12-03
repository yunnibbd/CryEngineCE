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

struct type_PER_BATCH
{
    float3 SkyDome_NightMoonTexGenUp;
    float4 SkyDome_StarSize;
    float4 vfHeightDensityRampParams;
    float4 vfScatteringParams;
    float4 vfGlobalEnvProbeParams0;
    float3 SkyDome_NightMoonTexGenRight;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 SkyDome_NightMoonDirSize;
    float4 vfDistributionParams;
    float4 vfSamplingParams;
    float3 vfColGradDelta;
    float4 irreg_kernel_2d[8];
    float4 vfRampParams;
    float4 vfColGradRadial;
    float4 vfGlobalEnvProbeParams1;
    float4 vfColGradParams;
    float4 vfHeightDensityParams;
    float3 vfColGradBase;
    float4 vfDistanceParams;
    float4 vfParams;
    float4 vfScatteringSecondaryColor;
    float4 vfSunDir;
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

constant spvUnsafeArray<float2, 8> _88 = spvUnsafeArray<float2, 8>({ float2(0.897907793521881103515625, -0.3476085364818572998046875), float2(0.55029928684234619140625, 0.2735866606235504150390625), float2(0.823885977268218994140625, 0.09885306656360626220703125), float2(0.9227390289306640625, -0.12210886180400848388671875), float2(0.800630152225494384765625, -0.0889568030834197998046875), float2(0.71167337894439697265625, 0.15886442363262176513671875), float2(0.870537817478179931640625, 0.085484556853771209716796875), float2(0.95602238178253173828125, -0.0581145398318767547607421875) });
constant spvUnsafeArray<float2, 6> _89 = spvUnsafeArray<float2, 6>({ float2(1.0), float2(-1.0, 1.0), float2(1.0, -1.0), float2(1.0, -1.0), float2(-1.0, 1.0), float2(-1.0) });
constant spvUnsafeArray<float2, 6> _90 = spvUnsafeArray<float2, 6>({ float2(1.0, 0.0), float2(0.0), float2(1.0), float2(1.0), float2(0.0), float2(0.0, 1.0) });

struct StarsVS_out
{
    float2 out_var_TEXCOORD [[user(locn0)]];
    float4 out_var_COLOR [[user(locn1)]];
    float4 gl_Position [[position]];
};

struct StarsVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_COLOR [[attribute(2)]];
};

vertex StarsVS_out StarsVS(StarsVS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], uint gl_VertexIndex [[vertex_id]])
{
    StarsVS_out out = {};
    float4 _103 = in.in_var_POSITION * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float _104 = _103.w;
    float4 _105 = _103;
    _105.z = _104;
    float2 _111 = fract(in.in_var_POSITION.xy * 256.0);
    float _121 = fract(_111.x + ((_111.y + 1.0) * PER_BATCH.SkyDome_StarSize.w)) * 8.0;
    int _123 = int(_121);
    float _133 = (_88[_123].x + (fract(_121) * _88[_123].y)) * powr(5.0, ((-7.940000057220458984375) - (in.in_var_COLOR.w * (-7.940000057220458984375))) * 0.4000000059604644775390625);
    uint _140 = gl_VertexIndex % 6u;
    float2 _160 = abs((fast::clamp((float2(dot(PER_BATCH.SkyDome_NightMoonTexGenRight, in.in_var_POSITION.xyz), dot(PER_BATCH.SkyDome_NightMoonTexGenUp, in.in_var_POSITION.xyz)) * PER_BATCH.SkyDome_NightMoonDirSize.w) + float2(0.5), float2(0.0), float2(1.0)) * 2.0) - float2(1.0));
    float2 _161 = _160 * _160;
    float2 _169 = _105.xy + (((_89[_140] * PER_BATCH.SkyDome_StarSize.xy) * step(1.0, _161.x + _161.y)) * _104);
    out.gl_Position = float4(_169.x, _169.y, _105.z, _105.w);
    out.out_var_TEXCOORD = _90[_140];
    out.out_var_COLOR = float4(in.in_var_COLOR.zyx * _133, _133);
    return out;
}

