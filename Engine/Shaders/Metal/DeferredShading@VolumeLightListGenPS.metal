#pragma clang diagnostic ignored "-Wunused-variable"

#include <metal_stdlib>
#include <simd/simd.h>
#include <metal_atomic>

using namespace metal;

struct STiledLightVolumeInfo
{
    float4x4 worldMat;
    float4 volumeTypeInfo;
    float4 volumeParams0;
    float4 volumeParams1;
    float4 volumeParams2;
    float4 volumeParams3;
};

struct type_StructuredBuffer_STiledLightVolumeInfo
{
    STiledLightVolumeInfo _m0[1];
};

struct anon_cbVolumeLightListGen
{
    float4x4 matViewProj;
    uint lightIndexOffset;
    uint numVertices;
    float4 screenScale;
    float4 viewerPos;
    float4 worldBasisX;
    float4 worldBasisY;
    float4 worldBasisZ;
};

struct type_CBVolumeLightListGen
{
    anon_cbVolumeLightListGen cbVolumeLightListGen;
};

struct VolumeLightListGenPS_in
{
    uint in_var_TEXCOORD0 [[user(locn0)]];
};

[[ early_fragment_tests ]] fragment void VolumeLightListGenPS(VolumeLightListGenPS_in in [[stage_in]], const device type_StructuredBuffer_STiledLightVolumeInfo& TiledLightsVolumeInfo [[buffer(2)]], constant type_CBVolumeLightListGen& CBVolumeLightListGen [[buffer(3)]], texture2d<float> DepthTex [[texture(0)]], texture_buffer<uint> VolumeOpaqueLightMaskUAV [[texture(1)]], device atomic_uint* VolumeOpaqueLightMaskUAV_atomic [[buffer(0)]], texture_buffer<uint> VolumeTranspLightMaskUAV [[texture(2)]], device atomic_uint* VolumeTranspLightMaskUAV_atomic [[buffer(1)]], float4 gl_FragCoord [[position]])
{
    uint2 _68 = uint2(gl_FragCoord.xy);
    uint _69 = _68.x;
    uint _70 = _68.y;
    float4 _76 = DepthTex.read(uint2(int3(int(_69), int(_70), 0).xy), 0);
    float2 _77 = float2(_68);
    float4 _89 = (CBVolumeLightListGen.cbVolumeLightListGen.worldBasisZ + (CBVolumeLightListGen.cbVolumeLightListGen.worldBasisX * _77.x)) + (CBVolumeLightListGen.cbVolumeLightListGen.worldBasisY * _77.y);
    float3 _93 = float3(_89.xyz);
    float4 _96 = TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeTypeInfo;
    uint _106 = uint(_96.x);
    uint _108 = uint(_96.w);
    uint _116 = ((_70 * uint2(CBVolumeLightListGen.cbVolumeLightListGen.screenScale.xy).x) + _69) * 8u;
    bool _118 = (_106 == 4u) ? true : false;
    bool _327;
    bool _328;
    if (_106 == 3u)
    {
        float3 _133 = float3(TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams0.w, TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.w, TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams2.w) - float3(CBVolumeLightListGen.cbVolumeLightListGen.viewerPos.xyz);
        float3x3 _137 = float3x3(TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams0.xyz, TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz, TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams2.xyz);
        float3 _138 = _133 * _137;
        float3 _143 = float3(1.0) / fast::normalize(((_133 - _93) * _137) - _138);
        float3 _147 = ((-TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams3.xyz) - _138) * _143;
        float3 _149 = (TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams3.xyz - _138) * _143;
        float3 _150 = precise::min(_147, _149);
        float3 _151 = precise::max(_147, _149);
        float _156 = precise::max(precise::max(_150.x, _150.y), _150.z);
        float _161 = precise::min(precise::min(_151.x, _151.y), _151.z);
        bool _194;
        bool _195;
        if (_156 <= _161)
        {
            bool _185 = _156 <= length(((_133 - float3((_89 * float4(_76.x)).xyz)) * _137) - _138);
            bool _192;
            if (_185)
            {
                _192 = (_161 >= length(((_133 - float3((_89 * float4(_76.y)).xyz)) * _137) - _138)) ? true : _118;
            }
            else
            {
                _192 = _118;
            }
            _194 = _192;
            _195 = _185 ? true : _118;
        }
        else
        {
            _194 = _118;
            _195 = _118;
        }
        _327 = _194;
        _328 = _195;
    }
    else
    {
        bool _325;
        bool _326;
        if (_106 == 2u)
        {
            float3 _206 = float3((_89 * float4(_76.y)).xyz);
            float3 _213 = float3((_89 * float4(_76.x)).xyz);
            float3 _221 = fast::normalize(cross(select(float3(1.0, 0.0, 0.0), float3(0.0, 0.0, 1.0), bool3(abs(TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.z) < 0.999000012874603271484375)), TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz));
            float3 _222 = cross(TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz, _221);
            float3 _226 = TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz * _96.y;
            float3 _227 = (_221 * _96.z) - _226;
            float3 _230 = ((-_221) * _96.z) - _226;
            float3 _232 = (_222 * _96.z) - _226;
            float3 _235 = ((-_222) * _96.z) - _226;
            float3 _243 = TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams0.xyz - float3(CBVolumeLightListGen.cbVolumeLightListGen.viewerPos.xyz);
            float3 _244 = -TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz;
            float3 _245 = _206 - _243;
            float3 _248 = _213 - _243;
            float3 _278 = _243 - (TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz * TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams0.w);
            _325 = ((dot(TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz, _206 - _278) < 0.0) && (dot(TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams1.xyz, _213 - _278) < 0.0)) ? false : (((dot(_235, _245) < 0.0) && (dot(_235, _248) < 0.0)) ? false : (((dot(_232, _245) < 0.0) && (dot(_232, _248) < 0.0)) ? false : (((dot(_230, _245) < 0.0) && (dot(_230, _248) < 0.0)) ? false : (((dot(_227, _245) < 0.0) && (dot(_227, _248) < 0.0)) ? false : ((dot(_244, _245) >= 0.0) || (dot(_244, _248) >= 0.0))))));
            _326 = true;
        }
        else
        {
            bool _323;
            bool _324;
            if (_106 == 1u)
            {
                float3 _298 = TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams0.xyz - float3(CBVolumeLightListGen.cbVolumeLightListGen.viewerPos.xyz);
                float _299 = dot(_298, fast::normalize(_93));
                float _305 = (TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams0.w * TiledLightsVolumeInfo._m0[in.in_var_TEXCOORD0].volumeParams0.w) - (dot(_298, _298) - (_299 * _299));
                bool _306 = _305 >= 0.0;
                bool _321;
                if (_306)
                {
                    _321 = ((_299 + sqrt(_305)) >= length(float3((_89 * float4(_76.y)).xyz))) ? true : _118;
                }
                else
                {
                    _321 = _118;
                }
                _323 = _321;
                _324 = _306 ? true : _118;
            }
            else
            {
                _323 = _118;
                _324 = _118;
            }
            _325 = _323;
            _326 = _324;
        }
        _327 = _325;
        _328 = _326;
    }
    uint _329 = _108 / 32u;
    if (_328)
    {
        uint _337 = atomic_fetch_or_explicit((device atomic_uint*)&VolumeTranspLightMaskUAV_atomic[_116 + _329], 1u << ((_108 & 31u) & 31u), memory_order_relaxed);
    }
    if (_327)
    {
        uint _345 = atomic_fetch_or_explicit((device atomic_uint*)&VolumeOpaqueLightMaskUAV_atomic[_116 + _329], 1u << ((_108 & 31u) & 31u), memory_order_relaxed);
    }
}

