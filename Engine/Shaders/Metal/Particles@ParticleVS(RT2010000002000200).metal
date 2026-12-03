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

constant float3 _93 = {};
constant float4 _94 = {};

constant spvUnsafeArray<float2, 8> _90 = spvUnsafeArray<float2, 8>({ float2(0.2939999997615814208984375, 0.0), float2(0.70599997043609619140625, 0.0), float2(0.0, 0.2939999997615814208984375), float2(1.0, 0.2939999997615814208984375), float2(0.0, 0.70599997043609619140625), float2(1.0, 0.70599997043609619140625), float2(0.2939999997615814208984375, 1.0), float2(0.70599997043609619140625, 1.0) });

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
    float4 _97 = in.in_var_POSITION;
    float4 _103 = in.in_var_TEXCOORD.zyxw;
    float3 _109 = (in.in_var_AXIS0 + in.in_var_AXIS1) * (0.5 * ParticleParamsCB.particleParams.softnessMultiplier);
    float _110 = dot(_109, _109);
    _97.w = 3.4028234663852885981170418348452e+38;
    float4 _117;
    if (_110 > 0.0)
    {
        float4 _116 = _97;
        _116.w = 1.0 / _110;
        _117 = _116;
    }
    else
    {
        _117 = _97;
    }
    float4 _134;
    if (in.in_var_TEXCOORD.z != 0.0)
    {
        _134 = float4(_90[gl_VertexIndex].x, _90[gl_VertexIndex].y, in.in_var_TEXCOORD.x, in.in_var_TEXCOORD.w);
    }
    else
    {
        _103.x = float(gl_VertexIndex & 1u);
        _103.y = float(int((gl_VertexIndex & 2u) != 0u));
        _134 = _103;
    }
    float4 _136 = _117;
    _136.w = 1.0;
    float2 _139 = (_134.xy * 2.0) - float2(1.0);
    float2 _143 = _139 * abs(ParticleParamsCB.particleParams.expansion);
    float2 _145 = _139 * fast::clamp(ParticleParamsCB.particleParams.expansion, float2(0.0), float2(1.0));
    float3 _150 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _136.xyz;
    float3 _156 = _136.xyz + ((in.in_var_AXIS0 * _143.x) + (in.in_var_AXIS1 * _143.y));
    float4 _157 = float4(_156.x, _156.y, _156.z, _136.w);
    float3 _158 = CBPerViewGlobal.CV_WorldViewPosition.xyz - _156;
    float3 _159 = cross(in.in_var_AXIS1, in.in_var_AXIS0);
    float3 _164 = _159 * float(int(sign(dot(_158, _159))));
    float4 _244;
    float4 _245;
    float3 _246;
    float4 _247;
    float4 _248;
    if (dot(_145, _145) != 0.0)
    {
        float4 _207;
        float4 _208;
        if (ParticleParamsCB.particleParams.sphericalApproximation != 0.0)
        {
            float _174 = length(in.in_var_AXIS0);
            float _175 = length(in.in_var_AXIS1);
            float _176 = precise::min(_174, _175);
            float3 _185 = (in.in_var_AXIS0 * ((_145.x * _176) / _174)) + (in.in_var_AXIS1 * ((_145.y * _176) / _175));
            float _186 = dot(_185, _185);
            float _189 = _186 / precise::max(_186, dot(_150, _150));
            float3 _198 = _156.xyz + (((_150 * _189) + (_185 * (1.0 - sqrt(1.0 - _189)))) * ParticleParamsCB.particleParams.sphericalApproximation);
            float4 _206;
            _206.w = in.in_var_COLOR.w * mix(1.0, fast::clamp(2.0 - (_189 * 2.5), 0.0, 1.0), ParticleParamsCB.particleParams.sphericalApproximation);
            _207 = _206;
            _208 = float4(_198.x, _198.y, _198.z, _136.w);
        }
        else
        {
            _207 = in.in_var_COLOR.zyxw;
            _208 = _157;
        }
        float3 _241;
        float4 _242;
        float4 _243;
        if (ParticleParamsCB.particleParams.curvature != 0.0)
        {
            float3 _218 = (in.in_var_AXIS0 * _145.x) + (in.in_var_AXIS1 * _145.y);
            float3 _223 = (_218 * dot(_158, _158)) - (_158 * dot(_158, _218));
            float3 _229 = mix(_164 * length(_223), _223 * length(_164), float3(ParticleParamsCB.particleParams.curvature));
            float3 _231 = _229.xyz;
            float3 _232 = cross(_164, _231);
            float _233 = dot(_164, _231);
            float3 _236 = (in.in_var_AXIS0 * _233) + cross(_232, in.in_var_AXIS0);
            _241 = (in.in_var_AXIS1 * _233) + cross(_232, in.in_var_AXIS1);
            _242 = float4(_236.x, _236.y, _236.z, float4(0.0).w);
            _243 = float4(_229.x, _229.y, _229.z, float4(0.0).w);
        }
        else
        {
            _241 = _93;
            _242 = float4(0.0);
            _243 = float4(0.0);
        }
        _244 = _207;
        _245 = _208;
        _246 = _241;
        _247 = _242;
        _248 = _243;
    }
    else
    {
        _244 = in.in_var_COLOR.zyxw;
        _245 = _157;
        _246 = _93;
        _247 = float4(0.0);
        _248 = float4(0.0);
    }
    bool _252 = !(ParticleParamsCB.particleParams.curvature != 0.0);
    float4 _263;
    float4 _264;
    if (_252)
    {
        float3 _260;
        if (dot(_164, _150) < 0.0)
        {
            _260 = -_164;
        }
        else
        {
            _260 = _164;
        }
        _263 = float4(in.in_var_AXIS0.x, in.in_var_AXIS0.y, in.in_var_AXIS0.z, _247.w);
        _264 = float4(_260.x, _260.y, _260.z, _248.w);
    }
    else
    {
        _263 = _247;
        _264 = _248;
    }
    float3 _268 = fast::normalize(_264.xyz);
    float4 _269 = float4(_268.x, _268.y, _268.z, _264.w);
    float3 _271 = fast::normalize(_263.xyz);
    float4 _272 = float4(_271.x, _271.y, _271.z, _263.w);
    float3 _273 = fast::normalize(select(_246, in.in_var_AXIS1, bool3(_252)));
    _269.w = _273.x;
    _272.w = _273.y;
    float4 _279;
    _279.w = _273.z;
    float4 _283 = _245 * CBPerViewGlobal.CV_ViewProjMatr;
    float2 _286 = _134.xy * ParticleParamsCB.particleParams.tileSize;
    float4 _287 = float4(_286.x, _286.y, _134.x, _134.y);
    float _292 = (_134.z * 255.0) * ParticleParamsCB.particleParams.tileSize.x;
    _287.x = _286.x + fract(_292);
    _287.y = (_286.y + (floor(_292) * ParticleParamsCB.particleParams.tileSize.y)) * ParticleParamsCB.particleParams.textureFrequency;
    float3 _315 = ParticleParamsCB.particleParams.alphaTestMin.xyz + (ParticleParamsCB.particleParams.alphaTestMax.xyz * _244.www);
    float4 _316 = float4(_315.x, _315.y, _315.z, float4(0.0).w);
    float _321 = precise::max(precise::min(_315.z, 1.0 - _315.y), 0.001000000047497451305389404296875);
    _316.z = _321;
    _316.x = _315.x / _321;
    float3 _331 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float _338 = dot(_331, float3(1.0));
    float4 _343 = float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06) + float4(_331, _338);
    float3 _344 = float3(CBPerViewGlobal.CV_SunLightDir.xyz) * _338;
    float _346 = length(float4(_344.x, _344.y, _344.z, float4(0.0, 0.0, 0.0, 9.9999997473787516355514526367188e-06).w));
    float _349 = _346 * (1.0 / _343.w);
    _316.w = _117.w;
    out.gl_Position = _283;
    out.out_var_TEXCOORD0 = _287;
    out.out_var_TEXCOORD1 = _316;
    out.out_var_TEXCOORD2 = float4(_245.x, _245.y, _245.z, _279.w);
    out.out_var_TEXCOORD3 = _272;
    out.out_var_TEXCOORD4 = _269;
    out.out_var_TEXCOORD5 = mix(float4(1.0, 1.0, 0.0, 1.0), float4(0.3499999940395355224609375, 0.3499999940395355224609375, 0.3499999940395355224609375, 1.0), float4(fast::clamp(_283.w * 0.00999999977648258209228515625, 0.0, 1.0)));
    out.out_var_TEXCOORD6 = float4((_343 * _349).xyz, 1.0);
    out.out_var_TEXCOORD7 = float4((_344.xyz * (1.0 - ParticleParamsCB.particleParams.backLighting)) * (1.0 / _346), (1.0 - _349) * 0.25);
    return out;
}

