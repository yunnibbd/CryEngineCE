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
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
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

constant float _90 = {};
constant float3 _91 = {};
constant float4 _93 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texture2d<float> heightTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _113 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _115 = float(_113.x);
    float _117 = float(_113.y);
    float2 _118 = float2(_115, _117);
    float3 _124 = float3((float2(1.0) / _118) * precise::min(_115, _117), 1.0);
    float3x3 _125 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _128 = fast::normalize((in.in_var_TEXCOORD4 * _125) * _124);
    float2 _130 = in.in_var_TEXCOORD0.xy * _118;
    float2 _135 = abs(dfdx(_130)) + abs(dfdy(_130));
    float2 _147 = (float2(_128.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_128.z * (-15.0));
    float2 _151 = in.in_var_TEXCOORD0.xy - (_147 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _157 = _151 + _147;
    float4 _167;
    float _170;
    float _172;
    float _172_copy;
    float _176;
    _167 = float4(_157, 0.0, log2(precise::max(_135.x, _135.y)));
    _170 = 0.933333337306976318359375;
    _172 = heightTex.sample(ssMaterialTrilinear, _157).x;
    _176 = heightTex.sample(ssMaterialTrilinear, _151).x;
    float4 _168;
    float _171;
    float _173;
    for (int _174 = 0; _174 < 15; _167 = _168, _170 = _171, _172_copy = _172, _172 = _173, _174++, _176 = _172_copy)
    {
        if (_172 >= _170)
        {
            break;
        }
        _171 = _170 - 0.066666670143604278564453125;
        float2 _184 = _167.xy + _147;
        _168 = float4(_184.x, _184.y, _167.z, _167.w);
        _173 = heightTex.sample(ssMaterialTrilinear, _184.xy, level(_167.w)).x;
    }
    float _191 = _170 + 0.066666670143604278564453125;
    float _192 = _170 - _172;
    float _193 = _191 - _176;
    float2 _194 = _147 * 15.0;
    float4 _200 = float4(_194, _194 + _151);
    float4 _202;
    _202 = _167;
    float4 _203;
    float _206;
    float _208;
    float _210;
    float _212;
    float _214;
    float _205 = _170;
    float _207 = _191;
    float _209 = _193;
    float _211 = _192;
    float _213 = 1.0;
    int _215 = 0;
    for (; _215 < 10; _202 = _203, _205 = _206, _207 = _208, _209 = _210, _211 = _212, _213 = _214, _215++)
    {
        if (abs(_213) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _228 = ((_207 * _211) - (_205 * _209)) / (_211 - _209);
        float2 _233 = (_200.xy * (-_228)) + _200.zw;
        _203 = float4(_233.x, _233.y, _202.z, _202.w);
        _214 = _228 - heightTex.sample(ssMaterialTrilinear, _233.xy, level(_202.w)).x;
        bool _241 = _214 < 0.0;
        _206 = _241 ? _228 : _205;
        _208 = _241 ? _207 : _228;
        _210 = _241 ? _209 : _214;
        _212 = _241 ? _214 : _211;
    }
    float2 _246 = float3(_202.xy, _90).xy;
    if ((diffuseTex.sample(ssMaterialAnisoHigh, _246).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _260 = normalsTex.sample(ssMaterialAnisoHigh, _246);
    float3 _261 = float3(_260.y, _260.x, _91.z);
    float2 _262 = _260.yx;
    _261.z = sqrt(fast::clamp(1.0 + dot(_262, -_262), 0.0, 1.0));
    float2 _304 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _125) * _124).xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z;
    float4 _308 = heightTex.sample(ssMaterialTrilinear, _246);
    float4 _315 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 1.0)));
    float4 _323 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 0.875)));
    float4 _331 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 0.75)));
    float4 _339 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 0.625)));
    float4 _347 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 0.5)));
    float4 _355 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 0.375)));
    float4 _363 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 0.25)));
    float4 _371 = heightTex.sample(ssMaterialTrilinear, (_246 + (_304 * 0.125)));
    int _378 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _380 = (fast::normalize(_125 * _261) * 0.5) + float3(0.5);
    float4 _381 = float4(_380.x, _380.y, _380.z, float4(0.0).w);
    _381.w = 0.0;
    float3 _383 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, _246).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _384 = float4(_383.x, _383.y, _383.z, float4(0.0).w);
    _384.w = 0.0;
    float4 _386;
    _386.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _246).x;
    float3 _387 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _395 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _387), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _387) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _387) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _396 = float4(_386.x, _395.x, _395.y, _395.z);
    float4 _415;
    float4 _416;
    float4 _417;
    if (_378 == 1)
    {
        float4 _412 = _384;
        _412.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _413 = _381;
        _413.w = 0.0;
        _415 = _412;
        _416 = float4(_396.x, _396.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _417 = _413;
    }
    else
    {
        float4 _407;
        if (_378 == 2)
        {
            float4 _406 = _396;
            _406.z = (fast::clamp((precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _315.x), _323.x), _331.x), _339.x), _347.x), _355.x), _363.x), _371.x) - _308.x) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _407 = _406;
        }
        else
        {
            _407 = _396;
        }
        _415 = _384;
        _416 = _407;
        _417 = _381;
    }
    float4 _423 = _417;
    _423.w = (float(_378) + (_417.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _423;
    out.out_var_SV_Target1 = _415;
    out.out_var_SV_Target2 = _416;
    return out;
}

