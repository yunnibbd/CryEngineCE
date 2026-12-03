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
    float4 _137 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _139 = PER_MATERIAL.MatSpecColor.w * _137.x;
    float4 _155 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _156 = float3(_155.y, _155.x, _117.z);
    float2 _157 = _155.yx;
    _156.z = sqrt(fast::clamp(1.0 + dot(_157, -_157), 0.0, 1.0));
    float3 _165 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _156);
    float3 _173 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _204 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _428;
    if (_204 != 0u)
    {
        float4 _214 = float4(_173, 1.0);
        float4 _216 = _214 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _222 = _216.xy / float2(_216.w);
        float _316;
        bool _317;
        do
        {
            float _227 = (_216.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _228 = _222.x;
            float _232 = _222.y;
            if (((((_228 >= 0.0) && (_228 <= 1.0)) && (_232 >= 0.0)) && (_232 <= 1.0)) && (_227 <= 1.0))
            {
                float _315;
                if (false || ((_204 & 16u) != 0u))
                {
                    _315 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _222.xy, _227, level(0.0));
                }
                else
                {
                    float2 _250 = Fwd_ShadowNoise.sample(ssPointWrap, ((_222 * 1000.0) * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625) * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _252 = _250.y;
                    float4 _254 = float4(_250.x, -_252, _252, _250.x);
                    float _256;
                    _256 = 0.0;
                    for (int _259 = 0; float(_259) < 2.0; )
                    {
                        float4 _268 = _254.zwxy;
                        float4 _272 = _222.xyxy;
                        float4 _273 = _272 + ((_254 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_259].xxww) + (_268 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_259].yyzz));
                        float2 _286 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_273.xy, _227).xy, _227, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_273.zw, _227).xy, _227, level(0.0)));
                        int _287 = _259 + 1;
                        float4 _295 = _272 + ((_254 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_287].xxww) + (_268 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_287].yyzz));
                        float2 _308 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_295.xy, _227).xy, _227, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_295.zw, _227).xy, _227, level(0.0)));
                        _256 += dot(float4(_286.x, _286.y, _308.x, _308.y), float4(0.25));
                        _259 += 2;
                        continue;
                    }
                    _315 = powr(_256, 2.0);
                }
                _316 = _315;
                _317 = true;
                break;
            }
            _316 = 1.0;
            _317 = false;
            break;
        } while(false);
        float _427;
        if ((!_317) && ((_204 & 2u) != 0u))
        {
            float4 _325 = _214 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _352;
            bool _353;
            do
            {
                float2 _334 = _325.xy / float2(_325.w);
                float _335 = (_325.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _336 = _334.x;
                float _340 = _334.y;
                if (((((_336 >= 0.0) && (_336 <= 1.0)) && (_340 >= 0.0)) && (_340 <= 1.0)) && (_335 <= 1.0))
                {
                    _352 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _334.xy, _335, level(0.0));
                    _353 = true;
                    break;
                }
                _352 = 1.0;
                _353 = false;
                break;
            } while(false);
            float _426;
            if ((!_353) && ((_204 & 4u) != 0u))
            {
                float4 _361 = _214 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _388;
                bool _389;
                do
                {
                    float2 _370 = _361.xy / float2(_361.w);
                    float _371 = (_361.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _372 = _370.x;
                    float _376 = _370.y;
                    if (((((_372 >= 0.0) && (_372 <= 1.0)) && (_376 >= 0.0)) && (_376 <= 1.0)) && (_371 <= 1.0))
                    {
                        _388 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _370.xy, _371, level(0.0));
                        _389 = true;
                        break;
                    }
                    _388 = 1.0;
                    _389 = false;
                    break;
                } while(false);
                float _425;
                if ((!_389) && ((_204 & 8u) != 0u))
                {
                    float4 _397 = _214 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _424;
                    do
                    {
                        float2 _406 = _397.xy / float2(_397.w);
                        float _407 = (_397.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _408 = _406.x;
                        float _412 = _406.y;
                        if (((((_408 >= 0.0) && (_408 <= 1.0)) && (_412 >= 0.0)) && (_412 <= 1.0)) && (_407 <= 1.0))
                        {
                            _424 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _406.xy, _407, level(0.0));
                            break;
                        }
                        _424 = 1.0;
                        break;
                    } while(false);
                    _425 = _424;
                }
                else
                {
                    _425 = _388;
                }
                _426 = _425;
            }
            else
            {
                _426 = _352;
            }
            _427 = _426;
        }
        else
        {
            _427 = _316;
        }
        _428 = _427;
    }
    else
    {
        _428 = 1.0;
    }
    float _463;
    if (true && ((_204 & 32u) != 0u))
    {
        float _457 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_173.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_173.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _463 = _428 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _457) : _457);
    }
    else
    {
        _463 = _428;
    }
    float _471 = dot(_165, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _483 = fast::clamp(_471, 0.0, 1.0);
    float3 _485 = ((CBPerViewGlobal.CV_SunColor.xyz * _463) * _483) * ((fast::clamp(0.1500000059604644775390625 - _471, 0.0, 1.0) * fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0)) + fast::clamp(_471 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _487 = -fast::normalize(in.in_var_TEXCOORD3.xyz);
    float _488 = 1.0 - _139;
    float _490 = precise::max(_488 * _488, 0.001000000047497451305389404296875);
    float _491 = _490 * _490;
    float3 _493 = fast::normalize(_487 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _495 = fast::clamp(dot(_165, _493), 0.0, 1.0);
    float _499 = (((_495 * _491) - _495) * _495) + 1.0;
    float _502 = dot(_165, _487);
    float _503 = abs(_502);
    float _504 = _503 + 9.9999997473787516355514526367188e-06;
    float3 _572 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _586 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + ((float2(_155.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _572, _572 * _485, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), (mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _493), 0.0, 1.0), 5.0))) * ((_491 / (_499 * _499)) * (0.5 / ((_483 * sqrt((((((-9.9999997473787516355514526367188e-06) - _503) * _491) + _504) * _504) + _491)) + (_504 * sqrt(((((-_483) * _491) + _483) * _483) + _491)))))) * _485, mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_502, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _139)))));
    float4 _590 = float4(_586, 1.0);
    out.out_var_SV_Target0 = float4(_590.x, _590.y, _590.z, _590.w);
    return out;
}

