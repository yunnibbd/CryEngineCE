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

constant float _95 = {};
constant float3 _96 = {};
constant float4 _98 = {};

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
    uint2 _119 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _121 = float(_119.x);
    float _123 = float(_119.y);
    float2 _124 = float2(_121, _123);
    float3 _130 = float3((float2(1.0) / _124) * precise::min(_121, _123), 1.0);
    float3x3 _131 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _134 = fast::normalize((in.in_var_TEXCOORD4 * _131) * _130);
    float2 _136 = in.in_var_TEXCOORD0.xy * _124;
    float2 _141 = abs(dfdx(_136)) + abs(dfdy(_136));
    float2 _153 = (float2(_134.xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z) / float2(_134.z * (-15.0));
    float2 _157 = in.in_var_TEXCOORD0.xy - (_153 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _163 = _157 + _153;
    float4 _173;
    float _176;
    float _178;
    float _178_copy;
    float _182;
    _173 = float4(_163, 0.0, log2(precise::max(_141.x, _141.y)));
    _176 = 0.933333337306976318359375;
    _178 = heightTex.sample(ssMaterialTrilinear, _163).x;
    _182 = heightTex.sample(ssMaterialTrilinear, _157).x;
    float4 _174;
    float _177;
    float _179;
    for (int _180 = 0; _180 < 15; _173 = _174, _176 = _177, _178_copy = _178, _178 = _179, _180++, _182 = _178_copy)
    {
        if (_178 >= _176)
        {
            break;
        }
        _177 = _176 - 0.066666670143604278564453125;
        float2 _190 = _173.xy + _153;
        _174 = float4(_190.x, _190.y, _173.z, _173.w);
        _179 = heightTex.sample(ssMaterialTrilinear, _190.xy, level(_173.w)).x;
    }
    float _197 = _176 + 0.066666670143604278564453125;
    float _198 = _176 - _178;
    float _199 = _197 - _182;
    float2 _200 = _153 * 15.0;
    float4 _206 = float4(_200, _200 + _157);
    float4 _208;
    _208 = _173;
    float4 _209;
    float _212;
    float _214;
    float _216;
    float _218;
    float _220;
    float _211 = _176;
    float _213 = _197;
    float _215 = _199;
    float _217 = _198;
    float _219 = 1.0;
    int _221 = 0;
    for (; _221 < 10; _208 = _209, _211 = _212, _213 = _214, _215 = _216, _217 = _218, _219 = _220, _221++)
    {
        if (abs(_219) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _234 = ((_213 * _217) - (_211 * _215)) / (_217 - _215);
        float2 _239 = (_206.xy * (-_234)) + _206.zw;
        _209 = float4(_239.x, _239.y, _208.z, _208.w);
        _220 = _234 - heightTex.sample(ssMaterialTrilinear, _239.xy, level(_208.w)).x;
        bool _247 = _220 < 0.0;
        _212 = _247 ? _234 : _211;
        _214 = _247 ? _213 : _234;
        _216 = _247 ? _215 : _220;
        _218 = _247 ? _220 : _217;
    }
    float2 _252 = float3(_208.xy, _95).xy;
    float4 _255 = normalsTex.sample(ssMaterialAnisoHigh, _252);
    float3 _256 = float3(_255.y, _255.x, _96.z);
    float2 _257 = _255.yx;
    _256.z = sqrt(fast::clamp(1.0 + dot(_257, -_257), 0.0, 1.0));
    float2 _301 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _131) * _130).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z;
    float4 _305 = heightTex.sample(ssMaterialTrilinear, _252);
    float4 _312 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 1.0)));
    float4 _320 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 0.875)));
    float4 _328 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 0.75)));
    float4 _336 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 0.625)));
    float4 _344 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 0.5)));
    float4 _352 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 0.375)));
    float4 _360 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 0.25)));
    float4 _368 = heightTex.sample(ssMaterialTrilinear, (_252 + (_301 * 0.125)));
    int _375 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _377 = (fast::normalize(_131 * _256) * 0.5) + float3(0.5);
    float4 _378 = float4(_377.x, _377.y, _377.z, float4(0.0).w);
    _378.w = 0.0;
    float3 _385 = fast::normalize(((_378.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _386 = abs(_385);
    float _387 = _386.z;
    float _389 = _386.y;
    float _391 = precise::max(_387, precise::max(_386.x, _389));
    float2 _400 = select(_386.xy, select(_386.xz, _386.yz, bool2(_389 < _391)), bool2(_387 < _391));
    float2 _406 = select(_400, _400.yx, bool2(_400.x < _400.y));
    float _407 = _406.x;
    float3 _423 = (((_385 / float3(_391)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_407, _406.y / _407, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _424 = float4(_423.x, _423.y, _423.z, _378.w);
    float3 _425 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _252).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _426 = float4(_425.x, _425.y, _425.z, float4(0.0).w);
    _426.w = 0.0;
    float4 _428;
    _428.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _252).x;
    float3 _429 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _437 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _429), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _429) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _429) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _438 = float4(_428.x, _437.x, _437.y, _437.z);
    float4 _457;
    float4 _458;
    float4 _459;
    if (_375 == 1)
    {
        float4 _454 = _426;
        _454.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _455 = _424;
        _455.w = 0.0;
        _457 = _454;
        _458 = float4(_438.x, _438.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _459 = _455;
    }
    else
    {
        float4 _449;
        if (_375 == 2)
        {
            float4 _448 = _438;
            _448.z = (fast::clamp((precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _312.x), _320.x), _328.x), _336.x), _344.x), _352.x), _360.x), _368.x) - _305.x) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _449 = _448;
        }
        else
        {
            _449 = _438;
        }
        _457 = _426;
        _458 = _449;
        _459 = _424;
    }
    float4 _465 = _459;
    _465.w = (float(_375) + (_459.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _465;
    out.out_var_SV_Target1 = _457;
    out.out_var_SV_Target2 = _458;
    return out;
}

