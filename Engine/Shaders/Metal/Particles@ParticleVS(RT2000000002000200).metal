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

struct anon_particleParams
{
    float2 expansion;
    float curvature;
    float textureFrequency;
    float2 tileSize;
    float frameCount;
    float firstTile;
    float4 alphaTestMin;
    float4 alphaTestMax;
    float softnessMultiplier;
    float sphericalApproximation;
    float thickness;
    float axisScale;
    float diffuseLighting;
    float emissiveLighting;
    float backLighting;
};

struct type_ParticleParamsCB
{
    anon_particleParams particleParams;
};

constant float3 _89 = {};
constant float4 _90 = {};

constant spvUnsafeArray<float2, 8> _87 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

struct ParticleVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6 [[user(locn6)]];
    float4 out_var_TEXCOORD7 [[user(locn7)]];
    float4 gl_Position [[position]];
};

struct ParticleVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_COLOR [[attribute(1)]];
    float4 in_var_TEXCOORD [[attribute(2)]];
    float3 in_var_AXIS0 [[attribute(3)]];
    float3 in_var_AXIS1 [[attribute(4)]];
};

vertex ParticleVS_out ParticleVS(ParticleVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_ParticleParamsCB& ParticleParamsCB [[buffer(1)]], uint gl_VertexIndex [[vertex_id]])
{
    ParticleVS_out out = {};
    float4 _93 = in.in_var_POSITION;
    float4 _99 = in.in_var_TEXCOORD.zyxw;
    float4 _100 = in.in_var_COLOR.zyxw;
    float3 _105 = (in.in_var_AXIS0 + in.in_var_AXIS1) * (0.5 * ParticleParamsCB.particleParams.softnessMultiplier);
    float _106 = dot(_105, _105);
    _93.w = 3.4028234663852885981170418348452e+38;
    float4 _113;
    if (_106 > 0.0)
    {
        float4 _112 = _93;
        _112.w = 1.0 / _106;
        _113 = _112;
    }
    else
    {
        _113 = _93;
    }
    float4 _130;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _130 = float4(_87[gl_VertexIndex].x, _87[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _99.x = float(gl_VertexIndex & 1u);
        _99.y = float(int((gl_VertexIndex & 2u) != 0u));
        _130 = _99;
    }
    float4 _132 = _113;
    _132.w = 1.0;
    float2 _135 = (_130.xy * 2.0) - float2(1.0);
    float2 _139 = _135 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _141 = _135 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _146 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _132.xyz;
    float3 _152 = _132.xyz + ((in.in_var_AXIS0 * _139.x) + (in.in_var_AXIS1 * _139.y));
    float4 _153 = float4(_152.x, _152.y, _152.z, _132.w);
    float3 _154 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _152;
    float3 _155 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _160 = _155 * float(int(sign(dot(_154, _155))));
    float4 _240;
    float4 _241;
    float3 _242;
    float4 _243;
    float4 _244;
    if (dot(_141, _141) != 0.0)
    {
        float4 _203;
        float4 _204;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _170 = length(in.in_var_AXIS0);
            float _171 = length(in.in_var_AXIS1);
            float _172 = precise::min(_170, _171);
            float3 _181 = (in.in_var_AXIS0 * ((_141.x * _172) / _170)) + (in.in_var_AXIS1 * ((_141.y * _172) / _171));
            float _182 = dot(_181, _181);
            float _185 = _182 / precise::max(_182, dot(_146, _146));
            float3 _194 = _152.xyz + (((_146 * _185) + (_181 * (1.0 - sqrt(1.0 - _185)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _202 = _100;
            _202.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_185 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _203 = _202;
            _204 = float4(_194.x, _194.y, _194.z, _132.w);
        }
        else
        {
            _203 = _100;
            _204 = _153;
        }
        float3 _237;
        float4 _238;
        float4 _239;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _214 = (in.in_var_AXIS0 * _141.x) + (in.in_var_AXIS1 * _141.y);
            float3 _219 = (_214 * dot(_154, _154)) - (_154 * dot(_154, _214));
            float3 _225 = mix(_160 * length(_219), _219 * length(_160), float3(ParticleParamsCB.particleParams.curvature));
            float3 _227 = _225.xyz;
            float3 _228 = cross(_160, _227);
            float _229 = dot(_160, _227);
            float3 _232 = (in.in_var_AXIS0 * _229) + cross(_228, in.in_var_AXIS0);
            _237 = (in.in_var_AXIS1 * _229) + cross(_228, in.in_var_AXIS1);
            _238 = float4(_232.x, _232.y, _232.z, float4(0.0).w);
            _239 = float4(_225.x, _225.y, _225.z, float4(0.0).w);
        }
        else
        {
            _237 = _89;
            _238 = float4(0.0);
            _239 = float4(0.0);
        }
        _240 = _203;
        _241 = _204;
        _242 = _237;
        _243 = _238;
        _244 = _239;
    }
    else
    {
        _240 = _100;
        _241 = _153;
        _242 = _89;
        _243 = float4(0.0);
        _244 = float4(0.0);
    }
    bool _248 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _259;
    float4 _260;
    if (_248)
    {
        float3 _256;
        if (dot(_160, _146) < 0.0)
        {
            _256 = -_160;
        }
        else
        {
            _256 = _160;
        }
        _259 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _243.w);
        _260 = float4(_256.x, _256.y, _256.z, _244.w);
    }
    else
    {
        _259 = _243;
        _260 = _244;
    }
    float3 _264 = fast::normalize(_260.xyz);
    float4 _265 = float4(_264.x, _264.y, _264.z, _260.w);
    float3 _267 = fast::normalize(_259.xyz);
    float4 _268 = float4(_267.x, _267.y, _267.z, _259.w);
    float3 _269 = fast::normalize(select(_242, in.in_var_AXIS1, bool3(_248)));
    _265.w = _269.x;
    _268.w = _269.y;
    float4 _275;
    _275.w = _269.z;
    float2 _282 = _130.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _283 = float4(_282.x, _282.y, _130.x, _130.y);
    float _288 = (_130.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _283.x = _282.x + fract(_288);
    _283.y = (_282.y + (floor(_288) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _311 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _240.www);
    float4 _312 = float4(_311.x, _311.y, _311.z, float4(0.0).w);
    float _317 = precise::max(precise::min(_311.z, 1.0 - _311.y), 0.001000000047497451305389404296875);
    _312.z = _317;
    _312.x = _311.x / _317;
    float3 _327 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _334 = dot(_327, float3(1.0));
    float4 _339 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_327, _334);
    float3 _340 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _334;
    float _342 = length(float4(_340.x, _340.y, _340.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _345 = _342 * (1.0 / _339.w);
    _312.w = _113.w;
    out.gl_Position = _241 * CBPerViewGlobal.CV_ViewProjMatr;
    out.out_var_TEXCOORD0 = _283;
    out.out_var_TEXCOORD1 = _312;
    out.out_var_TEXCOORD2 = float4(_241.x, _241.y, _241.z, _275.w);
    out.out_var_TEXCOORD3 = _268;
    out.out_var_TEXCOORD4 = _265;
    out.out_var_TEXCOORD5 = _240;
    out.out_var_TEXCOORD6 = float4((_339 * _345).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_340.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _342), (1.0 - _345) * 0.25);
    return out;
}

