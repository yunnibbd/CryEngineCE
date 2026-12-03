#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_ScreenSize;
    float4x4 g_mViewProjPrev;
    float4x4 g_mReprojectToPrev;
    float4 PS_NearFarClipDist;
    float4 PS_ScreenSize;
    float4 g_mSSRParams;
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

constant float4 _84 = {};

struct SSRRaytracePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SSRRaytracePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment SSRRaytracePS_out SSRRaytracePS(SSRRaytracePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> SSRRay_LinDepthSc [[texture(0)]], texture2d<float> SSRRay_LinDepth [[texture(1)]], texture2d<float> SSRRay_HDRTarg [[texture(2)]], texture2d<float> SSRRay_Norms [[texture(3)]], texture2d<float> SSRRay_Spec [[texture(4)]], texture2d<float> SSRRay_HDRLum [[texture(5)]], sampler SSRRay_HDRT_Sampler [[sampler(0)]], sampler SSRRay_LinDepth_Sampler [[sampler(1)]], sampler SSRRay_Norms_Sampler [[sampler(2)]])
{
    SSRRaytracePS_out out = {};
    float4 _103 = SSRRay_LinDepth.read(uint2(int3(int2((in.in_var_TEXCOORD0.xy * PER_BATCH.g_mSSRParams.xy) * PER_BATCH.g_ScreenSize.xy), 0).xy), 0);
    float _104 = _103.x;
    if (_104 == 1.0)
    {
        discard_fragment();
    }
    float3 _116 = (float3(in.in_var_TEXCOORD1.xyz) * _104) + CBPerViewGlobal.CV_WorldViewPosition.xyz;
    float2 _130 = in.in_var_TEXCOORD0.xy + PER_BATCH.g_ScreenSize.zw;
    float4 _136 = SSRRay_Spec.sample(SSRRay_Norms_Sampler, _130, level(0.0));
    float _141 = _136.x;
    float3 _150 = float3(fast::normalize(in.in_var_TEXCOORD1).xyz);
    float _561;
    float4 _562;
    do
    {
        float3 _164 = fast::normalize(reflect(_150, fast::normalize((SSRRay_Norms.sample(SSRRay_Norms_Sampler, _130, level(0.0)).xyz * 2.0) - float3(1.0))));
        float _166 = PER_BATCH.g_mSSRParams.z * PER_BATCH.PS_NearFarClipDist.y;
        float _168 = (1.0 - _104) * PER_BATCH.PS_NearFarClipDist.y;
        float3 _173 = -CBPerViewGlobal.CV_FrustumPlaneEquation[0].xyz;
        float _176 = dot(_164, _173);
        float _186;
        if (!(_176 >= 0.0))
        {
            float _183 = dot((_173 * CBPerViewGlobal.CV_FrustumPlaneEquation[0].w) - _116, _173) / _176;
            _186 = (_168 > _183) ? _183 : _168;
        }
        else
        {
            _186 = _168;
        }
        float3 _189 = -CBPerViewGlobal.CV_FrustumPlaneEquation[1].xyz;
        float _192 = dot(_164, _189);
        float _202;
        if (!(_192 >= 0.0))
        {
            float _199 = dot((_189 * CBPerViewGlobal.CV_FrustumPlaneEquation[1].w) - _116, _189) / _192;
            _202 = (_186 > _199) ? _199 : _186;
        }
        else
        {
            _202 = _186;
        }
        float3 _205 = -CBPerViewGlobal.CV_FrustumPlaneEquation[2].xyz;
        float _208 = dot(_164, _205);
        float _218;
        if (!(_208 >= 0.0))
        {
            float _215 = dot((_205 * CBPerViewGlobal.CV_FrustumPlaneEquation[2].w) - _116, _205) / _208;
            _218 = (_202 > _215) ? _215 : _202;
        }
        else
        {
            _218 = _202;
        }
        float3 _221 = -CBPerViewGlobal.CV_FrustumPlaneEquation[3].xyz;
        float _224 = dot(_164, _221);
        float _234;
        if (!(_224 >= 0.0))
        {
            float _231 = dot((_221 * CBPerViewGlobal.CV_FrustumPlaneEquation[3].w) - _116, _221) / _224;
            _234 = (_218 > _231) ? _231 : _218;
        }
        else
        {
            _234 = _218;
        }
        float _235 = precise::min(_234, _166);
        float3 _236 = _164 * _235;
        float _239 = fast::clamp(dot(_150, _236) + 0.5, 0.0, 1.0);
        if (_239 < 0.00999999977648258209228515625)
        {
            _561 = 0.0;
            _562 = float4(0.0);
            break;
        }
        float4 _249 = float4(_116, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
        float4 _255 = float4(_116 + _236, 1.0) * CBPerViewGlobal.CV_ViewProjMatr;
        float _257 = _255.w;
        float _261 = _249.w;
        float2 _264 = (_255.xy / float2(_257)) - (_249.xy / float2(_261));
        float4 _265 = _249;
        _265.z = _104;
        float4 _272 = _255;
        _272.z = CBPerViewGlobal.CV_ProjRatio.y / ((_255.z / _257) - CBPerViewGlobal.CV_ProjRatio.x);
        float2 _282 = float2(CBPerViewGlobal.CV_HPosScale.xy);
        float2 _283 = ((_265.xy * float2(0.5, -0.5)) + float2(0.5 * _261)) * _282;
        float4 _284 = float4(_283.x, _283.y, _265.z, _265.w);
        float2 _290 = ((_272.xy * float2(0.5, -0.5)) + float2(0.5 * _257)) * _282;
        float4 _292 = float4(_290.x, _290.y, _272.z, _272.w) - _284;
        int _302 = int(4.0 + precise::max(0.0, ceil(float(int(_141 * PER_BATCH.g_mSSRParams.w)) * sqrt(_235 / _166))));
        float _304 = 1.0 / float(_302);
        float _305 = 1.0 / PER_BATCH.PS_NearFarClipDist.y;
        bool _306 = _104 < _305;
        float _309 = 0.00999999977648258209228515625 + (0.23999999463558197021484375 * (1.0 - _141));
        float _312;
        float _315;
        float _359;
        float _311 = 1.0;
        float _314 = 1.0;
        float _316 = _304;
        int _318 = 0;
        for (;;)
        {
            if (_318 < _302)
            {
                float _323 = powr(_316, 2.0);
                float4 _325 = _284 + (_292 * _323);
                float4 _332 = SSRRay_LinDepthSc.sample(SSRRay_Norms_Sampler, (_325.xy / float2(_325.w)).xy, level(0.0));
                float _337 = (PER_BATCH.g_mSSRParams.x <= 1.0) ? _332.x : _332.y;
                float _340 = (_337 - _325.z) * PER_BATCH.PS_NearFarClipDist.y;
                if ((!_306) && (_337 < _305))
                {
                    _312 = _311;
                    _315 = _314;
                    int _319 = _318 + 1;
                    float _317 = _316 + _304;
                    _311 = _312;
                    _314 = _315;
                    _316 = _317;
                    _318 = _319;
                    continue;
                }
                if (_340 < 0.0)
                {
                    _359 = _323;
                    break;
                }
                float _350 = _340 / (_323 * _235);
                float _357;
                float _358;
                if (_350 < _309)
                {
                    bool _354 = _314 > _350;
                    _357 = _354 ? _323 : _311;
                    _358 = _354 ? _350 : _314;
                }
                else
                {
                    _357 = _311;
                    _358 = _314;
                }
                _312 = _357;
                _315 = _358;
                int _319 = _318 + 1;
                float _317 = _316 + _304;
                _311 = _312;
                _314 = _315;
                _316 = _317;
                _318 = _319;
                continue;
            }
            else
            {
                _359 = _311;
                break;
            }
        }
        float4 _559;
        float _560;
        if (_359 < 1.0)
        {
            float4 _364 = _284 + (_292 * _359);
            float2 _371 = (_364.xy / float2(_364.w)).xy * CBPerViewGlobal.CV_HPosScale.zw;
            float2 _372 = _371.xy;
            float4 _374 = SSRRay_LinDepthSc.sample(SSRRay_Norms_Sampler, _372, level(0.0));
            bool _376 = PER_BATCH.g_mSSRParams.x <= 1.0;
            float4 _389 = PER_BATCH.g_mReprojectToPrev * float4(_371, (CBPerViewGlobal.CV_ProjRatio.y / (_376 ? _374.x : _374.y)) + CBPerViewGlobal.CV_ProjRatio.x, 1.0);
            float2 _395 = (_389.xy / float2(_389.w)).xy * CBPerViewGlobal.CV_HPosScale.zw;
            float2 _397 = float2(0.070000000298023223876953125) * CBPerViewGlobal.CV_HPosScale.xy;
            float2 _398 = _395.xy;
            float2 _409;
            if (true && (_264.x > 0.0))
            {
                float2 _408 = float2(1.0);
                _408.x = precise::min(1.0, abs(1.0 - _395.x));
                _409 = _408;
            }
            else
            {
                _409 = float2(1.0);
            }
            float2 _420;
            if (true && (_264.x < 0.0))
            {
                float2 _419 = _409;
                _419.x = precise::min(_409.x, abs(-_395.x));
                _420 = _419;
            }
            else
            {
                _420 = _409;
            }
            float2 _432;
            if (true && (_264.y > 0.0))
            {
                float2 _431 = _420;
                _431.y = precise::min(_420.y, abs(-_395.y));
                _432 = _431;
            }
            else
            {
                _432 = _420;
            }
            float2 _443;
            if (true && (_264.y < 0.0))
            {
                float2 _442 = _432;
                _442.y = precise::min(_432.y, abs(1.0 - _395.y));
                _443 = _442;
            }
            else
            {
                _443 = _432;
            }
            float2 _446 = select(float2(1.0), _443 / _397, _443 < _397);
            float4 _454 = SSRRay_HDRTarg.gather(SSRRay_HDRT_Sampler, _398, int2(0), component::x);
            float4 _456 = SSRRay_HDRTarg.gather(SSRRay_HDRT_Sampler, _398, int2(0), component::y);
            float4 _458 = SSRRay_HDRTarg.gather(SSRRay_HDRT_Sampler, _398, int2(0), component::z);
            float4 _461 = precise::max(float4(0.0), float4(SSRRay_LinDepthSc.gather(SSRRay_Norms_Sampler, _372, int2(0), component::x).xyzw != float4(1.0)));
            float2 _468 = fract((_398 * CBPerViewGlobal.CV_ScreenSize.xy) * (float2(1.0) / PER_BATCH.g_mSSRParams.xy));
            float4 _483;
            if (!_306)
            {
                _483 = _461 * float4(not(select(SSRRay_LinDepthSc.gather(SSRRay_Norms_Sampler, _372, int2(0), component::y), SSRRay_LinDepthSc.gather(SSRRay_Norms_Sampler, _372, int2(0), component::x), bool4(_376)) < float4(_305)));
            }
            else
            {
                _483 = _461;
            }
            float _487 = _468.x;
            float _488 = 1.0 - _487;
            float _495 = _468.y;
            float _496 = 1.0 - _495;
            float4 _543 = float4(((((_483.x * _454.x) * _488) + ((_483.y * _454.y) * _487)) * _496) + ((((_483.z * _454.z) * _488) + ((_483.w * _454.w) * _487)) * _495), ((((_483.x * _456.x) * _488) + ((_483.y * _456.y) * _487)) * _496) + ((((_483.z * _456.z) * _488) + ((_483.w * _456.w) * _487)) * _495), ((((_483.x * _458.x) * _488) + ((_483.y * _458.y) * _487)) * _496) + ((((_483.z * _458.z) * _488) + ((_483.w * _458.w) * _487)) * _495), 1.0);
            float _544 = dot(_483, float4(0.25));
            float3 _547 = _543.xyz * (1.0 / _544);
            float4 _548 = float4(_547.x, _547.y, _547.z, _543.w);
            _548.w = _544;
            float3 _556 = precise::min(select(float3(0.0), _548.xyz, (as_type<uint3>(_548.xyz) & uint3(2139095040u)) != uint3(2139095040u)), float3(SSRRay_HDRLum.sample(SSRRay_LinDepth_Sampler, float4(in.in_var_TEXCOORD0.xy, 0.0, 0.0).xy, level(0.0)).x * 100.0));
            _559 = float4(_556.x, _556.y, _556.z, _548.w);
            _560 = precise::min(_446.x, _446.y) * _239;
        }
        else
        {
            _559 = float4(0.0);
            _560 = 0.0;
        }
        _561 = _560;
        _562 = _559;
        break;
    } while(false);
    float4 _565 = _562;
    _565.w = _562.w * _561;
    out.out_var_SV_Target0 = _565;
    return out;
}

