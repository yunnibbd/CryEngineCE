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
    float4 _0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing;
    float4 IrisColor;
    float2 _0CorneaRefraction_1CorneaSmoothness_2_3;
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

struct anon_cbFog
{
    float4 vfParams;
    float4 vfRampParams;
    float4 vfSunDir;
    packed_float3 vfColGradBase;
    float padding0;
    packed_float3 vfColGradDelta;
    float padding1;
    float4 vfColGradParams;
    float4 vfColGradRadial;
    float4 vfShadowDarkening;
    float4 vfShadowDarkeningSunAmb;
};

struct anon_cbVoxelFog
{
    float4 vfSamplingParams;
    float4 vfDistributionParams;
    float4 vfScatteringParams;
    float4 vfScatteringBlendParams;
    float4 vfScatteringColor;
    float4 vfScatteringSecondaryColor;
    float4 vfHeightDensityParams;
    float4 vfHeightDensityRampParams;
    float4 vfDistanceParams;
    float4 vfGlobalEnvProbeParams0;
    float4 vfGlobalEnvProbeParams1;
};

struct anon_cbShadowSampling
{
    float4x4 TexGen0;
    float4x4 TexGen1;
    float4x4 TexGen2;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 fDepthTestBias;
    float4 fOneDivFarDist;
    float4 fKernelRadius;
    float4 CloudShadowParams;
    float4 CloudShadowAnimParams;
    float4 irreg_kernel_2d[8];
};

struct anon_cbClouds
{
    float4 CloudShadingColorSun;
    float4 CloudShadingColorSky;
};

struct anon_cbSVOGI
{
    float4 IntegrationMode;
};

struct type_CBPerPassForward
{
    anon_cbFog cbFog;
    anon_cbVoxelFog cbVoxelFog;
    anon_cbShadowSampling cbShadowSampling;
    anon_cbClouds cbClouds;
    anon_cbSVOGI cbSVOGI;
};

constant float3 _90 = {};
constant float _91 = {};

struct EyePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct EyePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
};

