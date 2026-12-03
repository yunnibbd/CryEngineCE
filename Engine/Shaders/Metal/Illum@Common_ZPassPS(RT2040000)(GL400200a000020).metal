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

constant float3 _85 = {};
constant float4 _87 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _108 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _110 = float(_108.x);
    float _112 = float(_108.y);
    float3 _119 = float3((float2(1.0) / float2(_110, _112)) * precise::min(_110, _112), 1.0);
    float3x3 _120 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _124 = -fast::normalize((in.in_var_TEXCOORD4 * _120) * _119);
    float _125 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _130;
    _130 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _133 = 0; _133 < 2; )
    {
        float2 _142 = normalsTex.sample(ssMaterialAnisoHigh, _130.xy).yx;
        _130 += (_124 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y * (heightTex.sample(ssMaterialTrilinear, _130.xy).x + _125)) - _130.z) * sqrt(fast::clamp(1.0 + dot(_142, -_142), 0.0, 1.0))));
        _133++;
        continue;
    }
    float4 _163 = normalsTex.sample(ssMaterialAnisoHigh, _130.xy);
    float3 _164 = float3(_163.y, _163.x, _85.z);
    float2 _165 = _163.yx;
    _164.z = sqrt(fast::clamp(1.0 + dot(_165, -_165), 0.0, 1.0));
    float2 _209 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _120) * _119).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y;
    float4 _213 = heightTex.sample(ssMaterialTrilinear, _130.xy);
    float _214 = _213.x;
    float4 _220 = heightTex.sample(ssMaterialTrilinear, (_130.xy + (_209 * 1.0)));
    float4 _228 = heightTex.sample(ssMaterialTrilinear, (_130.xy + (_209 * 0.66600000858306884765625)));
    float4 _236 = heightTex.sample(ssMaterialTrilinear, (_130.xy + (_209 * 0.333000004291534423828125)));
    int _243 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _245 = (fast::normalize(_120 * _164) * 0.5) + float3(0.5);
    float4 _246 = float4(_245.x, _245.y, _245.z, float4(0.0).w);
    _246.w = 0.0;
    float3 _253 = fast::normalize(((_246.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _254 = abs(_253);
    float _255 = _254.z;
    float _257 = _254.y;
    float _259 = precise::max(_255, precise::max(_254.x, _257));
    float2 _268 = select(_254.xy, select(_254.xz, _254.yz, bool2(_257 < _259)), bool2(_255 < _259));
    float2 _274 = select(_268, _268.yx, bool2(_268.x < _268.y));
    float _275 = _274.x;
    float3 _291 = (((_253 / float3(_259)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_275, _274.y / _275, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _292 = float4(_291.x, _291.y, _291.z, _246.w);
    float3 _293 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _130.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _294 = float4(_293.x, _293.y, _293.z, float4(0.0).w);
    _294.w = 0.0;
    float4 _296;
    _296.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _130.xy).x;
    float3 _297 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _305 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _297), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _297) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _297) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _306 = float4(_296.x, _305.x, _305.y, _305.z);
    float4 _325;
    float4 _326;
    float4 _327;
    if (_243 == 1)
    {
        float4 _322 = _294;
        _322.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _323 = _292;
        _323.w = 0.0;
        _325 = _322;
        _326 = float4(_306.x, _306.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _327 = _323;
    }
    else
    {
        float4 _317;
        if (_243 == 2)
        {
            float4 _316 = _306;
            _316.z = (fast::clamp((precise::max(precise::max(precise::max(_214, _220.x), _228.x), _236.x) - _214) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _317 = _316;
        }
        else
        {
            _317 = _306;
        }
        _325 = _294;
        _326 = _317;
        _327 = _292;
    }
    float4 _333 = _327;
    _333.w = (float(_243) + (_327.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _333;
    out.out_var_SV_Target1 = _325;
    out.out_var_SV_Target2 = _326;
    return out;
}

