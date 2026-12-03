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

constant float3 _94 = {};
constant float4 _96 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    uint2 _119 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _121 = float(_119.x);
    float _123 = float(_119.y);
    float3 _130 = float3((float2(1.0) / float2(_121, _123)) * precise::min(_121, _123), 1.0);
    float3x3 _131 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _135 = -fast::normalize((in.in_var_TEXCOORD4 * _131) * _130);
    float _136 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _141;
    _141 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _144 = 0; _144 < 2; )
    {
        float2 _153 = normalsTex.sample(ssMaterialAnisoHigh, _141.xy).yx;
        _141 += (_135 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y * (heightTex.sample(ssMaterialTrilinear, _141.xy).x + _136)) - _141.z) * sqrt(fast::clamp(1.0 + dot(_153, -_153), 0.0, 1.0))));
        _144++;
        continue;
    }
    float4 _174 = normalsTex.sample(ssMaterialAnisoHigh, _141.xy);
    float3 _175 = float3(_174.y, _174.x, _94.z);
    float2 _176 = _174.yx;
    _175.z = sqrt(fast::clamp(1.0 + dot(_176, -_176), 0.0, 1.0));
    float2 _220 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _131) * _130).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.y;
    float4 _224 = heightTex.sample(ssMaterialTrilinear, _141.xy);
    float _225 = _224.x;
    float4 _231 = heightTex.sample(ssMaterialTrilinear, (_141.xy + (_220 * 1.0)));
    float4 _239 = heightTex.sample(ssMaterialTrilinear, (_141.xy + (_220 * 0.66600000858306884765625)));
    float4 _247 = heightTex.sample(ssMaterialTrilinear, (_141.xy + (_220 * 0.333000004291534423828125)));
    int _254 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _256 = (fast::normalize(_131 * _175) * 0.5) + float3(0.5);
    float4 _257 = float4(_256.x, _256.y, _256.z, float4(0.0).w);
    _257.w = 0.0;
    float3 _264 = fast::normalize(((_257.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _265 = abs(_264);
    float _266 = _265.z;
    float _268 = _265.y;
    float _270 = precise::max(_266, precise::max(_265.x, _268));
    float2 _279 = select(_265.xy, select(_265.xz, _265.yz, bool2(_268 < _270)), bool2(_266 < _270));
    float2 _285 = select(_279, _279.yx, bool2(_279.x < _279.y));
    float _286 = _285.x;
    float3 _302 = (((_264 / float3(_270)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_286, _285.y / _286, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _303 = float4(_302.x, _302.y, _302.z, _257.w);
    float3 _304 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _141.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _305 = float4(_304.x, _304.y, _304.z, float4(0.0).w);
    _305.w = 0.0;
    float4 _307;
    _307.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _141.xy).x;
    float3 _308 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _316 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _308), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _308) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _308) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _317 = float4(_307.x, _316.x, _316.y, _316.z);
    float4 _336;
    float4 _337;
    float4 _338;
    if (_254 == 1)
    {
        float4 _333 = _305;
        _333.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _334 = _303;
        _334.w = 0.0;
        _336 = _333;
        _337 = float4(_317.x, _317.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _338 = _334;
    }
    else
    {
        float4 _328;
        if (_254 == 2)
        {
            float4 _327 = _317;
            _327.z = (fast::clamp((precise::max(precise::max(precise::max(_225, _231.x), _239.x), _247.x) - _225) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _328 = _327;
        }
        else
        {
            _328 = _317;
        }
        _336 = _305;
        _337 = _328;
        _338 = _303;
    }
    float4 _344 = _338;
    _344.w = (float(_254) + (_338.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _357 = ((in.in_var_TEXCOORD5.xy / float2(in.in_var_TEXCOORD5.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _344;
    out.out_var_SV_Target1 = _336;
    out.out_var_SV_Target2 = _337;
    out_var_SV_Target3 = ((sqrt(abs(_357)) * select(float2(-1.0), float2(1.0), _357 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

