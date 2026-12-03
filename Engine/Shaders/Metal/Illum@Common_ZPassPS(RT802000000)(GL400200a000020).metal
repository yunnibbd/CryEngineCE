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

constant float3 _86 = {};
constant float4 _88 = {};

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
    float3 in_var_TEXCOORD5 [[user(locn6)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    float4 _107 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _108 = float3(_107.y, _107.x, _86.z);
    float2 _109 = _107.yx;
    _108.z = sqrt(fast::clamp(1.0 + dot(_109, -_109), 0.0, 1.0));
    int _144 = int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _146 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * _108) * 0.5) + float3(0.5);
    float4 _147 = float4(_146.x, _146.y, _146.z, float4(0.0).w);
    _147.w = 0.0;
    float3 _154 = fast::normalize(((_147.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _155 = abs(_154);
    float _156 = _155.z;
    float _158 = _155.y;
    float _160 = precise::max(_156, precise::max(_155.x, _158));
    float2 _169 = select(_155.xy, select(_155.xz, _155.yz, bool2(_158 < _160)), bool2(_156 < _160));
    float2 _175 = select(_169, _169.yx, bool2(_169.x < _169.y));
    _175.y = _175.y / _175.x;
    float4 _185 = normalsFittingTex.sample(ssPointClamp, _175);
    float3 _191 = (((_154 / float3(_160)).xyz * _185.w).xyz * 0.5) + float3(0.5);
    float4 _192 = float4(_191.x, _191.y, _191.z, _147.w);
    float3 _193 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _194 = float4(_193.x, _193.y, _193.z, float4(0.0).w);
    _194.w = 0.0;
    float4 _196;
    _196.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float3 _197 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _205 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _197), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _197) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _197) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _206 = float4(_196.x, _205.x, _205.y, _205.z);
    float4 _223;
    float4 _224;
    float4 _225;
    if (_144 == 1)
    {
        float4 _220 = _194;
        _220.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _221 = _192;
        _221.w = 0.0;
        _223 = _220;
        _224 = float4(_206.x, _206.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _225 = _221;
    }
    else
    {
        float4 _215;
        if (_144 == 2)
        {
            float4 _214 = _206;
            _214.z = 0.4980392158031463623046875;
            _215 = _214;
        }
        else
        {
            _215 = _206;
        }
        _223 = _194;
        _224 = _215;
        _225 = _192;
    }
    float4 _231 = _225;
    _231.w = (float(_144) + (_225.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _244 = ((in.in_var_TEXCOORD5.xy / float2(in.in_var_TEXCOORD5.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _231;
    out.out_var_SV_Target1 = _223;
    out.out_var_SV_Target2 = _224;
    out_var_SV_Target3 = ((sqrt(abs(_244)) * select(float2(-1.0), float2(1.0), _244 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

