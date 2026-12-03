#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[464];
    float4 MatSpecColor;
    char _m1_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float2 _0BumpScale_1BackLightScale_2_3;
    float4 TintColor;
    float _0TintCloudiness_1_2_3;
    char _m5_pad[16];
    float4 _0_1_2_3BumpMapTile;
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

constant float3 _120 = {};

struct GlassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct GlassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], texture2d<float> tintTex [[texture(2)]], texture2d<float> Fwd_CloudShadowMap [[texture(3)]], depth2d<float> Fwd_ShadowMap1 [[texture(4)]], texture2d<float> normalsTex [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> Fwd_ShadowNoise [[texture(7)]], depth2d<float> Fwd_ShadowMap3 [[texture(8)]], texture2d<float> Fwd_SceneDepth [[texture(9)]], depth2d<float> Fwd_ShadowMap2 [[texture(10)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssPointWrap [[sampler(2)]], sampler ssMaterialBilinearClamp [[sampler(3)]], sampler ssFwdComparison [[sampler(4)]], sampler ssMaterialAnisoHigh [[sampler(5)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    GlassPS_out out = {};
    float4 _137 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _138 = _137.xyz;
    float4 _142 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _144 = PER_MATERIAL.MatSpecColor.w * _142.x;
    float4 _160 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _161 = float3(_160.y, _160.x, _120.z);
    float2 _162 = _160.yx;
    _161.z = sqrt(fast::clamp(1.0 + dot(_162, -_162), 0.0, 1.0));
    float3 _170 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _161);
    float3 _178 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _209 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _433;
    if (_209 != 0u)
    {
        float4 _219 = float4(_178, 1.0);
        float4 _221 = _219 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _227 = _221.xy / float2(_221.w);
        float _321;
        bool _322;
        do
        {
            float _232 = (_221.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _233 = _227.x;
            float _237 = _227.y;
            if (((((_233 >= 0.0) && (_233 <= 1.0)) && (_237 >= 0.0)) && (_237 <= 1.0)) && (_232 <= 1.0))
            {
                float _320;
                if (false || ((_209 & 16u) != 0u))
                {
                    _320 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _227.xy, _232, level(0.0));
                }
                else
                {
                    float2 _255 = Fwd_ShadowNoise.sample(ssPointWrap, ((_227 * 1000.0) * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625) * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _257 = _255.y;
                    float4 _259 = float4(_255.x, -_257, _257, _255.x);
                    float _261;
                    _261 = 0.0;
                    for (int _264 = 0; float(_264) < 2.0; )
                    {
                        float4 _273 = _259.zwxy;
                        float4 _277 = _227.xyxy;
                        float4 _278 = _277 + ((_259 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_264].xxww) + (_273 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_264].yyzz));
                        float2 _291 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_278.xy, _232).xy, _232, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_278.zw, _232).xy, _232, level(0.0)));
                        int _292 = _264 + 1;
                        float4 _300 = _277 + ((_259 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_292].xxww) + (_273 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_292].yyzz));
                        float2 _313 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_300.xy, _232).xy, _232, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_300.zw, _232).xy, _232, level(0.0)));
                        _261 += dot(float4(_291.x, _291.y, _313.x, _313.y), float4(0.25));
                        _264 += 2;
                        continue;
                    }
                    _320 = powr(_261, 2.0);
                }
                _321 = _320;
                _322 = true;
                break;
            }
            _321 = 1.0;
            _322 = false;
            break;
        } while(false);
        float _432;
        if ((!_322) && ((_209 & 2u) != 0u))
        {
            float4 _330 = _219 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _357;
            bool _358;
            do
            {
                float2 _339 = _330.xy / float2(_330.w);
                float _340 = (_330.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _341 = _339.x;
                float _345 = _339.y;
                if (((((_341 >= 0.0) && (_341 <= 1.0)) && (_345 >= 0.0)) && (_345 <= 1.0)) && (_340 <= 1.0))
                {
                    _357 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _339.xy, _340, level(0.0));
                    _358 = true;
                    break;
                }
                _357 = 1.0;
                _358 = false;
                break;
            } while(false);
            float _431;
            if ((!_358) && ((_209 & 4u) != 0u))
            {
                float4 _366 = _219 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _393;
                bool _394;
                do
                {
                    float2 _375 = _366.xy / float2(_366.w);
                    float _376 = (_366.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _377 = _375.x;
                    float _381 = _375.y;
                    if (((((_377 >= 0.0) && (_377 <= 1.0)) && (_381 >= 0.0)) && (_381 <= 1.0)) && (_376 <= 1.0))
                    {
                        _393 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _375.xy, _376, level(0.0));
                        _394 = true;
                        break;
                    }
                    _393 = 1.0;
                    _394 = false;
                    break;
                } while(false);
                float _430;
                if ((!_394) && ((_209 & 8u) != 0u))
                {
                    float4 _402 = _219 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _429;
                    do
                    {
                        float2 _411 = _402.xy / float2(_402.w);
                        float _412 = (_402.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _413 = _411.x;
                        float _417 = _411.y;
                        if (((((_413 >= 0.0) && (_413 <= 1.0)) && (_417 >= 0.0)) && (_417 <= 1.0)) && (_412 <= 1.0))
                        {
                            _429 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _411.xy, _412, level(0.0));
                            break;
                        }
                        _429 = 1.0;
                        break;
                    } while(false);
                    _430 = _429;
                }
                else
                {
                    _430 = _393;
                }
                _431 = _430;
            }
            else
            {
                _431 = _357;
            }
            _432 = _431;
        }
        else
        {
            _432 = _321;
        }
        _433 = _432;
    }
    else
    {
        _433 = 1.0;
    }
    float _468;
    if (true && ((_209 & 32u) != 0u))
    {
        float _462 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_178.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_178.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _468 = _433 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _462) : _462);
    }
    else
    {
        _468 = _433;
    }
    float _476 = dot(_170, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _488 = fast::clamp(_476, 0.0, 1.0);
    float3 _490 = ((CBPerViewGlobal.CV_SunColor.xyz * _468) * _488) * ((fast::clamp(0.1500000059604644775390625 - _476, 0.0, 1.0) * fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0)) + fast::clamp(_476 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _491 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _492 = -_491;
    float _493 = 1.0 - _144;
    float _495 = precise::max(_493 * _493, 0.001000000047497451305389404296875);
    float _496 = _495 * _495;
    float3 _498 = fast::normalize(_492 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _500 = fast::clamp(dot(_170, _498), 0.0, 1.0);
    float _504 = (((_500 * _496) - _500) * _500) + 1.0;
    float _507 = dot(_170, _492);
    float _508 = abs(_507);
    float _509 = _508 + 9.9999997473787516355514526367188e-06;
    float3 _577 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _591 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + ((float2(_160.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _577, _577 * _490, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), (mix(_138, float3(fast::clamp(dot(_138, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _498), 0.0, 1.0), 5.0))) * ((_496 / (_504 * _504)) * (0.5 / ((_488 * sqrt((((((-9.9999997473787516355514526367188e-06) - _508) * _496) + _509) * _509) + _496)) + (_509 * sqrt(((((-_488) * _496) + _488) * _488) + _496)))))) * _490, mix(_138, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_507, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _144)))));
    float4 _595 = float4(_591, 1.0);
    float _630 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _640;
    if (abs(_630) > 0.00999999977648258209228515625)
    {
        _640 = (exp(_630 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _630;
    }
    else
    {
        _640 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _641 = length(in.in_var_TEXCOORD3.xyz);
    float _651 = fast::clamp((_641 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _661 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_640 * (_641 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_651 * (2.0 - _651)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _665 = fast::clamp((_178.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _690 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_665 * (2.0 - _665)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_641 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_491, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _661).xyz, _595.xyz, float3(fast::clamp(_661, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_690.x, _690.y, _690.z, _595.w);
    return out;
}

