#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4x4 TexGen1;
    float4x4 TexGen0;
    float4 irreg_kernel_2d[8];
    float4 CloudShadowParams;
    float4x4 TexGen2;
    float4 volFogShadowRange;
    float4 fOneDivFarDist;
    float4 fDepthTestBias;
    float4x4 TexGen3;
    float4 vInvShadowMapSize;
    float4 CloudShadowAnimParams;
    float4 vfViewPos;
    float4 fKernelRadius;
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

struct FogPassVolShadowsInterleavePassPS_out
{
    float4 out_var_SV_Target [[color(0)]];
};

struct FogPassVolShadowsInterleavePassPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment FogPassVolShadowsInterleavePassPS_out FogPassVolShadowsInterleavePassPS(FogPassVolShadowsInterleavePassPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> fogShadowDepthTex [[texture(0)]], depth2d<float> fogShadowMap0Tex [[texture(1)]], depth2d<float> fogShadowMap3Tex [[texture(2)]], texture2d<float> fogShadowInterleaveTex [[texture(3)]], depth2d<float> fogShadowMap2Tex [[texture(4)]], depth2d<float> fogShadowMap1Tex [[texture(5)]], sampler fogShadowLinearClampCompSS [[sampler(0)]], sampler fogShadowPointWrapSS [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    FogPassVolShadowsInterleavePassPS_out out = {};
    float2 out_var_SV_Target = {};
    float4 _78 = precise::min(fogShadowDepthTex.sample(fogShadowPointWrapSS, in.in_var_TEXCOORD0, level(0.0)), float4(PER_BATCH.volFogShadowRange.x));
    float _79 = _78.x;
    float4 _85 = fogShadowInterleaveTex.sample(fogShadowPointWrapSS, (gl_FragCoord.xy * float2(0.015625)));
    float _86 = _85.x;
    float _87 = _85.w;
    float3 _101 = float4(float2(int2(gl_FragCoord.xy)) * _79, _79, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
    float _103;
    _103 = 0.0;
    float _104;
    for (int _106 = 0; _106 < 16; _103 = _104, _106++)
    {
        uint _136 = as_type<uint>(PER_BATCH.fKernelRadius.z);
        float _284;
        if (_136 != 0u)
        {
            float4 _143 = float4((_101 * (((float(_106) + _86) * 0.0625) + (_87 * 0.0009765625))) + PER_BATCH.vfViewPos.xyz, 1.0);
            float4 _145 = _143 * PER_BATCH.TexGen0;
            float _172;
            bool _173;
            do
            {
                float2 _154 = _145.xy / float2(_145.w);
                float _155 = (_145.z * PER_BATCH.fOneDivFarDist.x) - PER_BATCH.fDepthTestBias.x;
                float _156 = _154.x;
                float _160 = _154.y;
                if (((((_156 >= 0.0) && (_156 <= 1.0)) && (_160 >= 0.0)) && (_160 <= 1.0)) && (_155 <= 1.0))
                {
                    _172 = fogShadowMap0Tex.sample_compare(fogShadowLinearClampCompSS, _154.xy, _155, level(0.0));
                    _173 = true;
                    break;
                }
                _172 = 1.0;
                _173 = false;
                break;
            } while(false);
            float _283;
            if ((!_173) && ((_136 & 2u) != 0u))
            {
                float4 _181 = _143 * PER_BATCH.TexGen1;
                float _208;
                bool _209;
                do
                {
                    float2 _190 = _181.xy / float2(_181.w);
                    float _191 = (_181.z * PER_BATCH.fOneDivFarDist.y) - PER_BATCH.fDepthTestBias.y;
                    float _192 = _190.x;
                    float _196 = _190.y;
                    if (((((_192 >= 0.0) && (_192 <= 1.0)) && (_196 >= 0.0)) && (_196 <= 1.0)) && (_191 <= 1.0))
                    {
                        _208 = fogShadowMap1Tex.sample_compare(fogShadowLinearClampCompSS, _190.xy, _191, level(0.0));
                        _209 = true;
                        break;
                    }
                    _208 = 1.0;
                    _209 = false;
                    break;
                } while(false);
                float _282;
                if ((!_209) && ((_136 & 4u) != 0u))
                {
                    float4 _217 = _143 * PER_BATCH.TexGen2;
                    float _244;
                    bool _245;
                    do
                    {
                        float2 _226 = _217.xy / float2(_217.w);
                        float _227 = (_217.z * PER_BATCH.fOneDivFarDist.z) - PER_BATCH.fDepthTestBias.z;
                        float _228 = _226.x;
                        float _232 = _226.y;
                        if (((((_228 >= 0.0) && (_228 <= 1.0)) && (_232 >= 0.0)) && (_232 <= 1.0)) && (_227 <= 1.0))
                        {
                            _244 = fogShadowMap2Tex.sample_compare(fogShadowLinearClampCompSS, _226.xy, _227, level(0.0));
                            _245 = true;
                            break;
                        }
                        _244 = 1.0;
                        _245 = false;
                        break;
                    } while(false);
                    float _281;
                    if ((!_245) && ((_136 & 8u) != 0u))
                    {
                        float4 _253 = _143 * PER_BATCH.TexGen3;
                        float _280;
                        do
                        {
                            float2 _262 = _253.xy / float2(_253.w);
                            float _263 = (_253.z * PER_BATCH.fOneDivFarDist.w) - PER_BATCH.fDepthTestBias.w;
                            float _264 = _262.x;
                            float _268 = _262.y;
                            if (((((_264 >= 0.0) && (_264 <= 1.0)) && (_268 >= 0.0)) && (_268 <= 1.0)) && (_263 <= 1.0))
                            {
                                _280 = fogShadowMap3Tex.sample_compare(fogShadowLinearClampCompSS, _262.xy, _263, level(0.0));
                                break;
                            }
                            _280 = 1.0;
                            break;
                        } while(false);
                        _281 = _280;
                    }
                    else
                    {
                        _281 = _244;
                    }
                    _282 = _281;
                }
                else
                {
                    _282 = _208;
                }
                _283 = _282;
            }
            else
            {
                _283 = _172;
            }
            _284 = _283;
        }
        else
        {
            _284 = 1.0;
        }
        _104 = _103 + _284;
    }
    out_var_SV_Target = float2(_79 * PER_BATCH.volFogShadowRange.y, _103 * 0.0625);
    out.out_var_SV_Target.xy = out_var_SV_Target;
    return out;
}

