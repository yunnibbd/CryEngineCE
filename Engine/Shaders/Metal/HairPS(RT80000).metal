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
    float4 _119 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _124 = fast::clamp(_119.w * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.y, 0.0, 1.0);
    if ((_124 - 0.0500000007450580596923828125) < 0.0)
    {
        discard_fragment();
    }
    float3 _134 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float3 _140 = _119.xyz * PER_MATERIAL.MatDifColor.xyz;
    float4 _144 = specularTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float _155 = fast::clamp(PER_MATERIAL.MatSpecColor.w, 0.5, 0.89999997615814208984375);
    float4 _159 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _160 = float3(_159.y, _159.x, _108.z);
    float2 _161 = _159.yx;
    _160.z = sqrt(fast::clamp(1.0 + dot(_161, -_161), 0.0, 1.0));
    float3 _170 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _134) * _160);
    float _214;
    if (PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x > 0.0)
    {
        float2 _194 = precise::max(precise::min((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) * CBPerViewGlobal.CV_ScreenSize.xy, CBPerViewGlobal.CV_ScreenSize.xy - float2(1.0)), float2(0.0));
        _214 = _124 * fast::clamp(mix(1.0, fast::clamp(abs(in.in_var_TEXCOORD4.w - (Fwd_SceneDepth.read(uint2(int3(int(_194.x), int(_194.y), 0).xy), 0).x * CBPerViewGlobal.CV_NearFarClipDist.y)) * 100.0, 0.0, 1.0), PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.x), 0.0, 1.0);
    }
    else
    {
        _214 = _124;
    }
    float3 _222 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _253 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _480;
    if (_253 != 0u)
    {
        float4 _263 = float4(_222, 1.0);
        float4 _265 = _263 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _271 = _265.xy / float2(_265.w);
        float _368;
        bool _369;
        do
        {
            float _276 = (_265.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _277 = _271.x;
            float _281 = _271.y;
            if (((((_277 >= 0.0) && (_277 <= 1.0)) && (_281 >= 0.0)) && (_281 <= 1.0)) && (_276 <= 1.0))
            {
                float _367;
                if (false || ((_253 & 16u) != 0u))
                {
                    _367 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _271.xy, _276, level(0.0));
                }
                else
                {
                    float2 _302 = Fwd_ShadowNoise.sample(ssPointWrap, ((_271 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _304 = _302.y;
                    float4 _306 = float4(_302.x, -_304, _304, _302.x);
                    float _308;
                    _308 = 0.0;
                    for (int _311 = 0; float(_311) < 8.0; )
                    {
                        float4 _320 = _306.zwxy;
                        float4 _324 = _271.xyxy;
                        float4 _325 = _324 + ((_306 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_311].xxww) + (_320 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_311].yyzz));
                        float2 _338 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_325.xy, _276).xy, _276, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_325.zw, _276).xy, _276, level(0.0)));
                        int _339 = _311 + 1;
                        float4 _347 = _324 + ((_306 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_339].xxww) + (_320 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_339].yyzz));
                        float2 _360 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_347.xy, _276).xy, _276, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_347.zw, _276).xy, _276, level(0.0)));
                        _308 += dot(float4(_338.x, _338.y, _360.x, _360.y), float4(0.0625));
                        _311 += 2;
                        continue;
                    }
                    _367 = powr(_308, 2.0);
                }
                _368 = _367;
                _369 = true;
                break;
            }
            _368 = 1.0;
            _369 = false;
            break;
        } while(false);
        float _479;
        if ((!_369) && ((_253 & 2u) != 0u))
        {
            float4 _377 = _263 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _404;
            bool _405;
            do
            {
                float2 _386 = _377.xy / float2(_377.w);
                float _387 = (_377.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _388 = _386.x;
                float _392 = _386.y;
                if (((((_388 >= 0.0) && (_388 <= 1.0)) && (_392 >= 0.0)) && (_392 <= 1.0)) && (_387 <= 1.0))
                {
                    _404 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _386.xy, _387, level(0.0));
                    _405 = true;
                    break;
                }
                _404 = 1.0;
                _405 = false;
                break;
            } while(false);
            float _478;
            if ((!_405) && ((_253 & 4u) != 0u))
            {
                float4 _413 = _263 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _440;
                bool _441;
                do
                {
                    float2 _422 = _413.xy / float2(_413.w);
                    float _423 = (_413.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _424 = _422.x;
                    float _428 = _422.y;
                    if (((((_424 >= 0.0) && (_424 <= 1.0)) && (_428 >= 0.0)) && (_428 <= 1.0)) && (_423 <= 1.0))
                    {
                        _440 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _422.xy, _423, level(0.0));
                        _441 = true;
                        break;
                    }
                    _440 = 1.0;
                    _441 = false;
                    break;
                } while(false);
                float _477;
                if ((!_441) && ((_253 & 8u) != 0u))
                {
                    float4 _449 = _263 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _476;
                    do
                    {
                        float2 _458 = _449.xy / float2(_449.w);
                        float _459 = (_449.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _460 = _458.x;
                        float _464 = _458.y;
                        if (((((_460 >= 0.0) && (_460 <= 1.0)) && (_464 >= 0.0)) && (_464 <= 1.0)) && (_459 <= 1.0))
                        {
                            _476 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _458.xy, _459, level(0.0));
                            break;
                        }
                        _476 = 1.0;
                        break;
                    } while(false);
                    _477 = _476;
                }
                else
                {
                    _477 = _440;
                }
                _478 = _477;
            }
            else
            {
                _478 = _404;
            }
            _479 = _478;
        }
        else
        {
            _479 = _368;
        }
        _480 = _479;
    }
    else
    {
        _480 = 1.0;
    }
    float _515;
    if (true && ((_253 & 32u) != 0u))
    {
        float _509 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_222.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_222.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _515 = _480 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _509) : _509);
    }
    else
    {
        _515 = _480;
    }
    float3 _522 = CBPerViewGlobal.CV_SunColor.xyz * _515;
    float3 _526 = fast::normalize((-fast::normalize(in.in_var_TEXCOORD3.xyz)) + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _527 = dot(_170, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _531 = 1.0 + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3.y;
    float _543 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz), _526);
    float _560 = dot(fast::normalize(in.in_var_TEXCOORD2.xyz + ((_170 * in.in_var_TEXCOORD1.w) * PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.w)), _526);
    float4 _578 = float4(((float3(fast::clamp((((_527 + dot(_134, CBPerViewGlobal.CV_SunLightDir.xyz)) * 0.5) + PER_MATERIAL._0ShiftVariation_1DiffuseWrap_2_3.y) / (_531 * _531), 0.0, 1.0)) * _522) * _140) + ((((precise::min(float3(_144.xyz) * PER_MATERIAL.MatSpecColor.xyz, float3(0.04500000178813934326171875)) * powr(sqrt(precise::max(1.0 - (_543 * _543), 0.00999999977648258209228515625)), exp2((10.0 * _155) + 1.0))) + ((PER_MATERIAL.SecondaryHighlightColor.xyz * powr(sqrt(precise::max(1.0 - (_560 * _560), 0.00999999977648258209228515625)), exp2((10.0 * precise::max(_155 / PER_MATERIAL._0SoftIntersection_1AlphaBlendMultiplier_2SecondaryHighlightWidth_3SecondaryHighlightShiftAmount.z, 0.4000000059604644775390625)) + 1.0))) * _140)) * fast::clamp(_527, 0.0, 1.0)) * _522), _214);
    out.out_var_SV_Target0 = float4(_578.x, _578.y, _578.z, _578.w);
    return out;
}

