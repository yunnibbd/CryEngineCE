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

// Implementation of the GLSL findLSB() function
template<typename T>
inline T spvFindLSB(T x)
{
    return select(ctz(x), T(-1), x == T(0));
}

struct type_PER_BATCH
{
    float4 irreg_kernel_2d[8];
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

struct type_StructuredBuffer_uint
{
    uint _m0[1];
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

kernel void TiledDeferredShadingCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_uint& TileLightMask [[buffer(2)]], const device type_StructuredBuffer_STiledLightShadeInfo& TiledLightsShadeInfo [[buffer(3)]], const device type_StructuredBuffer_STiledClipVolumeInfo& TiledClipVolumeInfo [[buffer(4)]], texture2d_array<float> SpotTexArray [[texture(0)]], texture2d_array<float> ShadowMaskRT [[texture(1)]], texture2d<float> NormalRT [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> ClipVolumeIndexRT [[texture(4)]], texture2d<float> SSReflectionRT [[texture(5)]], texture2d<float> DirectionalOccRT [[texture(6)]], texture2d<float> SpecularRT [[texture(7)]], texturecube_array<float> SpecCubeArray [[texture(8)]], texture2d<float> CausticsRT [[texture(9)]], texture2d<float> DiffuseRT [[texture(10)]], texture2d<float> EnvBRDF [[texture(11)]], texture2d<float> LTCTex_1 [[texture(12)]], texture2d<float> DepthRT [[texture(13)]], texture2d<float> AOColorBleedRT [[texture(14)]], texturecube_array<float> DiffuseCubeArray [[texture(15)]], texture2d<float, access::write> HDRSceneTargetUAV [[texture(16)]], texture2d<float, access::write> DiffuseAccUAV [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    threadgroup uint sTileLightCount;
    threadgroup spvUnsafeArray<uint, 255> sTileLightIndices;
    threadgroup uint sTileWithinProjection;
    threadgroup spvUnsafeArray<uint, 8> sTileLightMask;
    threadgroup spvUnsafeArray<uint, 8> sTileLightMaskCounts;
    do
    {
        uint _197 = (gl_LocalInvocationID.y * 8u) + gl_LocalInvocationID.x;
        uint2 _201 = (gl_WorkGroupID.xy * uint2(8u)) + gl_LocalInvocationID.xy;
        uint _202 = _201.x;
        uint _209 = _201.y;
        float2 _215 = float2((float(_202) + 0.5) * PER_BATCH.ScreenSize.z, (float(_209) + 0.5) * PER_BATCH.ScreenSize.w);
        if (_197 == 0u)
        {
            sTileLightCount = 0u;
            sTileWithinProjection = 0u;
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        uint _225 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileWithinProjection, uint(all(_215 > float2(0.0)) && all(_215 < float2(1.0))), memory_order_relaxed);
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (sTileWithinProjection == 0u)
        {
            break;
        }
        bool _245 = _197 < 8u;
        if (_245)
        {
            uint _248 = (uint((float(gl_WorkGroupID.y) * ceil(PER_BATCH.ScreenSize.xy * float2(0.125)).x) + float(gl_WorkGroupID.x)) * 8u) + _197;
            sTileLightMask[_197] = TileLightMask._m0[_248];
            sTileLightMaskCounts[_197] = popcount(TileLightMask._m0[_248]);
            uint _255 = atomic_fetch_add_explicit((threadgroup atomic_uint*)&sTileLightCount, sTileLightMaskCounts[_197], memory_order_relaxed);
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (_245)
        {
            uint _259;
            _259 = 0u;
            for (uint _262 = 0u; _262 < _197; )
            {
                _259 += sTileLightMaskCounts[_262];
                _262++;
                continue;
            }
            int _272 = int(spvFindLSB(sTileLightMask[_197] & 4294967295u));
            uint _274 = 0u;
            int _277 = _272;
            for (; _277 >= 0; )
            {
                sTileLightIndices[_259 + _274] = (_197 * 32u) + uint(_277);
                _274++;
                _277 = int(spvFindLSB(sTileLightMask[_197] & uint((_277 < 31) ? (~((1 << ((_277 + 1) & 31)) - 1)) : 0)));
                continue;
            }
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        float4 _298 = DepthRT.read(uint2(_201), 0u);
        float _299 = _298.x;
        float4 _301 = NormalRT.read(uint2(_201), 0u);
        float4 _303 = SpecularRT.read(uint2(_201), 0u);
        float _305 = _301.w * 3.99609375;
        int _307 = int(floor(_305));
        float3 _311 = fast::normalize((_301.xyz * 2.0) - float3(1.0));
        float _316 = (_303.z * 2.007874011993408203125) - 1.0;
        float _319 = (_303.w * 2.007874011993408203125) - 1.0;
        float3 _320 = float3(_303.y, _316, _319);
        float3 _325;
        if (!(_307 == 0))
        {
            _325 = float3(_320.x, float2(0.0).x, float2(0.0).y);
        }
        else
        {
            _325 = _320;
        }
        float3 _334 = float3(_325.x + (1.401999950408935546875 * _325.z), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _325), _325.x + (1.77199995517730712890625 * _325.y));
        float3 _335 = _334 * _334;
        float _336 = _303.x;
        bool _337 = _307 == 1;
        float3 _349;
        if (_337)
        {
            float _340 = fract(_305);
            float3 _347 = float3(_340 + (1.401999950408935546875 * _319), dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), float3(_340, _316, _319)), _340 + (1.77199995517730712890625 * _316));
            _349 = _347 * _347;
        }
        else
        {
            _349 = float3(0.0);
        }
        float3 _358 = float4(float2(int2(_201)) * _299, _299, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
        uint _369 = uint(ClipVolumeIndexRT.read(uint2(_201), 0u).x * 255.0);
        uint _370 = _369 & 63u;
        float4 _374 = ClipVolumeIndexRT.read(uint2(_201), 0u);
        float _375 = _374.y;
        float3 _376 = fast::normalize(_358);
        float3 _377 = reflect(_376, _311);
        float _379 = 6.0 - (_336 * 6.0);
        float3 _381;
        float3 _384;
        int _388;
        int _390;
        _381 = float3(0.0);
        _384 = float3(0.0);
        _388 = int((sTileLightCount > 0u) ? sTileLightIndices[0] : 0u);
        _390 = 0;
        int _389;
        int _391;
        float3 _382;
        float3 _385;
        float _387;
        for (float _386 = 0.0; uint(_390) < sTileLightCount; _381 = _382, _384 = _385, _386 = _387, _388 = _389, _390 = _391)
        {
            uint _397 = uint(_388);
            if (int(TiledLightsShadeInfo._m0[_397].lightType) != 1)
            {
                break;
            }
            float _433;
            do
            {
                uint _408 = TiledLightsShadeInfo._m0[_397].stencilID & 255u;
                if (_408 == 255u)
                {
                    _433 = 1.0;
                    break;
                }
                else
                {
                    if ((TiledClipVolumeInfo._m0[_370].data & 8u) != 0u)
                    {
                        if (_408 == (TiledClipVolumeInfo._m0[_370].data >> 24u))
                        {
                            _433 = _375;
                            break;
                        }
                        else
                        {
                            if (_408 == ((TiledClipVolumeInfo._m0[_370].data >> 16u) & 255u))
                            {
                                _433 = 1.0 - _375;
                                break;
                            }
                        }
                    }
                    _433 = float((_369 == _408) || (_369 == (TiledLightsShadeInfo._m0[_397].stencilID >> 16u)));
                    break;
                }
                break; // unreachable workaround
            } while(false);
            if ((_386 < 1.0) && (_433 > 0.0))
            {
                float3 _450 = TiledLightsShadeInfo._m0[_397].posRad.xyz - (_358 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _454 = dot(TiledLightsShadeInfo._m0[_397].projectorMatrix[0u].xyz, _450);
                float _458 = dot(TiledLightsShadeInfo._m0[_397].projectorMatrix[1u].xyz, _450);
                float _462 = dot(TiledLightsShadeInfo._m0[_397].projectorMatrix[2u].xyz, _450);
                float3 _463 = float3(_454, _458, _462);
                float3 _592;
                float3 _593;
                float _594;
                if (precise::max(precise::max(abs(_454), abs(_458)), abs(_462)) < 1.0)
                {
                    float3 _472 = _463 * _463;
                    float3 _473 = _472.yzx;
                    float3 _474 = _472.zxy;
                    float3 _487 = (_463 * sqrt((float3(1.0) - ((_473 + _474) * 0.5)) + ((_473 * _474) * 0.3333333432674407958984375))) * 1.0;
                    float _493 = fast::clamp(fast::clamp(1.0 + dot(_487, -_487), 0.0, 1.0) / ((device float*)&TiledLightsShadeInfo._m0[_397].attenuationParams)[1], 0.0, 1.0);
                    float _510 = float(TiledLightsShadeInfo._m0[_397].resIndex & 65535u);
                    float4 _514 = float4(_311, _510);
                    float _515 = float((TiledLightsShadeInfo._m0[_397].resIndex >> 16u) & 255u);
                    float4 _517 = DiffuseCubeArray.sample(SampStateTrilinearClamp, _514.xyz, uint(rint(_514.w)), level(_515));
                    float3 _521 = float3(_517.xyz);
                    float4 _542;
                    if (_337)
                    {
                        float4 _531 = float4(-_311, _510);
                        float3 _540 = _521.xyz + (float3(DiffuseCubeArray.sample(SampStateTrilinearClamp, _531.xyz, uint(rint(_531.w)), level(_515)).xyz) * _349);
                        _542 = float4(_540.x, _540.y, _540.z, _517.w);
                    }
                    else
                    {
                        _542 = float4(_521.x, _521.y, _521.z, _517.w);
                    }
                    float _545 = ((1.0 - _386) * (((_493 * _493) * (3.0 - (2.0 * _493))) * ((device float*)&TiledLightsShadeInfo._m0[_397].attenuationParams)[0])) * _433;
                    float3 _548 = TiledLightsShadeInfo._m0[_397].color.xyz * _545;
                    float3 _557 = fast::normalize(_377);
                    float3 _563 = select((_450 + TiledLightsShadeInfo._m0[_397].shadowMatrix[0u].xyz) / _557, (_450 + TiledLightsShadeInfo._m0[_397].shadowMatrix[1u].xyz) / _557, _557 > float3(0.0));
                    float4 _577 = float4((-_450) + (_557 * precise::min(precise::min(_563.x, _563.y), _563.z)), _510);
                    _592 = _381 + ((float3(SpecCubeArray.sample(SampStateTrilinearClamp, _577.xyz, uint(rint(_577.w)), level(precise::max(_379, float((TiledLightsShadeInfo._m0[_397].resIndex >> 24u) & 255u)))).xyz).xyz * _548) * TiledLightsShadeInfo._m0[_397].color.w);
                    _593 = _384 + (_542.xyz * _548);
                    _594 = _386 + _545;
                }
                else
                {
                    _592 = _381;
                    _593 = _384;
                    _594 = _386;
                }
                _382 = _592;
                _385 = _593;
                _387 = _594;
            }
            else
            {
                _382 = _381;
                _385 = _384;
                _387 = _386;
            }
            _391 = _390 + 1;
            _389 = int(sTileLightIndices[min(_391, 254)]);
        }
        float4 _599 = DirectionalOccRT.read(uint2(_201), 0u);
        float3 _602 = (_599.xyz * 2.0) - float3(1.0);
        float _603 = _599.w;
        float _608 = fast::clamp(1.0 - (_603 * PER_BATCH.SSDOParams.y), 0.0, 1.0);
        float3 _617 = float3(AOColorBleedRT.sample(SampStateTrilinearClamp, _215, level(0.0)).xyz);
        float3 _626 = -_376;
        float _627 = dot(_626, _311);
        float _632 = fast::clamp(1.0 - (_603 * PER_BATCH.SSDOParams.z), 0.0, 1.0);
        float _634 = precise::max(_632 * _632, 0.300000011920928955078125);
        float3 _642;
        float3 _645;
        int _647;
        int _649;
        _642 = _381 * fast::clamp((powr(_627 + _634, _336) - 1.0) + _634, 0.0, 1.0);
        _645 = _384 * powr(float3(_608 * _608), float3(1.0) - precise::min(((_617 * _617) * _617) * 3.0, float3(0.699999988079071044921875)));
        _647 = _388;
        _649 = _390;
        int _648;
        int _650;
        float3 _643;
        float3 _646;
        for (; uint(_649) < sTileLightCount; _642 = _643, _645 = _646, _647 = _648, _649 = _650)
        {
            uint _656 = uint(_647);
            int _659 = int(TiledLightsShadeInfo._m0[_656].lightType);
            if (_659 != 4)
            {
                break;
            }
            float _692;
            do
            {
                uint _667 = TiledLightsShadeInfo._m0[_656].stencilID & 255u;
                if (_667 == 255u)
                {
                    _692 = 1.0;
                    break;
                }
                else
                {
                    if ((TiledClipVolumeInfo._m0[_370].data & 8u) != 0u)
                    {
                        if (_667 == (TiledClipVolumeInfo._m0[_370].data >> 24u))
                        {
                            _692 = _375;
                            break;
                        }
                        else
                        {
                            if (_667 == ((TiledClipVolumeInfo._m0[_370].data >> 16u) & 255u))
                            {
                                _692 = 1.0 - _375;
                                break;
                            }
                        }
                    }
                    _692 = float((_369 == _667) || (_369 == (TiledLightsShadeInfo._m0[_656].stencilID >> 16u)));
                    break;
                }
                break; // unreachable workaround
            } while(false);
            if (!(_692 == 0.0))
            {
                float3 _707 = _358 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
                float3 _708 = TiledLightsShadeInfo._m0[_656].posRad.xyz - _707;
                float _843;
                float _844;
                float _845;
                float _846;
                float3 _847;
                if (_659 == 4)
                {
                    float3 _800 = (TiledLightsShadeInfo._m0[_656].projectorMatrix[0].xyz * dot(TiledLightsShadeInfo._m0[_656].projectorMatrix[0].xyz, _708)) - _708;
                    float2 _811 = fast::clamp(float2(dot(_800, TiledLightsShadeInfo._m0[_656].projectorMatrix[1].xyz), dot(_800, TiledLightsShadeInfo._m0[_656].projectorMatrix[2].xyz)), -TiledLightsShadeInfo._m0[_656].projectorMatrix[3].xy, TiledLightsShadeInfo._m0[_656].projectorMatrix[3].xy);
                    float3 _817 = _708 + ((TiledLightsShadeInfo._m0[_656].projectorMatrix[1].xyz * _811.x) + (TiledLightsShadeInfo._m0[_656].projectorMatrix[2].xyz * _811.y));
                    float3 _819 = _817 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_656].posRad)[3]);
                    float3 _824 = fast::normalize(_817);
                    float _829 = dot(-_824, TiledLightsShadeInfo._m0[_656].projectorMatrix[0u].xyz);
                    float _837 = fast::clamp(1.0 + dot(_819, -_819), 0.0, 1.0) * (1.0 - powr(fast::clamp(((device float*)&TiledLightsShadeInfo._m0[_656].projectorMatrix[3u])[3] / (_829 + 9.9999999747524270787835121154785e-07), 0.0, 1.0), ((device float*)&TiledLightsShadeInfo._m0[_656].posRad)[3]));
                    _843 = 1.0;
                    _844 = _837 * _837;
                    _845 = _829;
                    _846 = fast::clamp(dot(_311, _824), 0.0, 1.0) * fast::clamp(_829, 0.0, 1.0);
                    _847 = _824;
                }
                else
                {
                    float _740;
                    if (((device float*)&TiledLightsShadeInfo._m0[_656].attenuationParams)[0] > 0.0)
                    {
                        float _727 = length(_708);
                        float _732 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_656].posRad)[3] - _727) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_656].posRad)[3]), 0.0, 1.0);
                        float _736 = 1.0 + (precise::max(_727 - ((device float*)&TiledLightsShadeInfo._m0[_656].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_656].attenuationParams)[0]);
                        _740 = (_732 * _732) / (_736 * _736);
                    }
                    else
                    {
                        float3 _722 = _708 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_656].posRad)[3]);
                        _740 = fast::clamp(1.0 + dot(_722, -_722), 0.0, 1.0);
                    }
                    float3 _741 = fast::normalize(_708);
                    float _792;
                    float _793;
                    if (_659 == 3)
                    {
                        float _791;
                        if (_740 > 0.0)
                        {
                            float4 _758 = float4(_707, 1.0) * TiledLightsShadeInfo._m0[_656].projectorMatrix;
                            float _759 = _758.w;
                            float2 _762 = _758.xy / float2(_759);
                            float _764 = _762.x;
                            float _790;
                            if ((_759 > 0.0) && (precise::max(abs((_764 * 2.0) - 1.0), abs((_762.y * 2.0) - 1.0)) < 1.0))
                            {
                                float3 _785 = float3(_764, _762.y, float(TiledLightsShadeInfo._m0[_656].resIndex & 65535u));
                                _790 = SpotTexArray.sample(SampStateTrilinearClamp, _785.xy, uint(rint(_785.z)), level(float((TiledLightsShadeInfo._m0[_656].resIndex >> 16u) & 255u))).x;
                            }
                            else
                            {
                                _790 = 0.0;
                            }
                            _791 = _790;
                        }
                        else
                        {
                            _791 = 0.0;
                        }
                        _792 = _791;
                        _793 = _740;
                    }
                    else
                    {
                        _792 = 1.0;
                        _793 = _740 * _740;
                    }
                    _843 = _792;
                    _844 = _793;
                    _845 = 1.0;
                    _846 = fast::clamp(dot(_311, _741), 0.0, 1.0);
                    _847 = _741;
                }
                float3 _869 = mix(float3(1.0), TiledLightsShadeInfo._m0[_656].color.xyz, select(fast::clamp(float3(_845), float3(0.0), float3(1.0)), float3(_846) * (0.300000011920928955078125 + (0.699999988079071044921875 * (1.0 - fast::clamp(dot(_847, _602.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0)))), TiledLightsShadeInfo._m0[_656].color.xyz > float3(1.0)) * ((_844 * _692) * _843));
                _643 = _642 * _869;
                _646 = _645 * _869;
            }
            else
            {
                _643 = _642;
                _646 = _645;
            }
            _650 = _649 + 1;
            _648 = int(sTileLightIndices[min(_650, 254)]);
        }
        float4 _878 = SSReflectionRT.sample(SampStateTrilinearClamp, _215, level(0.0));
        float4 _887 = EnvBRDF.sample(SampStateTrilinearClamp, float2(_627, _336), level(0.0));
        float3 _900;
        float3 _902;
        _900 = mix(_642, _878.xyz, float3(_878.w)) * mix(_887.xxx, _887.yyy, _335);
        _902 = _645 + CausticsRT.read(uint2(_201), 0u).xyz;
        int _898;
        int _905;
        float3 _901;
        float3 _903;
        for (int _897 = _647, _904 = _649; uint(_904) < sTileLightCount; _897 = _898, _900 = _901, _902 = _903, _904 = _905)
        {
            uint _911 = uint(_897);
            int _914 = int(TiledLightsShadeInfo._m0[_911].lightType);
            float3 _925 = _358 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _926 = TiledLightsShadeInfo._m0[_911].posRad.xyz - _925;
            float _987;
            float3 _988;
            if (_914 == 9)
            {
                _987 = float((TiledClipVolumeInfo._m0[_369].data & 4u) != 0u);
                _988 = PER_BATCH.SunDir.xyz;
            }
            else
            {
                float _962;
                do
                {
                    uint _937 = TiledLightsShadeInfo._m0[_911].stencilID & 255u;
                    if (_937 == 255u)
                    {
                        _962 = 1.0;
                        break;
                    }
                    else
                    {
                        if ((TiledClipVolumeInfo._m0[_370].data & 8u) != 0u)
                        {
                            if (_937 == (TiledClipVolumeInfo._m0[_370].data >> 24u))
                            {
                                _962 = _375;
                                break;
                            }
                            else
                            {
                                if (_937 == ((TiledClipVolumeInfo._m0[_370].data >> 16u) & 255u))
                                {
                                    _962 = 1.0 - _375;
                                    break;
                                }
                            }
                        }
                        _962 = float((_369 == _937) || (_369 == (TiledLightsShadeInfo._m0[_911].stencilID >> 16u)));
                        break;
                    }
                    break; // unreachable workaround
                } while(false);
                float _963 = length(_926);
                float _969 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_911].posRad)[3] - _963) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_911].posRad)[3]), 0.0, 1.0);
                float _973 = 1.0 + (precise::max(_963 - ((device float*)&TiledLightsShadeInfo._m0[_911].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_911].attenuationParams)[0]);
                _987 = ((_969 * _969) / (_973 * _973)) * _962;
                _988 = fast::normalize(_926);
            }
            float _989 = dot(_311, _988);
            float _990 = fast::clamp(_989, 0.0, 1.0);
            bool _994 = _914 == 8;
            if ((_987 > 0.0) && (((_990 > 0.0) || _337) || _994))
            {
                float _1095;
                bool _1096;
                if (_914 != 9)
                {
                    float _1093;
                    bool _1094;
                    if (_914 == 6)
                    {
                        float4 _1058 = float4(_925, 1.0) * TiledLightsShadeInfo._m0[_911].projectorMatrix;
                        float _1059 = _1058.w;
                        float2 _1062 = _1058.xy / float2(_1059);
                        float _1064 = _1062.x;
                        float _1091;
                        bool _1092;
                        if ((_1059 < 0.0) || (precise::max(abs((_1064 * 2.0) - 1.0), abs((_1062.y * 2.0) - 1.0)) > 1.0))
                        {
                            _1091 = 1.0;
                            _1092 = true;
                        }
                        else
                        {
                            float3 _1086 = float3(_1064, _1062.y, float(TiledLightsShadeInfo._m0[_911].resIndex & 65535u));
                            _1091 = SpotTexArray.sample(SampStateTrilinearClamp, _1086.xy, uint(rint(_1086.z)), level(float((TiledLightsShadeInfo._m0[_911].resIndex >> 16u) & 255u))).x;
                            _1092 = false;
                        }
                        _1093 = _1091;
                        _1094 = _1092;
                    }
                    else
                    {
                        bool _1051;
                        if (_914 == 7)
                        {
                            float3 _1014 = abs(_988);
                            float _1015 = _1014.x;
                            float _1016 = _1014.y;
                            float _1018 = _1014.z;
                            _1051 = TiledLightsShadeInfo._m0[_911].resIndex != uint((((int(_1015 > _1016) * int(_1015 > _1018)) * int(_988.x == _1015)) + ((int(_1015 <= _1016) * int(_1016 > _1018)) * (2 + int(_988.y == _1016)))) + ((int(_1015 <= _1018) * int(_1016 <= _1018)) * (4 + int(_988.z == _1018))));
                        }
                        else
                        {
                            _1051 = false;
                        }
                        _1093 = 1.0;
                        _1094 = _1051;
                    }
                    _1095 = _1093;
                    _1096 = _1094;
                }
                else
                {
                    _1095 = 1.0;
                    _1096 = false;
                }
                float3 _2148;
                float3 _2149;
                if (!_1096)
                {
                    float _1115;
                    if (((device float*)&TiledLightsShadeInfo._m0[_911].shadowParams)[0] > 0.0)
                    {
                        uint3 _1110 = uint3(int3(int(_202), int(_209), int(TiledLightsShadeInfo._m0[_911].shadowMaskIndex)));
                        _1115 = (float4(1.0) - ShadowMaskRT.read(uint2(_1110.xy), uint(_1110.z), 0u)).x;
                    }
                    else
                    {
                        _1115 = 1.0;
                    }
                    float3 _2146;
                    float3 _2147;
                    if (_1115 > 0.0)
                    {
                        float _1125 = 1.0 - fast::clamp(dot(_988, _602.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0);
                        float _1129 = _1095 * ((_987 * _1115) * (_1125 * _1125));
                        float3 _2144;
                        float3 _2145;
                        if (_994)
                        {
                            float _1244 = float(TiledLightsShadeInfo._m0[_911].resIndex & 65535u);
                            float3 _2134;
                            float3 _2135;
                            do
                            {
                                float3 _1253 = float3(TiledLightsShadeInfo._m0[_911].projectorMatrix[0].x, TiledLightsShadeInfo._m0[_911].projectorMatrix[0].y, TiledLightsShadeInfo._m0[_911].projectorMatrix[0].z);
                                float3 _1257 = float3(TiledLightsShadeInfo._m0[_911].projectorMatrix[1].x, TiledLightsShadeInfo._m0[_911].projectorMatrix[1].y, TiledLightsShadeInfo._m0[_911].projectorMatrix[1].z);
                                float3 _1261 = float3(TiledLightsShadeInfo._m0[_911].projectorMatrix[2].x, TiledLightsShadeInfo._m0[_911].projectorMatrix[2].y, TiledLightsShadeInfo._m0[_911].projectorMatrix[2].z);
                                float3 _1265 = float3(TiledLightsShadeInfo._m0[_911].projectorMatrix[3].x, TiledLightsShadeInfo._m0[_911].projectorMatrix[3].y, TiledLightsShadeInfo._m0[_911].projectorMatrix[3].z);
                                uint _1267 = uint(TiledLightsShadeInfo._m0[_911].projectorMatrix[0].w);
                                bool _1269 = TiledLightsShadeInfo._m0[_911].projectorMatrix[1].w != 0.0;
                                bool _1271 = TiledLightsShadeInfo._m0[_911].projectorMatrix[2].w != 0.0;
                                float3 _1281 = _1253 - _358;
                                bool _1283 = dot(_1281, cross(_1257 - _1253, _1265 - _1253)) < 0.0;
                                bool _1284 = !_1269;
                                if (_1283 && _1284)
                                {
                                    _2134 = float3(0.0);
                                    _2135 = float3(0.0);
                                    break;
                                }
                                float _1288 = 1.0 - _336;
                                float _1292 = fast::clamp(dot(_311, _626), 0.0, 1.0);
                                float2 _1297 = (float2(precise::max(_1288 * _1288, 0.0199999995529651641845703125), sqrt(1.0 - _1292)) * 0.984375) + float2(0.0078125);
                                float4 _1301 = LTCTex_1.sample(SampStateTrilinearClamp, _1297, level(0.0));
                                float4 _1305 = LTCTex_2.sample(SampStateTrilinearClamp, _1297, level(0.0));
                                float3x3 _1312 = float3x3(float3(_1301.x, 0.0, _1301.z), float3(0.0, 1.0, 0.0), float3(_1301.y, 0.0, _1301.w));
                                float3 _1315 = fast::normalize(_626 - (_311 * _1292));
                                float3 _1316 = cross(_311, _1315);
                                float3 _2124;
                                float3 _2125;
                                if (_1267 == 1u)
                                {
                                    float3x3 _1814 = float3x3(_1315, _1316, _311);
                                    float3x3 _1815 = _1814 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1816 = _1281 * _1815;
                                    float3 _1817 = _1257 - _358;
                                    float3 _1818 = _1817 * _1815;
                                    float3 _1819 = _1261 - _358;
                                    float3 _1821 = _1265 - _358;
                                    float3 _1822 = _1821 * _1815;
                                    float3 _1865;
                                    if (_1271)
                                    {
                                        float3 _1825 = _1818 - _1816;
                                        float3 _1826 = _1822 - _1816;
                                        float3 _1827 = cross(_1825, _1826);
                                        float _1828 = dot(_1827, _1827);
                                        float _1829 = dot(_1827, _1816);
                                        float3 _1833 = ((_1827 * _1829) / float3(_1828)) - _1816;
                                        float _1834 = dot(_1825, _1826);
                                        float _1836 = 1.0 / dot(_1825, _1825);
                                        float3 _1839 = _1826 - ((_1825 * _1834) * _1836);
                                        float _1842 = dot(_1839, _1833) / dot(_1839, _1839);
                                        float3 _1857 = float3(float2(0.125) + (float2((dot(_1825, _1833) * _1836) - ((_1834 * _1836) * _1842), _1842) * 0.75), _1244);
                                        _1865 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _1857.xy, uint(rint(_1857.z)), level(log(2048.0 * (abs(_1829) / powr(_1828, 0.75))) * 0.91023921966552734375)).x);
                                    }
                                    else
                                    {
                                        _1865 = float3(1.0);
                                    }
                                    float3 _1866 = fast::normalize(_1816);
                                    float3 _1867 = fast::normalize(_1818);
                                    float3 _1868 = fast::normalize(_1819 * _1815);
                                    float3 _1869 = fast::normalize(_1822);
                                    float _1870 = dot(_1866, _1867);
                                    float _1871 = abs(_1870);
                                    float _1879 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1871)) * _1871)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1871) * _1871));
                                    float _1890 = dot(_1867, _1868);
                                    float _1891 = abs(_1890);
                                    float _1899 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1891)) * _1891)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1891) * _1891));
                                    float _1911 = dot(_1868, _1869);
                                    float _1912 = abs(_1911);
                                    float _1920 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1912)) * _1912)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1912) * _1912));
                                    float _1932 = dot(_1869, _1866);
                                    float _1933 = abs(_1932);
                                    float _1941 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1933)) * _1933)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1933) * _1933));
                                    float3 _1952 = (((cross(_1866, _1867) * ((_1870 > 0.0) ? _1879 : ((0.5 * rsqrt(precise::max(1.0 - (_1870 * _1870), 1.0000000116860974230803549289703e-07))) - _1879))) + (cross(_1867, _1868) * ((_1890 > 0.0) ? _1899 : ((0.5 * rsqrt(precise::max(1.0 - (_1890 * _1890), 1.0000000116860974230803549289703e-07))) - _1899)))) + (cross(_1868, _1869) * ((_1911 > 0.0) ? _1920 : ((0.5 * rsqrt(precise::max(1.0 - (_1911 * _1911), 1.0000000116860974230803549289703e-07))) - _1920)))) + (cross(_1869, _1866) * ((_1932 > 0.0) ? _1941 : ((0.5 * rsqrt(precise::max(1.0 - (_1932 * _1932), 1.0000000116860974230803549289703e-07))) - _1941)));
                                    float _1953 = length(_1952);
                                    float _1954 = _1952.z;
                                    float3x3 _1971 = _1814 * _1312;
                                    float3 _1972 = _1281 * _1971;
                                    float3 _1973 = _1817 * _1971;
                                    float3 _1975 = _1821 * _1971;
                                    float3 _2018;
                                    if (_1271)
                                    {
                                        float3 _1978 = _1973 - _1972;
                                        float3 _1979 = _1975 - _1972;
                                        float3 _1980 = cross(_1978, _1979);
                                        float _1981 = dot(_1980, _1980);
                                        float _1982 = dot(_1980, _1972);
                                        float3 _1986 = ((_1980 * _1982) / float3(_1981)) - _1972;
                                        float _1987 = dot(_1978, _1979);
                                        float _1989 = 1.0 / dot(_1978, _1978);
                                        float3 _1992 = _1979 - ((_1978 * _1987) * _1989);
                                        float _1995 = dot(_1992, _1986) / dot(_1992, _1992);
                                        float3 _2010 = float3(float2(0.125) + (float2((dot(_1978, _1986) * _1989) - ((_1987 * _1989) * _1995), _1995) * 0.75), _1244);
                                        _2018 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _2010.xy, uint(rint(_2010.z)), level(log(2048.0 * (abs(_1982) / powr(_1981, 0.75))) * 0.91023921966552734375)).x);
                                    }
                                    else
                                    {
                                        _2018 = float3(1.0);
                                    }
                                    float3 _2019 = fast::normalize(_1972);
                                    float3 _2020 = fast::normalize(_1973);
                                    float3 _2021 = fast::normalize(_1819 * _1971);
                                    float3 _2022 = fast::normalize(_1975);
                                    float _2023 = dot(_2019, _2020);
                                    float _2024 = abs(_2023);
                                    float _2032 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2024)) * _2024)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2024) * _2024));
                                    float _2043 = dot(_2020, _2021);
                                    float _2044 = abs(_2043);
                                    float _2052 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2044)) * _2044)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2044) * _2044));
                                    float _2064 = dot(_2021, _2022);
                                    float _2065 = abs(_2064);
                                    float _2073 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2065)) * _2065)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2065) * _2065));
                                    float _2085 = dot(_2022, _2019);
                                    float _2086 = abs(_2085);
                                    float _2094 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _2086)) * _2086)) / (3.41759395599365234375 + ((4.1616725921630859375 + _2086) * _2086));
                                    float3 _2105 = (((cross(_2019, _2020) * ((_2023 > 0.0) ? _2032 : ((0.5 * rsqrt(precise::max(1.0 - (_2023 * _2023), 1.0000000116860974230803549289703e-07))) - _2032))) + (cross(_2020, _2021) * ((_2043 > 0.0) ? _2052 : ((0.5 * rsqrt(precise::max(1.0 - (_2043 * _2043), 1.0000000116860974230803549289703e-07))) - _2052)))) + (cross(_2021, _2022) * ((_2064 > 0.0) ? _2073 : ((0.5 * rsqrt(precise::max(1.0 - (_2064 * _2064), 1.0000000116860974230803549289703e-07))) - _2073)))) + (cross(_2022, _2019) * ((_2085 > 0.0) ? _2094 : ((0.5 * rsqrt(precise::max(1.0 - (_2085 * _2085), 1.0000000116860974230803549289703e-07))) - _2094)));
                                    float _2106 = length(_2105);
                                    float _2107 = _2105.z;
                                    _2124 = float3(_1953 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1283 ? (-_1954) : _1954) / _1953) * 0.5) + 0.5, _1953) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1865;
                                    _2125 = float3(_2106 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1283 ? (-_2107) : _2107) / _2106) * 0.5) + 0.5, _2106) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _2018;
                                }
                                else
                                {
                                    float3 _1812;
                                    float3 _1813;
                                    if (_1267 == 2u)
                                    {
                                        float3 _1335;
                                        float3 _1337;
                                        float3 _1339;
                                        float3 _1574;
                                        do
                                        {
                                            float3x3 _1328 = float3x3(_1315, _1316, _311);
                                            float3 _1329 = _1281 * _1328;
                                            float3 _1331 = (_1257 - _358) * _1328;
                                            float3 _1333 = (_1261 - _358) * _1328;
                                            _1335 = (_1329 + _1333) * 0.5;
                                            _1337 = (_1331 - _1333) * 0.5;
                                            _1339 = (_1331 - _1329) * 0.5;
                                            float3 _1340 = _1335 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float3 _1341 = _1337 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float3 _1342 = _1339 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                            float _1344 = dot(cross(_1341, _1342), _1340);
                                            bool _1345 = _1344 < 9.9999999747524270787835121154785e-07;
                                            if (_1284 && _1345)
                                            {
                                                _1574 = float3(0.0);
                                                break;
                                            }
                                            else
                                            {
                                                if ((_1269 && _1345) && (_1344 > (-9.9999999747524270787835121154785e-07)))
                                                {
                                                    _1574 = float3(0.0);
                                                    break;
                                                }
                                            }
                                            float _1355 = dot(_1341, _1341);
                                            float _1356 = dot(_1342, _1342);
                                            float _1357 = dot(_1341, _1342);
                                            float _1359 = _1355 * _1356;
                                            float _1412;
                                            float _1413;
                                            float3 _1414;
                                            float3 _1415;
                                            if ((abs(_1357) / sqrt(_1359)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1372 = _1355 + _1356;
                                                float _1377 = 2.0 * sqrt(((-_1357) * _1357) + _1359);
                                                float _1380 = 0.5 * sqrt(_1372 - _1377);
                                                float _1383 = 0.5 * sqrt(_1372 + _1377);
                                                float _1384 = _1380 + _1383;
                                                float _1385 = _1380 - _1383;
                                                float _1386 = _1384 * _1384;
                                                float _1387 = _1385 * _1385;
                                                float3 _1406;
                                                float3 _1407;
                                                if (_1355 > _1356)
                                                {
                                                    float3 _1399 = _1341 * _1357;
                                                    _1406 = _1399 + (_1342 * (_1387 - _1355));
                                                    _1407 = _1399 + (_1342 * (_1386 - _1355));
                                                }
                                                else
                                                {
                                                    float3 _1392 = _1342 * _1357;
                                                    _1406 = _1392 + (_1341 * (_1387 - _1356));
                                                    _1407 = _1392 + (_1341 * (_1386 - _1356));
                                                }
                                                _1412 = 1.0 / _1387;
                                                _1413 = 1.0 / _1386;
                                                _1414 = fast::normalize(_1406);
                                                _1415 = fast::normalize(_1407);
                                            }
                                            else
                                            {
                                                float _1366 = 1.0 / _1355;
                                                float _1367 = 1.0 / _1356;
                                                _1412 = _1367;
                                                _1413 = _1366;
                                                _1414 = _1342 * sqrt(_1367);
                                                _1415 = _1341 * sqrt(_1366);
                                            }
                                            float3 _1416 = cross(_1415, _1414);
                                            float3 _1422;
                                            if (dot(_1340, _1416) < 0.0)
                                            {
                                                _1422 = _1416 * (-1.0);
                                            }
                                            else
                                            {
                                                _1422 = _1416;
                                            }
                                            float _1423 = dot(_1422, _1340);
                                            float _1425 = dot(_1415, _1340) / _1423;
                                            float _1427 = dot(_1414, _1340) / _1423;
                                            float _1428 = _1423 * _1423;
                                            float _1429 = _1413 * _1428;
                                            float _1430 = _1412 * _1428;
                                            float _1431 = _1429 * _1430;
                                            float _1433 = 1.0 + (_1425 * _1425);
                                            float _1434 = _1427 * _1427;
                                            float4 _1444 = float4(_1431, ((_1431 * (_1433 + _1434)) - _1429) - _1430, (1.0 - (_1429 * _1433)) - (_1430 * (1.0 + _1434)), 1.0);
                                            float2 _1446 = _1444.yz * float2(0.3333333432674407958984375);
                                            float _1448 = _1446.y;
                                            float _1449 = _1446.x;
                                            float _1450 = -_1448;
                                            float _1452 = (_1450 * _1448) + _1449;
                                            float _1453 = -_1449;
                                            float _1455 = (_1453 * _1448) + _1431;
                                            float _1458 = dot(float2(_1448, _1453), float4(_1444.x, _1446.x, _1446.y, _1444.w).xy);
                                            float _1468 = sqrt(dot(float2(4.0 * _1452, -_1455), float3(_1452, _1455, _1458).zy));
                                            float _1471 = precise::atan2(_1468, -((((-2.0) * _1448) * _1452) + _1455)) * 0.3333333432674407958984375;
                                            float _1474 = 2.0 * sqrt(-_1452);
                                            float _1476 = _1474 * cos(_1471);
                                            float _1479 = _1474 * cos(_1471 + 2.0943334102630615234375);
                                            float _1484 = (((_1476 + _1479) > (2.0 * _1448)) ? _1476 : _1479) - _1448;
                                            float _1485 = -_1431;
                                            float _1487 = 2.0 * _1449;
                                            float _1493 = precise::atan2(_1431 * _1468, -((_1485 * _1455) + (_1487 * _1458))) * 0.3333333432674407958984375;
                                            float _1496 = 2.0 * sqrt(-_1458);
                                            float _1498 = _1496 * cos(_1493);
                                            float _1501 = _1496 * cos(_1493 + 2.0943334102630615234375);
                                            float _1505 = (((_1498 + _1501) < _1487) ? _1498 : _1501) + _1449;
                                            float _1508 = ((-_1484) * _1505) - _1485;
                                            float _1516 = _1485 / _1505;
                                            float _1517 = ((_1449 * _1508) - (_1448 * (_1484 * _1485))) / ((_1450 * _1508) + (_1449 * _1505));
                                            float3 _1518 = float3(_1516, _1517, _1484);
                                            float3 _1533;
                                            if ((_1516 < _1517) && (_1516 < _1484))
                                            {
                                                _1533 = _1518.yxz;
                                            }
                                            else
                                            {
                                                float3 _1531;
                                                if ((_1484 < _1516) && (_1484 < _1517))
                                                {
                                                    _1531 = _1518.xzy;
                                                }
                                                else
                                                {
                                                    _1531 = _1518;
                                                }
                                                _1533 = _1531;
                                            }
                                            float _1548 = -_1533.y;
                                            float _1550 = sqrt(_1548 / _1533.z);
                                            float _1552 = sqrt(_1548 / _1533.x);
                                            float _1560 = (_1550 * _1552) * rsqrt((1.0 + (_1550 * _1550)) * (1.0 + (_1552 * _1552)));
                                            _1574 = float3(_1560 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1429 * _1425) / (_1429 - _1533.y), (_1430 * _1427) / (_1430 - _1533.y), 1.0) * transpose(float3x3(_1415, _1414, _1422))).z * 0.5) + 0.5, _1560) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                            break;
                                        } while(false);
                                        float3 _1811;
                                        do
                                        {
                                            float3 _1577 = _1335 * _1312;
                                            float3 _1578 = _1337 * _1312;
                                            float3 _1579 = _1339 * _1312;
                                            float _1581 = dot(cross(_1578, _1579), _1577);
                                            bool _1582 = _1581 < 9.9999999747524270787835121154785e-07;
                                            if (_1284 && _1582)
                                            {
                                                _1811 = float3(0.0);
                                                break;
                                            }
                                            else
                                            {
                                                if ((_1269 && _1582) && (_1581 > (-9.9999999747524270787835121154785e-07)))
                                                {
                                                    _1811 = float3(0.0);
                                                    break;
                                                }
                                            }
                                            float _1592 = dot(_1578, _1578);
                                            float _1593 = dot(_1579, _1579);
                                            float _1594 = dot(_1578, _1579);
                                            float _1596 = _1592 * _1593;
                                            float _1649;
                                            float _1650;
                                            float3 _1651;
                                            float3 _1652;
                                            if ((abs(_1594) / sqrt(_1596)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1609 = _1592 + _1593;
                                                float _1614 = 2.0 * sqrt(((-_1594) * _1594) + _1596);
                                                float _1617 = 0.5 * sqrt(_1609 - _1614);
                                                float _1620 = 0.5 * sqrt(_1609 + _1614);
                                                float _1621 = _1617 + _1620;
                                                float _1622 = _1617 - _1620;
                                                float _1623 = _1621 * _1621;
                                                float _1624 = _1622 * _1622;
                                                float3 _1643;
                                                float3 _1644;
                                                if (_1592 > _1593)
                                                {
                                                    float3 _1636 = _1578 * _1594;
                                                    _1643 = _1636 + (_1579 * (_1624 - _1592));
                                                    _1644 = _1636 + (_1579 * (_1623 - _1592));
                                                }
                                                else
                                                {
                                                    float3 _1629 = _1579 * _1594;
                                                    _1643 = _1629 + (_1578 * (_1624 - _1593));
                                                    _1644 = _1629 + (_1578 * (_1623 - _1593));
                                                }
                                                _1649 = 1.0 / _1624;
                                                _1650 = 1.0 / _1623;
                                                _1651 = fast::normalize(_1643);
                                                _1652 = fast::normalize(_1644);
                                            }
                                            else
                                            {
                                                float _1603 = 1.0 / _1592;
                                                float _1604 = 1.0 / _1593;
                                                _1649 = _1604;
                                                _1650 = _1603;
                                                _1651 = _1579 * sqrt(_1604);
                                                _1652 = _1578 * sqrt(_1603);
                                            }
                                            float3 _1653 = cross(_1652, _1651);
                                            float3 _1659;
                                            if (dot(_1577, _1653) < 0.0)
                                            {
                                                _1659 = _1653 * (-1.0);
                                            }
                                            else
                                            {
                                                _1659 = _1653;
                                            }
                                            float _1660 = dot(_1659, _1577);
                                            float _1662 = dot(_1652, _1577) / _1660;
                                            float _1664 = dot(_1651, _1577) / _1660;
                                            float _1665 = _1660 * _1660;
                                            float _1666 = _1650 * _1665;
                                            float _1667 = _1649 * _1665;
                                            float _1668 = _1666 * _1667;
                                            float _1670 = 1.0 + (_1662 * _1662);
                                            float _1671 = _1664 * _1664;
                                            float4 _1681 = float4(_1668, ((_1668 * (_1670 + _1671)) - _1666) - _1667, (1.0 - (_1666 * _1670)) - (_1667 * (1.0 + _1671)), 1.0);
                                            float2 _1683 = _1681.yz * float2(0.3333333432674407958984375);
                                            float _1685 = _1683.y;
                                            float _1686 = _1683.x;
                                            float _1687 = -_1685;
                                            float _1689 = (_1687 * _1685) + _1686;
                                            float _1690 = -_1686;
                                            float _1692 = (_1690 * _1685) + _1668;
                                            float _1695 = dot(float2(_1685, _1690), float4(_1681.x, _1683.x, _1683.y, _1681.w).xy);
                                            float _1705 = sqrt(dot(float2(4.0 * _1689, -_1692), float3(_1689, _1692, _1695).zy));
                                            float _1708 = precise::atan2(_1705, -((((-2.0) * _1685) * _1689) + _1692)) * 0.3333333432674407958984375;
                                            float _1711 = 2.0 * sqrt(-_1689);
                                            float _1713 = _1711 * cos(_1708);
                                            float _1716 = _1711 * cos(_1708 + 2.0943334102630615234375);
                                            float _1721 = (((_1713 + _1716) > (2.0 * _1685)) ? _1713 : _1716) - _1685;
                                            float _1722 = -_1668;
                                            float _1724 = 2.0 * _1686;
                                            float _1730 = precise::atan2(_1668 * _1705, -((_1722 * _1692) + (_1724 * _1695))) * 0.3333333432674407958984375;
                                            float _1733 = 2.0 * sqrt(-_1695);
                                            float _1735 = _1733 * cos(_1730);
                                            float _1738 = _1733 * cos(_1730 + 2.0943334102630615234375);
                                            float _1742 = (((_1735 + _1738) < _1724) ? _1735 : _1738) + _1686;
                                            float _1745 = ((-_1721) * _1742) - _1722;
                                            float _1753 = _1722 / _1742;
                                            float _1754 = ((_1686 * _1745) - (_1685 * (_1721 * _1722))) / ((_1687 * _1745) + (_1686 * _1742));
                                            float3 _1755 = float3(_1753, _1754, _1721);
                                            float3 _1770;
                                            if ((_1753 < _1754) && (_1753 < _1721))
                                            {
                                                _1770 = _1755.yxz;
                                            }
                                            else
                                            {
                                                float3 _1768;
                                                if ((_1721 < _1753) && (_1721 < _1754))
                                                {
                                                    _1768 = _1755.xzy;
                                                }
                                                else
                                                {
                                                    _1768 = _1755;
                                                }
                                                _1770 = _1768;
                                            }
                                            float _1785 = -_1770.y;
                                            float _1787 = sqrt(_1785 / _1770.z);
                                            float _1789 = sqrt(_1785 / _1770.x);
                                            float _1797 = (_1787 * _1789) * rsqrt((1.0 + (_1787 * _1787)) * (1.0 + (_1789 * _1789)));
                                            _1811 = float3(_1797 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1666 * _1662) / (_1666 - _1770.y), (_1667 * _1664) / (_1667 - _1770.y), 1.0) * transpose(float3x3(_1652, _1651, _1659))).z * 0.5) + 0.5, _1797) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                            break;
                                        } while(false);
                                        _1812 = _1574;
                                        _1813 = _1811;
                                    }
                                    else
                                    {
                                        _1812 = float3(0.0);
                                        _1813 = float3(0.0);
                                    }
                                    _2124 = _1812;
                                    _2125 = _1813;
                                }
                                _2134 = _2125 * (((_335 * fast::clamp(dot(float3((TiledLightsShadeInfo._m0[_911].projectorMatrix[0].x + TiledLightsShadeInfo._m0[_911].projectorMatrix[1].x) * 0.5, TiledLightsShadeInfo._m0[_911].projectorMatrix[0].y, (TiledLightsShadeInfo._m0[_911].projectorMatrix[0].z + TiledLightsShadeInfo._m0[_911].projectorMatrix[2].z) * 0.5) - _358, _311), 0.0, 1.0)) * _1305.x) + ((float3(1.0) - _335) * _1305.y));
                                _2135 = _2124;
                                break;
                            } while(false);
                            float3 _2137 = TiledLightsShadeInfo._m0[_911].color.xyz * _1129;
                            _2144 = _900 + ((_2137 * TiledLightsShadeInfo._m0[_911].color.w) * _2134);
                            _2145 = _902 + (_2137 * _2135);
                        }
                        else
                        {
                            float _1134 = 1.0 - precise::min(_336, 1.0);
                            float _1135 = _1134 * _1134;
                            float3 _1137 = fast::normalize(_626 + _988);
                            float _1141 = abs(dot(_311, _626));
                            float _1142 = _1141 + 9.9999997473787516355514526367188e-06;
                            float3 _1143 = float3(_990);
                            float3 _1145 = float3(fast::clamp(dot(_626, _1137), 0.0, 1.0));
                            float3 _1153 = float3(0.5 * _1135) + (((_1145 * 2.0) * _1145) * _1135);
                            float _1154 = _1153.x;
                            float3 _1155 = float3(1.0) - _1143;
                            float _1156 = _1155.x;
                            float3 _1162 = float3(1.0) - precise::max(float3(_1142), float3(0.100000001490116119384765625));
                            float _1163 = _1162.x;
                            float _1174 = 1.0 - _336;
                            float _1176 = precise::max(_1174 * _1174, 0.001000000047497451305389404296875);
                            float _1177 = _1176 * _1176;
                            float _1179 = fast::clamp(dot(_311, _1137), 0.0, 1.0);
                            float _1183 = (((_1179 * _1177) - _1179) * _1179) + 1.0;
                            float _1215 = mix(0.0, 0.5, dot(_349, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
                            float _1216 = 1.0 + _1215;
                            float _1218 = 1.0 / (_1216 * _1216);
                            float3 _1230 = TiledLightsShadeInfo._m0[_911].color.xyz * _1129;
                            _2144 = _900 + (((_1230 * TiledLightsShadeInfo._m0[_911].color.w) * (mix(_335, float3(fast::clamp(dot(_335, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(_988, _1137), 0.0, 1.0), 5.0))) * ((_1177 / (_1183 * _1183)) * (0.5 / ((_990 * sqrt((((((-9.9999997473787516355514526367188e-06) - _1141) * _1177) + _1142) * _1142) + _1177)) + (_1142 * sqrt(((((-_990) * _1177) + _990) * _990) + _1177))))))) * _990);
                            _2145 = _902 + (_1230 * select(float3((_1143 * ((mix(1.0, _1154, (((_1156 * _1156) * _1156) * _1156) * _1156) * mix(1.0, _1154, (((_1163 * _1163) * _1163) * _1163) * _1163)) * mix(1.0, 0.662251651287078857421875, _1135))).x).xxx, (_349 * fast::clamp(((-_989) + _1215) * _1218, 0.0, 1.0)) + float3(fast::clamp((_989 + _1215) * _1218, 0.0, 1.0)), bool3(_337)));
                        }
                        _2146 = _2144;
                        _2147 = _2145;
                    }
                    else
                    {
                        _2146 = _900;
                        _2147 = _902;
                    }
                    _2148 = _2146;
                    _2149 = _2147;
                }
                else
                {
                    _2148 = _900;
                    _2149 = _902;
                }
                _901 = _2148;
                _903 = _2149;
            }
            else
            {
                _901 = _900;
                _903 = _902;
            }
            _905 = _904 + 1;
            _898 = int(sTileLightIndices[min(_905, 254)]);
        }
        float4 _2154 = DiffuseRT.read(uint2(_201), 0u);
        float3 _2155 = _2154.xyz;
        float _2158 = _2154.w * 3.99609375;
        float3 _2167 = float4(_2155 * _2155, _2158).xyz * fast::clamp(1.0 - dot(_335, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0);
        float3 _2180;
        float3 _2181;
        if (_2158 > 0.0)
        {
            _2180 = _900;
            _2181 = _902 * select(float3(1.0), sqrt(_2167), bool3(floor(_2158) != 1.0));
        }
        else
        {
            _2180 = (_902 * _2167) + _900;
            _2181 = float3(0.0);
        }
        DiffuseAccUAV.write(float4(_2181, 0.0), uint2(_201));
        HDRSceneTargetUAV.write(float4(_2180, 1.0), uint2(_201));
        break;
    } while(false);
}

