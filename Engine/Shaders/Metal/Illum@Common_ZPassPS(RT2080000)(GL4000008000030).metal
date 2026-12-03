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

constant float _102 = {};
constant float3 _103 = {};
constant float _105 = {};
constant float4 _106 = {};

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
    uint2 _126 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _128 = float(_126.x);
    float _130 = float(_126.y);
    float2 _131 = float2(_128, _130);
    float3 _137 = float3((float2(1.0) / _131) * precise::min(_128, _130), 1.0);
    float3x3 _138 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _141 = fast::normalize((in.in_var_TEXCOORD4 * _138) * _137);
    float4 _157 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _163 = fast::clamp(powr((in.in_var_COLOR0.w * _157.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _164 = in.in_var_TEXCOORD0.xy * _131;
    float2 _169 = abs(dfdx(_164)) + abs(dfdy(_164));
    float2 _181 = (float2(_141.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_141.z * (-15.0));
    float2 _185 = in.in_var_TEXCOORD0.xy - (_181 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float4 _189 = heightTex.sample(ssMaterialTrilinear, _185);
    float _190 = _189.x;
    float2 _200 = _185 + _181;
    float4 _203 = float4(_200, 0.0, log2(precise::max(_169.x, _169.y)));
    float4 _207 = heightTex.sample(ssMaterialTrilinear, _200);
    float _208 = _207.x;
    float4 _220;
    float _223;
    float _225;
    float _225_copy;
    float _229;
    _220 = _203;
    _223 = 0.933333337306976318359375;
    _225 = _208 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_203.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _208));
    _229 = _190 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_185 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _190));
    float4 _221;
    float _224;
    float _226;
    for (int _227 = 0; _227 < 15; _220 = _221, _223 = _224, _225_copy = _225, _225 = _226, _227++, _229 = _225_copy)
    {
        if (_225 >= _223)
        {
            break;
        }
        _224 = _223 - 0.066666670143604278564453125;
        float2 _237 = _220.xy + _181;
        _221 = float4(_237.x, _237.y, _220.z, _220.w);
        float2 _240 = _237.xy;
        float4 _243 = heightTex.sample(ssMaterialTrilinear, _240, level(_220.w));
        float _244 = _243.x;
        _226 = _244 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, float4(_240 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y, _105, _220.w).xy, level(_220.w)).x - _244));
    }
    float _257 = _223 + 0.066666670143604278564453125;
    float _258 = _223 - _225;
    float _259 = _257 - _229;
    float2 _260 = _181 * 15.0;
    float4 _266 = float4(_260, _260 + _185);
    float4 _268;
    _268 = _220;
    float4 _269;
    float _272;
    float _274;
    float _276;
    float _278;
    float _280;
    float _271 = _223;
    float _273 = _257;
    float _275 = _259;
    float _277 = _258;
    float _279 = 1.0;
    int _281 = 0;
    for (; _281 < 10; _268 = _269, _271 = _272, _273 = _274, _275 = _276, _277 = _278, _279 = _280, _281++)
    {
        if (abs(_279) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _294 = ((_273 * _277) - (_271 * _275)) / (_277 - _275);
        float2 _299 = (_266.xy * (-_294)) + _266.zw;
        _269 = float4(_299.x, _299.y, _268.z, _268.w);
        float2 _302 = _299.xy;
        float4 _305 = heightTex.sample(ssMaterialTrilinear, _302, level(_268.w));
        float _306 = _305.x;
        float2 _308 = _302 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        _280 = _294 - (_306 + (_163 * (heightTex.sample(ssMaterialTrilinear, float4(_308, _105, _268.w).xy, level(_268.w)).x - _306)));
        bool _320 = _280 < 0.0;
        _272 = _320 ? _294 : _271;
        _274 = _320 ? _273 : _294;
        _276 = _320 ? _275 : _280;
        _278 = _320 ? _280 : _277;
    }
    float2 _325 = float3(_268.xy, _102).xy;
    float4 _328 = normalsTex.sample(ssMaterialAnisoHigh, _325);
    float3 _329 = float3(_328.y, _328.x, _103.z);
    float2 _330 = _328.yx;
    _329.z = sqrt(fast::clamp(1.0 + dot(_330, -_330), 0.0, 1.0));
    float2 _338 = _325 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _341 = Bump2Tex.sample(ssMaterialAnisoHigh, _338);
    float3 _342 = float3(_341.y, _341.x, _103.z);
    float2 _343 = _341.yx;
    _342.z = sqrt(fast::clamp(1.0 + dot(_343, -_343), 0.0, 1.0));
    float3 _350 = float3(_163);
    float2 _403 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _138) * _137).xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z;
    float4 _407 = heightTex.sample(ssMaterialTrilinear, _325);
    float _408 = _407.x;
    float4 _412 = Height2Tex.sample(ssMaterialTrilinear, _338);
    float2 _418 = _325 + (_403 * 1.0);
    float4 _422 = heightTex.sample(ssMaterialTrilinear, _418);
    float _423 = _422.x;
    float2 _435 = _325 + (_403 * 0.875);
    float4 _439 = heightTex.sample(ssMaterialTrilinear, _435);
    float _440 = _439.x;
    float2 _452 = _325 + (_403 * 0.75);
    float4 _456 = heightTex.sample(ssMaterialTrilinear, _452);
    float _457 = _456.x;
    float2 _469 = _325 + (_403 * 0.625);
    float4 _473 = heightTex.sample(ssMaterialTrilinear, _469);
    float _474 = _473.x;
    float2 _486 = _325 + (_403 * 0.5);
    float4 _490 = heightTex.sample(ssMaterialTrilinear, _486);
    float _491 = _490.x;
    float2 _503 = _325 + (_403 * 0.375);
    float4 _507 = heightTex.sample(ssMaterialTrilinear, _503);
    float _508 = _507.x;
    float2 _520 = _325 + (_403 * 0.25);
    float4 _524 = heightTex.sample(ssMaterialTrilinear, _520);
    float _525 = _524.x;
    float2 _537 = _325 + (_403 * 0.125);
    float4 _541 = heightTex.sample(ssMaterialTrilinear, _537);
    float _542 = _541.x;
    float _552 = precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _423 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_418 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _423))), _440 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_435 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _440))), _457 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_452 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _457))), _474 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_469 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _474))), _491 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_486 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _491))), _508 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_503 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _508))), _525 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_520 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _525))), _542 + (_163 * (Height2Tex.sample(ssMaterialTrilinear, (_537 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _542)));
    int _557 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _559 = (fast::normalize(_138 * mix(_329, _342, _350)) * 0.5) + float3(0.5);
    float4 _560 = float4(_559.x, _559.y, _559.z, float4(0.0).w);
    _560.w = 0.0;
    float3 _567 = fast::normalize(((_560.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _568 = abs(_567);
    float _569 = _568.z;
    float _571 = _568.y;
    float _573 = precise::max(_569, precise::max(_568.x, _571));
    float2 _582 = select(_568.xy, select(_568.xz, _568.yz, bool2(_571 < _573)), bool2(_569 < _573));
    float2 _588 = select(_582, _582.yx, bool2(_582.x < _582.y));
    float _589 = _588.x;
    float3 _605 = (((_567 / float3(_573)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_589, _588.y / _589, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _606 = float4(_605.x, _605.y, _605.z, _560.w);
    float3 _607 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, _325).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _338).xyz, _350) * PER_MATERIAL.MatDifColor.xyz);
    float4 _608 = float4(_607.x, _607.y, _607.z, float4(0.0).w);
    _608.w = 0.0;
    float4 _610;
    _610.x = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _325).x, smoothness2Tex.sample(ssMaterialTrilinear, _338).x, _163);
    float3 _611 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _350));
    float3 _619 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _611), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _611) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _611) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _620 = float4(_610.x, _619.x, _619.y, _619.z);
    float4 _639;
    float4 _640;
    float4 _641;
    if (_557 == 1)
    {
        float4 _636 = _608;
        _636.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _637 = _606;
        _637.w = 0.0;
        _639 = _636;
        _640 = float4(_620.x, _620.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _641 = _637;
    }
    else
    {
        float4 _631;
        if (_557 == 2)
        {
            float4 _630 = _620;
            _630.z = (fast::clamp((_552 - (_408 + (_163 * (_412.x - _408)))) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _631 = _630;
        }
        else
        {
            _631 = _620;
        }
        _639 = _608;
        _640 = _631;
        _641 = _606;
    }
    float4 _647 = _641;
    _647.w = (float(_557) + (_641.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _647;
    out.out_var_SV_Target1 = _639;
    out.out_var_SV_Target2 = _640;
    return out;
}

