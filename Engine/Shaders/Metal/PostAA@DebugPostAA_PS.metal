#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vDebugParams;
    float4 PS_ScreenSize;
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

struct DebugPostAA_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment DebugPostAA_PS_out DebugPostAA_PS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> PostAA_Dbg [[texture(0)]], sampler PostAA_DbgSampler [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    DebugPostAA_PS_out out = {};
    float2 _59 = fast::clamp(PER_BATCH.vDebugParams.xy, float2(0.0), PER_BATCH.PS_ScreenSize.xy);
    float2 _80 = gl_FragCoord.xy - (_59 - (PER_BATCH.PS_ScreenSize.xy * 0.25));
    bool2 _81 = _80 > float2(0.0);
    float2 _82 = PER_BATCH.PS_ScreenSize.xy * 0.5;
    bool2 _83 = _80 < _82;
    float2 _85 = float2(bool2(_81.x && _83.x, _81.y && _83.y));
    bool2 _86 = _80 >= float2(0.0);
    bool2 _87 = _80 < float2(1.0);
    bool2 _88 = bool2(_86.x && _87.x, _86.y && _87.y);
    bool2 _90 = _80 >= (_82 - float2(1.0));
    bool2 _91 = bool2(_90.x && _83.x, _90.y && _83.y);
    bool2 _92 = bool2(_88.x || _91.x, _88.y || _91.y);
    float2 _93 = _80.yx;
    bool2 _94 = _93 > float2(0.0);
    bool2 _95 = bool2(_92.x && _94.x, _92.y && _94.y);
    bool2 _98 = _93 < (PER_BATCH.PS_ScreenSize.yx * 0.5);
    float2 _100 = float2(bool2(_95.x && _98.x, _95.y && _98.y));
    float4 _104 = PostAA_Dbg.sample(PostAA_DbgSampler, (((((gl_FragCoord.xy - _59) * (1.0 / PER_BATCH.vDebugParams.w)) + _59) * PER_BATCH.PS_ScreenSize.zw) * 2.0));
    float2 _122 = PER_BATCH.PS_ScreenSize.xy * float2(0.0500000007450580596923828125, (0.0500000007450580596923828125 * PER_BATCH.PS_ScreenSize.x) / PER_BATCH.PS_ScreenSize.y);
    bool2 _123 = _80 < _122;
    float2 _125 = float2(bool2(_81.x && _123.x, _81.y && _123.y));
    float4 _161;
    if (precise::min(_125.x, _125.y) != 0.0)
    {
        _161 = float4(1.0 - step(length(float2(_80.x / _122.x, _80.y / _122.y) - float2(0.5 + ((0.5 * (CBPerViewGlobal.CV_ProjMatr[0u].z - CBPerViewGlobal.CV_ProjMatrUnjittered[0u].z)) * PER_BATCH.PS_ScreenSize.x), 0.5 + ((0.5 * (CBPerViewGlobal.CV_ProjMatr[1u].z - CBPerViewGlobal.CV_ProjMatrUnjittered[1u].z)) * PER_BATCH.PS_ScreenSize.y))), 0.0500000007450580596923828125));
    }
    else
    {
        _161 = precise::max(mix(PostAA_Dbg.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0), _104, float4(precise::min(_85.x, _85.y))), float4(precise::max(_100.x, _100.y)));
    }
    out.out_var_SV_Target0 = _161;
    return out;
}

