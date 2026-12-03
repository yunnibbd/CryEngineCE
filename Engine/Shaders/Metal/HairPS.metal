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
    float4 _0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount;
    float4 SecondaryHighlightColor;
    float2 _0ShiftVariation_1DiffuseWrap_2_3;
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

constant float3 _108 = {};

struct HairPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct HairPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment HairPS_out HairPS(HairPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], depth2d<float> Fwd_ShadowMap0 [[texture(0)]], texture2d<float> specularTex [[texture(1)]], texture2d<float> Fwd_CloudShadowMap [[texture(2)]], depth2d<float> Fwd_ShadowMap1 [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> Fwd_ShadowNoise [[texture(5)]], depth2d<float> Fwd_ShadowMap3 [[texture(6)]], texture2d<float> Fwd_SceneDepth [[texture(7)]], depth2d<float> Fwd_ShadowMap2 [[texture(8)]], texture2d<float> diffuseTex [[texture(9)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssPointWrap [[sampler(1)]], sampler ssFwdComparison [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    HairPS_out out = {};
    float4 _120 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _125 = fast::clamp(_120.w * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.y, 0.0, 1.0);
    if ((_125 - 0.0500000007450580596923828125) < 0.0)
    {
        discard_fragment();
    }
    float3 _135 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float3 _141 = _120.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _145 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _156 = fast::clamp(PER_MATERIAL.MatSpecColor.w, 0.5, 0.89999997615814208984375);
    float4 _160 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _161 = float3(_160.y, _160.x, _108.z);
    float2 _162 = _160.yx;
    _161.z = sqrt(fast::clamp(1.0 + dot(_162, -_162), 0.0, 1.0));
    float3 _171 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _135) * _161);
    float _215;
    if (PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x > 0.0)
    {
        float2 _195 = precise::max(precise::min((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) * CBPerViewGlobal.CV_ScreenSize.xy, CBPerViewGlobal.CV_ScreenSize.xy - float2(1.0)), float2(0.0));
        _215 = _125 * fast::clamp(mix(1.0, fast::clamp(abs(in.in_var_TEXCOORD4.w - (Fwd_SceneDepth.read(uint2(int3(int(_195.x), int(_195.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)) * 100.0, 0.0, 1.0), PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x), 0.0, 1.0);
    }
    else
    {
        _215 = _125;
    }
    float3 _223 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _254 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _478;
    if (_254 != 0u)
    {
        float4 _264 = float4(_223, 1.0);
        float4 _266 = _264 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _272 = _266.xy / float2(_266.w);
        float _366;
        bool _367;
        do
        {
            float _277 = (_266.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _278 = _272.x;
            float _282 = _272.y;
            if (((((_278 >= 0.0) && (_278 <= 1.0)) && (_282 >= 0.0)) && (_282 <= 1.0)) && (_277 <= 1.0))
            {
                float _365;
                if (false || ((_254 & 16u) != 0u))
                {
                    _365 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _272.xy, _277, level(0.0));
                }
                else
                {
                    float2 _300 = Fwd_ShadowNoise.sample(ssPointWrap, ((_272 * 1000.0) * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625) * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _302 = _300.y;
                    float4 _304 = float4(_300.x, -_302, _302, _300.x);
                    float _306;
                    _306 = 0.0;
                    for (int _309 = 0; float(_309) < 2.0; )
                    {
                        float4 _318 = _304.zwxy;
                        float4 _322 = _272.xyxy;
                        float4 _323 = _322 + ((_304 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_309].xxww) + (_318 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_309].yyzz));
                        float2 _336 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_323.xy, _277).xy, _277, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_323.zw, _277).xy, _277, level(0.0)));
                        int _337 = _309 + 1;
                        float4 _345 = _322 + ((_304 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_337].xxww) + (_318 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_337].yyzz));
                        float2 _358 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_345.xy, _277).xy, _277, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_345.zw, _277).xy, _277, level(0.0)));
                        _306 += dot(float4(_336.x, _336.y, _358.x, _358.y), float4(0.25));
                        _309 += 2;
                        continue;
                    }
                    _365 = powr(_306, 2.0);
                }
                _366 = _365;
                _367 = true;
                break;
            }
            _366 = 1.0;
            _367 = false;
            break;
        } while(false);
        float _477;
        if ((!_367) && ((_254 & 2u) != 0u))
        {
            float4 _375 = _264 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _402;
            bool _403;
            do
            {
                float2 _384 = _375.xy / float2(_375.w);
                float _385 = (_375.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _386 = _384.x;
                float _390 = _384.y;
                if (((((_386 >= 0.0) && (_386 <= 1.0)) && (_390 >= 0.0)) && (_390 <= 1.0)) && (_385 <= 1.0))
                {
                    _402 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _384.xy, _385, level(0.0));
                    _403 = true;
                    break;
                }
                _402 = 1.0;
                _403 = false;
                break;
            } while(false);
            float _476;
            if ((!_403) && ((_254 & 4u) != 0u))
            {
                float4 _411 = _264 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _438;
                bool _439;
                do
                {
                    float2 _420 = _411.xy / float2(_411.w);
                    float _421 = (_411.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _422 = _420.x;
                    float _426 = _420.y;
                    if (((((_422 >= 0.0) && (_422 <= 1.0)) && (_426 >= 0.0)) && (_426 <= 1.0)) && (_421 <= 1.0))
                    {
                        _438 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _420.xy, _421, level(0.0));
                        _439 = true;
                        break;
                    }
                    _438 = 1.0;
                    _439 = false;
                    break;
                } while(false);
                float _475;
                if ((!_439) && ((_254 & 8u) != 0u))
                {
                    float4 _447 = _264 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _474;
                    do
                    {
                        float2 _456 = _447.xy / float2(_447.w);
                        float _457 = (_447.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _458 = _456.x;
                        float _462 = _456.y;
                        if (((((_458 >= 0.0) && (_458 <= 1.0)) && (_462 >= 0.0)) && (_462 <= 1.0)) && (_457 <= 1.0))
                        {
                            _474 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _456.xy, _457, level(0.0));
                            break;
                        }
                        _474 = 1.0;
                        break;
                    } while(false);
                    _475 = _474;
                }
                else
                {
                    _475 = _438;
                }
                _476 = _475;
            }
            else
            {
                _476 = _402;
            }
            _477 = _476;
        }
        else
        {
            _477 = _366;
        }
        _478 = _477;
    }
    else
    {
        _478 = 1.0;
    }
    float _513;
    if (true && ((_254 & 32u) != 0u))
    {
        float _507 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_223.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_223.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _513 = _478 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _507) : _507);
    }
    else
    {
        _513 = _478;
    }
    float3 _520 = CBPerViewGlobal.CV_SunColor.xyz * _513;
    float3 _524 = fast::normalize((-fast::normalize(in.in_var_TEXCOORD3.xyz)) + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _525 = dot(_171, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _529 = 1.0 + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3.y;
    float _541 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz), _524);
    float _558 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz + ((_171 * in.in_var_TEXCOORD1.w) * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.w)), _524);
    float4 _576 = float4(((float3(fast::clamp((((_525 + dot(_135, CBPerViewGlobal.CV_SunLightDir.xyz)) * 0.5) + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3.y) / (_529 * _529), 0.0, 1.0)) * _520) * _141) + ((((precise::min(float3(_145.xyz) * PER_MATERIAL.MatSpecColor.xyz, float3(0.04500000178813934326171875)) * powr(sqrt(precise::max(1.0 - (_541 * _541), 0.00999999977648258209228515625)), exp2((10.0 * _156) + 1.0))) + ((PER_MATERIAL.SecondaryHighlightColor.xyz * powr(sqrt(precise::max(1.0 - (_558 * _558), 0.00999999977648258209228515625)), exp2((10.0 * precise::max(_156 / PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.z, 0.4000000059604644775390625)) + 1.0))) * _141)) * fast::clamp(_525, 0.0, 1.0)) * _520), _215);
    out.out_var_SV_Target0 = float4(_576.x, _576.y, _576.z, _576.w);
    return out;
}

