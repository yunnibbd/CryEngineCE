#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

template<typename T, size_t Num>
struct spvUnsafeArray
{
    T elements[Num ? Num : 1];
    
    thread T& operator [] (size_t pos) thread
    {
        return elements[pos];
    }
    constexpr const thread T& operator [] (size_t pos) const thread
    {
        return elements[pos];
    }
    
    device T& operator [] (size_t pos) device
    {
        return elements[pos];
    }
    constexpr const device T& operator [] (size_t pos) const device
    {
        return elements[pos];
    }
    
    constexpr const constant T& operator [] (size_t pos) const constant
    {
        return elements[pos];
    }
    
    threadgroup T& operator [] (size_t pos) threadgroup
    {
        return elements[pos];
    }
    constexpr const threadgroup T& operator [] (size_t pos) const threadgroup
    {
        return elements[pos];
    }
};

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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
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

constant float3 _147 = {};

constant spvUnsafeArray<float, 4> _135 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _136 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _137 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _138 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _139 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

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

fragment GlassPS_out GlassPS(GlassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], constant type_CBPerPassForward& CBPerPassForward [[buffer(3)]], texture2d<float> Fwd_SceneTarget [[texture(0)]], depth2d<float> Fwd_ShadowMap0 [[texture(1)]], texture2d<float> tintTex [[texture(2)]], texture2d<float> Fwd_CloudShadowMap [[texture(3)]], depth2d<float> Fwd_ShadowMap1 [[texture(4)]], texture2d<float> normalsTex [[texture(5)]], texture2d<float> smoothnessTex [[texture(6)]], texture2d<float> Fwd_ShadowNoise [[texture(7)]], depth2d<float> Fwd_ShadowMap3 [[texture(8)]], texture2d<float> Fwd_SceneDepth [[texture(9)]], depth2d<float> Fwd_ShadowMap2 [[texture(10)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssPointWrap [[sampler(2)]], sampler ssMaterialBilinearClamp [[sampler(3)]], sampler ssFwdComparison [[sampler(4)]], sampler ssMaterialAnisoHigh [[sampler(5)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    GlassPS_out out = {};
    int2 _164 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_139[_164.y & 3][_164.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _184 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _185 = _184.xyz;
    float4 _189 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _191 = PER_MATERIAL.MatSpecColor.w * _189.x;
    float4 _207 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _208 = float3(_207.y, _207.x, _147.z);
    float2 _209 = _207.yx;
    _208.z = sqrt(fast::clamp(1.0 + dot(_209, -_209), 0.0, 1.0));
    float3 _217 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _208);
    float3 _225 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _256 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _480;
    if (_256 != 0u)
    {
        float4 _266 = float4(_225, 1.0);
        float4 _268 = _266 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _274 = _268.xy / float2(_268.w);
        float _368;
        bool _369;
        do
        {
            float _279 = (_268.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _280 = _274.x;
            float _284 = _274.y;
            if (((((_280 >= 0.0) && (_280 <= 1.0)) && (_284 >= 0.0)) && (_284 <= 1.0)) && (_279 <= 1.0))
            {
                float _367;
                if (false || ((_256 & 16u) != 0u))
                {
                    _367 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _274.xy, _279, level(0.0));
                }
                else
                {
                    float2 _302 = Fwd_ShadowNoise.sample(ssPointWrap, ((_274 * 1000.0) * 16.5), level(0.0)).xy * (float2(1.10000002384185791015625) * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _304 = _302.y;
                    float4 _306 = float4(_302.x, -_304, _304, _302.x);
                    float _308;
                    _308 = 0.0;
                    for (int _311 = 0; float(_311) < 2.0; )
                    {
                        float4 _320 = _306.zwxy;
                        float4 _324 = _274.xyxy;
                        float4 _325 = _324 + ((_306 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_311].xxww) + (_320 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_311].yyzz));
                        float2 _338 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_325.xy, _279).xy, _279, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_325.zw, _279).xy, _279, level(0.0)));
                        int _339 = _311 + 1;
                        float4 _347 = _324 + ((_306 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_339].xxww) + (_320 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_339].yyzz));
                        float2 _360 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_347.xy, _279).xy, _279, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_347.zw, _279).xy, _279, level(0.0)));
                        _308 += dot(float4(_338.x, _338.y, _360.x, _360.y), float4(0.25));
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
        if ((!_369) && ((_256 & 2u) != 0u))
        {
            float4 _377 = _266 * CBPerPassForward.cbShadowSampling.TexGen1;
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
            if ((!_405) && ((_256 & 4u) != 0u))
            {
                float4 _413 = _266 * CBPerPassForward.cbShadowSampling.TexGen2;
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
                if ((!_441) && ((_256 & 8u) != 0u))
                {
                    float4 _449 = _266 * CBPerPassForward.cbShadowSampling.TexGen3;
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
    if (true && ((_256 & 32u) != 0u))
    {
        float _509 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_225.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_225.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _515 = _480 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _509) : _509);
    }
    else
    {
        _515 = _480;
    }
    float _523 = dot(_217, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _535 = fast::clamp(_523, 0.0, 1.0);
    float3 _537 = ((CBPerViewGlobal.CV_SunColor.xyz * _515) * _535) * ((fast::clamp(0.1500000059604644775390625 - _523, 0.0, 1.0) * fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0)) + fast::clamp(_523 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _538 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _539 = -_538;
    float _540 = 1.0 - _191;
    float _542 = precise::max(_540 * _540, 0.001000000047497451305389404296875);
    float _543 = _542 * _542;
    float3 _545 = fast::normalize(_539 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _547 = fast::clamp(dot(_217, _545), 0.0, 1.0);
    float _551 = (((_547 * _543) - _547) * _547) + 1.0;
    float _554 = dot(_217, _539);
    float _555 = abs(_554);
    float _556 = _555 + 9.9999997473787516355514526367188e-06;
    float3 _623 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _637 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + ((float2(_207.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _623, _623 * _537, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), (mix(_185, float3(fast::clamp(dot(_185, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _545), 0.0, 1.0), 5.0))) * ((_543 / (_551 * _551)) * (0.5 / ((_535 * sqrt((((((-9.9999997473787516355514526367188e-06) - _555) * _543) + _556) * _556) + _543)) + (_556 * sqrt(((((-_535) * _543) + _535) * _535) + _543)))))) * _537, mix(_185, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_554, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _191)))));
    float4 _641 = float4(_637, 1.0);
    float _676 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _686;
    if (abs(_676) > 0.00999999977648258209228515625)
    {
        _686 = (exp(_676 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _676;
    }
    else
    {
        _686 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _687 = length(in.in_var_TEXCOORD3.xyz);
    float _697 = fast::clamp((_687 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _707 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_686 * (_687 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_697 * (2.0 - _697)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _711 = fast::clamp((_225.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _736 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_711 * (2.0 - _711)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_687 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_538, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _707).xyz, _641.xyz, float3(fast::clamp(_707, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_736.x, _736.y, _736.z, _641.w);
    return out;
}

