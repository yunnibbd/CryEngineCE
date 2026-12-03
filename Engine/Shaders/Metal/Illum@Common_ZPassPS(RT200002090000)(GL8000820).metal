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
    float4 _0_1_2DecalFalloff_3DecalAlphaMult;
    float4 _0DecalAngleBasedFading_1DecalDiffuseOpacity_2DecalNormalOpacity_3DecalSpecularOpacity;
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

constant float _85 = {};
constant float3 _86 = {};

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
    float3 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> DecalOpacityTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _105 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _107 = float(_105.x);
    float _109 = float(_105.y);
    float2 _110 = float2(_107, _109);
    float3x3 _117 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _120 = fast::normalize((in.in_var_TEXCOORD4 * _117) * float3((float2(1.0) / _110) * precise::min(_107, _109), 1.0));
    float2 _122 = in.in_var_TEXCOORD0.xy * _110;
    float2 _127 = abs(dfdx(_122)) + abs(dfdy(_122));
    float2 _139 = (float2(_120.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_120.z * (-15.0));
    float2 _143 = in.in_var_TEXCOORD0.xy - (_139 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _149 = _143 + _139;
    float4 _159;
    float _162;
    float _164;
    float _164_copy;
    float _168;
    _159 = float4(_149, 0.0, log2(precise::max(_127.x, _127.y)));
    _162 = 0.933333337306976318359375;
    _164 = heightTex.sample(ssMaterialTrilinear, _149).x;
    _168 = heightTex.sample(ssMaterialTrilinear, _143).x;
    float4 _160;
    float _163;
    float _165;
    for (int _166 = 0; _166 < 15; _159 = _160, _162 = _163, _164_copy = _164, _164 = _165, _166++, _168 = _164_copy)
    {
        if (_164 >= _162)
        {
            break;
        }
        _163 = _162 - 0.066666670143604278564453125;
        float2 _176 = _159.xy + _139;
        _160 = float4(_176.x, _176.y, _159.z, _159.w);
        _165 = heightTex.sample(ssMaterialTrilinear, _176.xy, level(_159.w)).x;
    }
    float _183 = _162 + 0.066666670143604278564453125;
    float _184 = _162 - _164;
    float _185 = _183 - _168;
    float2 _186 = _139 * 15.0;
    float4 _192 = float4(_186, _186 + _143);
    float4 _194;
    _194 = _159;
    float4 _195;
    float _198;
    float _200;
    float _202;
    float _204;
    float _206;
    float _197 = _162;
    float _199 = _183;
    float _201 = _185;
    float _203 = _184;
    float _205 = 1.0;
    int _207 = 0;
    for (; _207 < 10; _194 = _195, _197 = _198, _199 = _200, _201 = _202, _203 = _204, _205 = _206, _207++)
    {
        if (abs(_205) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _220 = ((_199 * _203) - (_197 * _201)) / (_203 - _201);
        float2 _225 = (_192.xy * (-_220)) + _192.zw;
        _195 = float4(_225.x, _225.y, _194.z, _194.w);
        _206 = _220 - heightTex.sample(ssMaterialTrilinear, _225.xy, level(_194.w)).x;
        bool _233 = _206 < 0.0;
        _198 = _233 ? _220 : _197;
        _200 = _233 ? _199 : _220;
        _202 = _233 ? _201 : _206;
        _204 = _233 ? _206 : _203;
    }
    float2 _238 = float3(_194.xy, _85).xy;
    float4 _241 = normalsTex.sample(ssMaterialAnisoHigh, _238);
    float3 _242 = float3(_241.y, _241.x, _86.z);
    float2 _243 = _241.yx;
    _242.z = sqrt(fast::clamp(1.0 + dot(_243, -_243), 0.0, 1.0));
    int2 _270 = int2(gl_FragCoord.xy);
    float3 _280 = fast::normalize(_117 * _242) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    bool _292 = (_270.x & 1) == (_270.y & 1);
    float3 _293 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, _238).xyz * PER_MATERIAL.MatDifColor.xyz);
    float3 _301 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _293), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _293) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _293) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _305 = select(_301.xz, _301.xy, bool2(_292));
    float4 _306 = float4(_305.x, _305.y, float4(0.0).z, float4(0.0).w);
    _306.z = _292 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _238).x) : ((_280.xy * rsqrt((8.0 * _280.z) + 8.0)) + float2(0.5)).x;
    _306.w = fast::clamp(fast::clamp(powr(((diffuseTex.sample(ssMaterialAnisoHigh, _238).w * PER_MATERIAL.MatDifColor.w) * DecalOpacityTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.zw).x) * PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.w, PER_MATERIAL._0_1_2DecalFalloff_3DecalAlphaMult.z), 0.0, 1.0), 0.0, 1.0);
    out.out_var_SV_Target0 = _306;
    return out;
}

