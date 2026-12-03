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

constant float _104 = {};
constant float3 _105 = {};
constant float4 _107 = {};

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
    uint2 _130 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _132 = float(_130.x);
    float _134 = float(_130.y);
    float2 _135 = float2(_132, _134);
    float3 _141 = float3((float2(1.0) / _135) * precise::min(_132, _134), 1.0);
    float3x3 _142 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _145 = fast::normalize((in.in_var_TEXCOORD4 * _142) * _141);
    float2 _147 = in.in_var_TEXCOORD0.xy * _135;
    float2 _152 = abs(dfdx(_147)) + abs(dfdy(_147));
    float2 _164 = (float2(_145.xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z) / float2(_145.z * (-15.0));
    float2 _168 = in.in_var_TEXCOORD0.xy - (_164 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _174 = _168 + _164;
    float4 _184;
    float _187;
    float _189;
    float _189_copy;
    float _193;
    _184 = float4(_174, 0.0, log2(precise::max(_152.x, _152.y)));
    _187 = 0.933333337306976318359375;
    _189 = heightTex.sample(ssMaterialTrilinear, _174).x;
    _193 = heightTex.sample(ssMaterialTrilinear, _168).x;
    float4 _185;
    float _188;
    float _190;
    for (int _191 = 0; _191 < 15; _184 = _185, _187 = _188, _189_copy = _189, _189 = _190, _191++, _193 = _189_copy)
    {
        if (_189 >= _187)
        {
            break;
        }
        _188 = _187 - 0.066666670143604278564453125;
        float2 _201 = _184.xy + _164;
        _185 = float4(_201.x, _201.y, _184.z, _184.w);
        _190 = heightTex.sample(ssMaterialTrilinear, _201.xy, level(_184.w)).x;
    }
    float _208 = _187 + 0.066666670143604278564453125;
    float _209 = _187 - _189;
    float _210 = _208 - _193;
    float2 _211 = _164 * 15.0;
    float4 _217 = float4(_211, _211 + _168);
    float4 _219;
    _219 = _184;
    float4 _220;
    float _223;
    float _225;
    float _227;
    float _229;
    float _231;
    float _222 = _187;
    float _224 = _208;
    float _226 = _210;
    float _228 = _209;
    float _230 = 1.0;
    int _232 = 0;
    for (; _232 < 10; _219 = _220, _222 = _223, _224 = _225, _226 = _227, _228 = _229, _230 = _231, _232++)
    {
        if (abs(_230) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _245 = ((_224 * _228) - (_222 * _226)) / (_228 - _226);
        float2 _250 = (_217.xy * (-_245)) + _217.zw;
        _220 = float4(_250.x, _250.y, _219.z, _219.w);
        _231 = _245 - heightTex.sample(ssMaterialTrilinear, _250.xy, level(_219.w)).x;
        bool _258 = _231 < 0.0;
        _223 = _258 ? _245 : _222;
        _225 = _258 ? _224 : _245;
        _227 = _258 ? _226 : _231;
        _229 = _258 ? _231 : _228;
    }
    float2 _263 = float3(_219.xy, _104).xy;
    float4 _266 = normalsTex.sample(ssMaterialAnisoHigh, _263);
    float3 _267 = float3(_266.y, _266.x, _105.z);
    float2 _268 = _266.yx;
    _267.z = sqrt(fast::clamp(1.0 + dot(_268, -_268), 0.0, 1.0));
    float2 _312 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _142) * _141).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z;
    float4 _316 = heightTex.sample(ssMaterialTrilinear, _263);
    float4 _323 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 1.0)));
    float4 _331 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 0.875)));
    float4 _339 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 0.75)));
    float4 _347 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 0.625)));
    float4 _355 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 0.5)));
    float4 _363 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 0.375)));
    float4 _371 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 0.25)));
    float4 _379 = heightTex.sample(ssMaterialTrilinear, (_263 + (_312 * 0.125)));
    int _386 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _388 = (fast::normalize(_142 * _267) * 0.5) + float3(0.5);
    float4 _389 = float4(_388.x, _388.y, _388.z, float4(0.0).w);
    _389.w = 0.0;
    float3 _396 = fast::normalize(((_389.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _397 = abs(_396);
    float _398 = _397.z;
    float _400 = _397.y;
    float _402 = precise::max(_398, precise::max(_397.x, _400));
    float2 _411 = select(_397.xy, select(_397.xz, _397.yz, bool2(_400 < _402)), bool2(_398 < _402));
    float2 _417 = select(_411, _411.yx, bool2(_411.x < _411.y));
    float _418 = _417.x;
    float3 _434 = (((_396 / float3(_402)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_418, _417.y / _418, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _435 = float4(_434.x, _434.y, _434.z, _389.w);
    float3 _436 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _263).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _437 = float4(_436.x, _436.y, _436.z, float4(0.0).w);
    _437.w = 0.0;
    float4 _439;
    _439.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _263).x;
    float3 _440 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _448 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _440), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _440) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _440) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _449 = float4(_439.x, _448.x, _448.y, _448.z);
    float4 _468;
    float4 _469;
    float4 _470;
    if (_386 == 1)
    {
        float4 _465 = _437;
        _465.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _466 = _435;
        _466.w = 0.0;
        _468 = _465;
        _469 = float4(_449.x, _449.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _470 = _466;
    }
    else
    {
        float4 _460;
        if (_386 == 2)
        {
            float4 _459 = _449;
            _459.z = (fast::clamp((precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _323.x), _331.x), _339.x), _347.x), _355.x), _363.x), _371.x), _379.x) - _316.x) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _460 = _459;
        }
        else
        {
            _460 = _449;
        }
        _468 = _437;
        _469 = _460;
        _470 = _435;
    }
    float4 _476 = _470;
    _476.w = (float(_386) + (_470.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _489 = ((in.in_var_TEXCOORD5.xy / float2(in.in_var_TEXCOORD5.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _476;
    out.out_var_SV_Target1 = _468;
    out.out_var_SV_Target2 = _469;
    out_var_SV_Target3 = ((sqrt(abs(_489)) * select(float2(-1.0), float2(1.0), _489 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

