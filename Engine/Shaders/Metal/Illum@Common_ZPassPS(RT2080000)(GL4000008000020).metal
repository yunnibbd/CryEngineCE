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

constant float _94 = {};
constant float3 _95 = {};
constant float4 _97 = {};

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
    uint2 _117 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _119 = float(_117.x);
    float _121 = float(_117.y);
    float2 _122 = float2(_119, _121);
    float3 _128 = float3((float2(1.0) / _122) * precise::min(_119, _121), 1.0);
    float3x3 _129 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _132 = fast::normalize((in.in_var_TEXCOORD4 * _129) * _128);
    float2 _134 = in.in_var_TEXCOORD0.xy * _122;
    float2 _139 = abs(dfdx(_134)) + abs(dfdy(_134));
    float2 _151 = (float2(_132.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_132.z * (-15.0));
    float2 _155 = in.in_var_TEXCOORD0.xy - (_151 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _161 = _155 + _151;
    float4 _171;
    float _174;
    float _176;
    float _176_copy;
    float _180;
    _171 = float4(_161, 0.0, log2(precise::max(_139.x, _139.y)));
    _174 = 0.933333337306976318359375;
    _176 = heightTex.sample(ssMaterialTrilinear, _161).x;
    _180 = heightTex.sample(ssMaterialTrilinear, _155).x;
    float4 _172;
    float _175;
    float _177;
    for (int _178 = 0; _178 < 15; _171 = _172, _174 = _175, _176_copy = _176, _176 = _177, _178++, _180 = _176_copy)
    {
        if (_176 >= _174)
        {
            break;
        }
        _175 = _174 - 0.066666670143604278564453125;
        float2 _188 = _171.xy + _151;
        _172 = float4(_188.x, _188.y, _171.z, _171.w);
        _177 = heightTex.sample(ssMaterialTrilinear, _188.xy, level(_171.w)).x;
    }
    float _195 = _174 + 0.066666670143604278564453125;
    float _196 = _174 - _176;
    float _197 = _195 - _180;
    float2 _198 = _151 * 15.0;
    float4 _204 = float4(_198, _198 + _155);
    float4 _206;
    _206 = _171;
    float4 _207;
    float _210;
    float _212;
    float _214;
    float _216;
    float _218;
    float _209 = _174;
    float _211 = _195;
    float _213 = _197;
    float _215 = _196;
    float _217 = 1.0;
    int _219 = 0;
    for (; _219 < 10; _206 = _207, _209 = _210, _211 = _212, _213 = _214, _215 = _216, _217 = _218, _219++)
    {
        if (abs(_217) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _232 = ((_211 * _215) - (_209 * _213)) / (_215 - _213);
        float2 _237 = (_204.xy * (-_232)) + _204.zw;
        _207 = float4(_237.x, _237.y, _206.z, _206.w);
        _218 = _232 - heightTex.sample(ssMaterialTrilinear, _237.xy, level(_206.w)).x;
        bool _245 = _218 < 0.0;
        _210 = _245 ? _232 : _209;
        _212 = _245 ? _211 : _232;
        _214 = _245 ? _213 : _218;
        _216 = _245 ? _218 : _215;
    }
    float2 _250 = float3(_206.xy, _94).xy;
    float4 _253 = normalsTex.sample(ssMaterialAnisoHigh, _250);
    float3 _254 = float3(_253.y, _253.x, _95.z);
    float2 _255 = _253.yx;
    _254.z = sqrt(fast::clamp(1.0 + dot(_255, -_255), 0.0, 1.0));
    float2 _297 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _129) * _128).xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z;
    float4 _301 = heightTex.sample(ssMaterialTrilinear, _250);
    float4 _308 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 1.0)));
    float4 _316 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 0.875)));
    float4 _324 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 0.75)));
    float4 _332 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 0.625)));
    float4 _340 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 0.5)));
    float4 _348 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 0.375)));
    float4 _356 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 0.25)));
    float4 _364 = heightTex.sample(ssMaterialTrilinear, (_250 + (_297 * 0.125)));
    int _371 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _373 = (fast::normalize(_129 * _254) * 0.5) + float3(0.5);
    float4 _374 = float4(_373.x, _373.y, _373.z, float4(0.0).w);
    _374.w = 0.0;
    float3 _381 = fast::normalize(((_374.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _382 = abs(_381);
    float _383 = _382.z;
    float _385 = _382.y;
    float _387 = precise::max(_383, precise::max(_382.x, _385));
    float2 _396 = select(_382.xy, select(_382.xz, _382.yz, bool2(_385 < _387)), bool2(_383 < _387));
    float2 _402 = select(_396, _396.yx, bool2(_396.x < _396.y));
    float _403 = _402.x;
    float3 _419 = (((_381 / float3(_387)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_403, _402.y / _403, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _420 = float4(_419.x, _419.y, _419.z, _374.w);
    float3 _421 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, _250).xyz * PER_MATERIAL.MatDifColor.xyz);
    float4 _422 = float4(_421.x, _421.y, _421.z, float4(0.0).w);
    _422.w = 0.0;
    float4 _424;
    _424.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _250).x;
    float3 _425 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _433 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _425), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _425) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _425) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _434 = float4(_424.x, _433.x, _433.y, _433.z);
    float4 _453;
    float4 _454;
    float4 _455;
    if (_371 == 1)
    {
        float4 _450 = _422;
        _450.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _451 = _420;
        _451.w = 0.0;
        _453 = _450;
        _454 = float4(_434.x, _434.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _455 = _451;
    }
    else
    {
        float4 _445;
        if (_371 == 2)
        {
            float4 _444 = _434;
            _444.z = (fast::clamp((precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _308.x), _316.x), _324.x), _332.x), _340.x), _348.x), _356.x), _364.x) - _301.x) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _445 = _444;
        }
        else
        {
            _445 = _434;
        }
        _453 = _422;
        _454 = _445;
        _455 = _420;
    }
    float4 _461 = _455;
    _461.w = (float(_371) + (_455.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _461;
    out.out_var_SV_Target1 = _453;
    out.out_var_SV_Target2 = _454;
    return out;
}

