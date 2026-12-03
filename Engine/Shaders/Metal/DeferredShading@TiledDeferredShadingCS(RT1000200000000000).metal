#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wmissing-prototypes"
#pragma clang diagnostic ignored "-Wmissing-braces"

#include <metal_stdlib>
#include <simd/simd.h>
#include <metal_atomic>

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
    float4 irreg_kernel_2d[8];
    float4 ProjParams;
    float4 SunDir;
    float4 SSDOParams;
    float4 ScreenSize;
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

struct type_RWStructuredBuffer_uint
{
    uint _m0[1];
};

struct STiledLightCullInfo
{
    uint volumeType;
    uint PADDING0;
    float2 depthBounds;
    float4 posRad;
    float4 volumeParams0;
    float4 volumeParams1;
    float4 volumeParams2;
};

struct type_StructuredBuffer_STiledLightCullInfo
{
    STiledLightCullInfo _m0[1];
};

struct STiledLightShadeInfo
{
    uint lightType;
    uint resIndex;
    uint shadowMaskIndex;
    uint stencilID;
    float4 posRad;
    float2 attenuationParams;
    float2 shadowParams;
    float4 color;
    float4x4 projectorMatrix;
    float4x4 shadowMatrix;
};

struct type_StructuredBuffer_STiledLightShadeInfo
{
    STiledLightShadeInfo _m0[1];
};

struct STiledClipVolumeInfo
{
    uint data;
};

struct type_StructuredBuffer_STiledClipVolumeInfo
{
    STiledClipVolumeInfo _m0[1];
};

