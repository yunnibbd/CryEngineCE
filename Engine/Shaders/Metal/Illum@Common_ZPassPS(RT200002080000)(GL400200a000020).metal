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

constant float _88 = {};
constant float3 _89 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texture2d<float> heightTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _109 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _111 = float(_109.x);
    float _113 = float(_109.y);
    float2 _114 = float2(_111, _113);
    float3x3 _121 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _124 = fast::normalize((in.in_var_TEXCOORD4 * _121) * float3((float2(1.0) / _114) * precise::min(_111, _113), 1.0));
    float2 _126 = in.in_var_TEXCOORD0.xy * _114;
    float2 _131 = abs(dfdx(_126)) + abs(dfdy(_126));
    float2 _143 = (float2(_124.xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z) / float2(_124.z * (-15.0));
    float2 _147 = in.in_var_TEXCOORD0.xy - (_143 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _153 = _147 + _143;
    float4 _163;
    float _166;
    float _168;
    float _168_copy;
    float _172;
    _163 = float4(_153, 0.0, log2(precise::max(_131.x, _131.y)));
    _166 = 0.933333337306976318359375;
    _168 = heightTex.sample(ssMaterialTrilinear, _153).x;
    _172 = heightTex.sample(ssMaterialTrilinear, _147).x;
    float4 _164;
    float _167;
    float _169;
    for (int _170 = 0; _170 < 15; _163 = _164, _166 = _167, _168_copy = _168, _168 = _169, _170++, _172 = _168_copy)
    {
        if (_168 >= _166)
        {
            break;
        }
        _167 = _166 - 0.066666670143604278564453125;
        float2 _180 = _163.xy + _143;
        _164 = float4(_180.x, _180.y, _163.z, _163.w);
        _169 = heightTex.sample(ssMaterialTrilinear, _180.xy, level(_163.w)).x;
    }
    float _187 = _166 + 0.066666670143604278564453125;
    float _188 = _166 - _168;
    float _189 = _187 - _172;
    float2 _190 = _143 * 15.0;
    float4 _196 = float4(_190, _190 + _147);
    float4 _198;
    _198 = _163;
    float4 _199;
    float _202;
    float _204;
    float _206;
    float _208;
    float _210;
    float _201 = _166;
    float _203 = _187;
    float _205 = _189;
    float _207 = _188;
    float _209 = 1.0;
    int _211 = 0;
    for (; _211 < 10; _198 = _199, _201 = _202, _203 = _204, _205 = _206, _207 = _208, _209 = _210, _211++)
    {
        if (abs(_209) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _224 = ((_203 * _207) - (_201 * _205)) / (_207 - _205);
        float2 _229 = (_196.xy * (-_224)) + _196.zw;
        _199 = float4(_229.x, _229.y, _198.z, _198.w);
        _210 = _224 - heightTex.sample(ssMaterialTrilinear, _229.xy, level(_198.w)).x;
        bool _237 = _210 < 0.0;
        _202 = _237 ? _224 : _201;
        _204 = _237 ? _203 : _224;
        _206 = _237 ? _205 : _210;
        _208 = _237 ? _210 : _207;
    }
    float2 _242 = float3(_198.xy, _88).xy;
    float4 _245 = normalsTex.sample(ssMaterialAnisoHigh, _242);
    float3 _246 = float3(_245.y, _245.x, _89.z);
    float2 _247 = _245.yx;
    _246.z = sqrt(fast::clamp(1.0 + dot(_247, -_247), 0.0, 1.0));
    int2 _279 = int2(gl_FragCoord.xy);
    float3 _289 = fast::normalize(_121 * _246) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _296 = (_289.xy * rsqrt((8.0 * _289.z) + 8.0)) + float2(0.5);
    bool _301 = (_279.x & 1) == (_279.y & 1);
    float3 _302 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _242).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float3 _310 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _302), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _302) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _302) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _314 = select(_310.xz, _310.xy, bool2(_301));
    float4 _315 = float4(_314.x, _314.y, float4(0.0).z, float4(0.0).w);
    _315.z = _301 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _242).x) : _296.x;
    _315.w = _301 ? dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _296.y;
    out.out_var_SV_Target0 = _315;
    return out;
}

