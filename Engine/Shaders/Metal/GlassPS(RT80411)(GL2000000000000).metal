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
    int2 _163 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_139[_163.y & 3][_163.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float4 _183 = tintTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float3 _184 = _183.xyz;
    float4 _188 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float _190 = PER_MATERIAL.MatSpecColor.w * _188.x;
    float4 _206 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0_1_2_3BumpMapTile.w));
    float3 _207 = float3(_206.y, _206.x, _147.z);
    float2 _208 = _206.yx;
    _207.z = sqrt(fast::clamp(1.0 + dot(_208, -_208), 0.0, 1.0));
    float3 _216 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, (cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * (gl_FrontFacing ? 1.0 : (-1.0))) * _207);
    float3 _224 = in.in_var_TEXCOORD3.xyz + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    uint _255 = as_type<uint>(CBPerPassForward.cbShadowSampling.fKernelRadius.z);
    float _482;
    if (_255 != 0u)
    {
        float4 _265 = float4(_224, 1.0);
        float4 _267 = _265 * CBPerPassForward.cbShadowSampling.TexGen0;
        float2 _273 = _267.xy / float2(_267.w);
        float _370;
        bool _371;
        do
        {
            float _278 = (_267.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.x) - CBPerPassForward.cbShadowSampling.fDepthTestBias.x;
            float _279 = _273.x;
            float _283 = _273.y;
            if (((((_279 >= 0.0) && (_279 <= 1.0)) && (_283 >= 0.0)) && (_283 <= 1.0)) && (_278 <= 1.0))
            {
                float _369;
                if (false || ((_255 & 16u) != 0u))
                {
                    _369 = Fwd_ShadowMap0.sample_compare(ssFwdComparison, _273.xy, _278, level(0.0));
                }
                else
                {
                    float4 _302 = Fwd_ShadowNoise.sample(ssPointWrap, ((_273 * 1000.0) * (CBPerPassForward.cbShadowSampling.fKernelRadius.y * 15.0)));
                    float2 _304 = _302.xy * (CBPerPassForward.cbShadowSampling.fKernelRadius.xy * CBPerPassForward.cbShadowSampling.vInvShadowMapSize.xx);
                    float _306 = _304.y;
                    float4 _308 = float4(_304.x, -_306, _306, _304.x);
                    float _310;
                    _310 = 0.0;
                    for (int _313 = 0; float(_313) < 8.0; )
                    {
                        float4 _322 = _308.zwxy;
                        float4 _326 = _273.xyxy;
                        float4 _327 = _326 + ((_308 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_313].xxww) + (_322 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_313].yyzz));
                        float2 _340 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_327.xy, _278).xy, _278, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_327.zw, _278).xy, _278, level(0.0)));
                        int _341 = _313 + 1;
                        float4 _349 = _326 + ((_308 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_341].xxww) + (_322 * CBPerPassForward.cbShadowSampling.irreg_kernel_2d[_341].yyzz));
                        float2 _362 = float2(Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_349.xy, _278).xy, _278, level(0.0)), Fwd_ShadowMap0.sample_compare(ssFwdComparison, float3(_349.zw, _278).xy, _278, level(0.0)));
                        _310 += dot(float4(_340.x, _340.y, _362.x, _362.y), float4(0.0625));
                        _313 += 2;
                        continue;
                    }
                    _369 = powr(_310, 2.0);
                }
                _370 = _369;
                _371 = true;
                break;
            }
            _370 = 1.0;
            _371 = false;
            break;
        } while(false);
        float _481;
        if ((!_371) && ((_255 & 2u) != 0u))
        {
            float4 _379 = _265 * CBPerPassForward.cbShadowSampling.TexGen1;
            float _406;
            bool _407;
            do
            {
                float2 _388 = _379.xy / float2(_379.w);
                float _389 = (_379.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.y) - CBPerPassForward.cbShadowSampling.fDepthTestBias.y;
                float _390 = _388.x;
                float _394 = _388.y;
                if (((((_390 >= 0.0) && (_390 <= 1.0)) && (_394 >= 0.0)) && (_394 <= 1.0)) && (_389 <= 1.0))
                {
                    _406 = Fwd_ShadowMap1.sample_compare(ssFwdComparison, _388.xy, _389, level(0.0));
                    _407 = true;
                    break;
                }
                _406 = 1.0;
                _407 = false;
                break;
            } while(false);
            float _480;
            if ((!_407) && ((_255 & 4u) != 0u))
            {
                float4 _415 = _265 * CBPerPassForward.cbShadowSampling.TexGen2;
                float _442;
                bool _443;
                do
                {
                    float2 _424 = _415.xy / float2(_415.w);
                    float _425 = (_415.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.z) - CBPerPassForward.cbShadowSampling.fDepthTestBias.z;
                    float _426 = _424.x;
                    float _430 = _424.y;
                    if (((((_426 >= 0.0) && (_426 <= 1.0)) && (_430 >= 0.0)) && (_430 <= 1.0)) && (_425 <= 1.0))
                    {
                        _442 = Fwd_ShadowMap2.sample_compare(ssFwdComparison, _424.xy, _425, level(0.0));
                        _443 = true;
                        break;
                    }
                    _442 = 1.0;
                    _443 = false;
                    break;
                } while(false);
                float _479;
                if ((!_443) && ((_255 & 8u) != 0u))
                {
                    float4 _451 = _265 * CBPerPassForward.cbShadowSampling.TexGen3;
                    float _478;
                    do
                    {
                        float2 _460 = _451.xy / float2(_451.w);
                        float _461 = (_451.z * CBPerPassForward.cbShadowSampling.fOneDivFarDist.w) - CBPerPassForward.cbShadowSampling.fDepthTestBias.w;
                        float _462 = _460.x;
                        float _466 = _460.y;
                        if (((((_462 >= 0.0) && (_462 <= 1.0)) && (_466 >= 0.0)) && (_466 <= 1.0)) && (_461 <= 1.0))
                        {
                            _478 = Fwd_ShadowMap3.sample_compare(ssFwdComparison, _460.xy, _461, level(0.0));
                            break;
                        }
                        _478 = 1.0;
                        break;
                    } while(false);
                    _479 = _478;
                }
                else
                {
                    _479 = _442;
                }
                _480 = _479;
            }
            else
            {
                _480 = _406;
            }
            _481 = _480;
        }
        else
        {
            _481 = _370;
        }
        _482 = _481;
    }
    else
    {
        _482 = 1.0;
    }
    float _517;
    if (true && ((_255 & 32u) != 0u))
    {
        float _511 = fast::clamp(Fwd_CloudShadowMap.sample(ssFwdBilinearWrap, float4(((_224.xy + (CBPerViewGlobal.CV_SunLightDir.xy * ((-_224.z) / CBPerViewGlobal.CV_SunLightDir.z))) * CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.xy) - CBPerPassForward.cbShadowSampling.CloudShadowAnimParams.zw, 0.0, 0.0).xy, level(0.0)).x * CBPerPassForward.cbShadowSampling.CloudShadowParams.w, 0.0, 1.0);
        _517 = _482 * ((CBPerPassForward.cbShadowSampling.CloudShadowParams.z > 0.0) ? (1.0 - _511) : _511);
    }
    else
    {
        _517 = _482;
    }
    float _525 = dot(_216, CBPerViewGlobal.CV_SunLightDir.xyz);
    float _537 = fast::clamp(_525, 0.0, 1.0);
    float3 _539 = ((CBPerViewGlobal.CV_SunColor.xyz * _517) * _537) * ((fast::clamp(0.1500000059604644775390625 - _525, 0.0, 1.0) * fast::clamp((PER_MATERIAL._0BumpScale_1BackLightScale_2_3.y * 2.0) - 1.0, 0.0, 1.0)) + fast::clamp(_525 + 0.1500000059604644775390625, 0.0, 1.0));
    float3 _540 = fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _541 = -_540;
    float _542 = 1.0 - _190;
    float _544 = precise::max(_542 * _542, 0.001000000047497451305389404296875);
    float _545 = _544 * _544;
    float3 _547 = fast::normalize(_541 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _549 = fast::clamp(dot(_216, _547), 0.0, 1.0);
    float _553 = (((_549 * _545) - _549) * _549) + 1.0;
    float _556 = dot(_216, _541);
    float _557 = abs(_556);
    float _558 = _557 + 9.9999997473787516355514526367188e-06;
    float3 _625 = fast::clamp(PER_MATERIAL.TintColor.xyz, float3(0.0), float3(1.0)).xyz;
    float3 _639 = mix(mix(Fwd_SceneTarget.sample(ssMaterialBilinearClamp, ((in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) + ((float2(_206.yx) * (CBPerViewGlobal.CV_HPosScale.xy * 0.100000001490116119384765625)) * fast::clamp((Fwd_SceneDepth.read(uint2(uint2(floor(gl_FragCoord.xy))), 0u).x * CBPerViewGlobal.CV_NearFarClipDist.y) - in.in_var_TEXCOORD4.w, 0.0, 1.0)))).xyz * _625, _625 * _539, float3(fast::clamp(PER_MATERIAL._0TintCloudiness_1_2_3, 0.0, 1.0))), (mix(_184, float3(fast::clamp(dot(_184, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _547), 0.0, 1.0), 5.0))) * ((_545 / (_553 * _553)) * (0.5 / ((_537 * sqrt((((((-9.9999997473787516355514526367188e-06) - _557) * _545) + _558) * _558) + _545)) + (_558 * sqrt(((((-_537) * _545) + _537) * _537) + _545)))))) * _539, mix(_184, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(_556, 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _190)))));
    float4 _643 = float4(_639, 1.0);
    float _678 = CBPerPassForward.cbFog.vfParams.x * in.in_var_TEXCOORD3.z;
    float _688;
    if (abs(_678) > 0.00999999977648258209228515625)
    {
        _688 = (exp(_678 + CBPerPassForward.cbFog.vfParams.z) - CBPerPassForward.cbFog.vfParams.w) / _678;
    }
    else
    {
        _688 = CBPerPassForward.cbFog.vfParams.w;
    }
    float _689 = length(in.in_var_TEXCOORD3.xyz);
    float _699 = fast::clamp((_689 * CBPerPassForward.cbFog.vfRampParams.x) + CBPerPassForward.cbFog.vfRampParams.y, 0.0, 1.0);
    float _709 = precise::max(1.0 - ((1.0 - fast::clamp(exp2(-(_688 * (_689 * CBPerPassForward.cbFog.vfParams.y))), 0.0, 1.0)) * (((_699 * (2.0 - _699)) * CBPerPassForward.cbFog.vfRampParams.z) + CBPerPassForward.cbFog.vfRampParams.w)), CBPerPassForward.cbFog.vfSunDir.w);
    float _713 = fast::clamp((_224.z * CBPerPassForward.cbFog.vfColGradParams.x) + CBPerPassForward.cbFog.vfColGradParams.y, 0.0, 1.0);
    float3 _738 = mix(float4(((float3(CBPerPassForward.cbFog.vfColGradBase) + (float3(CBPerPassForward.cbFog.vfColGradDelta) * (_713 * (2.0 - _713)))) * 1.0) + ((CBPerPassForward.cbFog.vfColGradRadial.xyz * (powr(fast::clamp(_689 * CBPerPassForward.cbFog.vfColGradRadial.w, 0.0, 1.0), CBPerPassForward.cbFog.vfColGradParams.w) * exp2((dot(_540, CBPerPassForward.cbFog.vfSunDir.xyz) * (-CBPerPassForward.cbFog.vfColGradParams.z)) + CBPerPassForward.cbFog.vfColGradParams.z))) * 1.0), _709).xyz, _643.xyz, float3(fast::clamp(_709, 0.0, 1.0)));
    out.out_var_SV_Target0 = float4(_738.x, _738.y, _738.z, _643.w);
    return out;
}

