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
    float4 _136 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _137 = _136.xyz;
    float4 _141 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _143 = PER_MATERIAL.MatSpecColor.w * _141.x;
    float4 _159 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _160 = float3(_159.y, _159.x, _120.z);
    float2 _161 = _159.yx;
    _160.z = sqrt(fast::clamp(1.0 + dot(_161, -_161), 0.0, 1.0));
    float3 _169 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _160);
    float3 _177 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _208 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _435;
    if (_208 != 0u)
    {
        float4 _218 = float4(_177, 1.0);
        float4 _220 = _218 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _226 = _220.xy / float2(_220.w);
        float _323;
        bool _324;
        do
        {
            float _231 = (_220.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _232 = _226.x;
            float _236 = _226.y;
            if (((((_232 >= 0.0) && (_232 <= 1.0)) && (_236 >= 0.0)) && (_236 <= 1.0)) && (_231 <= 1.0))
            {
                float _322;
                if (false || ((_208 & 16u) != 0u))
                {
                    _322 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _226.xy, _231, level(0.0));
                }
                else
                {
                    float4 _255 = Fwd_ShadowNoise.sample(ssPointWrap, ((_226 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)));
                    float2 _257 = _255.xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _259 = _257.y;
                    float4 _261 = float4(_257.x, -_259, _259, _257.x);
                    float _263;
                    _263 = 0.0;
                    for (int _266 = 0; float(_266) < 8.0; )
                    {
                        float4 _275 = _261.zwxy;
                        float4 _279 = _226.xyxy;
                        float4 _280 = _279 + ((_261 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_266].xxww) + (_275 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_266].yyzz));
                        float2 _293 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_280.xy, _231).xy, _231, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_280.zw, _231).xy, _231, level(0.0)));
                        int _294 = _266 + 1;
                        float4 _302 = _279 + ((_261 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_294].xxww) + (_275 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_294].yyzz));
                        float2 _315 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_302.xy, _231).xy, _231, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_302.zw, _231).xy, _231, level(0.0)));
                        _263 += dot(float4(_293.x, _293.y, _315.x, _315.y), float4(0.0625));
                        _266 += 2;
                        continue;
                    }
                    _322 = powr(_263, 2.0);
                }
                _323 = _322;
                _324 = true;
                break;
            }
            _323 = 1.0;
            _324 = false;
            break;
        } while(false);
        float _434;
        if ((!_324) && ((_208 & 2u) != 0u))
        {
            float4 _332 = _218 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _359;
            bool _360;
            do
            {
                float2 _341 = _332.xy / float2(_332.w);
                float _342 = (_332.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _343 = _341.x;
                float _347 = _341.y;
                if (((((_343 >= 0.0) && (_343 <= 1.0)) && (_347 >= 0.0)) && (_347 <= 1.0)) && (_342 <= 1.0))
                {
                    _359 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _341.xy, _342, level(0.0));
                    _360 = true;
                    break;
                }
                _359 = 1.0;
                _360 = false;
                break;
            } while(false);
            float _433;
            if ((!_360) && ((_208 & 4u) != 0u))
            {
                float4 _368 = _218 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _395;
                bool _396;
                do
                {
                    float2 _377 = _368.xy / float2(_368.w);
                    float _378 = (_368.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _379 = _377.x;
                    float _383 = _377.y;
                    if (((((_379 >= 0.0) && (_379 <= 1.0)) && (_383 >= 0.0)) && (_383 <= 1.0)) && (_378 <= 1.0))
                    {
                        _395 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _377.xy, _378, level(0.0));
                        _396 = true;
                        break;
                    }
                    _395 = 1.0;
                    _396 = false;
                    break;
                } while(false);
                float _432;
                if ((!_396) && ((_208 & 8u) != 0u))
                {
                    float4 _404 = _218 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _431;
                    do
                    {
                        float2 _413 = _404.xy / float2(_404.w);
                        float _414 = (_404.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _415 = _413.x;
                        float _419 = _413.y;
                        if (((((_415 >= 0.0) && (_415 <= 1.0)) && (_419 >= 0.0)) && (_419 <= 1.0)) && (_414 <= 1.0))
                        {
                            _431 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _413.xy, _414, level(0.0));
                            break;
                        }
                        _431 = 1.0;
                        break;
                    } while(false);
                    _432 = _431;
                }
                else
                {
                    _432 = _395;
                }
                _433 = _432;
            }
            else
            {
                _433 = _359;
            }
            _434 = _433;
        }
        else
        {
            _434 = _323;
        }
        _435 = _434;
    }
    else
    {
        _435 = 1.0;
    }
    float _470;
    if (true && ((_208 & 32u) != 0u))
    {
        float _464 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_177.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_177.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _470 = _435 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _464) : _464);
    }
    else
    {
        _470 = _435;
    }
    float _478 = dot(_169, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _490 = fast::clamp(_478, 0.0, 1.0);
    float3 _492 = ((CBPerViewGlobal.CV_SunColor.xyz * _470) * _490) * ((fast::clamp(0.1500000059604644775390625 - _478, 0.0, 1.0) * fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0)) + fast::clamp(_478 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _493 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _494 = -_493;
    float _495 = 1.0 - _143;
    float _497 = precise::max(_495 * _495, 0.001000000047497451305389404296875);
    float _498 = _497 * _497;
    float3 _500 = fast::normalize(_494 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _502 = fast::clamp(dot(_169, _500), 0.0, 1.0);
    float _506 = (((_502 * _498) - _502) * _502) + 1.0;
    float _509 = dot(_169, _494);
    float _510 = abs(_509);
    float _511 = _510 + 9.9999997473787516355514526367188e-06;
    float3 _579 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _593 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + ((float2(_159.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _579, _579 * _492, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), (mix(_137, float3(fast::clamp(dot(_137, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _500), 0.0, 1.0), 5.0))) * ((_498 / (_506 * _506)) * (0.5 / ((_490 * sqrt((((((-9.9999997473787516355514526367188e-06) - _510) * _498) + _511) * _511) + _498)) + (_511 * sqrt(((((-_490) * _498) + _490) * _490) + _498)))))) * _492, mix(_137, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_509, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _143)))));
    float4 _597 = float4(_593, 1.0);
    float _632 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _642;
    if (abs(_632) > 0.00999999977648258209228515625)
    {
        _642 = (exp(_632 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _632;
    }
    else
    {
        _642 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _643 = length(in.in_var_TEXCOORD3.xyz);
    float _653 = fast::clamp((_643 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _663 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_642 * (_643 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_653 * (2.0 - _653)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _667 = fast::clamp((_177.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _692 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_667 * (2.0 - _667)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_643 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_493, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _663).xyz, _597.xyz, float3(fast::clamp(_663, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_692.x, _692.y, _692.z, _597.w);
    return out;
}