fragment EyePS_out EyePS(EyePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> corneaBumpTex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]])
{
    EyePS_out out = {};
    float3 _102 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float3x3 _104 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _102);
    float4 _114 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float4 _120 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _125 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _126 = -_125;
    float3 _127 = _126 * _104;
    uint2 _134 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float2 _140 = in.in_var_TEXCOORD0.xy * float2(float(_134.x), float(_134.y));
    float2 _141 = dfdx(_140);
    float2 _142 = dfdy(_140);
    float2 _145 = abs(_141) + abs(_142);
    float _149 = log2(precise::max(_145.x, _145.y));
    float2 _152 = float2(in.in_var_TEXCOORD0.xy);
    float2 _163 = (float2(_127.xy) * (PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.x * 10.0)) / float2(_127.z * (-8.0));
    float4 _167 = float4(_152 + _163, 0.0, _149);
    float4 _175;
    float _178;
    float _180;
    float _180_copy;
    float _184;
    _175 = _167;
    _178 = 0.875;
    _180 = heightTex.sample(ssMaterialTrilinear, _167.xy, level(_149)).x;
    _184 = heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float4 _176;
    float _179;
    float _181;
    for (int _182 = 0; _182 < 8; _175 = _176, _178 = _179, _180_copy = _180, _180 = _181, _182++, _184 = _180_copy)
    {
        if (_180 >= _178)
        {
            break;
        }
        _179 = _178 - 0.125;
        float2 _192 = _175.xy + _163;
        _176 = float4(_192.x, _192.y, _175.z, _175.w);
        _181 = heightTex.sample(ssMaterialTrilinear, _192.xy, level(_175.w)).x;
    }
    float _199 = _178 + 0.125;
    float _200 = _178 - _180;
    float _201 = _199 - _184;
    float2 _202 = _163 * 8.0;
    float4 _208 = float4(_202, _202 + _152);
    float4 _210;
    _210 = _175;
    float4 _211;
    float _214;
    float _216;
    float _218;
    float _220;
    float _222;
    float _213 = _178;
    float _215 = _199;
    float _217 = _201;
    float _219 = _200;
    float _221 = 1.0;
    int _223 = 0;
    for (; _223 < 10; _210 = _211, _213 = _214, _215 = _216, _217 = _218, _219 = _220, _221 = _222, _223++)
    {
        if (abs(_221) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _236 = ((_215 * _219) - (_213 * _217)) / (_219 - _217);
        float2 _241 = (_208.xy * (-_236)) + _208.zw;
        _211 = float4(_241.x, _241.y, _210.z, _210.w);
        _222 = _236 - heightTex.sample(ssMaterialTrilinear, _241.xy, level(_210.w)).x;
        bool _249 = _222 < 0.0;
        _214 = _249 ? _236 : _213;
        _216 = _249 ? _215 : _236;
        _218 = _249 ? _217 : _222;
        _220 = _249 ? _222 : _219;
    }
    float2 _251 = _210.xy - _152;
    float4 _255 = corneaBumpTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _256 = float3(_255.y, _255.x, _90.z);
    float2 _257 = _255.yx;
    _256.z = sqrt(fast::clamp(1.0 + dot(_257, -_257), 0.0, 1.0));
    float3 _265 = fast::normalize(_104 * _256);
    float2 _281 = in.in_var_TEXCOORD0.xy + (_251 + float2(((refract(_127, _256, 0.75) * PER_MATERIAL._0CorneaRefraction_1CorneaSmoothness_2_3.x) * diffuseTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy + _251)).w).xy));
    float4 _285 = diffuseTex.sample(ssMaterialAnisoHigh, _281);
    float _286 = _285.w;
    float3 _294 = _285.xyz;
    float4 _308 = normalsTex.sample(ssMaterialAnisoHigh, _281);
    float3 _309 = float3(_308.y, _308.x, _90.z);
    float2 _310 = _308.yx;
    _309.z = sqrt(fast::clamp(1.0 + dot(_310, -_310), 0.0, 1.0));
    float2 _325 = (-corneaBumpTex.sample(ssMaterialAnisoHigh, _281).yx) * 4.0;
    float3 _326 = float3(_325.x, _325.y, _90.z);
    float2 _327 = _325.xy;
    _326.z = sqrt(fast::clamp(1.0 + dot(_327, -_327), 0.0, 1.0));
    float3 _341 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _342 = dot(CBPerViewGlobal.CV_SunLightDir.xyz, _102);
    float _348 = 1.0 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.z;
    float3 _355 = CBPerViewGlobal.CV_SunLightDir.xyz * _104;
    float _368 = 1.0 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.y;
    float _379 = exp2((10.0 * mix(PER_MATERIAL.MatSpecColor.w * _114.x, PER_MATERIAL._0CorneaRefraction_1CorneaSmoothness_2_3.y, _120.w)) + 1.0);
    float2 _391 = float2(_355.xy) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.x;
    float4 _399 = heightTex.sample(ssMaterialTrilinear, float4(_281, 0.0, _149).xy, level(_149));
    float _400 = _399.x;
    float3 _445 = (float3(mix(fast::clamp((_342 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.y) / (_368 * _368), 0.0, 1.0), ((powr(fast::clamp((dot(fast::normalize(_104 * _309), CBPerViewGlobal.CV_SunLightDir.xyz) + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.z) / _348, 0.0, 1.0), 2.0) * 3.0) / (2.0 * _348)) * mix(1.0, 0.5 + (fast::clamp(powr(dot(_355, fast::normalize(_326)), 8.0), 0.0, 1.0) * 2.0), powr(fast::clamp(_342 + 0.20000000298023223876953125, 0.0, 1.0), 0.20000000298023223876953125)), _286)) * (1.0 - (fast::clamp((precise::max(precise::max(precise::max(_400, heightTex.sample(ssMaterialTrilinear, float4(_281 + (_391 * 1.0), 0.0, _149).xy, level(_149)).x), heightTex.sample(ssMaterialTrilinear, float4(_281 + (_391 * 0.66600000858306884765625), 0.0, _149).xy, level(_149)).x), heightTex.sample(ssMaterialTrilinear, float4(_281 + (_391 * 0.333000004291534423828125), 0.0, _149).xy, level(_149)).x) - _400) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.w, 0.0, 1.0) * _286))) * _341;
    float _488 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _498;
    if (abs(_488) > 0.00999999977648258209228515625)
    {
        _498 = (exp(_488 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _488;
    }
    else
    {
        _498 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _499 = length(in.in_var_TEXCOORD3.xyz);
    float _509 = fast::clamp((_499 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _519 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_498 * (_499 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_509 * (2.0 - _509)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _523 = fast::clamp(((in.in_var_TEXCOORD3.xyz + float3(_91, _91, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w)).z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _548 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_523 * (2.0 - _523)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_499 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_125, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _519).xyz, ((_445 * (mix(fast::clamp(float3((PER_MATERIAL.IrisColor * 2.0).xyz) * _294, float3(0.0), float3(1.0)), _294, float3(powr(1.0 - _286, 8.0))) * PER_MATERIAL.MatDifColor.xyz)) + ((((PER_MATERIAL.MatSpecColor.xyz * (((_379 * 0.125) + 0.25) * powr(fast::clamp(dot(_265, fast::normalize(_126 + CBPerViewGlobal.CV_SunLightDir.xyz)), 0.0, 1.0), _379))) * dot(CBPerViewGlobal.CV_SunLightDir.xyz, _265)) * _341) * 1.0)).xyz, float3(fast::clamp(_519, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_548.x, _548.y, _548.z, float4(0.0, 0.0, 0.0, 1.0).w);
    return out;
}

