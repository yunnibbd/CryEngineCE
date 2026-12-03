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

constant float3 _117 = {};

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

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(2)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], texture2d<float> Fwd_CloudShadowMap [[texture(2)]], depth2d<float> Fwd_ShadowMap1 [[texture(3)]], texture2d<float> normalsTex [[texture(4)]], texture2d<float> smoothnessTex [[texture(5)]], texture2d<float> Fwd_ShadowNoise [[texture(6)]], depth2d<float> Fwd_ShadowMap3 [[texture(7)]], texture2d<float> Fwd_SceneDepth [[texture(8)]], depth2d<float> Fwd_ShadowMap2 [[texture(9)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssPointWrap [[sampler(2)]], sampler ssMaterialBilinearClamp [[sampler(3)]], sampler ssFwdComparison [[sampler(4)]], sampler ssMaterialAnisoHigh [[sampler(5)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    GlassPS_out out = {};
    float4 _136 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _138 = PER_MATERIAL.MatSpecColor.w * _136.x;
    float4 _154 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _155 = float3(_154.y, _154.x, _117.z);
    float2 _156 = _154.yx;
    _155.z = sqrt(fast::clamp(1.0 + dot(_156, -_156), 0.0, 1.0));
    float3 _164 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _155);
    float3 _172 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _203 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _430;
    if (_203 != 0u)
    {
        float4 _213 = float4(_172, 1.0);
        float4 _215 = _213 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _221 = _215.xy / float2(_215.w);
        float _318;
        bool _319;
        do
        {
            float _226 = (_215.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _227 = _221.x;
            float _231 = _221.y;
            if (((((_227 >= 0.0) && (_227 <= 1.0)) && (_231 >= 0.0)) && (_231 <= 1.0)) && (_226 <= 1.0))
            {
                float _317;
                if (false || ((_203 & 16u) != 0u))
                {
                    _317 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _221.xy, _226, level(0.0));
                }
                else
                {
                    float2 _252 = Fwd_ShadowNoise.sample(ssPointWrap, ((_221 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)), level(0.0)).xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _254 = _252.y;
                    float4 _256 = float4(_252.x, -_254, _254, _252.x);
                    float _258;
                    _258 = 0.0;
                    for (int _261 = 0; float(_261) < 8.0; )
                    {
                        float4 _270 = _256.zwxy;
                        float4 _274 = _221.xyxy;
                        float4 _275 = _274 + ((_256 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_261].xxww) + (_270 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_261].yyzz));
                        float2 _288 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_275.xy, _226).xy, _226, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_275.zw, _226).xy, _226, level(0.0)));
                        int _289 = _261 + 1;
                        float4 _297 = _274 + ((_256 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_289].xxww) + (_270 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_289].yyzz));
                        float2 _310 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_297.xy, _226).xy, _226, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_297.zw, _226).xy, _226, level(0.0)));
                        _258 += dot(float4(_288.x, _288.y, _310.x, _310.y), float4(0.0625));
                        _261 += 2;
                        continue;
                    }
                    _317 = powr(_258, 2.0);
                }
                _318 = _317;
                _319 = true;
                break;
            }
            _318 = 1.0;
            _319 = false;
            break;
        } while(false);
        float _429;
        if ((!_319) && ((_203 & 2u) != 0u))
        {
            float4 _327 = _213 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _354;
            bool _355;
            do
            {
                float2 _336 = _327.xy / float2(_327.w);
                float _337 = (_327.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _338 = _336.x;
                float _342 = _336.y;
                if (((((_338 >= 0.0) && (_338 <= 1.0)) && (_342 >= 0.0)) && (_342 <= 1.0)) && (_337 <= 1.0))
                {
                    _354 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _336.xy, _337, level(0.0));
                    _355 = true;
                    break;
                }
                _354 = 1.0;
                _355 = false;
                break;
            } while(false);
            float _428;
            if ((!_355) && ((_203 & 4u) != 0u))
            {
                float4 _363 = _213 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _390;
                bool _391;
                do
                {
                    float2 _372 = _363.xy / float2(_363.w);
                    float _373 = (_363.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _374 = _372.x;
                    float _378 = _372.y;
                    if (((((_374 >= 0.0) && (_374 <= 1.0)) && (_378 >= 0.0)) && (_378 <= 1.0)) && (_373 <= 1.0))
                    {
                        _390 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _372.xy, _373, level(0.0));
                        _391 = true;
                        break;
                    }
                    _390 = 1.0;
                    _391 = false;
                    break;
                } while(false);
                float _427;
                if ((!_391) && ((_203 & 8u) != 0u))
                {
                    float4 _399 = _213 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _426;
                    do
                    {
                        float2 _408 = _399.xy / float2(_399.w);
                        float _409 = (_399.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _410 = _408.x;
                        float _414 = _408.y;
                        if (((((_410 >= 0.0) && (_410 <= 1.0)) && (_414 >= 0.0)) && (_414 <= 1.0)) && (_409 <= 1.0))
                        {
                            _426 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _408.xy, _409, level(0.0));
                            break;
                        }
                        _426 = 1.0;
                        break;
                    } while(false);
                    _427 = _426;
                }
                else
                {
                    _427 = _390;
                }
                _428 = _427;
            }
            else
            {
                _428 = _354;
            }
            _429 = _428;
        }
        else
        {
            _429 = _318;
        }
        _430 = _429;
    }
    else
    {
        _430 = 1.0;
    }
    float _465;
    if (true && ((_203 & 32u) != 0u))
    {
        float _459 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_172.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_172.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _465 = _430 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _459) : _459);
    }
    else
    {
        _465 = _430;
    }
    float _473 = dot(_164, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _485 = fast::clamp(_473, 0.0, 1.0);
    float3 _487 = ((CBPerViewGlobal.CV_SunColor.xyz * _465) * _485) * ((fast::clamp(0.1500000059604644775390625 - _473, 0.0, 1.0) * fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0)) + fast::clamp(_473 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _489 = -fast::normalize(in.in_var_TEXCOORD3.xyz);
    float _490 = 1.0 - _138;
    float _492 = precise::max(_490 * _490, 0.001000000047497451305389404296875);
    float _493 = _492 * _492;
    float3 _495 = fast::normalize(_489 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _497 = fast::clamp(dot(_164, _495), 0.0, 1.0);
    float _501 = (((_497 * _493) - _497) * _497) + 1.0;
    float _504 = dot(_164, _489);
    float _505 = abs(_504);
    float _506 = _505 + 9.9999997473787516355514526367188e-06;
    float3 _574 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _588 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + ((float2(_154.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _574, _574 * _487, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), (mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _495), 0.0, 1.0), 5.0))) * ((_493 / (_501 * _501)) * (0.5 / ((_485 * sqrt((((((-9.9999997473787516355514526367188e-06) - _505) * _493) + _506) * _506) + _493)) + (_506 * sqrt(((((-_485) * _493) + _485) * _485) + _493)))))) * _487, mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_504, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _138)))));
    float4 _592 = float4(_588, 1.0);
    out.out_var_SV_Target0 = float4(_592.x, _592.y, _592.z, _592.w);
    return out;
}

