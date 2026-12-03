#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

constant float3 _91 = {};
constant float4 _93 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Bump2Tex [[texture(2)]], texture2d<float> normalsFittingTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> BlendTex [[texture(5)]], texture2d<float> smoothness2Tex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    float4 _123 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _129 = fast::clamp(powr((in.in_var_COLOR0.w * _123.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float4 _133 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _134 = float3(_133.y, _133.x, _91.z);
    float2 _135 = _133.yx;
    _134.z = sqrt(fast::clamp(1.0 + dot(_135, -_135), 0.0, 1.0));
    float2 _143 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _146 = Bump2Tex.sample(ssMaterialAnisoHigh, _143);
    float3 _147 = float3(_146.y, _146.x, _91.z);
    float2 _148 = _146.yx;
    _147.z = sqrt(fast::clamp(1.0 + dot(_148, -_148), 0.0, 1.0));
    float3 _155 = float3(_129);
    int _201 = int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _203 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * mix(_134, _147, _155)) * 0.5) + float3(0.5);
    float4 _204 = float4(_203.x, _203.y, _203.z, float4(0.0).w);
    _204.w = 0.0;
    float3 _211 = fast::normalize(((_204.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _212 = abs(_211);
    float _213 = _212.z;
    float _215 = _212.y;
    float _217 = precise::max(_213, precise::max(_212.x, _215));
    float2 _226 = select(_212.xy, select(_212.xz, _212.yz, bool2(_215 < _217)), bool2(_213 < _217));
    float2 _232 = select(_226, _226.yx, bool2(_226.x < _226.y));
    float _233 = _232.x;
    float3 _249 = (((_211 / float3(_217)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_233, _232.y / _233, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _250 = float4(_249.x, _249.y, _249.z, _204.w);
    float3 _251 = sqrt((mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _143).xyz, _155) * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _252 = float4(_251.x, _251.y, _251.z, float4(0.0).w);
    _252.w = 0.0;
    float4 _254;
    _254.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _143).x, _129);
    float3 _255 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _155));
    float3 _263 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _255), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _255) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _255) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _264 = float4(_254.x, _263.x, _263.y, _263.z);
    float4 _281;
    float4 _282;
    float4 _283;
    if (_201 == 1)
    {
        float4 _278 = _252;
        _278.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _279 = _250;
        _279.w = 0.0;
        _281 = _278;
        _282 = float4(_264.x, _264.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _283 = _279;
    }
    else
    {
        float4 _273;
        if (_201 == 2)
        {
            float4 _272 = _264;
            _272.z = 0.4980392158031463623046875;
            _273 = _272;
        }
        else
        {
            _273 = _264;
        }
        _281 = _252;
        _282 = _273;
        _283 = _250;
    }
    float4 _289 = _283;
    _289.w = (float(_201) + (_283.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _302 = ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _289;
    out.out_var_SV_Target1 = _281;
    out.out_var_SV_Target2 = _282;
    out_var_SV_Target3 = ((sqrt(abs(_302)) * select(float2(-1.0), float2(1.0), _302 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

