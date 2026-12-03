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

kernel void TiledDeferredShadingCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], device type_RWStructuredBuffer_uint& TileTranspLightMaskUAV [[buffer(2)]], const device type_StructuredBuffer_STiledLightCullInfo& TiledLightsCullInfo [[buffer(3)]], const device type_StructuredBuffer_STiledLightShadeInfo& TiledLightsShadeInfo [[buffer(4)]], const device type_StructuredBuffer_STiledClipVolumeInfo& TiledClipVolumeInfo [[buffer(5)]], texture2d_array<float> SpotTexArray [[texture(0)]], texture2d_array<float> ShadowMaskRT [[texture(1)]], texture2d<float> NormalRT [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> ClipVolumeIndexRT [[texture(4)]], texture2d<float> SSReflectionRT [[texture(5)]], texture2d<float> DirectionalOccRT [[texture(6)]], texture2d<float> SpecularRT [[texture(7)]], texturecube_array<float> SpecCubeArray [[texture(8)]], texture2d<float> CausticsRT [[texture(9)]], texture2d<float> DiffuseRT [[texture(10)]], texture2d<float> EnvBRDF [[texture(11)]], texture2d<float> LTCTex_1 [[texture(12)]], texture2d<float> DepthRT [[texture(13)]], texture2d<float> AOColorBleedRT [[texture(14)]], texturecube_array<float> DiffuseCubeArray [[texture(15)]], texture2d<float, access::write> HDRSceneTargetUAV [[texture(16)]], texture2d<float, access::write> DiffuseAccUAV [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    threadgroup uint sTileLightCount;
    threadgroup spvUnsafeArray<uint, 255> sTileLightIndices;
    threadgroup uint sTileMinZ;
    threadgroup uint sTileMaxZ;
    threadgroup uint sTileWithinProjection;
    do
    {
        uint _204 = (gl_LocalInvocationID.y * 8u) + gl_LocalInvocationID.x;
        uint2 _208 = (gl_WorkGroupID.xy * uint2(8u)) + gl_LocalInvocationID.xy;
        uint _209 = _208.x;
        uint _216 = _208.y;
        float2 _222 = float2((float(_209) + 0.5) * PER_BATCH.ScreenSize.z, (float(_216) + 0.5) * PER_BATCH.ScreenSize.w);
        bool _223 = _204 == 0u;
        if (_223)
        {
            sTileLightCount = 0u;
            sTileWithinProjection = 0u;
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _232 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileWithinProjection, uint(all(_222 > float2(0.0)) && all(_222 < float2(1.0))), memory_order_relaxed);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (sTileWithinProjection == 0u)
        {
            break;
        }
        if (_223)
        {
            sTileMinZ = 2139095039u;
            sTileMaxZ = 0u;
        }
        sTileLightIndices[_204] = 255u;
        float4 _241 = DepthRT.read(uint2(_208), 0u);
        float _242 = _241.x;
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _245 = atomic_fetch_min_explicit((threadgroup atomic_uint*)&sTileMinZ, as_type<uint>(_242), memory_order_relaxed);
        uint _247 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileMaxZ, as_type<uint>(_242 + 9.9999997473787516355514526367188e-05), memory_order_relaxed);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        float _249 = as_type<float>(sTileMinZ);
        float _251 = as_type<float>(sTileMaxZ);
        bool _252 = _249 == 1.0;
        float2 _256 = ceil(PER_BATCH.ScreenSize.xy * float2(0.125));
        float2 _257 = _256 * float2(0.5);
        float2 _259 = _257 - float2(gl_WorkGroupID.xy);
        float4 _268 = float4(PER_BATCH.ProjParams.x * _257.x, 0.0, PER_BATCH.ProjParams.z + _259.x, 0.0);
        float4 _278 = float4(0.0, (-PER_BATCH.ProjParams.y) * _257.y, PER_BATCH.ProjParams.w + _259.y, 0.0);
        float4 _280 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) - _268);
        float4 _282 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) + _268);
        float4 _284 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) - _278);
        float4 _286 = fast::normalize(float4(0.0, 0.0, 1.0, 0.0) + _278);
        uint _296 = uint((float(gl_WorkGroupID.y) * _256.x) + float(gl_WorkGroupID.x));
        for (uint _298 = _204; _298 < 255u; _298 += 64u)
        {
            uint _305 = TiledLightsCullInfo._m0[_298].volumeType;
            if (_305 == 0u)
            {
                break;
            }
            bool _313 = ((device float*)&TiledLightsCullInfo._m0[_298].depthBounds)[0] < _251;
            if (_313)
            {
                float4 _321 = float4(TiledLightsCullInfo._m0[_298].posRad.xyz, 1.0);
                float _322 = dot(_280, _321);
                float _323 = dot(_282, _321);
                float _324 = dot(_284, _321);
                float _325 = dot(_286, _321);
                bool _487;
                if (_305 == 1u)
                {
                    float _478 = -TiledLightsCullInfo._m0[_298].posRad.w;
                    _487 = (((_313 && (_322 >= _478)) && (_323 >= _478)) && (_324 >= _478)) && (_325 >= _478);
                }
                else
                {
                    bool _476;
                    if (_305 == 2u)
                    {
                        float3 _405 = TiledLightsCullInfo._m0[_298].posRad.xyz - (TiledLightsCullInfo._m0[_298].volumeParams0.xyz * TiledLightsCullInfo._m0[_298].posRad.w);
                        float3 _406 = _280.xyz;
                        float _421 = -TiledLightsCullInfo._m0[_298].posRad.w;
                        float3 _425 = _282.xyz;
                        float3 _442 = _284.xyz;
                        float3 _459 = _286.xyz;
                        _476 = (((_313 && (((_322 > 0.0) || (dot(_280, float4(_405 + ((_406 - (TiledLightsCullInfo._m0[_298].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_298].volumeParams0.xyz, _406))) * TiledLightsCullInfo._m0[_298].volumeParams0.w), 1.0)) > 0.0)) && (_322 >= _421))) && (((_323 > 0.0) || (dot(_282, float4(_405 + ((_425 - (TiledLightsCullInfo._m0[_298].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_298].volumeParams0.xyz, _425))) * TiledLightsCullInfo._m0[_298].volumeParams0.w), 1.0)) > 0.0)) && (_323 >= _421))) && (((_324 > 0.0) || (dot(_284, float4(_405 + ((_442 - (TiledLightsCullInfo._m0[_298].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_298].volumeParams0.xyz, _442))) * TiledLightsCullInfo._m0[_298].volumeParams0.w), 1.0)) > 0.0)) && (_324 >= _421))) && (((_325 > 0.0) || (dot(_286, float4(_405 + ((_459 - (TiledLightsCullInfo._m0[_298].volumeParams0.xyz * dot(TiledLightsCullInfo._m0[_298].volumeParams0.xyz, _459))) * TiledLightsCullInfo._m0[_298].volumeParams0.w), 1.0)) > 0.0)) && (_325 >= _421));
                    }
                    else
                    {
                        bool _398;
                        if (_305 == 3u)
                        {
                            float3 _346 = float3(TiledLightsCullInfo._m0[_298].volumeParams0.w, TiledLightsCullInfo._m0[_298].volumeParams1.w, TiledLightsCullInfo._m0[_298].volumeParams2.w);
                            float3 _347 = _280.xyz;
                            float3 _362 = _282.xyz;
                            float3 _374 = _284.xyz;
                            float3 _386 = _286.xyz;
                            _398 = (((_313 && ((-_322) <= dot(_346, float3(abs(dot(_347, TiledLightsCullInfo._m0[_298].volumeParams0.xyz)), abs(dot(_347, TiledLightsCullInfo._m0[_298].volumeParams1.xyz)), abs(dot(_347, TiledLightsCullInfo._m0[_298].volumeParams2.xyz)))))) && ((-_323) <= dot(_346, float3(abs(dot(_362, TiledLightsCullInfo._m0[_298].volumeParams0.xyz)), abs(dot(_362, TiledLightsCullInfo._m0[_298].volumeParams1.xyz)), abs(dot(_362, TiledLightsCullInfo._m0[_298].volumeParams2.xyz)))))) && ((-_324) <= dot(_346, float3(abs(dot(_374, TiledLightsCullInfo._m0[_298].volumeParams0.xyz)), abs(dot(_374, TiledLightsCullInfo._m0[_298].volumeParams1.xyz)), abs(dot(_374, TiledLightsCullInfo._m0[_298].volumeParams2.xyz)))))) && ((-_325) <= dot(_346, float3(abs(dot(_386, TiledLightsCullInfo._m0[_298].volumeParams0.xyz)), abs(dot(_386, TiledLightsCullInfo._m0[_298].volumeParams1.xyz)), abs(dot(_386, TiledLightsCullInfo._m0[_298].volumeParams2.xyz)))));
                        }
                        else
                        {
                            _398 = _313;
                        }
                        _476 = _398;
                    }
                    _487 = _476;
                }
                if (_487)
                {
                    if ((((device float*)&TiledLightsCullInfo._m0[_298].depthBounds)[1] >= _249) && (!_252))
                    {
                        uint _495 = atomic_fetch_add_explicit((threadgroup atomic_uint*)&sTileLightCount, 1u, memory_order_relaxed);
                        sTileLightIndices[_495] = _298;
                    }
                    if (_305 != 4u)
                    {
                        uint _507 = atomic_fetch_or_explicit((device atomic_uint*)&TileTranspLightMaskUAV._m0[(_296 * 8u) + (_298 / 32u)], 1u << ((_298 & 31u) & 31u), memory_order_relaxed);
                    }
                }
            }
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _509;
        _509 = 2u;
        for (; _509 <= 64u; _509 = 2u * _509)
        {
            uint _515 = _509 / 2u;
            for (uint _517 = _515; _517 > 0u; )
            {
                uint _522 = ~_517;
                uint _525 = sTileLightIndices[_204 & _522];
                uint _526 = _204 | _517;
                uint _528 = sTileLightIndices[_526];
                uint _530 = _509 & _204;
                uint _533 = _204 ^ _517;
                uint _535 = sTileLightIndices[_533];
                uint _536 = sTileLightIndices[_204];
                threadgroup_barrier(mem_flags::mem_threadgroup);
                sTileLightIndices[_204] = ((_525 <= _528) == (_530 != 0u)) ? _535 : _536;
                threadgroup_barrier(mem_flags::mem_threadgroup);
                _517 /= 2u;
                continue;
            }
        }
        float4 _539 = NormalRT.read(uint2(_208), 0u);
        float4 _541 = SpecularRT.read(uint2(_208), 0u);
        float _543 = _539.w * 3.99609375;
        int _545 = int(floor(_543));
        float3 _549 = fast::normalize((_539.xyz * 2.0) - float3(1.0));
        float _554 = (_541.z * 2.007874011993408203125) - 1.0;
        float _557 = (_541.w * 2.007874011993408203125) - 1.0;
        float3 _558 = float3(_541.y, _554, _557);
        float3 _563;
        if (!(_545 == 0))
        {
            _563 = float3(_558.x, float2(0.0).x, float2(0.0).y);
        }
        else
        {
            _563 = _558;
        }
        float3 _572 = float3(_563.x + (1.401999950408935546875 * _563.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _563), _563.x + (1.77199995517730712890625 * _563.y));
        float3 _573 = _572 * _572;
        float _574 = _541.x;
        bool _575 = _545 == 1;
        float3 _587;
        if (_575)
        {
            float _578 = fract(_543);
            float3 _585 = float3(_578 + (1.401999950408935546875 * _557), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), float3(_578, _554, _557)), _578 + (1.77199995517730712890625 * _554));
            _587 = _585 * _585;
        }
        else
        {
            _587 = float3(0.0);
        }
        float3 _596 = float4(float2(int2(_208)) * _242, _242, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
        uint _607 = uint(ClipVolumeIndexRT.read(uint2(_208), 0u).x * 255.0);
        uint _608 = _607 & 63u;
        float4 _612 = ClipVolumeIndexRT.read(uint2(_208), 0u);
        float _613 = _612.y;
        float3 _614 = fast::normalize(_596);
        float3 _615 = reflect(_614, _549);
        float _617 = 6.0 - (_574 * 6.0);
        float3 _619;
        float3 _622;
        int _626;
        int _628;
        _619 = float3(0.0);
        _622 = float3(0.0);
        _626 = int((sTileLightCount > 0u) ? sTileLightIndices[0] : 0u);
        _628 = 0;
        int _627;
        int _629;
        float3 _620;
        float3 _623;
        float _625;
        for (float _624 = 0.0; uint(_628) < sTileLightCount; _619 = _620, _622 = _623, _624 = _625, _626 = _627, _628 = _629)
        {
            uint _635 = uint(_626);
            if (int(TiledLightsShadeInfo._m0[_635].lightType) != 1)
            {
                break;
            }
            float _671;
            do
            {
                uint _646 = TiledLightsShadeInfo._m0[_635].stencilID & 255u;
                if (_646 == 255u)
                {
                    _671 = 1.0;
                    break;
                }
                else
                {
                    if ((TiledClipVolumeInfo._m0[_608].data & 8u) != 0u)
                    {
                        if (_646 == (TiledClipVolumeInfo._m0[_608].data >> 24u))
                        {
                            _671 = _613;
                            break;
                        }
                        else
                        {
                            if (_646 == ((TiledClipVolumeInfo._m0[_608].data >> 16u) & 255u))
                            {
                                _671 = 1.0 - _613;
                                break;
                            }
                        }
                    }
                    _671 = float((_607 == _646) || (_607 == (TiledLightsShadeInfo._m0[_635].stencilID >> 16u)));
                    break;
                }
                break; // unreachable workaround
            } while(false);
            if ((_624 < 1.0) && (_671 > 0.0))
            {
                float3 _688 = TiledLightsShadeInfo._m0[_635].posRad.xyz - (_596 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _692 = dot(TiledLightsShadeInfo._m0[_635].projectorMatrix[0u].xyz, _688);
                float _696 = dot(TiledLightsShadeInfo._m0[_635].projectorMatrix[1u].xyz, _688);
                float _700 = dot(TiledLightsShadeInfo._m0[_635].projectorMatrix[2u].xyz, _688);
                float3 _701 = float3(_692, _696, _700);
                float3 _830;
                float3 _831;
                float _832;
                if (precise::max(precise::max(abs(_692), abs(_696)), abs(_700)) < 1.0)
                {
                    float3 _710 = _701 * _701;
                    float3 _711 = _710.yzx;
                    float3 _712 = _710.zxy;
                    float3 _725 = (_701 * sqrt((float3(1.0) - ((_711 + _712) * 0.5)) + ((_711 * _712) * 0.3333333432674407958984375))) * 1.0;
                    float _731 = fast::clamp(fast::clamp(1.0 + dot(_725, -_725), 0.0, 1.0) / ((device float*)&TiledLightsShadeInfo._m0[_635].attenuationParams)[1], 0.0, 1.0);
                    float _748 = float(TiledLightsShadeInfo._m0[_635].resIndex & 65535u);
                    float4 _752 = float4(_549, _748);
                    float _753 = float((TiledLightsShadeInfo._m0[_635].resIndex >> 16u) & 255u);
                    float4 _755 = DiffuseCubeArray.sample(SampStateTrilinearClamp, _752.xyz, uint(rint(_752.w)), level(_753));
                    float3 _759 = float3(_755.xyz);
                    float4 _780;
                    if (_575)
                    {
                        float4 _769 = float4(-_549, _748);
                        float3 _778 = _759.xyz + (float3(DiffuseCubeArray.sample(SampStateTrilinearClamp, _769.xyz, uint(rint(_769.w)), level(_753)).xyz) * _587);
                        _780 = float4(_778.x, _778.y, _778.z, _755.w);
                    }
                    else
                    {
                        _780 = float4(_759.x, _759.y, _759.z, _755.w);
                    }
                    float _783 = ((1.0 - _624) * (((_731 * _731) * (3.0 - (2.0 * _731))) * ((device float*)&TiledLightsShadeInfo._m0[_635].attenuationParams)[0])) * _671;
                    float3 _786 = TiledLightsShadeInfo._m0[_635].color.xyz * _783;
                    float3 _795 = fast::normalize(_615);
                    float3 _801 = select((_688 + TiledLightsShadeInfo._m0[_635].shadowMatrix[0u].xyz) / _795, (_688 + TiledLightsShadeInfo._m0[_635].shadowMatrix[1u].xyz) / _795, _795 > float3(0.0));
                    float4 _815 = float4((-_688) + (_795 * precise::min(precise::min(_801.x, _801.y), _801.z)), _748);
                    _830 = _619 + ((float3(SpecCubeArray.sample(SampStateTrilinearClamp, _815.xyz, uint(rint(_815.w)), level(precise::max(_617, float((TiledLightsShadeInfo._m0[_635].resIndex >> 24u) & 255u)))).xyz).xyz * _786) * TiledLightsShadeInfo._m0[_635].color.w);
                    _831 = _622 + (_780.xyz * _786);
                    _832 = _624 + _783;
                }
                else
                {
                    _830 = _619;
                    _831 = _622;
                    _832 = _624;
                }
                _620 = _830;
                _623 = _831;
                _625 = _832;
            }
            else
            {
                _620 = _619;
                _623 = _622;
                _625 = _624;
            }
            _629 = _628 + 1;
            _627 = int(sTileLightIndices[min(_629, 254)]);
        }
        float4 _837 = DirectionalOccRT.read(uint2(_208), 0u);
        float3 _840 = (_837.xyz * 2.0) - float3(1.0);
        float _841 = _837.w;
        float _846 = fast::clamp(1.0 - (_841 * PER_BATCH.SSDOParams.y), 0.0, 1.0);
        float3 _855 = float3(AOColorBleedRT.sample(SampStateTrilinearClamp, _222, level(0.0)).xyz);
        float3 _864 = -_614;
        float _865 = dot(_864, _549);
        float _870 = fast::clamp(1.0 - (_841 * PER_BATCH.SSDOParams.z), 0.0, 1.0);
        float _872 = precise::max(_870 * _870, 0.300000011920928955078125);
        float3 _880;
        float3 _883;
        int _885;
        int _887;
        _880 = _619 * fast::clamp((powr(_865 + _872, _574) - 1.0) + _872, 0.0, 1.0);
        _883 = _622 * powr(float3(_846 * _846), float3(1.0) - precise::min(((_855 * _855) * _855) * 3.0, float3(0.699999988079071044921875)));
        _885 = _626;
        _887 = _628;
        int _886;
        int _888;
        float3 _881;
        float3 _884;
        for (; uint(_887) < sTileLightCount; _880 = _881, _883 = _884, _885 = _886, _887 = _888)
        {
            uint _894 = uint(_885);
            int _897 = int(TiledLightsShadeInfo._m0[_894].lightType);
            if (_897 != 4)
            {
                break;
            }
            float _930;
            do
            {
                uint _905 = TiledLightsShadeInfo._m0[_894].stencilID & 255u;
                if (_905 == 255u)
                {
                    _930 = 1.0;
                    break;
                }
                else
                {
                    if ((TiledClipVolumeInfo._m0[_608].data & 8u) != 0u)
                    {
                        if (_905 == (TiledClipVolumeInfo._m0[_608].data >> 24u))
                        {
                            _930 = _613;
                            break;
                        }
                        else
                        {
                            if (_905 == ((TiledClipVolumeInfo._m0[_608].data >> 16u) & 255u))
                            {
                                _930 = 1.0 - _613;
                                break;
                            }
                        }
                    }
                    _930 = float((_607 == _905) || (_607 == (TiledLightsShadeInfo._m0[_894].stencilID >> 16u)));
                    break;
                }
                break; // unreachable workaround
            } while(false);
            if (!(_930 == 0.0))
            {
                float3 _945 = _596 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
                float3 _946 = TiledLightsShadeInfo._m0[_894].posRad.xyz - _945;
                float _1081;
                float _1082;
                float _1083;
                float _1084;
                float3 _1085;
                if (_897 == 4)
                {
                    float3 _1038 = (TiledLightsShadeInfo._m0[_894].projectorMatrix[0].xyz * dot(TiledLightsShadeInfo._m0[_894].projectorMatrix[0].xyz, _946)) - _946;
                    float2 _1049 = fast::clamp(float2(dot(_1038, TiledLightsShadeInfo._m0[_894].projectorMatrix[1].xyz), dot(_1038, TiledLightsShadeInfo._m0[_894].projectorMatrix[2].xyz)), -TiledLightsShadeInfo._m0[_894].projectorMatrix[3].xy, TiledLightsShadeInfo._m0[_894].projectorMatrix[3].xy);
                    float3 _1055 = _946 + ((TiledLightsShadeInfo._m0[_894].projectorMatrix[1].xyz * _1049.x) + (TiledLightsShadeInfo._m0[_894].projectorMatrix[2].xyz * _1049.y));
                    float3 _1057 = _1055 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_894].posRad)[3]);
                    float3 _1062 = fast::normalize(_1055);
                    float _1067 = dot(-_1062, TiledLightsShadeInfo._m0[_894].projectorMatrix[0u].xyz);
                    float _1075 = fast::clamp(1.0 + dot(_1057, -_1057), 0.0, 1.0) * (1.0 - powr(fast::clamp(((device float*)&TiledLightsShadeInfo._m0[_894].projectorMatrix[3u])[3] / (_1067 + 9.9999999747524270787835121154785e-07), 0.0, 1.0), ((device float*)&TiledLightsShadeInfo._m0[_894].posRad)[3]));
                    _1081 = 1.0;
                    _1082 = _1075 * _1075;
                    _1083 = _1067;
                    _1084 = fast::clamp(dot(_549, _1062), 0.0, 1.0) * fast::clamp(_1067, 0.0, 1.0);
                    _1085 = _1062;
                }
                else
                {
                    float _978;
                    if (((device float*)&TiledLightsShadeInfo._m0[_894].attenuationParams)[0] > 0.0)
                    {
                        float _965 = length(_946);
                        float _970 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_894].posRad)[3] - _965) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_894].posRad)[3]), 0.0, 1.0);
                        float _974 = 1.0 + (precise::max(_965 - ((device float*)&TiledLightsShadeInfo._m0[_894].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_894].attenuationParams)[0]);
                        _978 = (_970 * _970) / (_974 * _974);
                    }
                    else
                    {
                        float3 _960 = _946 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_894].posRad)[3]);
                        _978 = fast::clamp(1.0 + dot(_960, -_960), 0.0, 1.0);
                    }
                    float3 _979 = fast::normalize(_946);
                    float _1030;
                    float _1031;
                    if (_897 == 3)
                    {
                        float _1029;
                        if (_978 > 0.0)
                        {
                            float4 _996 = float4(_945, 1.0) * TiledLightsShadeInfo._m0[_894].projectorMatrix;
                            float _997 = _996.w;
                            float2 _1000 = _996.xy / float2(_997);
                            float _1002 = _1000.x;
                            float _1028;
                            if ((_997 > 0.0) && (precise::max(abs((_1002 * 2.0) - 1.0), abs((_1000.y * 2.0) - 1.0)) < 1.0))
                            {
                                float3 _1023 = float3(_1002, _1000.y, float(TiledLightsShadeInfo._m0[_894].resIndex & 65535u));
                                _1028 = SpotTexArray.sample(SampStateTrilinearClamp, _1023.xy, uint(rint(_1023.z)), level(float((TiledLightsShadeInfo._m0[_894].resIndex >> 16u) & 255u))).x;
                            }
                            else
                            {
                                _1028 = 0.0;
                            }
                            _1029 = _1028;
                        }
                        else
                        {
                            _1029 = 0.0;
                        }
                        _1030 = _1029;
                        _1031 = _978;
                    }
                    else
                    {
                        _1030 = 1.0;
                        _1031 = _978 * _978;
                    }
                    _1081 = _1030;
                    _1082 = _1031;
                    _1083 = 1.0;
                    _1084 = fast::clamp(dot(_549, _979), 0.0, 1.0);
                    _1085 = _979;
                }
                float3 _1107 = mix(float3(1.0), TiledLightsShadeInfo._m0[_894].color.xyz, select(fast::clamp(float3(_1083), float3(0.0), float3(1.0)), float3(_1084) * (0.300000011920928955078125 + (0.699999988079071044921875 * (1.0 - fast::clamp(dot(_1085, _840.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0)))), TiledLightsShadeInfo._m0[_894].color.xyz > float3(1.0)) * ((_1082 * _930) * _1081));
                _881 = _880 * _1107;
                _884 = _883 * _1107;
            }
            else
            {
                _881 = _880;
                _884 = _883;
            }
            _888 = _887 + 1;
            _886 = int(sTileLightIndices[min(_888, 254)]);
        }
        float4 _1116 = SSReflectionRT.sample(SampStateTrilinearClamp, _222, level(0.0));
        float4 _1125 = EnvBRDF.sample(SampStateTrilinearClamp, float2(_865, _574), level(0.0));
        float3 _1138;
        float3 _1140;
        _1138 = mix(_880, _1116.xyz, float3(_1116.w)) * mix(_1125.xxx, _1125.yyy, _573);
        _1140 = _883 + CausticsRT.read(uint2(_208), 0u).xyz;
        int _1136;
        int _1143;
        float3 _1139;
        float3 _1141;
        for (int _1135 = _885, _1142 = _887; uint(_1142) < sTileLightCount; _1135 = _1136, _1138 = _1139, _1140 = _1141, _1142 = _1143)
        {
            uint _1149 = uint(_1135);
            int _1152 = int(TiledLightsShadeInfo._m0[_1149].lightType);
            float3 _1163 = _596 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _1164 = TiledLightsShadeInfo._m0[_1149].posRad.xyz - _1163;
            float _1225;
            float3 _1226;
            if (_1152 == 9)
            {
                _1225 = float((TiledClipVolumeInfo._m0[_607].data & 4u) != 0u);
                _1226 = PER_BATCH.SunDir.xyz;
            }
            else
            {
                float _1200;
                do
                {
                    uint _1175 = TiledLightsShadeInfo._m0[_1149].stencilID & 255u;
                    if (_1175 == 255u)
                    {
                        _1200 = 1.0;
                        break;
                    }
                    else
                    {
                        if ((TiledClipVolumeInfo._m0[_608].data & 8u) != 0u)
                        {
                            if (_1175 == (TiledClipVolumeInfo._m0[_608].data >> 24u))
                            {
                                _1200 = _613;
                                break;
                            }
                            else
                            {
                                if (_1175 == ((TiledClipVolumeInfo._m0[_608].data >> 16u) & 255u))
                                {
                                    _1200 = 1.0 - _613;
                                    break;
                                }
                            }
                        }
                        _1200 = float((_607 == _1175) || (_607 == (TiledLightsShadeInfo._m0[_1149].stencilID >> 16u)));
                        break;
                    }
                    break; // unreachable workaround
                } while(false);
                float _1201 = length(_1164);
                float _1207 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_1149].posRad)[3] - _1201) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_1149].posRad)[3]), 0.0, 1.0);
                float _1211 = 1.0 + (precise::max(_1201 - ((device float*)&TiledLightsShadeInfo._m0[_1149].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_1149].attenuationParams)[0]);
                _1225 = ((_1207 * _1207) / (_1211 * _1211)) * _1200;
                _1226 = fast::normalize(_1164);
            }
            float _1227 = dot(_549, _1226);
            float _1228 = fast::clamp(_1227, 0.0, 1.0);
            bool _1232 = _1152 == 8;
            if ((_1225 > 0.0) && (((_1228 > 0.0) || _575) || _1232))
            {
                float _1333;
                bool _1334;
                if (_1152 != 9)
                {
                    float _1331;
                    bool _1332;
                    if (_1152 == 6)
                    {
                        float4 _1296 = float4(_1163, 1.0) * TiledLightsShadeInfo._m0[_1149].projectorMatrix;
                        float _1297 = _1296.w;
                        float2 _1300 = _1296.xy / float2(_1297);
                        float _1302 = _1300.x;
                        float _1329;
                        bool _1330;
                        if ((_1297 < 0.0) || (precise::max(abs((_1302 * 2.0) - 1.0), abs((_1300.y * 2.0) - 1.0)) > 1.0))
                        {
                            _1329 = 1.0;
                            _1330 = true;
                        }
                        else
                        {
                            float3 _1324 = float3(_1302, _1300.y, float(TiledLightsShadeInfo._m0[_1149].resIndex & 65535u));
                            _1329 = SpotTexArray.sample(SampStateTrilinearClamp, _1324.xy, uint(rint(_1324.z)), level(float((TiledLightsShadeInfo._m0[_1149].resIndex >> 16u) & 255u))).x;
                            _1330 = false;
                        }
                        _1331 = _1329;
                        _1332 = _1330;
                    }
                    else
                    {
                        bool _1289;
                        if (_1152 == 7)
                        {
                            float3 _1252 = abs(_1226);
                            float _1253 = _1252.x;
                            float _1254 = _1252.y;
                            float _1256 = _1252.z;
                            _1289 = TiledLightsShadeInfo._m0[_1149].resIndex != uint((((int(_1253 > _1254) * int(_1253 > _1256)) * int(_1226.x == _1253)) + ((int(_1253 <= _1254) * int(_1254 > _1256)) * (2 + int(_1226.y == _1254)))) + ((int(_1253 <= _1256) * int(_1254 <= _1256)) * (4 + int(_1226.z == _1256))));
                        }
                        else
                        {
                            _1289 = false;
                        }
                        _1331 = 1.0;
                        _1332 = _1289;
                    }
                    _1333 = _1331;
                    _1334 = _1332;
                }
                else
                {
                    _1333 = 1.0;
                    _1334 = false;
                }
                float3 _2386;
                float3 _2387;
                if (!_1334)
                {
                    float _1353;
                    if (((device float*)&TiledLightsShadeInfo._m0[_1149].shadowParams)[0] > 0.0)
                    {
                        uint3 _1348 = uint3(int3(int(_209), int(_216), int(TiledLightsShadeInfo._m0[_1149].shadowMaskIndex)));
                        _1353 = (float4(1.0) - ShadowMaskRT.read(uint2(_1348.xy), uint(_1348.z), 0u)).x;
                    }
                    else
                    {
                        _1353 = 1.0;
                    }
                    float3 _2384;
                    float3 _2385;
                    if (_1353 > 0.0)
                    {
                        float _1363 = 1.0 - fast::clamp(dot(_1226, _840.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0);
                        float _1367 = _1333 * ((_1225 * _1353) * (_1363 * _1363));
                        float3 _2382;
                        float3 _2383;
                        if (_1232)
                        {
                            float _1482 = float(TiledLightsShadeInfo._m0[_1149].resIndex & 65535u);
                            float3 _2372;
                            float3 _2373;
                            do
                            {
                                float3 _1491 = float3(TiledLightsShadeInfo._m0[_1149].projectorMatrix[0].x, TiledLightsShadeInfo._m0[_1149].projectorMatrix[0].y, TiledLightsShadeInfo._m0[_1149].projectorMatrix[0].z);
                                float3 _1495 = float3(TiledLightsShadeInfo._m0[_1149].projectorMatrix[1].x, TiledLightsShadeInfo._m0[_1149].projectorMatrix[1].y, TiledLightsShadeInfo._m0[_1149].projectorMatrix[1].z);
                                float3 _1499 = float3(TiledLightsShadeInfo._m0[_1149].projectorMatrix[2].x, TiledLightsShadeInfo._m0[_1149].projectorMatrix[2].y, TiledLightsShadeInfo._m0[_1149].projectorMatrix[2].z);
                                float3 _1503 = float3(TiledLightsShadeInfo._m0[_1149].projectorMatrix[3].x, TiledLightsShadeInfo._m0[_1149].projectorMatrix[3].y, TiledLightsShadeInfo._m0[_1149].projectorMatrix[3].z);
                                uint _1505 = uint(TiledLightsShadeInfo._m0[_1149].projectorMatrix[0].w);
                                bool _1507 = TiledLightsShadeInfo._m0[_1149].projectorMatrix[1].w != 0.0;
                                bool _1509 = TiledLightsShadeInfo._m0[_1149].projectorMatrix[2].w != 0.0;
                                float3 _1519 = _1491 - _596;
                                bool _1521 = dot(_1519, cross(_1495 - _1491, _1503 - _1491)) < 0.0;
                                bool _1522 = !_1507;
                                if (_1521 && _1522)
                                {
                                    _2372 = float3(0.0);
                                    _2373 = float3(0.0);
                                    break;
                                }
                                float _1526 = 1.0 - _574;
                                float _1530 = fast::clamp(dot(_549, _864), 0.0, 1.0);
                                float2 _1535 = (float2(precise::max(_1526 * _1526, 0.0199999995529651641845703125), sqrt(1.0 - _1530)) * 0.984375) + float2(0.0078125);
                                float4 _1539 = LTCTex_1.sample(SampStateTrilinearClamp, _1535, level(0.0));
                                float4 _1543 = LTCTex_2.sample(SampStateTrilinearClamp, _1535, level(0.0));
                                float3x3 _1550 = float3x3(float3(_1539.x, 0.0, _1539.z), float3(0.0, 1.0, 0.0), float3(_1539.y, 0.0, _1539.w));
                                float3 _1553 = fast::normalize(_864 - (_549 * _1530));
                                float3 _1554 = cross(_549, _1553);
                                float3 _2362;
                                float3 _2363;
                                if (_1505 == 1u)
                                {
                                    float3x3 _2052 = float3x3(_1553, _1554, _549);
                                    float3x3 _2053 = _2052 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _2054 = _1519 * _2053;
                                    float3 _2055 = _1495 - _596;
                                    float3 _2056 = _2055 * _2053;
                                    float3 _2057 = _1499 - _596;
                                    float3 _2059 = _1503 - _596;
                                    float3 _2060 = _2059 * _2053;
                                    float3 _2103;
                                    if (_1509)
                                    {
                                        float3 _2063 = _2056 - _2054;
                                        float3 _2064 = _2060 - _2054;
                                        float3 _2065 = cross(_2063, _2064);
                                        float _2066 = dot(_2065, _2065);
                                        float _2067 = dot(_2065, _2054);
                                        float3 _2071 = ((_2065 * _2067) / float3(_2066)) - _2054;
                                        float _2072 = dot(_2063, _2064);
                                        float _2074 = 1.0 / dot(_2063, _2063);
                                        float3 _2077 = _2064 - ((_2063 * _2072) * _2074);
                                        float _2080 = dot(_2077, _2071) / dot(_2077, _2077);
                                        float3 _2095 = float3(float2(0.125) + (float2((dot(_2063, _2071) * _2074) - ((_2072 * _2074) * _2080), _2080) * 0.75), _1482);
                                        _2103 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _2095.xy, uint(rint(_2095.z)), level(log(2048.0 * (abs(_2067) / powr(_2066, 0.75))) * 0.91023921966552734375)).x);
                                    }
                                    else
                                    {
                                        _2103 = float3(1.0);
                                    }
                                    float3 _2104 = fast::normalize(_2054);
                                    float3 _2105 = fast::normalize(_2056);
                                    float3 _2106 = fast::normalize(_2057 * _2053);
                                    float3 _2107 = fast::normalize(_2060);
                                    float _2108 = dot(_2104, _2105);
                                    float _2109 = abs(_2108);
                                    float _2117 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2109)) * _2109)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2109) * _2109));
                                    float _2128 = dot(_2105, _2106);
                                    float _2129 = abs(_2128);
                                    float _2137 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2129)) * _2129)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2129) * _2129));
                                    float _2149 = dot(_2106, _2107);
                                    float _2150 = abs(_2149);
                                    float _2158 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2150)) * _2150)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2150) * _2150));
                                    float _2170 = dot(_2107, _2104);
                                    float _2171 = abs(_2170);
                                    float _2179 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2171)) * _2171)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2171) * _2171));
                                    float3 _2190 = (((cross(_2104, _2105) * ((_2108 > 0.0) ? _2117 : ((0.5 * rsqrt(precise::max(1.0 - (_2108 * _2108), 1.0000000116860974230803549289703e-07))) - _2117))) + (cross(_2105, _2106) * ((_2128 > 0.0) ? _2137 : ((0.5 * rsqrt(precise::max(1.0 - (_2128 * _2128), 1.0000000116860974230803549289703e-07))) - _2137)))) + (cross(_2106, _2107) * ((_2149 > 0.0) ? _2158 : ((0.5 * rsqrt(precise::max(1.0 - (_2149 * _2149), 1.0000000116860974230803549289703e-07))) - _2158)))) + (cross(_2107, _2104) * ((_2170 > 0.0) ? _2179 : ((0.5 * rsqrt(precise::max(1.0 - (_2170 * _2170), 1.0000000116860974230803549289703e-07))) - _2179)));
                                    float _2191 = length(_2190);
                                    float _2192 = _2190.z;
                                    float3x3 _2209 = _2052 * _1550;
                                    float3 _2210 = _1519 * _2209;
                                    float3 _2211 = _2055 * _2209;
                                    float3 _2213 = _2059 * _2209;
                                    float3 _2256;
                                    if (_1509)
                                    {
                                        float3 _2216 = _2211 - _2210;
                                        float3 _2217 = _2213 - _2210;
                                        float3 _2218 = cross(_2216, _2217);
                                        float _2219 = dot(_2218, _2218);
                                        float _2220 = dot(_2218, _2210);
                                        float3 _2224 = ((_2218 * _2220) / float3(_2219)) - _2210;
                                        float _2225 = dot(_2216, _2217);
                                        float _2227 = 1.0 / dot(_2216, _2216);
                                        float3 _2230 = _2217 - ((_2216 * _2225) * _2227);
                                        float _2233 = dot(_2230, _2224) / dot(_2230, _2230);
                                        float3 _2248 = float3(float2(0.125) + (float2((dot(_2216, _2224) * _2227) - ((_2225 * _2227) * _2233), _2233) * 0.75), _1482);
                                        _2256 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _2248.xy, uint(rint(_2248.z)), level(log(2048.0 * (abs(_2220) / powr(_2219, 0.75))) * 0.91023921966552734375)).x);
                                    }
                                    else
                                    {
                                        _2256 = float3(1.0);
                                    }
                                    float3 _2257 = fast::normalize(_2210);
                                    float3 _2258 = fast::normalize(_2211);
                                    float3 _2259 = fast::normalize(_2057 * _2209);
                                    float3 _2260 = fast::normalize(_2213);
                                    float _2261 = dot(_2257, _2258);
                                    float _2262 = abs(_2261);
                                    float _2270 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2262)) * _2262)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2262) * _2262));
                                    float _2281 = dot(_2258, _2259);
                                    float _2282 = abs(_2281);
                                    float _2290 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2282)) * _2282)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2282) * _2282));
                                    float _2302 = dot(_2259, _2260);
                                    float _2303 = abs(_2302);
                                    float _2311 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2303)) * _2303)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2303) * _2303));
                                    float _2323 = dot(_2260, _2257);
                                    float _2324 = abs(_2323);
                                    float _2332 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2324)) * _2324)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2324) * _2324));
                                    float3 _2343 = (((cross(_2257, _2258) * ((_2261 > 0.0) ? _2270 : ((0.5 * rsqrt(precise::max(1.0 - (_2261 * _2261), 1.0000000116860974230803549289703e-07))) - _2270))) + (cross(_2258, _2259) * ((_2281 > 0.0) ? _2290 : ((0.5 * rsqrt(precise::max(1.0 - (_2281 * _2281), 1.0000000116860974230803549289703e-07))) - _2290)))) + (cross(_2259, _2260) * ((_2302 > 0.0) ? _2311 : ((0.5 * rsqrt(precise::max(1.0 - (_2302 * _2302), 1.0000000116860974230803549289703e-07))) - _2311)))) + (cross(_2260, _2257) * ((_2323 > 0.0) ? _2332 : ((0.5 * rsqrt(precise::max(1.0 - (_2323 * _2323), 1.0000000116860974230803549289703e-07))) - _2332)));
                                    float _2344 = length(_2343);
                                    float _2345 = _2343.z;
                                    _2362 = float3(_2191 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1521 ? (-_2192) : _2192) / _2191) * 0.5) + 0.5, _2191) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _2103;
                                    _2363 = float3(_2344 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1521 ? (-_2345) : _2345) / _2344) * 0.5) + 0.5, _2344) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _2256;
                                }
                                else
                                {
                                    float3 _2050;
                                    float3 _2051;
                                    if (_1505 == 2u)
                                    {
                                        float3 _1573;
                                        float3 _1575;
                                        float3 _1577;
                                        float3 _1812;
                                        do
                                        {
                                            float3x3 _1566 = float3x3(_1553, _1554, _549);
                                            float3 _1567 = _1519 * _1566;
                                            float3 _1569 = (_1495 - _596) * _1566;
                                            float3 _1571 = (_1499 - _596) * _1566;
                                            _1573 = (_1567 + _1571) * 0.5;
                                            _1575 = (_1569 - _1571) * 0.5;
                                            _1577 = (_1569 - _1567) * 0.5;
                                            float3 _1578 = _1573 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float3 _1579 = _1575 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float3 _1580 = _1577 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float _1582 = dot(cross(_1579, _1580), _1578);
                                            bool _1583 = _1582 < 9.9999999747524270787835121154785e-07;
                                            if (_1522 && _1583)
                                            {
                                                _1812 = float3(0.0);
                                                break;
                                            }
                                            else
                                            {
                                                if ((_1507 && _1583) && (_1582 > (-9.9999999747524270787835121154785e-07)))
                                                {
                                                    _1812 = float3(0.0);
                                                    break;
                                                }
                                            }
                                            float _1593 = dot(_1579, _1579);
                                            float _1594 = dot(_1580, _1580);
                                            float _1595 = dot(_1579, _1580);
                                            float _1597 = _1593 * _1594;
                                            float _1650;
                                            float _1651;
                                            float3 _1652;
                                            float3 _1653;
                                            if ((abs(_1595) / sqrt(_1597)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1610 = _1593 + _1594;
                                                float _1615 = 2.0 * sqrt(((-_1595) * _1595) + _1597);
                                                float _1618 = 0.5 * sqrt(_1610 - _1615);
                                                float _1621 = 0.5 * sqrt(_1610 + _1615);
                                                float _1622 = _1618 + _1621;
                                                float _1623 = _1618 - _1621;
                                                float _1624 = _1622 * _1622;
                                                float _1625 = _1623 * _1623;
                                                float3 _1644;
                                                float3 _1645;
                                                if (_1593 > _1594)
                                                {
                                                    float3 _1637 = _1579 * _1595;
                                                    _1644 = _1637 + (_1580 * (_1625 - _1593));
                                                    _1645 = _1637 + (_1580 * (_1624 - _1593));
                                                }
                                                else
                                                {
                                                    float3 _1630 = _1580 * _1595;
                                                    _1644 = _1630 + (_1579 * (_1625 - _1594));
                                                    _1645 = _1630 + (_1579 * (_1624 - _1594));
                                                }
                                                _1650 = 1.0 / _1625;
                                                _1651 = 1.0 / _1624;
                                                _1652 = fast::normalize(_1644);
                                                _1653 = fast::normalize(_1645);
                                            }
                                            else
                                            {
                                                float _1604 = 1.0 / _1593;
                                                float _1605 = 1.0 / _1594;
                                                _1650 = _1605;
                                                _1651 = _1604;
                                                _1652 = _1580 * sqrt(_1605);
                                                _1653 = _1579 * sqrt(_1604);
                                            }
                                            float3 _1654 = cross(_1653, _1652);
                                            float3 _1660;
                                            if (dot(_1578, _1654) < 0.0)
                                            {
                                                _1660 = _1654 * (-1.0);
                                            }
                                            else
                                            {
                                                _1660 = _1654;
                                            }
                                            float _1661 = dot(_1660, _1578);
                                            float _1663 = dot(_1653, _1578) / _1661;
                                            float _1665 = dot(_1652, _1578) / _1661;
                                            float _1666 = _1661 * _1661;
                                            float _1667 = _1651 * _1666;
                                            float _1668 = _1650 * _1666;
                                            float _1669 = _1667 * _1668;
                                            float _1671 = 1.0 + (_1663 * _1663);
                                            float _1672 = _1665 * _1665;
                                            float4 _1682 = float4(_1669, ((_1669 * (_1671 + _1672)) - _1667) - _1668, (1.0 - (_1667 * _1671)) - (_1668 * (1.0 + _1672)), 1.0);
                                            float2 _1684 = _1682.yz * float2(0.3333333432674407958984375);
                                            float _1686 = _1684.y;
                                            float _1687 = _1684.x;
                                            float _1688 = -_1686;
                                            float _1690 = (_1688 * _1686) + _1687;
                                            float _1691 = -_1687;
                                            float _1693 = (_1691 * _1686) + _1669;
                                            float _1696 = dot(float2(_1686, _1691), float4(_1682.x, _1684.x, _1684.y, _1682.w).xy);
                                            float _1706 = sqrt(dot(float2(4.0 * _1690, -_1693), float3(_1690, _1693, _1696).zy));
                                            float _1709 = precise::atan2(_1706, -((((-2.0) * _1686) * _1690) + _1693)) * 0.3333333432674407958984375;
                                            float _1712 = 2.0 * sqrt(-_1690);
                                            float _1714 = _1712 * cos(_1709);
                                            float _1717 = _1712 * cos(_1709 + 2.0943334102630615234375);
                                            float _1722 = (((_1714 + _1717) > (2.0 * _1686)) ? _1714 : _1717) - _1686;
                                            float _1723 = -_1669;
                                            float _1725 = 2.0 * _1687;
                                            float _1731 = precise::atan2(_1669 * _1706, -((_1723 * _1693) + (_1725 * _1696))) * 0.3333333432674407958984375;
                                            float _1734 = 2.0 * sqrt(-_1696);
                                            float _1736 = _1734 * cos(_1731);
                                            float _1739 = _1734 * cos(_1731 + 2.0943334102630615234375);
                                            float _1743 = (((_1736 + _1739) < _1725) ? _1736 : _1739) + _1687;
                                            float _1746 = ((-_1722) * _1743) - _1723;
                                            float _1754 = _1723 / _1743;
                                            float _1755 = ((_1687 * _1746) - (_1686 * (_1722 * _1723))) / ((_1688 * _1746) + (_1687 * _1743));
                                            float3 _1756 = float3(_1754, _1755, _1722);
                                            float3 _1771;
                                            if ((_1754 < _1755) && (_1754 < _1722))
                                            {
                                                _1771 = _1756.yxz;
                                            }
                                            else
                                            {
                                                float3 _1769;
                                                if ((_1722 < _1754) && (_1722 < _1755))
                                                {
                                                    _1769 = _1756.xzy;
                                                }
                                                else
                                                {
                                                    _1769 = _1756;
                                                }
                                                _1771 = _1769;
                                            }
                                            float _1786 = -_1771.y;
                                            float _1788 = sqrt(_1786 / _1771.z);
                                            float _1790 = sqrt(_1786 / _1771.x);
                                            float _1798 = (_1788 * _1790) * rsqrt((1.0 + (_1788 * _1788)) * (1.0 + (_1790 * _1790)));
                                            _1812 = float3(_1798 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1667 * _1663) / (_1667 - _1771.y), (_1668 * _1665) / (_1668 - _1771.y), 1.0) * transpose(float3x3(_1653, _1652, _1660))).z * 0.5) + 0.5, _1798) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                            break;
                                        } while(false);
                                        float3 _2049;
                                        do
                                        {
                                            float3 _1815 = _1573 * _1550;
                                            float3 _1816 = _1575 * _1550;
                                            float3 _1817 = _1577 * _1550;
                                            float _1819 = dot(cross(_1816, _1817), _1815);
                                            bool _1820 = _1819 < 9.9999999747524270787835121154785e-07;
                                            if (_1522 && _1820)
                                            {
                                                _2049 = float3(0.0);
                                                break;
                                            }
                                            else
                                            {
                                                if ((_1507 && _1820) && (_1819 > (-9.9999999747524270787835121154785e-07)))
                                                {
                                                    _2049 = float3(0.0);
                                                    break;
                                                }
                                            }
                                            float _1830 = dot(_1816, _1816);
                                            float _1831 = dot(_1817, _1817);
                                            float _1832 = dot(_1816, _1817);
                                            float _1834 = _1830 * _1831;
                                            float _1887;
                                            float _1888;
                                            float3 _1889;
                                            float3 _1890;
                                            if ((abs(_1832) / sqrt(_1834)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1847 = _1830 + _1831;
                                                float _1852 = 2.0 * sqrt(((-_1832) * _1832) + _1834);
                                                float _1855 = 0.5 * sqrt(_1847 - _1852);
                                                float _1858 = 0.5 * sqrt(_1847 + _1852);
                                                float _1859 = _1855 + _1858;
                                                float _1860 = _1855 - _1858;
                                                float _1861 = _1859 * _1859;
                                                float _1862 = _1860 * _1860;
                                                float3 _1881;
                                                float3 _1882;
                                                if (_1830 > _1831)
                                                {
                                                    float3 _1874 = _1816 * _1832;
                                                    _1881 = _1874 + (_1817 * (_1862 - _1830));
                                                    _1882 = _1874 + (_1817 * (_1861 - _1830));
                                                }
                                                else
                                                {
                                                    float3 _1867 = _1817 * _1832;
                                                    _1881 = _1867 + (_1816 * (_1862 - _1831));
                                                    _1882 = _1867 + (_1816 * (_1861 - _1831));
                                                }
                                                _1887 = 1.0 / _1862;
                                                _1888 = 1.0 / _1861;
                                                _1889 = fast::normalize(_1881);
                                                _1890 = fast::normalize(_1882);
                                            }
                                            else
                                            {
                                                float _1841 = 1.0 / _1830;
                                                float _1842 = 1.0 / _1831;
                                                _1887 = _1842;
                                                _1888 = _1841;
                                                _1889 = _1817 * sqrt(_1842);
                                                _1890 = _1816 * sqrt(_1841);
                                            }
                                            float3 _1891 = cross(_1890, _1889);
                                            float3 _1897;
                                            if (dot(_1815, _1891) < 0.0)
                                            {
                                                _1897 = _1891 * (-1.0);
                                            }
                                            else
                                            {
                                                _1897 = _1891;
                                            }
                                            float _1898 = dot(_1897, _1815);
                                            float _1900 = dot(_1890, _1815) / _1898;
                                            float _1902 = dot(_1889, _1815) / _1898;
                                            float _1903 = _1898 * _1898;
                                            float _1904 = _1888 * _1903;
                                            float _1905 = _1887 * _1903;
                                            float _1906 = _1904 * _1905;
                                            float _1908 = 1.0 + (_1900 * _1900);
                                            float _1909 = _1902 * _1902;
                                            float4 _1919 = float4(_1906, ((_1906 * (_1908 + _1909)) - _1904) - _1905, (1.0 - (_1904 * _1908)) - (_1905 * (1.0 + _1909)), 1.0);
                                            float2 _1921 = _1919.yz * float2(0.3333333432674407958984375);
                                            float _1923 = _1921.y;
                                            float _1924 = _1921.x;
                                            float _1925 = -_1923;
                                            float _1927 = (_1925 * _1923) + _1924;
                                            float _1928 = -_1924;
                                            float _1930 = (_1928 * _1923) + _1906;
                                            float _1933 = dot(float2(_1923, _1928), float4(_1919.x, _1921.x, _1921.y, _1919.w).xy);
                                            float _1943 = sqrt(dot(float2(4.0 * _1927, -_1930), float3(_1927, _1930, _1933).zy));
                                            float _1946 = precise::atan2(_1943, -((((-2.0) * _1923) * _1927) + _1930)) * 0.3333333432674407958984375;
                                            float _1949 = 2.0 * sqrt(-_1927);
                                            float _1951 = _1949 * cos(_1946);
                                            float _1954 = _1949 * cos(_1946 + 2.0943334102630615234375);
                                            float _1959 = (((_1951 + _1954) > (2.0 * _1923)) ? _1951 : _1954) - _1923;
                                            float _1960 = -_1906;
                                            float _1962 = 2.0 * _1924;
                                            float _1968 = precise::atan2(_1906 * _1943, -((_1960 * _1930) + (_1962 * _1933))) * 0.3333333432674407958984375;
                                            float _1971 = 2.0 * sqrt(-_1933);
                                            float _1973 = _1971 * cos(_1968);
                                            float _1976 = _1971 * cos(_1968 + 2.0943334102630615234375);
                                            float _1980 = (((_1973 + _1976) < _1962) ? _1973 : _1976) + _1924;
                                            float _1983 = ((-_1959) * _1980) - _1960;
                                            float _1991 = _1960 / _1980;
                                            float _1992 = ((_1924 * _1983) - (_1923 * (_1959 * _1960))) / ((_1925 * _1983) + (_1924 * _1980));
                                            float3 _1993 = float3(_1991, _1992, _1959);
                                            float3 _2008;
                                            if ((_1991 < _1992) && (_1991 < _1959))
                                            {
                                                _2008 = _1993.yxz;
                                            }
                                            else
                                            {
                                                float3 _2006;
                                                if ((_1959 < _1991) && (_1959 < _1992))
                                                {
                                                    _2006 = _1993.xzy;
                                                }
                                                else
                                                {
                                                    _2006 = _1993;
                                                }
                                                _2008 = _2006;
                                            }
                                            float _2023 = -_2008.y;
                                            float _2025 = sqrt(_2023 / _2008.z);
                                            float _2027 = sqrt(_2023 / _2008.x);
                                            float _2035 = (_2025 * _2027) * rsqrt((1.0 + (_2025 * _2025)) * (1.0 + (_2027 * _2027)));
                                            _2049 = float3(_2035 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1904 * _1900) / (_1904 - _2008.y), (_1905 * _1902) / (_1905 - _2008.y), 1.0) * transpose(float3x3(_1890, _1889, _1897))).z * 0.5) + 0.5, _2035) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                            break;
                                        } while(false);
                                        _2050 = _1812;
                                        _2051 = _2049;
                                    }
                                    else
                                    {
                                        _2050 = float3(0.0);
                                        _2051 = float3(0.0);
                                    }
                                    _2362 = _2050;
                                    _2363 = _2051;
                                }
                                _2372 = _2363 * (((_573 * fast::clamp(dot(float3((TiledLightsShadeInfo._m0[_1149].projectorMatrix[0].x + TiledLightsShadeInfo._m0[_1149].projectorMatrix[1].x) * 0.5, TiledLightsShadeInfo._m0[_1149].projectorMatrix[0].y, (TiledLightsShadeInfo._m0[_1149].projectorMatrix[0].z + TiledLightsShadeInfo._m0[_1149].projectorMatrix[2].z) * 0.5) - _596, _549), 0.0, 1.0)) * _1543.x) + ((float3(1.0) - _573) * _1543.y));
                                _2373 = _2362;
                                break;
                            } while(false);
                            float3 _2375 = TiledLightsShadeInfo._m0[_1149].color.xyz * _1367;
                            _2382 = _1138 + ((_2375 * TiledLightsShadeInfo._m0[_1149].color.w) * _2372);
                            _2383 = _1140 + (_2375 * _2373);
                        }
                        else
                        {
                            float _1372 = 1.0 - precise::min(_574, 1.0);
                            float _1373 = _1372 * _1372;
                            float3 _1375 = fast::normalize(_864 + _1226);
                            float _1379 = abs(dot(_549, _864));
                            float _1380 = _1379 + 9.9999997473787516355514526367188e-06;
                            float3 _1381 = float3(_1228);
                            float3 _1383 = float3(fast::clamp(dot(_864, _1375), 0.0, 1.0));
                            float3 _1391 = float3(0.5 * _1373) + (((_1383 * 2.0) * _1383) * _1373);
                            float _1392 = _1391.x;
                            float3 _1393 = float3(1.0) - _1381;
                            float _1394 = _1393.x;
                            float3 _1400 = float3(1.0) - precise::max(float3(_1380), float3(0.100000001490116119384765625));
                            float _1401 = _1400.x;
                            float _1412 = 1.0 - _574;
                            float _1414 = precise::max(_1412 * _1412, 0.001000000047497451305389404296875);
                            float _1415 = _1414 * _1414;
                            float _1417 = fast::clamp(dot(_549, _1375), 0.0, 1.0);
                            float _1421 = (((_1417 * _1415) - _1417) * _1417) + 1.0;
                            float _1453 = mix(0.0, 0.5, dot(_587, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
                            float _1454 = 1.0 + _1453;
                            float _1456 = 1.0 / (_1454 * _1454);
                            float3 _1468 = TiledLightsShadeInfo._m0[_1149].color.xyz * _1367;
                            _2382 = _1138 + (((_1468 * TiledLightsShadeInfo._m0[_1149].color.w) * (mix(_573, float3(fast::clamp(dot(_573, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(_1226, _1375), 0.0, 1.0), 5.0))) * ((_1415 / (_1421 * _1421)) * (0.5 / ((_1228 * sqrt((((((-9.9999997473787516355514526367188e-06) - _1379) * _1415) + _1380) * _1380) + _1415)) + (_1380 * sqrt(((((-_1228) * _1415) + _1228) * _1228) + _1415))))))) * _1228);
                            _2383 = _1140 + (_1468 * select(float3((_1381 * ((mix(1.0, _1392, (((_1394 * _1394) * _1394) * _1394) * _1394) * mix(1.0, _1392, (((_1401 * _1401) * _1401) * _1401) * _1401)) * mix(1.0, 0.662251651287078857421875, _1373))).x).xxx, (_587 * fast::clamp(((-_1227) + _1453) * _1456, 0.0, 1.0)) + float3(fast::clamp((_1227 + _1453) * _1456, 0.0, 1.0)), bool3(_575)));
                        }
                        _2384 = _2382;
                        _2385 = _2383;
                    }
                    else
                    {
                        _2384 = _1138;
                        _2385 = _1140;
                    }
                    _2386 = _2384;
                    _2387 = _2385;
                }
                else
                {
                    _2386 = _1138;
                    _2387 = _1140;
                }
                _1139 = _2386;
                _1141 = _2387;
            }
            else
            {
                _1139 = _1138;
                _1141 = _1140;
            }
            _1143 = _1142 + 1;
            _1136 = int(sTileLightIndices[min(_1143, 254)]);
        }
        float4 _2392 = DiffuseRT.read(uint2(_208), 0u);
        float3 _2393 = _2392.xyz;
        float _2396 = _2392.w * 3.99609375;
        float3 _2405 = float4(_2393 * _2393, _2396).xyz * fast::clamp(1.0 - dot(_573, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0);
        float3 _2418;
        float3 _2419;
        if (_2396 > 0.0)
        {
            _2418 = _1138;
            _2419 = _1140 * select(float3(1.0), sqrt(_2405), bool3(floor(_2396) != 1.0));
        }
        else
        {
            _2418 = (_1140 * _2405) + _1138;
            _2419 = float3(0.0);
        }
        DiffuseAccUAV.write(float4(_2419, 0.0), uint2(_208));
        HDRSceneTargetUAV.write(float4(_2418, 1.0), uint2(_208));
        break;
    } while(false);
}

