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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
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

constant float3 _81 = {};
constant float4 _83 = {};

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
    float3 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float3x3 _102 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _105 = -fast::normalize(in.in_var_TEXCOORD4 * _102);
    float _106 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _111;
    _111 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _114 = 0; _114 < 2; )
    {
        float2 _123 = normalsTex.sample(ssMaterialAnisoHigh, _111.xy).yx;
        _111 += (_105 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y * (heightTex.sample(ssMaterialTrilinear, _111.xy).x + _106)) - _111.z) * sqrt(fast::clamp(1.0 + dot(_123, -_123), 0.0, 1.0))));
        _114++;
        continue;
    }
    float4 _144 = normalsTex.sample(ssMaterialAnisoHigh, _111.xy);
    float3 _145 = float3(_144.y, _144.x, _81.z);
    float2 _146 = _144.yx;
    _145.z = sqrt(fast::clamp(1.0 + dot(_146, -_146), 0.0, 1.0));
    float2 _187 = float2(fast::normalize(CBPerViewGlobal.CV_SunLightDir.xyz * _102).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y;
    float4 _191 = heightTex.sample(ssMaterialTrilinear, _111.xy);
    float _192 = _191.x;
    float4 _198 = heightTex.sample(ssMaterialTrilinear, (_111.xy + (_187 * 1.0)));
    float4 _206 = heightTex.sample(ssMaterialTrilinear, (_111.xy + (_187 * 0.66600000858306884765625)));
    float4 _214 = heightTex.sample(ssMaterialTrilinear, (_111.xy + (_187 * 0.333000004291534423828125)));
    int _221 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _223 = (fast::normalize(_102 * _145) * 0.5) + float3(0.5);
    float4 _224 = float4(_223.x, _223.y, _223.z, float4(0.0).w);
    _224.w = 0.0;
    float3 _231 = fast::normalize(((_224.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _232 = abs(_231);
    float _233 = _232.z;
    float _235 = _232.y;
    float _237 = precise::max(_233, precise::max(_232.x, _235));
    float2 _246 = select(_232.xy, select(_232.xz, _232.yz, bool2(_235 < _237)), bool2(_233 < _237));
    float2 _252 = select(_246, _246.yx, bool2(_246.x < _246.y));
    float _253 = _252.x;
    float3 _269 = (((_231 / float3(_237)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_253, _252.y / _253, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _270 = float4(_269.x, _269.y, _269.z, _224.w);
    float3 _271 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, _111.xy).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _272 = float4(_271.x, _271.y, _271.z, float4(0.0).w);
    _272.w = 0.0;
    float4 _274;
    _274.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _111.xy).x;
    float3 _275 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _283 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _275), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _275) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _275) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _284 = float4(_274.x, _283.x, _283.y, _283.z);
    float4 _303;
    float4 _304;
    float4 _305;
    if (_221 == 1)
    {
        float4 _300 = _272;
        _300.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _301 = _270;
        _301.w = 0.0;
        _303 = _300;
        _304 = float4(_284.x, _284.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _305 = _301;
    }
    else
    {
        float4 _295;
        if (_221 == 2)
        {
            float4 _294 = _284;
            _294.z = (fast::clamp((precise::max(precise::max(precise::max(_192, _198.x), _206.x), _214.x) - _192) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _295 = _294;
        }
        else
        {
            _295 = _284;
        }
        _303 = _272;
        _304 = _295;
        _305 = _270;
    }
    float4 _311 = _305;
    _311.w = (float(_221) + (_305.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _311;
    out.out_var_SV_Target1 = _303;
    out.out_var_SV_Target2 = _304;
    return out;
}

