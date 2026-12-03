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

struct type_PER_BATCH
{
    float4 vAspectRatio;
    float4 vDofParamsFocus1;
    float4 vDofParamsFocus0;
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

constant spvUnsafeArray<float2, 6> _77 = spvUnsafeArray<float2, 6>({ float2(1.0), float2(-1.0, 1.0), float2(1.0, -1.0), float2(1.0, -1.0), float2(-1.0, 1.0), float2(-1.0) });

struct DofBokehRefVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_COLOR0 [[user(locn1)]];
    float4 gl_Position [[position]];
};

vertex DofBokehRefVS_out DofBokehRefVS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> texDofBkRef_SceneTarget [[texture(0)]], texture2d<float> texDofBkRef_SceneDepth [[texture(1)]], sampler ssDofBkRef_SceneDepth [[sampler(0)]], sampler ssDofBkRef_SceneTarget [[sampler(1)]], uint gl_VertexIndex [[vertex_id]])
{
    DofBokehRefVS_out out = {};
    float4 _287;
    float4 _288;
    float4 _289;
    do
    {
        float _87 = float(int(gl_VertexIndex / 6u));
        float _91 = fmod(_87, CBPerViewGlobal.CV_ScreenSize.x);
        float2 _102 = CBPerViewGlobal.CV_ScreenSize.zw * 2.0;
        float4 _112 = float4(((((float4(_91, (_87 - _91) / CBPerViewGlobal.CV_ScreenSize.x, 0.0, 0.0).xy / CBPerViewGlobal.CV_HPosScale.xy).xy * _102).xy + CBPerViewGlobal.CV_ScreenSize.zw).xy * 2.0) - float2(1.0), 0.0, 1.0);
        float2 _113 = _112.xy;
        float2 _122 = (((_113 * float2(1.0, -1.0)) + _112.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
        float2 _128 = float4(_122, 0.0, 0.0).xy;
        float2 _132 = _122.xy;
        float _138 = texDofBkRef_SceneDepth.sample(ssDofBkRef_SceneDepth, _128, level(0.0)).x * CBPerViewGlobal.CV_NearFarClipDist.y;
        float4 _146 = fast::clamp((float4(_138) * PER_BATCH.vDofParamsFocus0.xzxz) + PER_BATCH.vDofParamsFocus0.ywyw, float4(0.0), float4(1.0));
        float _164 = fast::clamp(precise::max(_146.y, _146.w) * PER_BATCH.vDofParamsFocus1.z, 0.0, 1.0);
        float _170 = precise::min(20.0, ((_164 + precise::max(_146.x, _146.z)) * PER_BATCH.vDofParamsFocus1.w) * 5.5);
        if (_170 < 0.100000001490116119384765625)
        {
            _287 = float4(float2(0.0).x, float2(0.0).y, _112.z, _112.w);
            _288 = float4(1.0);
            _289 = float4(0.0);
            break;
        }
        float _175 = precise::max(1.0, _170);
        float4 _176 = float4(_175);
        if (_175 == 0.0)
        {
            _287 = float4(float2(0.0).x, float2(0.0).y, _112.z, _112.w);
            _288 = _176;
            _289 = float4(0.0);
            break;
        }
        float4 _182 = float4(0.0);
        _182.w = sqrt(_175);
        float2 _191 = precise::max(_102, ((_176.xy * _102).xy * PER_BATCH.vAspectRatio.xy).xy);
        float4 _192 = float4(_191.x, _191.y, _176.z, _176.w);
        float _195 = precise::min(20.0, (_164 * PER_BATCH.vDofParamsFocus1.w) + (PER_BATCH.vDofParamsFocus1.y * fast::clamp(1.0 - (_138 / PER_BATCH.vDofParamsFocus1.x), 0.0, 1.0)));
        _192.z = _195;
        float4 _200 = texDofBkRef_SceneTarget.sample(ssDofBkRef_SceneTarget, _128, level(0.0));
        float4 _210 = texDofBkRef_SceneTarget.sample(ssDofBkRef_SceneTarget, float4(_132 + (CBPerViewGlobal.CV_ScreenSize.zw * float2(2.0)), 0.0, 0.0).xy, level(0.0));
        float4 _220 = texDofBkRef_SceneTarget.sample(ssDofBkRef_SceneTarget, float4(_132 + (CBPerViewGlobal.CV_ScreenSize.zw * float2(2.0, 0.0)), 0.0, 0.0).xy, level(0.0));
        float4 _230 = texDofBkRef_SceneTarget.sample(ssDofBkRef_SceneTarget, float4(_132 + (CBPerViewGlobal.CV_ScreenSize.zw * float2(0.0, 2.0)), 0.0, 0.0).xy, level(0.0));
        if (((int2(_132 * CBPerViewGlobal.CV_ScreenSize.xy) - int2(2) * (int2(_132 * CBPerViewGlobal.CV_ScreenSize.xy) / int2(2))).x > 0) && (abs((dot(float3(_200.xyz), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) * 3.0) - ((dot(float3(_210.xyz), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) + dot(float3(_220.xyz), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875))) + dot(float3(_230.xyz), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)))) < 0.0199999995529651641845703125))
        {
            _287 = float4(float2(0.0).x, float2(0.0).y, _112.z, _112.w);
            _288 = _192;
            _289 = _182;
            break;
        }
        float4 _266 = ((_200 + _210) + _220) + _230;
        float3 _272 = float3(_266.xyz).xyz * float3(0.25);
        uint _274 = gl_VertexIndex % 6u;
        float2 _279 = _113 + (_77[_274] * _192.xy);
        _287 = float4(_279.x, _279.y, _112.z, _112.w);
        _288 = float4((_77[_274] * 0.5) + float2(0.5), _195, _175);
        _289 = float4(_272.x, _272.y, _272.z, _182.w);
        break;
    } while(false);
    out.gl_Position = _287;
    out.out_var_TEXCOORD0 = _288;
    out.out_var_COLOR0 = _289;
    return out;
}

