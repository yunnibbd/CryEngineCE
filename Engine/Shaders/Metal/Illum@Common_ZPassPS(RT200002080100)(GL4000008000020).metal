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
    float3 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> diffuseTex [[texture(2)]], texture2d<float> heightTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    uint2 _108 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _110 = float(_108.x);
    float _112 = float(_108.y);
    float2 _113 = float2(_110, _112);
    float3x3 _120 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _123 = fast::normalize((in.in_var_TEXCOORD4 * _120) * float3((float2(1.0) / _113) * precise::min(_110, _112), 1.0));
    float2 _125 = in.in_var_TEXCOORD0.xy * _113;
    float2 _130 = abs(dfdx(_125)) + abs(dfdy(_125));
    float2 _142 = (float2(_123.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_123.z * (-15.0));
    float2 _146 = in.in_var_TEXCOORD0.xy - (_142 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _152 = _146 + _142;
    float4 _162;
    float _165;
    float _167;
    float _167_copy;
    float _171;
    _162 = float4(_152, 0.0, log2(precise::max(_130.x, _130.y)));
    _165 = 0.933333337306976318359375;
    _167 = heightTex.sample(ssMaterialTrilinear, _152).x;
    _171 = heightTex.sample(ssMaterialTrilinear, _146).x;
    float4 _163;
    float _166;
    float _168;
    for (int _169 = 0; _169 < 15; _162 = _163, _165 = _166, _167_copy = _167, _167 = _168, _169++, _171 = _167_copy)
    {
        if (_167 >= _165)
        {
            break;
        }
        _166 = _165 - 0.066666670143604278564453125;
        float2 _179 = _162.xy + _142;
        _163 = float4(_179.x, _179.y, _162.z, _162.w);
        _168 = heightTex.sample(ssMaterialTrilinear, _179.xy, level(_162.w)).x;
    }
    float _186 = _165 + 0.066666670143604278564453125;
    float _187 = _165 - _167;
    float _188 = _186 - _171;
    float2 _189 = _142 * 15.0;
    float4 _195 = float4(_189, _189 + _146);
    float4 _197;
    _197 = _162;
    float4 _198;
    float _201;
    float _203;
    float _205;
    float _207;
    float _209;
    float _200 = _165;
    float _202 = _186;
    float _204 = _188;
    float _206 = _187;
    float _208 = 1.0;
    int _210 = 0;
    for (; _210 < 10; _197 = _198, _200 = _201, _202 = _203, _204 = _205, _206 = _207, _208 = _209, _210++)
    {
        if (abs(_208) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _223 = ((_202 * _206) - (_200 * _204)) / (_206 - _204);
        float2 _228 = (_195.xy * (-_223)) + _195.zw;
        _198 = float4(_228.x, _228.y, _197.z, _197.w);
        _209 = _223 - heightTex.sample(ssMaterialTrilinear, _228.xy, level(_197.w)).x;
        bool _236 = _209 < 0.0;
        _201 = _236 ? _223 : _200;
        _203 = _236 ? _202 : _223;
        _205 = _236 ? _204 : _209;
        _207 = _236 ? _209 : _206;
    }
    float2 _241 = float3(_197.xy, _88).xy;
    if ((diffuseTex.sample(ssMaterialAnisoHigh, _241).w - in.in_var_TEXCOORD3.w) < 0.0)
    {
        discard_fragment();
    }
    float4 _255 = normalsTex.sample(ssMaterialAnisoHigh, _241);
    float3 _256 = float3(_255.y, _255.x, _89.z);
    float2 _257 = _255.yx;
    _256.z = sqrt(fast::clamp(1.0 + dot(_257, -_257), 0.0, 1.0));
    int2 _287 = int2(gl_FragCoord.xy);
    float3 _297 = fast::normalize(_120 * _256) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _304 = (_297.xy * rsqrt((8.0 * _297.z) + 8.0)) + float2(0.5);
    bool _309 = (_287.x & 1) == (_287.y & 1);
    float3 _310 = sqrt(diffuseTex.sample(ssMaterialAnisoHigh, _241).xyz * PER_MATERIAL.MatDifColor.xyz);
    float3 _318 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _310), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _310) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _310) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _322 = select(_318.xz, _318.xy, bool2(_309));
    float4 _323 = float4(_322.x, _322.y, float4(0.0).z, float4(0.0).w);
    _323.z = _309 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _241).x) : _304.x;
    _323.w = _309 ? dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _304.y;
    out.out_var_SV_Target0 = _323;
    return out;
}