kernel void TiledDeferredShadingCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], device type_RWStructuredBuffer_uint& TileTranspLightMaskUAV [[buffer(2)]], const device type_StructuredBuffer_STiledLightCullInfo& TiledLightsCullInfo [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& TiledLightsShadeInfo [[buffer(4)]], const device type_StructuredBuffer_STiledClipVolumeInfo& TiledClipVolumeInfo [[buffer(5)]], texture2d_array<float> SpotTexArray [[texture(0)]], texture2d_array<float> ShadowMaskRT [[texture(1)]], texture2d<float> NormalRT [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> ClipVolumeIndexRT [[texture(4)]], texture2d<float> DirectionalOccRT [[texture(5)]], texture2d<float> SpecularRT [[texture(6)]], texturecube_array<float> SpecCubeArray [[texture(7)]], texture2d<float> CausticsRT [[texture(8)]], texture2d<float> DiffuseRT [[texture(9)]], texture2d<float> EnvBRDF [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], texture2d<float> DepthRT [[texture(12)]], texture2d<float> AOColorBleedRT [[texture(13)]], texturecube_array<float> DiffuseCubeArray [[texture(14)]], texture2d<float, access::write> HDRSceneTargetUAV [[texture(15)]], texture2d<float, access::write> DiffuseAccUAV [[texture(16)]], sampler SampStateTrilinearClamp [[sampler(0)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    threadgroup uint sTileLightCount;
    threadgroup spvUnsafeArray<uint, 255> sTileLightIndices;
    threadgroup uint sTileMinZ;
    threadgroup uint sTileMaxZ;
    threadgroup uint sTileWithinProjection;
    do
    {
        uint _203 = (gl_LocalInvocationID.y * 8u) + gl_LocalInvocationID.x;
        uint2 _207 = (gl_WorkGroupID.xy * uint2(8u)) + gl_LocalInvocationID.xy;
        uint _208 = _207.x;
        uint _215 = _207.y;
        float2 _221 = float2((float(_208) + 0.5) * PER_BATCH.ScreenSize.z, (float(_215) + 0.5) * PER_BATCH.ScreenSize.w);
        bool _222 = _203 == 0u;
        if (_222)
        {
            sTileLightCount = 0u;
            sTileWithinProjection = 0u;
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _231 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileWithinProjection, uint(all(_221 > float2(0.0)) && all(_221 < float2(1.0))), memory_order_relaxed);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (sTileWithinProjection == 0u)
        {
            break;
        }
        if (_222)
        {
            sTileMinZ = 2139095039u;
            sTileMaxZ = 0u;
        }
        sTileLightIndices[_203] = 255u;
        float4 _240 = DepthRT.read(uint2(_207), 0u);
        float _241 = _240.x;
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _244 = atomic_fetch_min_explicit((threadgroup atomic_uint*)&sTileMinZ, as_type<uint>(_241), memory_order_relaxed);
        uint _246 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileMaxZ, as_type<uint>(_241 + 9.9999997473787516355514526367188e-05), memory_order_relaxed);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        float _248 = as_type<float>(sTileMinZ);
        float _250 = as_type<float>(sTileMaxZ);
        bool _251 = _248 == 1.0;
        float2 _255 = ceil(PER_BATCH.ScreenSize.xy * float2(0.125));
        float2 _256 = _255 * float2(0.5);
        float2 _258 = _256 - float2(gl_WorkGroupID.xy);
        float4 _267 = float4(PER_BATCH.ProjParams.x * _256.x, 0.0, PER_BATCH.ProjParams.z + _258.x, 0.0);
        float4 _277 = float4(0.0, (-PER_BATCH.ProjParams.y) * _256.y, PER_BATCH.ProjParams.w + _258.y, 0.0);
        float4 _279 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) - _267);
        float4 _281 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) + _267);
        float4 _283 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) - _277);
        float4 _285 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) + _277);
        uint _295 = uint((float(gl_WorkGroupID.y) * _255.x) + float(gl_WorkGroupID.x));
        for (uint _297 = _203; _297 < 255u; _297 += 64u)
        {
            uint _304 = TiledLightsCullInfo._m0[_297].volumeType;
            if (_304 == 0u)
            {
                break;
            }
            bool _312 = ((device float*)&TiledLightsCullInfo._m0[_297].depthBounds)[0] < _250;
            if (_312)
            {
                float4 _320 = float4(TiledLightsCullInfo._m0[_297].posRad.xyz, 1.0);
                float _321 = dot(_279, _320);
                float _322 = dot(_281, _320);
                float _323 = dot(_283, _320);
                float _324 = dot(_285, _320);
                bool _486;
                if (_304 == 1u)
                {
                    float _477 = -TiledLightsCullInfo._m0[_297].posRad.w;
                    _486 = (((_312 && (_321 >= _477)) && (_322 >= _477)) && (_323 >= _477)) && (_324 >= _477);
                }
                else
                {
                    bool _475;
                    if (_304 == 2u)
                    {
                        float3 _404 = TiledLightsCullInfo._m0[_297].posRad.xyz - (TiledLightsCullInfo._m0[_297].volumeParams0.xyz * TiledLightsCullInfo._m0[_297].posRad.w);
                        float3 _405 = _279.xyz;
                        float _420 = -TiledLightsCullInfo._m0[_297].posRad.w;
                        float3 _424 = _281.xyz;
                        float3 _441 = _283.xyz;
                        float3 _458 = _285.xyz;
                        _475 = (((_312 && (((_321 > 0.0) || (dot(_279, float4(_404 + ((_405 - (TiledLightsCullInfo._m0[_297].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_297].volumeParams0.xyz, _405))) * TiledLightsCullInfo._m0[_297].volumeParams0.w), 1.0)) > 0.0)) && (_321 >= _420))) && (((_322 > 0.0) || (dot(_281, float4(_404 + ((_424 - (TiledLightsCullInfo._m0[_297].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_297].volumeParams0.xyz, _424))) * TiledLightsCullInfo._m0[_297].volumeParams0.w), 1.0)) > 0.0)) && (_322 >= _420))) && (((_323 > 0.0) || (dot(_283, float4(_404 + ((_441 - (TiledLightsCullInfo._m0[_297].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_297].volumeParams0.xyz, _441))) * TiledLightsCullInfo._m0[_297].volumeParams0.w), 1.0)) > 0.0)) && (_323 >= _420))) && (((_324 > 0.0) || (dot(_285, float4(_404 + ((_458 - (TiledLightsCullInfo._m0[_297].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_297].volumeParams0.xyz, _458))) * TiledLightsCullInfo._m0[_297].volumeParams0.w), 1.0)) > 0.0)) && (_324 >= _420));
                    }
                    else
                    {
                        bool _397;
                        if (_304 == 3u)
                        {
                            float3 _345 = float3(TiledLightsCullInfo._m0[_297].volumeParams0.w, TiledLightsCullInfo._m0[_297].volumeParams1.w, TiledLightsCullInfo._m0[_297].volumeParams2.w);
                            float3 _346 = _279.xyz;
                            float3 _361 = _281.xyz;
                            float3 _373 = _283.xyz;
                            float3 _385 = _285.xyz;
                            _397 = (((_312 && ((-_321) <= dot(_345, float3(abs(dot(_346, TiledLightsCullInfo._m0[_297].volumeParams0.xyz)), abs(dot(_346, TiledLightsCullInfo._m0[_297].volumeParams1.xyz)), abs(dot(_346, TiledLightsCullInfo._m0[_297].volumeParams2.xyz)))))) && ((-_322) <= dot(_345, float3(abs(dot(_361, TiledLightsCullInfo._m0[_297].volumeParams0.xyz)), abs(dot(_361, TiledLightsCullInfo._m0[_297].volumeParams1.xyz)), abs(dot(_361, TiledLightsCullInfo._m0[_297].volumeParams2.xyz)))))) && ((-_323) <= dot(_345, float3(abs(dot(_373, TiledLightsCullInfo._m0[_297].volumeParams0.xyz)), abs(dot(_373, TiledLightsCullInfo._m0[_297].volumeParams1.xyz)), abs(dot(_373, TiledLightsCullInfo._m0[_297].volumeParams2.xyz)))))) && ((-_324) <= dot(_345, float3(abs(dot(_385, TiledLightsCullInfo._m0[_297].volumeParams0.xyz)), abs(dot(_385, TiledLightsCullInfo._m0[_297].volumeParams1.xyz)), abs(dot(_385, TiledLightsCullInfo._m0[_297].volumeParams2.xyz)))));
                        }
                        else
                        {
                            _397 = _312;
                        }
                        _475 = _397;
                    }
                    _486 = _475;
                }
                if (_486)
                {
                    if ((((device float*)&TiledLightsCullInfo._m0[_297].depthBounds)[1] >= _248) && (!_251))
                    {
                        uint _494 = atomic_fetch_add_explicit((threadgroup atomic_uint*)&sTileLightCount, 1u, memory_order_relaxed);
                        sTileLightIndices[_494] = _297;
                    }
                    if (_304 != 4u)
                    {
                        uint _506 = atomic_fetch_or_explicit((device atomic_uint*)&TileTranspLightMaskUAV._m0[(_295 * 8u) + (_297 / 32u)], 1u << ((_297 & 31u) & 31u), memory_order_relaxed);
                    }
                }
            }
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _508;
        _508 = 2u;
        for (; _508 <= 64u; _508 = 2u * _508)
        {
            uint _514 = _508 / 2u;
            for (uint _516 = _514; _516 > 0u; )
            {
                uint _521 = ~_516;
                uint _524 = sTileLightIndices[_203 & _521];
                uint _525 = _203 | _516;
                uint _527 = sTileLightIndices[_525];
                uint _529 = _508 & _203;
                uint _532 = _203 ^ _516;
                uint _534 = sTileLightIndices[_532];
                uint _535 = sTileLightIndices[_203];
                threadgroup_barrier(mem_flags::mem_threadgroup);
                sTileLightIndices[_203] = ((_524 <= _527) == (_529 != 0u)) ? _534 : _535;
                threadgroup_barrier(mem_flags::mem_threadgroup);
                _516 /= 2u;
                continue;
            }
        }
        float4 _538 = NormalRT.read(uint2(_207), 0u);
        float4 _540 = SpecularRT.read(uint2(_207), 0u);
        float _542 = _538.w * 3.99609375;
        int _544 = int(floor(_542));
        float3 _548 = fast::normalize((_538.xyz * 2.0) - float3(1.0));
        float _553 = (_540.z * 2.007874011993408203125) - 1.0;
        float _556 = (_540.w * 2.007874011993408203125) - 1.0;
        float3 _557 = float3(_540.y, _553, _556);
        float3 _562;
        if (!(_544 == 0))
        {
            _562 = float3(_557.x, float2(0.0).x, float2(0.0).y);
        }
        else
        {
            _562 = _557;
        }
        float3 _571 = float3(_562.x + (1.401999950408935546875 * _562.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _562), _562.x + (1.77199995517730712890625 * _562.y));
        float3 _572 = _571 * _571;
        float _573 = _540.x;
        bool _574 = _544 == 1;
        float3 _586;
        if (_574)
        {
            float _577 = fract(_542);
            float3 _584 = float3(_577 + (1.401999950408935546875 * _556), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), float3(_577, _553, _556)), _577 + (1.77199995517730712890625 * _553));
            _586 = _584 * _584;
        }
        else
        {
            _586 = float3(0.0);
        }
        float3 _595 = float4(float2(int2(_207)) * _241, _241, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
        uint _606 = uint(ClipVolumeIndexRT.read(uint2(_207), 0u).x * 255.0);
        uint _607 = _606 & 63u;
        float4 _611 = ClipVolumeIndexRT.read(uint2(_207), 0u);
        float _612 = _611.y;
        float3 _613 = fast::normalize(_595);
        float3 _614 = reflect(_613, _548);
        float _616 = 6.0 - (_573 * 6.0);
        float3 _618;
        float3 _621;
        int _625;
        int _627;
        _618 = float3(0.0);
        _621 = float3(0.0);
        _625 = int((sTileLightCount > 0u) ? sTileLightIndices[0] : 0u);
        _627 = 0;
        int _626;
        int _628;
        float3 _619;
        float3 _622;
        float _624;
        for (float _623 = 0.0; uint(_627) < sTileLightCount; _618 = _619, _621 = _622, _623 = _624, _625 = _626, _627 = _628)
        {
            uint _634 = uint(_625);
            if (int(TiledLightsShadeInfo._m0[_634].lightType) != 1)
            {
                break;
            }
            float _670;
            do
            {
                uint _645 = TiledLightsShadeInfo._m0[_634].stencilID & 255u;
                if (_645 == 255u)
                {
                    _670 = 1.0;
                    break;
                }
                else
                {
                    if ((TiledClipVolumeInfo._m0[_607].data & 8u) != 0u)
                    {
                        if (_645 == (TiledClipVolumeInfo._m0[_607].data >> 24u))
                        {
                            _670 = _612;
                            break;
                        }
                        else
                        {
                            if (_645 == ((TiledClipVolumeInfo._m0[_607].data >> 16u) & 255u))
                            {
                                _670 = 1.0 - _612;
                                break;
                            }
                        }
                    }
                    _670 = float((_606 == _645) || (_606 == (TiledLightsShadeInfo._m0[_634].stencilID >> 16u)));
                    break;
                }
                break; // unreachable workaround
            } while(false);
            if ((_623 < 1.0) && (_670 > 0.0))
            {
                float3 _687 = TiledLightsShadeInfo._m0[_634].posRad.xyz - (_595 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _691 = dot(TiledLightsShadeInfo._m0[_634].projectorMatrix[0u].xyz, _687);
                float _695 = dot(TiledLightsShadeInfo._m0[_634].projectorMatrix[1u].xyz, _687);
                float _699 = dot(TiledLightsShadeInfo._m0[_634].projectorMatrix[2u].xyz, _687);
                float3 _700 = float3(_691, _695, _699);
                float3 _829;
                float3 _830;
                float _831;
                if (precise::max(precise::max(abs(_691), abs(_695)), abs(_699)) < 1.0)
                {
                    float3 _709 = _700 * _700;
                    float3 _710 = _709.yzx;
                    float3 _711 = _709.zxy;
                    float3 _724 = (_700 * sqrt((float3(1.0) - ((_710 + _711) * 0.5)) + ((_710 * _711) * 0.3333333432674407958984375))) * 1.0;
                    float _730 = fast::clamp(fast::clamp(1.0 + dot(_724, -_724), 0.0, 1.0) / ((device float*)&TiledLightsShadeInfo._m0[_634].attenuationParams)[1], 0.0, 1.0);
                    float _747 = float(TiledLightsShadeInfo._m0[_634].resIndex & 65535u);
                    float4 _751 = float4(_548, _747);
                    float _752 = float((TiledLightsShadeInfo._m0[_634].resIndex >> 16u) & 255u);
                    float4 _754 = DiffuseCubeArray.sample(SampStateTrilinearClamp, _751.xyz, uint(rint(_751.w)), level(_752));
                    float3 _758 = float3(_754.xyz);
                    float4 _779;
                    if (_574)
                    {
                        float4 _768 = float4(-_548, _747);
                        float3 _777 = _758.xyz + (float3(DiffuseCubeArray.sample(SampStateTrilinearClamp, _768.xyz, uint(rint(_768.w)), level(_752)).xyz) * _586);
                        _779 = float4(_777.x, _777.y, _777.z, _754.w);
                    }
                    else
                    {
                        _779 = float4(_758.x, _758.y, _758.z, _754.w);
                    }
                    float _782 = ((1.0 - _623) * (((_730 * _730) * (3.0 - (2.0 * _730))) * ((device float*)&TiledLightsShadeInfo._m0[_634].attenuationParams)[0])) * _670;
                    float3 _785 = TiledLightsShadeInfo._m0[_634].color.xyz * _782;
                    float3 _794 = fast::normalize(_614);
                    float3 _800 = select((_687 + TiledLightsShadeInfo._m0[_634].shadowMatrix[0u].xyz) / _794, (_687 + TiledLightsShadeInfo._m0[_634].shadowMatrix[1u].xyz) / _794, _794 > float3(0.0));
                    float4 _814 = float4((-_687) + (_794 * precise::min(precise::min(_800.x, _800.y), _800.z)), _747);
                    _829 = _618 + ((float3(SpecCubeArray.sample(SampStateTrilinearClamp, _814.xyz, uint(rint(_814.w)), level(precise::max(_616, float((TiledLightsShadeInfo._m0[_634].resIndex >> 24u) & 255u)))).xyz).xyz * _785) * TiledLightsShadeInfo._m0[_634].color.w);
                    _830 = _621 + (_779.xyz * _785);
                    _831 = _623 + _782;
                }
                else
                {
                    _829 = _618;
                    _830 = _621;
                    _831 = _623;
                }
                _619 = _829;
                _622 = _830;
                _624 = _831;
            }
            else
            {
                _619 = _618;
                _622 = _621;
                _624 = _623;
            }
            _628 = _627 + 1;
            _626 = int(sTileLightIndices[min(_628, 254)]);
        }
        float4 _836 = DirectionalOccRT.read(uint2(_207), 0u);
        float3 _839 = (_836.xyz * 2.0) - float3(1.0);
        float _840 = _836.w;
        float _845 = fast::clamp(1.0 - (_840 * PER_BATCH.SSDOParams.y), 0.0, 1.0);
        float3 _854 = float3(AOColorBleedRT.sample(SampStateTrilinearClamp, _221, level(0.0)).xyz);
        float3 _863 = -_613;
        float _864 = dot(_863, _548);
        float _869 = fast::clamp(1.0 - (_840 * PER_BATCH.SSDOParams.z), 0.0, 1.0);
        float _871 = precise::max(_869 * _869, 0.300000011920928955078125);
        float3 _879;
        float3 _882;
        int _884;
        int _886;
        _879 = _618 * fast::clamp((powr(_864 + _871, _573) - 1.0) + _871, 0.0, 1.0);
        _882 = _621 * powr(float3(_845 * _845), float3(1.0) - precise::min(((_854 * _854) * _854) * 3.0, float3(0.699999988079071044921875)));
        _884 = _625;
        _886 = _627;
        int _885;
        int _887;
        float3 _880;
        float3 _883;
        for (; uint(_886) < sTileLightCount; _879 = _880, _882 = _883, _884 = _885, _886 = _887)
        {
            uint _893 = uint(_884);
            int _896 = int(TiledLightsShadeInfo._m0[_893].lightType);
            if (_896 != 4)
            {
                break;
            }
            float _929;
            do
            {
                uint _904 = TiledLightsShadeInfo._m0[_893].stencilID & 255u;
                if (_904 == 255u)
                {
                    _929 = 1.0;
                    break;
                }
                else
                {
                    if ((TiledClipVolumeInfo._m0[_607].data & 8u) != 0u)
                    {
                        if (_904 == (TiledClipVolumeInfo._m0[_607].data >> 24u))
                        {
                            _929 = _612;
                            break;
                        }
                        else
                        {
                            if (_904 == ((TiledClipVolumeInfo._m0[_607].data >> 16u) & 255u))
                            {
                                _929 = 1.0 - _612;
                                break;
                            }
                        }
                    }
                    _929 = float((_606 == _904) || (_606 == (TiledLightsShadeInfo._m0[_893].stencilID >> 16u)));
                    break;
                }
                break; // unreachable workaround
            } while(false);
            if (!(_929 == 0.0))
            {
                float3 _944 = _595 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
                float3 _945 = TiledLightsShadeInfo._m0[_893].posRad.xyz - _944;
                float _1080;
                float _1081;
                float _1082;
                float _1083;
                float3 _1084;
                if (_896 == 4)
                {
                    float3 _1037 = (TiledLightsShadeInfo._m0[_893].projectorMatrix[0].xyz * dot(TiledLightsShadeInfo._m0[_893].projectorMatrix[0].xyz, _945)) - _945;
                    float2 _1048 = fast::clamp(float2(dot(_1037, TiledLightsShadeInfo._m0[_893].projectorMatrix[1].xyz), dot(_1037, TiledLightsShadeInfo._m0[_893].projectorMatrix[2].xyz)), -TiledLightsShadeInfo._m0[_893].projectorMatrix[3].xy, TiledLightsShadeInfo._m0[_893].projectorMatrix[3].xy);
                    float3 _1054 = _945 + ((TiledLightsShadeInfo._m0[_893].projectorMatrix[1].xyz * _1048.x) + (TiledLightsShadeInfo._m0[_893].projectorMatrix[2].xyz * _1048.y));
                    float3 _1056 = _1054 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_893].posRad)[3]);
                    float3 _1061 = fast::normalize(_1054);
                    float _1066 = dot(-_1061, TiledLightsShadeInfo._m0[_893].projectorMatrix[0u].xyz);
                    float _1074 = fast::clamp(1.0 + dot(_1056, -_1056), 0.0, 1.0) * (1.0 - powr(fast::clamp(((device float*)&TiledLightsShadeInfo._m0[_893].projectorMatrix[3u])[3] / (_1066 + 9.9999999747524270787835121154785e-07), 0.0, 1.0), ((device float*)&TiledLightsShadeInfo._m0[_893].posRad)[3]));
                    _1080 = 1.0;
                    _1081 = _1074 * _1074;
                    _1082 = _1066;
                    _1083 = fast::clamp(dot(_548, _1061), 0.0, 1.0) * fast::clamp(_1066, 0.0, 1.0);
                    _1084 = _1061;
                }
                else
                {
                    float _977;
                    if (((device float*)&TiledLightsShadeInfo._m0[_893].attenuationParams)[0] > 0.0)
                    {
                        float _964 = length(_945);
                        float _969 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_893].posRad)[3] - _964) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_893].posRad)[3]), 0.0, 1.0);
                        float _973 = 1.0 + (precise::max(_964 - ((device float*)&TiledLightsShadeInfo._m0[_893].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_893].attenuationParams)[0]);
                        _977 = (_969 * _969) / (_973 * _973);
                    }
                    else
                    {
                        float3 _959 = _945 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_893].posRad)[3]);
                        _977 = fast::clamp(1.0 + dot(_959, -_959), 0.0, 1.0);
                    }
                    float3 _978 = fast::normalize(_945);
                    float _1029;
                    float _1030;
                    if (_896 == 3)
                    {
                        float _1028;
                        if (_977 > 0.0)
                        {
                            float4 _995 = float4(_944, 1.0) * TiledLightsShadeInfo._m0[_893].projectorMatrix;
                            float _996 = _995.w;
                            float2 _999 = _995.xy / float2(_996);
                            float _1001 = _999.x;
                            float _1027;
                            if ((_996 > 0.0) && (precise::max(abs((_1001 * 2.0) - 1.0), abs((_999.y * 2.0) - 1.0)) < 1.0))
                            {
                                float3 _1022 = float3(_1001, _999.y, float(TiledLightsShadeInfo._m0[_893].resIndex & 65535u));
                                _1027 = SpotTexArray.sample(SampStateTrilinearClamp, _1022.xy, uint(rint(_1022.z)), level(float((TiledLightsShadeInfo._m0[_893].resIndex >> 16u) & 255u))).x;
                            }
                            else
                            {
                                _1027 = 0.0;
                            }
                            _1028 = _1027;
                        }
                        else
                        {
                            _1028 = 0.0;
                        }
                        _1029 = _1028;
                        _1030 = _977;
                    }
                    else
                    {
                        _1029 = 1.0;
                        _1030 = _977 * _977;
                    }
                    _1080 = _1029;
                    _1081 = _1030;
                    _1082 = 1.0;
                    _1083 = fast::clamp(dot(_548, _978), 0.0, 1.0);
                    _1084 = _978;
                }
                float3 _1106 = mix(float3(1.0), TiledLightsShadeInfo._m0[_893].color.xyz, select(fast::clamp(float3(_1082), float3(0.0), float3(1.0)), float3(_1083) * (0.300000011920928955078125 + (0.699999988079071044921875 * (1.0 - fast::clamp(dot(_1084, _839.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0)))), TiledLightsShadeInfo._m0[_893].color.xyz > float3(1.0)) * ((_1081 * _929) * _1080));
                _880 = _879 * _1106;
                _883 = _882 * _1106;
            }
            else
            {
                _880 = _879;
                _883 = _882;
            }
            _887 = _886 + 1;
            _885 = int(sTileLightIndices[min(_887, 254)]);
        }
        float4 _1116 = EnvBRDF.sample(SampStateTrilinearClamp, float2(_864, _573), level(0.0));
        float3 _1129;
        float3 _1131;
        _1129 = _879 * mix(_1116.xxx, _1116.yyy, _572);
        _1131 = _882 + CausticsRT.read(uint2(_207), 0u).xyz;
        int _1127;
        int _1134;
        float3 _1130;
        float3 _1132;
        for (int _1126 = _884, _1133 = _886; uint(_1133) < sTileLightCount; _1126 = _1127, _1129 = _1130, _1131 = _1132, _1133 = _1134)
        {
            uint _1140 = uint(_1126);
            int _1143 = int(TiledLightsShadeInfo._m0[_1140].lightType);
            float3 _1154 = _595 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _1155 = TiledLightsShadeInfo._m0[_1140].posRad.xyz - _1154;
            float _1216;
            float3 _1217;
            if (_1143 == 9)
            {
                _1216 = float((TiledClipVolumeInfo._m0[_606].data & 4u) != 0u);
                _1217 = PER_BATCH.SunDir.xyz;
            }
            else
            {
                float _1191;
                do
                {
                    uint _1166 = TiledLightsShadeInfo._m0[_1140].stencilID & 255u;
                    if (_1166 == 255u)
                    {
                        _1191 = 1.0;
                        break;
                    }
                    else
                    {
                        if ((TiledClipVolumeInfo._m0[_607].data & 8u) != 0u)
                        {
                            if (_1166 == (TiledClipVolumeInfo._m0[_607].data >> 24u))
                            {
                                _1191 = _612;
                                break;
                            }
                            else
                            {
                                if (_1166 == ((TiledClipVolumeInfo._m0[_607].data >> 16u) & 255u))
                                {
                                    _1191 = 1.0 - _612;
                                    break;
                                }
                            }
                        }
                        _1191 = float((_606 == _1166) || (_606 == (TiledLightsShadeInfo._m0[_1140].stencilID >> 16u)));
                        break;
                    }
                    break; // unreachable workaround
                } while(false);
                float _1192 = length(_1155);
                float _1198 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_1140].posRad)[3] - _1192) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_1140].posRad)[3]), 0.0, 1.0);
                float _1202 = 1.0 + (precise::max(_1192 - ((device float*)&TiledLightsShadeInfo._m0[_1140].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_1140].attenuationParams)[0]);
                _1216 = ((_1198 * _1198) / (_1202 * _1202)) * _1191;
                _1217 = fast::normalize(_1155);
            }
            float _1218 = dot(_548, _1217);
            float _1219 = fast::clamp(_1218, 0.0, 1.0);
            bool _1223 = _1143 == 8;
            if ((_1216 > 0.0) && (((_1219 > 0.0) || _574) || _1223))
            {
                float _1324;
                bool _1325;
                if (_1143 != 9)
                {
                    float _1322;
                    bool _1323;
                    if (_1143 == 6)
                    {
                        float4 _1287 = float4(_1154, 1.0) * TiledLightsShadeInfo._m0[_1140].projectorMatrix;
                        float _1288 = _1287.w;
                        float2 _1291 = _1287.xy / float2(_1288);
                        float _1293 = _1291.x;
                        float _1320;
                        bool _1321;
                        if ((_1288 < 0.0) || (precise::max(abs((_1293 * 2.0) - 1.0), abs((_1291.y * 2.0) - 1.0)) > 1.0))
                        {
                            _1320 = 1.0;
                            _1321 = true;
                        }
                        else
                        {
                            float3 _1315 = float3(_1293, _1291.y, float(TiledLightsShadeInfo._m0[_1140].resIndex & 65535u));
                            _1320 = SpotTexArray.sample(SampStateTrilinearClamp, _1315.xy, uint(rint(_1315.z)), level(float((TiledLightsShadeInfo._m0[_1140].resIndex >> 16u) & 255u))).x;
                            _1321 = false;
                        }
                        _1322 = _1320;
                        _1323 = _1321;
                    }
                    else
                    {
                        bool _1280;
                        if (_1143 == 7)
                        {
                            float3 _1243 = abs(_1217);
                            float _1244 = _1243.x;
                            float _1245 = _1243.y;
                            float _1247 = _1243.z;
                            _1280 = TiledLightsShadeInfo._m0[_1140].resIndex != uint((((int(_1244 > _1245) * int(_1244 > _1247)) * int(_1217.x == _1244)) + ((int(_1244 <= _1245) * int(_1245 > _1247)) * (2 + int(_1217.y == _1245)))) + ((int(_1244 <= _1247) * int(_1245 <= _1247)) * (4 + int(_1217.z == _1247))));
                        }
                        else
                        {
                            _1280 = false;
                        }
                        _1322 = 1.0;
                        _1323 = _1280;
                    }
                    _1324 = _1322;
                    _1325 = _1323;
                }
                else
                {
                    _1324 = 1.0;
                    _1325 = false;
                }
                float3 _2377;
                float3 _2378;
                if (!_1325)
                {
                    float _1344;
                    if (((device float*)&TiledLightsShadeInfo._m0[_1140].shadowParams)[0] > 0.0)
                    {
                        uint3 _1339 = uint3(int3(int(_208), int(_215), int(TiledLightsShadeInfo._m0[_1140].shadowMaskIndex)));
                        _1344 = (float4(1.0) - ShadowMaskRT.read(uint2(_1339.xy), uint(_1339.z), 0u)).x;
                    }
                    else
                    {
                        _1344 = 1.0;
                    }
                    float3 _2375;
                    float3 _2376;
                    if (_1344 > 0.0)
                    {
                        float _1354 = 1.0 - fast::clamp(dot(_1217, _839.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0);
                        float _1358 = _1324 * ((_1216 * _1344) * (_1354 * _1354));
                        float3 _2373;
                        float3 _2374;
                        if (_1223)
                        {
                            float _1473 = float(TiledLightsShadeInfo._m0[_1140].resIndex & 65535u);
                            float3 _2363;
                            float3 _2364;
                            do
                            {
                                float3 _1482 = float3(TiledLightsShadeInfo._m0[_1140].projectorMatrix[0].x, TiledLightsShadeInfo._m0[_1140].projectorMatrix[0].y, TiledLightsShadeInfo._m0[_1140].projectorMatrix[0].z);
                                float3 _1486 = float3(TiledLightsShadeInfo._m0[_1140].projectorMatrix[1].x, TiledLightsShadeInfo._m0[_1140].projectorMatrix[1].y, TiledLightsShadeInfo._m0[_1140].projectorMatrix[1].z);
                                float3 _1490 = float3(TiledLightsShadeInfo._m0[_1140].projectorMatrix[2].x, TiledLightsShadeInfo._m0[_1140].projectorMatrix[2].y, TiledLightsShadeInfo._m0[_1140].projectorMatrix[2].z);
                                float3 _1494 = float3(TiledLightsShadeInfo._m0[_1140].projectorMatrix[3].x, TiledLightsShadeInfo._m0[_1140].projectorMatrix[3].y, TiledLightsShadeInfo._m0[_1140].projectorMatrix[3].z);
                                uint _1496 = uint(TiledLightsShadeInfo._m0[_1140].projectorMatrix[0].w);
                                bool _1498 = TiledLightsShadeInfo._m0[_1140].projectorMatrix[1].w != 0.0;
                                bool _1500 = TiledLightsShadeInfo._m0[_1140].projectorMatrix[2].w != 0.0;
                                float3 _1510 = _1482 - _595;
                                bool _1512 = dot(_1510, cross(_1486 - _1482, _1494 - _1482)) < 0.0;
                                bool _1513 = !_1498;
                                if (_1512 && _1513)
                                {
                                    _2363 = float3(0.0);
                                    _2364 = float3(0.0);
                                    break;
                                }
                                float _1517 = 1.0 - _573;
                                float _1521 = fast::clamp(dot(_548, _863), 0.0, 1.0);
                                float2 _1526 = (float2(precise::max(_1517 * _1517, 0.0199999995529651641845703125), sqrt(1.0 - _1521)) * 0.984375) + float2(0.0078125);
                                float4 _1530 = LTCTex_1.sample(SampStateTrilinearClamp, _1526, level(0.0));
                                float4 _1534 = LTCTex_2.sample(SampStateTrilinearClamp, _1526, level(0.0));
                                float3x3 _1541 = float3x3(float3(_1530.x, 0.0, _1530.z), float3(0.0, 1.0, 0.0), float3(_1530.y, 0.0, _1530.w));
                                float3 _1544 = fast::normalize(_863 - (_548 * _1521));
                                float3 _1545 = cross(_548, _1544);
                                float3 _2353;
                                float3 _2354;
                                if (_1496 == 1u)
                                {
                                    float3x3 _2043 = float3x3(_1544, _1545, _548);
                                    float3x3 _2044 = _2043 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _2045 = _1510 * _2044;
                                    float3 _2046 = _1486 - _595;
                                    float3 _2047 = _2046 * _2044;
                                    float3 _2048 = _1490 - _595;
                                    float3 _2050 = _1494 - _595;
                                    float3 _2051 = _2050 * _2044;
                                    float3 _2094;
                                    if (_1500)
                                    {
                                        float3 _2054 = _2047 - _2045;
                                        float3 _2055 = _2051 - _2045;
                                        float3 _2056 = cross(_2054, _2055);
                                        float _2057 = dot(_2056, _2056);
                                        float _2058 = dot(_2056, _2045);
                                        float3 _2062 = ((_2056 * _2058) / float3(_2057)) - _2045;
                                        float _2063 = dot(_2054, _2055);
                                        float _2065 = 1.0 / dot(_2054, _2054);
                                        float3 _2068 = _2055 - ((_2054 * _2063) * _2065);
                                        float _2071 = dot(_2068, _2062) / dot(_2068, _2068);
                                        float3 _2086 = float3(float2(0.125) + (float2((dot(_2054, _2062) * _2065) - ((_2063 * _2065) * _2071), _2071) * 0.75), _1473);
                                        _2094 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _2086.xy, uint(rint(_2086.z)), level(log(2048.0 * (abs(_2058) / powr(_2057, 0.75))) * 0.91023921966552734375)).x);
                                    }
                                    else
                                    {
                                        _2094 = float3(1.0);
                                    }
                                    float3 _2095 = fast::normalize(_2045);
                                    float3 _2096 = fast::normalize(_2047);
                                    float3 _2097 = fast::normalize(_2048 * _2044);
                                    float3 _2098 = fast::normalize(_2051);
                                    float _2099 = dot(_2095, _2096);
                                    float _2100 = abs(_2099);
                                    float _2108 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2100)) * _2100)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2100) * _2100));
                                    float _2119 = dot(_2096, _2097);
                                    float _2120 = abs(_2119);
                                    float _2128 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2120)) * _2120)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2120) * _2120));
                                    float _2140 = dot(_2097, _2098);
                                    float _2141 = abs(_2140);
                                    float _2149 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2141)) * _2141)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2141) * _2141));
                                    float _2161 = dot(_2098, _2095);
                                    float _2162 = abs(_2161);
                                    float _2170 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2162)) * _2162)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2162) * _2162));
                                    float3 _2181 = (((cross(_2095, _2096) * ((_2099 > 0.0) ? _2108 : ((0.5 * rsqrt(precise::max(1.0 - (_2099 * _2099), 1.0000000116860974230803549289703e-07))) - _2108))) + (cross(_2096, _2097) * ((_2119 > 0.0) ? _2128 : ((0.5 * rsqrt(precise::max(1.0 - (_2119 * _2119), 1.0000000116860974230803549289703e-07))) - _2128)))) + (cross(_2097, _2098) * ((_2140 > 0.0) ? _2149 : ((0.5 * rsqrt(precise::max(1.0 - (_2140 * _2140), 1.0000000116860974230803549289703e-07))) - _2149)))) + (cross(_2098, _2095) * ((_2161 > 0.0) ? _2170 : ((0.5 * rsqrt(precise::max(1.0 - (_2161 * _2161), 1.0000000116860974230803549289703e-07))) - _2170)));
                                    float _2182 = length(_2181);
                                    float _2183 = _2181.z;
                                    float3x3 _2200 = _2043 * _1541;
                                    float3 _2201 = _1510 * _2200;
                                    float3 _2202 = _2046 * _2200;
                                    float3 _2204 = _2050 * _2200;
                                    float3 _2247;
                                    if (_1500)
                                    {
                                        float3 _2207 = _2202 - _2201;
                                        float3 _2208 = _2204 - _2201;
                                        float3 _2209 = cross(_2207, _2208);
                                        float _2210 = dot(_2209, _2209);
                                        float _2211 = dot(_2209, _2201);
                                        float3 _2215 = ((_2209 * _2211) / float3(_2210)) - _2201;
                                        float _2216 = dot(_2207, _2208);
                                        float _2218 = 1.0 / dot(_2207, _2207);
                                        float3 _2221 = _2208 - ((_2207 * _2216) * _2218);
                                        float _2224 = dot(_2221, _2215) / dot(_2221, _2221);
                                        float3 _2239 = float3(float2(0.125) + (float2((dot(_2207, _2215) * _2218) - ((_2216 * _2218) * _2224), _2224) * 0.75), _1473);
                                        _2247 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _2239.xy, uint(rint(_2239.z)), level(log(2048.0 * (abs(_2211) / powr(_2210, 0.75))) * 0.91023921966552734375)).x);
                                    }
                                    else
                                    {
                                        _2247 = float3(1.0);
                                    }
                                    float3 _2248 = fast::normalize(_2201);
                                    float3 _2249 = fast::normalize(_2202);
                                    float3 _2250 = fast::normalize(_2048 * _2200);
                                    float3 _2251 = fast::normalize(_2204);
                                    float _2252 = dot(_2248, _2249);
                                    float _2253 = abs(_2252);
                                    float _2261 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2253)) * _2253)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2253) * _2253));
                                    float _2272 = dot(_2249, _2250);
                                    float _2273 = abs(_2272);
                                    float _2281 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2273)) * _2273)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2273) * _2273));
                                    float _2293 = dot(_2250, _2251);
                                    float _2294 = abs(_2293);
                                    float _2302 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2294)) * _2294)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2294) * _2294));
                                    float _2314 = dot(_2251, _2248);
                                    float _2315 = abs(_2314);
                                    float _2323 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2315)) * _2315)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2315) * _2315));
                                    float3 _2334 = (((cross(_2248, _2249) * ((_2252 > 0.0) ? _2261 : ((0.5 * rsqrt(precise::max(1.0 - (_2252 * _2252), 1.0000000116860974230803549289703e-07))) - _2261))) + (cross(_2249, _2250) * ((_2272 > 0.0) ? _2281 : ((0.5 * rsqrt(precise::max(1.0 - (_2272 * _2272), 1.0000000116860974230803549289703e-07))) - _2281)))) + (cross(_2250, _2251) * ((_2293 > 0.0) ? _2302 : ((0.5 * rsqrt(precise::max(1.0 - (_2293 * _2293), 1.0000000116860974230803549289703e-07))) - _2302)))) + (cross(_2251, _2248) * ((_2314 > 0.0) ? _2323 : ((0.5 * rsqrt(precise::max(1.0 - (_2314 * _2314), 1.0000000116860974230803549289703e-07))) - _2323)));
                                    float _2335 = length(_2334);
                                    float _2336 = _2334.z;
                                    _2353 = float3(_2182 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1512 ? (-_2183) : _2183) / _2182) * 0.5) + 0.5, _2182) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _2094;
                                    _2354 = float3(_2335 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1512 ? (-_2336) : _2336) / _2335) * 0.5) + 0.5, _2335) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _2247;
                                }
                                else
                                {
                                    float3 _2041;
                                    float3 _2042;
                                    if (_1496 == 2u)
                                    {
                                        float3 _1564;
                                        float3 _1566;
                                        float3 _1568;
                                        float3 _1803;
                                        do
                                        {
                                            float3x3 _1557 = float3x3(_1544, _1545, _548);
                                            float3 _1558 = _1510 * _1557;
                                            float3 _1560 = (_1486 - _595) * _1557;
                                            float3 _1562 = (_1490 - _595) * _1557;
                                            _1564 = (_1558 + _1562) * 0.5;
                                            _1566 = (_1560 - _1562) * 0.5;
                                            _1568 = (_1560 - _1558) * 0.5;
                                            float3 _1569 = _1564 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float3 _1570 = _1566 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float3 _1571 = _1568 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float _1573 = dot(cross(_1570, _1571), _1569);
                                            bool _1574 = _1573 < 9.9999999747524270787835121154785e-07;
                                            if (_1513 && _1574)
                                            {
                                                _1803 = float3(0.0);
                                                break;
                                            }
                                            else
                                            {
                                                if ((_1498 && _1574) && (_1573 > (-9.9999999747524270787835121154785e-07)))
                                                {
                                                    _1803 = float3(0.0);
                                                    break;
                                                }
                                            }
                                            float _1584 = dot(_1570, _1570);
                                            float _1585 = dot(_1571, _1571);
                                            float _1586 = dot(_1570, _1571);
                                            float _1588 = _1584 * _1585;
                                            float _1641;
                                            float _1642;
                                            float3 _1643;
                                            float3 _1644;
                                            if ((abs(_1586) / sqrt(_1588)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1601 = _1584 + _1585;
                                                float _1606 = 2.0 * sqrt(((-_1586) * _1586) + _1588);
                                                float _1609 = 0.5 * sqrt(_1601 - _1606);
                                                float _1612 = 0.5 * sqrt(_1601 + _1606);
                                                float _1613 = _1609 + _1612;
                                                float _1614 = _1609 - _1612;
                                                float _1615 = _1613 * _1613;
                                                float _1616 = _1614 * _1614;
                                                float3 _1635;
                                                float3 _1636;
                                                if (_1584 > _1585)
                                                {
                                                    float3 _1628 = _1570 * _1586;
                                                    _1635 = _1628 + (_1571 * (_1616 - _1584));
                                                    _1636 = _1628 + (_1571 * (_1615 - _1584));
                                                }
                                                else
                                                {
                                                    float3 _1621 = _1571 * _1586;
                                                    _1635 = _1621 + (_1570 * (_1616 - _1585));
                                                    _1636 = _1621 + (_1570 * (_1615 - _1585));
                                                }
                                                _1641 = 1.0 / _1616;
                                                _1642 = 1.0 / _1615;
                                                _1643 = fast::normalize(_1635);
                                                _1644 = fast::normalize(_1636);
                                            }
                                            else
                                            {
                                                float _1595 = 1.0 / _1584;
                                                float _1596 = 1.0 / _1585;
                                                _1641 = _1596;
                                                _1642 = _1595;
                                                _1643 = _1571 * sqrt(_1596);
                                                _1644 = _1570 * sqrt(_1595);
                                            }
                                            float3 _1645 = cross(_1644, _1643);
                                            float3 _1651;
                                            if (dot(_1569, _1645) < 0.0)
                                            {
                                                _1651 = _1645 * (-1.0);
                                            }
                                            else
                                            {
                                                _1651 = _1645;
                                            }
                                            float _1652 = dot(_1651, _1569);
                                            float _1654 = dot(_1644, _1569) / _1652;
                                            float _1656 = dot(_1643, _1569) / _1652;
                                            float _1657 = _1652 * _1652;
                                            float _1658 = _1642 * _1657;
                                            float _1659 = _1641 * _1657;
                                            float _1660 = _1658 * _1659;
                                            float _1662 = 1.0 + (_1654 * _1654);
                                            float _1663 = _1656 * _1656;
                                            float4 _1673 = float4(_1660, ((_1660 * (_1662 + _1663)) - _1658) - _1659, (1.0 - (_1658 * _1662)) - (_1659 * (1.0 + _1663)), 1.0);
                                            float2 _1675 = _1673.yz * float2(0.3333333432674407958984375);
                                            float _1677 = _1675.y;
                                            float _1678 = _1675.x;
                                            float _1679 = -_1677;
                                            float _1681 = (_1679 * _1677) + _1678;
                                            float _1682 = -_1678;
                                            float _1684 = (_1682 * _1677) + _1660;
                                            float _1687 = dot(float2(_1677, _1682), float4(_1673.x, _1675.x, _1675.y, _1673.w).xy);
                                            float _1697 = sqrt(dot(float2(4.0 * _1681, -_1684), float3(_1681, _1684, _1687).zy));
                                            float _1700 = precise::atan2(_1697, -((((-2.0) * _1677) * _1681) + _1684)) * 0.3333333432674407958984375;
                                            float _1703 = 2.0 * sqrt(-_1681);
                                            float _1705 = _1703 * cos(_1700);
                                            float _1708 = _1703 * cos(_1700 + 2.0943334102630615234375);
                                            float _1713 = (((_1705 + _1708) > (2.0 * _1677)) ? _1705 : _1708) - _1677;
                                            float _1714 = -_1660;
                                            float _1716 = 2.0 * _1678;
                                            float _1722 = precise::atan2(_1660 * _1697, -((_1714 * _1684) + (_1716 * _1687))) * 0.3333333432674407958984375;
                                            float _1725 = 2.0 * sqrt(-_1687);
                                            float _1727 = _1725 * cos(_1722);
                                            float _1730 = _1725 * cos(_1722 + 2.0943334102630615234375);
                                            float _1734 = (((_1727 + _1730) < _1716) ? _1727 : _1730) + _1678;
                                            float _1737 = ((-_1713) * _1734) - _1714;
                                            float _1745 = _1714 / _1734;
                                            float _1746 = ((_1678 * _1737) - (_1677 * (_1713 * _1714))) / ((_1679 * _1737) + (_1678 * _1734));
                                            float3 _1747 = float3(_1745, _1746, _1713);
                                            float3 _1762;
                                            if ((_1745 < _1746) && (_1745 < _1713))
                                            {
                                                _1762 = _1747.yxz;
                                            }
                                            else
                                            {
                                                float3 _1760;
                                                if ((_1713 < _1745) && (_1713 < _1746))
                                                {
                                                    _1760 = _1747.xzy;
                                                }
                                                else
                                                {
                                                    _1760 = _1747;
                                                }
                                                _1762 = _1760;
                                            }
                                            float _1777 = -_1762.y;
                                            float _1779 = sqrt(_1777 / _1762.z);
                                            float _1781 = sqrt(_1777 / _1762.x);
                                            float _1789 = (_1779 * _1781) * rsqrt((1.0 + (_1779 * _1779)) * (1.0 + (_1781 * _1781)));
                                            _1803 = float3(_1789 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1658 * _1654) / (_1658 - _1762.y), (_1659 * _1656) / (_1659 - _1762.y), 1.0) * transpose(float3x3(_1644, _1643, _1651))).z * 0.5) + 0.5, _1789) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                            break;
                                        } while(false);
                                        float3 _2040;
                                        do
                                        {
                                            float3 _1806 = _1564 * _1541;
                                            float3 _1807 = _1566 * _1541;
                                            float3 _1808 = _1568 * _1541;
                                            float _1810 = dot(cross(_1807, _1808), _1806);
                                            bool _1811 = _1810 < 9.9999999747524270787835121154785e-07;
                                            if (_1513 && _1811)
                                            {
                                                _2040 = float3(0.0);
                                                break;
                                            }
                                            else
                                            {
                                                if ((_1498 && _1811) && (_1810 > (-9.9999999747524270787835121154785e-07)))
                                                {
                                                    _2040 = float3(0.0);
                                                    break;
                                                }
                                            }
                                            float _1821 = dot(_1807, _1807);
                                            float _1822 = dot(_1808, _1808);
                                            float _1823 = dot(_1807, _1808);
                                            float _1825 = _1821 * _1822;
                                            float _1878;
                                            float _1879;
                                            float3 _1880;
                                            float3 _1881;
                                            if ((abs(_1823) / sqrt(_1825)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1838 = _1821 + _1822;
                                                float _1843 = 2.0 * sqrt(((-_1823) * _1823) + _1825);
                                                float _1846 = 0.5 * sqrt(_1838 - _1843);
                                                float _1849 = 0.5 * sqrt(_1838 + _1843);
                                                float _1850 = _1846 + _1849;
                                                float _1851 = _1846 - _1849;
                                                float _1852 = _1850 * _1850;
                                                float _1853 = _1851 * _1851;
                                                float3 _1872;
                                                float3 _1873;
                                                if (_1821 > _1822)
                                                {
                                                    float3 _1865 = _1807 * _1823;
                                                    _1872 = _1865 + (_1808 * (_1853 - _1821));
                                                    _1873 = _1865 + (_1808 * (_1852 - _1821));
                                                }
                                                else
                                                {
                                                    float3 _1858 = _1808 * _1823;
                                                    _1872 = _1858 + (_1807 * (_1853 - _1822));
                                                    _1873 = _1858 + (_1807 * (_1852 - _1822));
                                                }
                                                _1878 = 1.0 / _1853;
                                                _1879 = 1.0 / _1852;
                                                _1880 = fast::normalize(_1872);
                                                _1881 = fast::normalize(_1873);
                                            }
                                            else
                                            {
                                                float _1832 = 1.0 / _1821;
                                                float _1833 = 1.0 / _1822;
                                                _1878 = _1833;
                                                _1879 = _1832;
                                                _1880 = _1808 * sqrt(_1833);
                                                _1881 = _1807 * sqrt(_1832);
                                            }
                                            float3 _1882 = cross(_1881, _1880);
                                            float3 _1888;
                                            if (dot(_1806, _1882) < 0.0)
                                            {
                                                _1888 = _1882 * (-1.0);
                                            }
                                            else
                                            {
                                                _1888 = _1882;
                                            }
                                            float _1889 = dot(_1888, _1806);
                                            float _1891 = dot(_1881, _1806) / _1889;
                                            float _1893 = dot(_1880, _1806) / _1889;
                                            float _1894 = _1889 * _1889;
                                            float _1895 = _1879 * _1894;
                                            float _1896 = _1878 * _1894;
                                            float _1897 = _1895 * _1896;
                                            float _1899 = 1.0 + (_1891 * _1891);
                                            float _1900 = _1893 * _1893;
                                            float4 _1910 = float4(_1897, ((_1897 * (_1899 + _1900)) - _1895) - _1896, (1.0 - (_1895 * _1899)) - (_1896 * (1.0 + _1900)), 1.0);
                                            float2 _1912 = _1910.yz * float2(0.3333333432674407958984375);
                                            float _1914 = _1912.y;
                                            float _1915 = _1912.x;
                                            float _1916 = -_1914;
                                            float _1918 = (_1916 * _1914) + _1915;
                                            float _1919 = -_1915;
                                            float _1921 = (_1919 * _1914) + _1897;
                                            float _1924 = dot(float2(_1914, _1919), float4(_1910.x, _1912.x, _1912.y, _1910.w).xy);
                                            float _1934 = sqrt(dot(float2(4.0 * _1918, -_1921), float3(_1918, _1921, _1924).zy));
                                            float _1937 = precise::atan2(_1934, -((((-2.0) * _1914) * _1918) + _1921)) * 0.3333333432674407958984375;
                                            float _1940 = 2.0 * sqrt(-_1918);
                                            float _1942 = _1940 * cos(_1937);
                                            float _1945 = _1940 * cos(_1937 + 2.0943334102630615234375);
                                            float _1950 = (((_1942 + _1945) > (2.0 * _1914)) ? _1942 : _1945) - _1914;
                                            float _1951 = -_1897;
                                            float _1953 = 2.0 * _1915;
                                            float _1959 = precise::atan2(_1897 * _1934, -((_1951 * _1921) + (_1953 * _1924))) * 0.3333333432674407958984375;
                                            float _1962 = 2.0 * sqrt(-_1924);
                                            float _1964 = _1962 * cos(_1959);
                                            float _1967 = _1962 * cos(_1959 + 2.0943334102630615234375);
                                            float _1971 = (((_1964 + _1967) < _1953) ? _1964 : _1967) + _1915;
                                            float _1974 = ((-_1950) * _1971) - _1951;
                                            float _1982 = _1951 / _1971;
                                            float _1983 = ((_1915 * _1974) - (_1914 * (_1950 * _1951))) / ((_1916 * _1974) + (_1915 * _1971));
                                            float3 _1984 = float3(_1982, _1983, _1950);
                                            float3 _1999;
                                            if ((_1982 < _1983) && (_1982 < _1950))
                                            {
                                                _1999 = _1984.yxz;
                                            }
                                            else
                                            {
                                                float3 _1997;
                                                if ((_1950 < _1982) && (_1950 < _1983))
                                                {
                                                    _1997 = _1984.xzy;
                                                }
                                                else
                                                {
                                                    _1997 = _1984;
                                                }
                                                _1999 = _1997;
                                            }
                                            float _2014 = -_1999.y;
                                            float _2016 = sqrt(_2014 / _1999.z);
                                            float _2018 = sqrt(_2014 / _1999.x);
                                            float _2026 = (_2016 * _2018) * rsqrt((1.0 + (_2016 * _2016)) * (1.0 + (_2018 * _2018)));
                                            _2040 = float3(_2026 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1895 * _1891) / (_1895 - _1999.y), (_1896 * _1893) / (_1896 - _1999.y), 1.0) * transpose(float3x3(_1881, _1880, _1888))).z * 0.5) + 0.5, _2026) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                            break;
                                        } while(false);
                                        _2041 = _1803;
                                        _2042 = _2040;
                                    }
                                    else
                                    {
                                        _2041 = float3(0.0);
                                        _2042 = float3(0.0);
                                    }
                                    _2353 = _2041;
                                    _2354 = _2042;
                                }
                                _2363 = _2354 * (((_572 * fast::clamp(dot(float3((TiledLightsShadeInfo._m0[_1140].projectorMatrix[0].x + TiledLightsShadeInfo._m0[_1140].projectorMatrix[1].x) * 0.5, TiledLightsShadeInfo._m0[_1140].projectorMatrix[0].y, (TiledLightsShadeInfo._m0[_1140].projectorMatrix[0].z + TiledLightsShadeInfo._m0[_1140].projectorMatrix[2].z) * 0.5) - _595, _548), 0.0, 1.0)) * _1534.x) + ((float3(1.0) - _572) * _1534.y));
                                _2364 = _2353;
                                break;
                            } while(false);
                            float3 _2366 = TiledLightsShadeInfo._m0[_1140].color.xyz * _1358;
                            _2373 = _1129 + ((_2366 * TiledLightsShadeInfo._m0[_1140].color.w) * _2363);
                            _2374 = _1131 + (_2366 * _2364);
                        }
                        else
                        {
                            float _1363 = 1.0 - precise::min(_573, 1.0);
                            float _1364 = _1363 * _1363;
                            float3 _1366 = fast::normalize(_863 + _1217);
                            float _1370 = abs(dot(_548, _863));
                            float _1371 = _1370 + 9.9999997473787516355514526367188e-06;
                            float3 _1372 = float3(_1219);
                            float3 _1374 = float3(fast::clamp(dot(_863, _1366), 0.0, 1.0));
                            float3 _1382 = float3(0.5 * _1364) + (((_1374 * 2.0) * _1374) * _1364);
                            float _1383 = _1382.x;
                            float3 _1384 = float3(1.0) - _1372;
                            float _1385 = _1384.x;
                            float3 _1391 = float3(1.0) - precise::max(float3(_1371), float3(0.100000001490116119384765625));
                            float _1392 = _1391.x;
                            float _1403 = 1.0 - _573;
                            float _1405 = precise::max(_1403 * _1403, 0.001000000047497451305389404296875);
                            float _1406 = _1405 * _1405;
                            float _1408 = fast::clamp(dot(_548, _1366), 0.0, 1.0);
                            float _1412 = (((_1408 * _1406) - _1408) * _1408) + 1.0;
                            float _1444 = mix(0.0, 0.5, dot(_586, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
                            float _1445 = 1.0 + _1444;
                            float _1447 = 1.0 / (_1445 * _1445);
                            float3 _1459 = TiledLightsShadeInfo._m0[_1140].color.xyz * _1358;
                            _2373 = _1129 + (((_1459 * TiledLightsShadeInfo._m0[_1140].color.w) * (mix(_572, float3(fast::clamp(dot(_572, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(_1217, _1366), 0.0, 1.0), 5.0))) * ((_1406 / (_1412 * _1412)) * (0.5 / ((_1219 * sqrt((((((-9.9999997473787516355514526367188e-06) - _1370) * _1406) + _1371) * _1371) + _1406)) + (_1371 * sqrt(((((-_1219) * _1406) + _1219) * _1219) + _1406))))))) * _1219);
                            _2374 = _1131 + (_1459 * select(float3((_1372 * ((mix(1.0, _1383, (((_1385 * _1385) * _1385) * _1385) * _1385) * mix(1.0, _1383, (((_1392 * _1392) * _1392) * _1392) * _1392)) * mix(1.0, 0.662251651287078857421875, _1364))).x).xxx, (_586 * fast::clamp(((-_1218) + _1444) * _1447, 0.0, 1.0)) + float3(fast::clamp((_1218 + _1444) * _1447, 0.0, 1.0)), bool3(_574)));
                        }
                        _2375 = _2373;
                        _2376 = _2374;
                    }
                    else
                    {
                        _2375 = _1129;
                        _2376 = _1131;
                    }
                    _2377 = _2375;
                    _2378 = _2376;
                }
                else
                {
                    _2377 = _1129;
                    _2378 = _1131;
                }
                _1130 = _2377;
                _1132 = _2378;
            }
            else
            {
                _1130 = _1129;
                _1132 = _1131;
            }
            _1134 = _1133 + 1;
            _1127 = int(sTileLightIndices[min(_1134, 254)]);
        }
        float4 _2383 = DiffuseRT.read(uint2(_207), 0u);
        float3 _2384 = _2383.xyz;
        float _2387 = _2383.w * 3.99609375;
        float3 _2396 = float4(_2384 * _2384, _2387).xyz * fast::clamp(1.0 - dot(_572, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0);
        float3 _2409;
        float3 _2410;
        if (_2387 > 0.0)
        {
            _2409 = _1129;
            _2410 = _1131 * select(float3(1.0), sqrt(_2396), bool3(floor(_2387) != 1.0));
        }
        else
        {
            _2409 = (_1131 * _2396) + _1129;
            _2410 = float3(0.0);
        }
        DiffuseAccUAV.write(float4(_2410, 0.0), uint2(_207));
        HDRSceneTargetUAV.write(float4(_2409, 1.0), uint2(_207));
        break;
    } while(false);
}

