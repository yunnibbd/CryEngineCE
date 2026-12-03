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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[48];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _89 = {};
constant float4 _91 = {};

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

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Height2Tex [[texture(2)]], texture2d<float> Bump2Tex [[texture(3)]], texture2d<float> normalsFittingTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> BlendTex [[texture(6)]], texture2d<float> smoothness2Tex [[texture(7)]], texture2d<float> diffuseTex [[texture(8)]], texture2d<float> heightTex [[texture(9)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float3x3 _110 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float4 _128 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _134 = fast::clamp(powr((in.in_var_COLOR0.w * _128.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float3 _135 = -fast::normalize(in.in_var_TEXCOORD4 * _110);
    float _136 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _141;
    _141 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _144 = 0; _144 < 2; )
    {
        float2 _153 = normalsTex.sample(ssMaterialAnisoHigh, _141.xy).yx;
        float _158 = sqrt(fast::clamp(1.0 + dot(_153, -_153), 0.0, 1.0));
        float4 _162 = heightTex.sample(ssMaterialTrilinear, _141.xy);
        float _163 = _162.x;
        float2 _164 = _141.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float2 _169 = Bump2Tex.sample(ssMaterialAnisoHigh, _164).yx;
        _141 += (_135 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y * ((_163 + ((Height2Tex.sample(ssMaterialTrilinear, _164) - float4(_163)) * _134).x) + _136)) - _141.z) * (_158 + (_134 * (sqrt(fast::clamp(1.0 + dot(_169, -_169), 0.0, 1.0)) - _158)))));
        _144++;
        continue;
    }
    float4 _197 = normalsTex.sample(ssMaterialAnisoHigh, _141.xy);
    float3 _198 = float3(_197.y, _197.x, _89.z);
    float2 _199 = _197.yx;
    _198.z = sqrt(fast::clamp(1.0 + dot(_199, -_199), 0.0, 1.0));
    float2 _207 = _141.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _210 = Bump2Tex.sample(ssMaterialAnisoHigh, _207);
    float3 _211 = float3(_210.y, _210.x, _89.z);
    float2 _212 = _210.yx;
    _211.z = sqrt(fast::clamp(1.0 + dot(_212, -_212), 0.0, 1.0));
    float3 _219 = float3(_134);
    float2 _271 = float2(fast::normalize(CBPerViewGlobal.CV_SunLightDir.xyz * _110).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y;
    float4 _275 = heightTex.sample(ssMaterialTrilinear, _141.xy);
    float _276 = _275.x;
    float4 _280 = Height2Tex.sample(ssMaterialTrilinear, _207);
    float _284 = _276 + (_134 * (_280.x - _276));
    float2 _286 = _141.xy + (_271 * 1.0);
    float4 _290 = heightTex.sample(ssMaterialTrilinear, _286);
    float _291 = _290.x;
    float4 _296 = Height2Tex.sample(ssMaterialTrilinear, (_286 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y));
    float2 _303 = _141.xy + (_271 * 0.66600000858306884765625);
    float4 _307 = heightTex.sample(ssMaterialTrilinear, _303);
    float _308 = _307.x;
    float4 _313 = Height2Tex.sample(ssMaterialTrilinear, (_303 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y));
    float2 _320 = _141.xy + (_271 * 0.333000004291534423828125);
    float4 _324 = heightTex.sample(ssMaterialTrilinear, _320);
    float _325 = _324.x;
    float4 _330 = Height2Tex.sample(ssMaterialTrilinear, (_320 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y));
    int _340 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _342 = (fast::normalize(_110 * mix(_198, _211, _219)) * 0.5) + float3(0.5);
    float4 _343 = float4(_342.x, _342.y, _342.z, float4(0.0).w);
    _343.w = 0.0;
    float3 _350 = fast::normalize(((_343.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _351 = abs(_350);
    float _352 = _351.z;
    float _354 = _351.y;
    float _356 = precise::max(_352, precise::max(_351.x, _354));
    float2 _365 = select(_351.xy, select(_351.xz, _351.yz, bool2(_354 < _356)), bool2(_352 < _356));
    float2 _371 = select(_365, _365.yx, bool2(_365.x < _365.y));
    float _372 = _371.x;
    float3 _388 = (((_350 / float3(_356)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_372, _371.y / _372, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _389 = float4(_388.x, _388.y, _388.z, _343.w);
    float3 _390 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, _141.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _207).xyz, _219) * PER_MATERIAL.MatDifColor.xyz);
    float4 _391 = float4(_390.x, _390.y, _390.z, float4(0.0).w);
    _391.w = 0.0;
    float4 _393;
    _393.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _141.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _207).x, _134);
    float3 _394 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _219));
    float3 _402 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _394), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _394) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _394) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _403 = float4(_393.x, _402.x, _402.y, _402.z);
    float4 _422;
    float4 _423;
    float4 _424;
    if (_340 == 1)
    {
        float4 _419 = _391;
        _419.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _420 = _389;
        _420.w = 0.0;
        _422 = _419;
        _423 = float4(_403.x, _403.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _424 = _420;
    }
    else
    {
        float4 _414;
        if (_340 == 2)
        {
            float4 _413 = _403;
            _413.z = (fast::clamp((precise::max(precise::max(precise::max(_284, _291 + (_134 * (_296.x - _291))), _308 + (_134 * (_313.x - _308))), _325 + (_134 * (_330.x - _325))) - _284) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _414 = _413;
        }
        else
        {
            _414 = _403;
        }
        _422 = _391;
        _423 = _414;
        _424 = _389;
    }
    float4 _430 = _424;
    _430.w = (float(_340) + (_424.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _430;
    out.out_var_SV_Target1 = _422;
    out.out_var_SV_Target2 = _423;
    return out;
}

