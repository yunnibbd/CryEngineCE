#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 g_DisplacementParams;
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

struct DeferredSnowPOM_Apply_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
};

struct DeferredSnowPOM_Apply_PS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DeferredSnowPOM_Apply_PS_out DeferredSnowPOM_Apply_PS(DeferredSnowPOM_Apply_PS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> dspaSceneTargetTex [[texture(0)]], texture2d<float> dspaSnowTex [[texture(1)]], sampler dspaLinearClampSampler [[sampler(0)]])
{
    DeferredSnowPOM_Apply_PS_out out = {};
    float4 _203;
    float4 _204;
    do
    {
        float4 _63 = dspaSnowTex.sample(dspaLinearClampSampler, in.in_var_TEXCOORD0.xy);
        float4 _71 = dspaSceneTargetTex.sample(dspaLinearClampSampler, in.in_var_TEXCOORD0.xy);
        float _79 = 0.20000000298023223876953125 * _63.y;
        float _81 = 1.0 - in.in_var_TEXCOORD0.y;
        float2 _88 = ((float2(0.0, -1.0) * ((_81 >= _79) ? 1.0 : powr(_81 / _79, 0.75))) * (0.037500001490116119384765625 * PER_BATCH.g_DisplacementParams.x)) * float2(0.100000001490116119384765625);
        float2 _90 = in.in_var_TEXCOORD0.xy - (_88 * 5.0);
        float2 _91 = _90 + _88;
        float4 _95 = dspaSnowTex.sample(dspaLinearClampSampler, _91);
        float4 _102;
        float _105;
        float2 _107;
        float4 _109;
        float _111;
        _102 = _63;
        _105 = 0.89999997615814208984375;
        _107 = _91;
        _109 = _95;
        _111 = ((_95.w * 1.52587890625e-05) + _95.z) * CBPerViewGlobal.CV_NearFarClipDist.y;
        float4 _103;
        float _106;
        float2 _108;
        float4 _110;
        float _112;
        for (int _113 = 0; _113 < 10; _102 = _103, _105 = _106, _107 = _108, _109 = _110, _111 = _112, _113++)
        {
            bool _119 = _109.x < _105;
            if (_119)
            {
                float2 _123 = _107 + _88;
                float4 _127 = dspaSnowTex.sample(dspaLinearClampSampler, _123, level(0.0));
                _106 = _105 - 0.100000001490116119384765625;
                _108 = _123;
                _110 = _127;
                _112 = ((_127.w * 1.52587890625e-05) + _127.z) * CBPerViewGlobal.CV_NearFarClipDist.y;
            }
            else
            {
                _106 = _105;
                _108 = _107;
                _110 = _109;
                _112 = _111;
            }
            _103 = select(_102, _109, bool4(_119));
        }
        if ((_111 > (((_63.w * 1.52587890625e-05) + _63.z) * CBPerViewGlobal.CV_NearFarClipDist.y)) || (_109.x < 0.5))
        {
            _203 = _71;
            _204 = _63;
            break;
        }
        float _140 = _105 + 0.100000001490116119384765625;
        float _141 = _105 - _109.x;
        float _143 = _140 - _102.x;
        float2 _144 = _88 * 10.0;
        float4 _150 = float4(_144, _144 + _90);
        float2 _163;
        _163 = _107;
        float _153;
        float _156;
        float _158;
        float _160;
        float _162;
        float2 _164;
        float _152 = _105;
        float _155 = _140;
        float _157 = _143;
        float _159 = _141;
        float _161 = 1.0;
        int _165 = 0;
        for (; _165 < 2; _152 = _153, _155 = _156, _157 = _158, _159 = _160, _161 = _162, _163 = _164, _165++)
        {
            if (abs(_161) > 0.00999999977648258209228515625)
            {
                float _178 = ((_155 * _159) - (_152 * _157)) / (_159 - _157);
                float2 _183 = (_150.xy * (-_178)) + _150.zw;
                float _189 = _178 - dspaSnowTex.sample(dspaLinearClampSampler, _183, level(0.0)).x;
                bool _190 = _189 < 0.0;
                _153 = _190 ? _178 : _152;
                _156 = _190 ? _155 : _178;
                _158 = _190 ? _157 : _189;
                _160 = _190 ? _189 : _159;
                _162 = _189;
                _164 = _183;
            }
            else
            {
                _153 = _152;
                _156 = _155;
                _158 = _157;
                _160 = _159;
                _162 = _161;
                _164 = _163;
            }
        }
        _203 = dspaSceneTargetTex.sample(dspaLinearClampSampler, _163, level(0.0));
        _204 = dspaSnowTex.sample(dspaLinearClampSampler, _163, level(0.0));
        break;
    } while(false);
    out.out_var_SV_Target0 = _203;
    out.out_var_SV_Target1 = _204;
    return out;
}

