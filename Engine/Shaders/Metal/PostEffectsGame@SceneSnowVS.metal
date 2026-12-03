#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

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

struct type_CBSnowCluster
{
    float4 vWaterLevel;
    float4 vSnowFlakeParams;
    float4 vSnowClusterPos;
    float4 vSnowClusterPosPrev;
    float3x4 mSnowOccMatr;
};

constant float4 _64 = {};

struct SceneSnowVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct SceneSnowVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float3 in_var_TEXCOORD1 [[attribute(2)]];
};

vertex SceneSnowVS_out SceneSnowVS(SceneSnowVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBSnowCluster& CBSnowCluster [[buffer(1)]])
{
    SceneSnowVS_out out = {};
    float2 _75 = (in.in_var_TEXCOORD1.xy * CBSnowCluster.vSnowFlakeParams.y) * in.in_var_TEXCOORD0;
    float4 _82 = in.in_var_POSITION + float4(CBSnowCluster.vSnowClusterPos.xyz, 0.0);
    float4 _89 = in.in_var_POSITION + float4(CBSnowCluster.vSnowClusterPosPrev.xyz, 0.0);
    float _97 = in.in_var_TEXCOORD1.z + (CBSnowCluster.vSnowFlakeParams.w * ((CBPerViewGlobal.CV_AnimGenParams.x * 2.0) - 1.0));
    float4 _110 = float4(_82.xy, _89.xy) + (float2(sin(_97), cos(_97)) * CBSnowCluster.vSnowFlakeParams.z).xyxy;
    float4 _111 = float4(_110.x, _110.y, _82.z, _82.w);
    float4 _115 = _111 * CBPerViewGlobal.CV_ViewProjMatr;
    float4 _118 = float4(_110.z, _110.w, _89.z, _89.w) * CBPerViewGlobal.CV_PrevViewProjMatr;
    float4 _131 = float4(_115.xy, _118.xy) + (_75.xyxy * sqrt(sqrt(float4(_115.ww, _118.ww))));
    float2 _134 = _131.xy - _131.zw;
    float _135 = length(_134);
    float _161;
    float _162;
    float4 _163;
    float4 _164;
    float2 _165;
    if (_135 > 9.9999997473787516355514526367188e-05)
    {
        float2 _139 = _115.xy;
        float2 _140 = _131.xy - _139;
        float _143 = precise::min(_135, 0.3499999940395355224609375);
        float _144 = _143 * _143;
        float2 _145 = (_134 / float2(_135)) * _144;
        float2 _152 = _118.xy - (_145 * 0.75);
        float2 _155 = _139 + (_145 * 0.25);
        _161 = precise::max(fast::clamp(length(_140) / _144, 0.0, 1.0), 0.20000000298023223876953125);
        _162 = 0.5 + (0.5 * dot(fast::normalize(_140), _145));
        _163 = float4(_155.x, _155.y, _115.z, _115.w);
        _164 = float4(_152.x, _152.y, _118.z, _118.w);
        _165 = _145;
    }
    else
    {
        _161 = 1.0;
        _162 = 1.0;
        _163 = _115;
        _164 = _118;
        _165 = _134;
    }
    float4 _166 = float4(_165.x, _165.y, float4(0.0).z, float4(0.0).w);
    float4 _168 = mix(_164, _163, float4(_162));
    float _169 = _168.w;
    float2 _174 = _168.xy + (_75 * sqrt(sqrt(_169)));
    float2 _187 = (((_174.xy * float2(1.0, -1.0)) + _168.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float4 _188 = float4(_187.x, _187.y, _168.z, _168.w);
    float2 _191 = ((in.in_var_TEXCOORD0 * 0.5) + float2(0.5)) * float2(0.5);
    float _193 = floor(in.in_var_TEXCOORD1.z) * 0.5;
    float4 _197;
    _197.x = _191.x + fract(_193);
    _197.y = _191.y + fract(floor(_193) * 0.5);
    float2 _209 = float2(1.0 - fast::clamp(_169 - CBPerViewGlobal.CV_NearFarClipDist.x, 0.0, 1.0), _161);
    _188.z = _82.z;
    float _217 = _75.x;
    float _223 = _75.y;
    float3 _234 = fast::normalize(float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w) - ((_111.xyz + (CBPerViewGlobal.CV_CameraRightVector.xyz * _217)) + (CBPerViewGlobal.CV_CameraUpVector.xyz * _223)));
    float3 _240 = fast::normalize(cross(float3(CBPerViewGlobal.CV_CameraUpVector.xyz), _234));
    _166.w = fast::clamp((dot(CBPerViewGlobal.CV_SunLightDir.xyz, mix(_234, fast::normalize(cross(cross(_234, (_240 * _217) - ((-fast::normalize(cross(_234, _240))) * _223)), _234)), float3(0.75))) * 0.75) + 0.25, 0.0, 1.0);
    out.gl_Position = float4(_174.x, _174.y, _168.z, _168.w);
    out.out_var_TEXCOORD0 = float4(_197.x, _197.y, _209.y, _209.x);
    out.out_var_TEXCOORD1 = _188;
    out.out_var_TEXCOORD2 = _166;
    return out;
}

