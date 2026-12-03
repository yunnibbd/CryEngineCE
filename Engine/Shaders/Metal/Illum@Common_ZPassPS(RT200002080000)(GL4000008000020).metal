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

constant float _87 = {};
constant float3 _88 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texture2d<float> heightTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _107 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _109 = float(_107.x);
    float _111 = float(_107.y);
    float2 _112 = float2(_109, _111);
    float3x3 _119 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _122 = fast::normalize((in.in_var_TEXCOORD4 * _119) * float3((float2(1.0) / _112) * precise::min(_109, _111), 1.0));
    float2 _124 = in.in_var_TEXCOORD0.xy * _112;
    float2 _129 = abs(dfdx(_124)) + abs(dfdy(_124));
    float2 _141 = (float2(_122.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_122.z * (-15.0));
    float2 _145 = in.in_var_TEXCOORD0.xy - (_141 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _151 = _145 + _141;
    float4 _161;
    float _164;
    float _166;
    float _166_copy;
    float _170;
    _161 = float4(_151, 0.0, log2(precise::max(_129.x, _129.y)));
    _164 = 0.933333337306976318359375;
    _166 = heightTex.sample(ssMaterialTrilinear, _151).x;
    _170 = heightTex.sample(ssMaterialTrilinear, _145).x;
    float4 _162;
    float _165;
    float _167;
    for (int _168 = 0; _168 < 15; _161 = _162, _164 = _165, _166_copy = _166, _166 = _167, _168++, _170 = _166_copy)
    {
        if (_166 >= _164)
        {
            break;
        }
        _165 = _164 - 0.066666670143604278564453125;
        float2 _178 = _161.xy + _141;
        _162 = float4(_178.x, _178.y, _161.z, _161.w);
        _167 = heightTex.sample(ssMaterialTrilinear, _178.xy, level(_161.w)).x;
    }
    float _185 = _164 + 0.066666670143604278564453125;
    float _186 = _164 - _166;
    float _187 = _185 - _170;
    float2 _188 = _141 * 15.0;
    float4 _194 = float4(_188, _188 + _145);
    float4 _196;
    _196 = _161;
    float4 _197;
    float _200;
    float _202;
    float _204;
    float _206;
    float _208;
    float _199 = _164;
    float _201 = _185;
    float _203 = _187;
    float _205 = _186;
    float _207 = 1.0;
    int _209 = 0;
    for (; _209 < 10; _196 = _197, _199 = _200, _201 = _202, _203 = _204, _205 = _206, _207 = _208, _209++)
    {
        if (abs(_207) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _222 = ((_201 * _205) - (_199 * _203)) / (_205 - _203);
        float2 _227 = (_194.xy * (-_222)) + _194.zw;
        _197 = float4(_227.x, _227.y, _196.z, _196.w);
        _208 = _222 - heightTex.sample(ssMaterialTrilinear, _227.xy, level(_196.w)).x;
        bool _235 = _208 < 0.0;
        _200 = _235 ? _222 : _199;
        _202 = _235 ? _201 : _222;
        _204 = _235 ? _203 : _208;
        _206 = _235 ? _208 : _205;
    }
    float2 _240 = float3(_196.xy, _87).xy;
    float4 _243 = normalsTex.sample(ssMaterialAnisoHigh, _240);
    float3 _244 = float3(_243.y, _243.x, _88.z);
    float2 _245 = _243.yx;
    _244.z = sqrt(fast::clamp(1.0 + dot(_245, -_245), 0.0, 1.0));
    int2 _275 = int2(gl_FragCoord.xy);
    float3 _285 = fast::normalize(_119 * _244) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _292 = (_285.xy * rsqrt((8.0 * _285.z) + 8.0)) + float2(0.5);
    bool _297 = (_275.x & 1) == (_275.y & 1);
    float3 _298 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, _240).xyz * PER_MATERIAL.MatDifColor.xyz);
    float3 _306 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _298), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _298) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _298) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _310 = select(_306.xz, _306.xy, bool2(_297));
    float4 _311 = float4(_310.x, _310.y, float4(0.0).z, float4(0.0).w);
    _311.z = _297 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _240).x) : _292.x;
    _311.w = _297 ? dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _292.y;
    out.out_var_SV_Target0 = _311;
    return out;
}

