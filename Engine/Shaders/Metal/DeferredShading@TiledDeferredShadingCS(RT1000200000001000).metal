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

constant int _169 = {};
constant uint _170 = {};
constant float _171 = {};
constant float3 _172 = {};
constant bool _173 = {};
constant float3 _190 = {};
constant float4 _191 = {};
constant float2 _192 = {};

kernel void TiledDeferredShadingCS(constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], const device type_StructuredBuffer_STiledLightShadeInfo& TiledLightsShadeInfo [[buffer(2)]], const device type_StructuredBuffer_STiledClipVolumeInfo& TiledClipVolumeInfo [[buffer(3)]], texture2d_array<float> SpotTexArray [[texture(0)]], texture2d_array<float> ShadowMaskRT [[texture(1)]], texture2d<float> NormalRT [[texture(2)]], texture2d<float> LTCTex_2 [[texture(3)]], texture2d<float> ClipVolumeIndexRT [[texture(4)]], texture2d<float> DirectionalOccRT [[texture(5)]], texture2d<float> SpecularRT [[texture(6)]], texturecube_array<float> SpecCubeArray [[texture(7)]], texture2d<float> CausticsRT [[texture(8)]], texture2d<float> DiffuseRT [[texture(9)]], texture2d<float> EnvBRDF [[texture(10)]], texture2d<float> LTCTex_1 [[texture(11)]], texture2d<float> DepthRT [[texture(12)]], texture2d<float> AOColorBleedRT [[texture(13)]], texturecube_array<float> DiffuseCubeArray [[texture(14)]], texture2d<float, access::write> HDRSceneTargetUAV [[texture(15)]], texture2d<float, access::write> DiffuseAccUAV [[texture(16)]], texture_buffer<uint> TileLightMask [[texture(17)]], sampler SampStateTrilinearClamp [[sampler(0)]], uint3 gl_WorkGroupID [[threadgroup_position_in_grid]], uint3 gl_LocalInvocationID [[thread_position_in_threadgroup]])
{
    threadgroup uint sTileLightCount;
    threadgroup spvUnsafeArray<uint, 255> sTileLightIndices;
    threadgroup uint sTileWithinProjection;
    threadgroup spvUnsafeArray<uint, 8> sTileLightMask;
    threadgroup spvUnsafeArray<uint, 8> sTileLightMaskCounts;
    uint _199 = (gl_LocalInvocationID.y * 8u) + gl_LocalInvocationID.x;
    uint2 _203 = (gl_WorkGroupID.xy * uint2(8u)) + gl_LocalInvocationID.xy;
    uint _204 = _203.x;
    uint _211 = _203.y;
    float2 _217 = float2((float(_204) + 0.5) * PER_BATCH.ScreenSize.z, (float(_211) + 0.5) * PER_BATCH.ScreenSize.w);
    if (_199 == 0u)
    {
        sTileLightCount = 0u;
        sTileWithinProjection = 0u;
    }
    threadgroup_barrier(mem_flags::mem_threadgroup);
    uint _227 = atomic_fetch_max_explicit((threadgroup atomic_uint*)&sTileWithinProjection, uint(all(_217 > float2(0.0)) && all(_217 < float2(1.0))), memory_order_relaxed);
    threadgroup_barrier(mem_flags::mem_threadgroup);
    uint _228 = sTileWithinProjection;
    bool _230 = (_228 == 0u) ? true : false;
    float3 _390;
    float _391;
    float _392;
    float3 _393;
    float3 _394;
    bool _395;
    float3 _396;
    float3 _397;
    float _398;
    uint _399;
    uint _400;
    int _401;
    if (_230)
    {
        _390 = _172;
        _391 = _171;
        _392 = _171;
        _393 = _172;
        _394 = _172;
        _395 = _173;
        _396 = _172;
        _397 = _172;
        _398 = _171;
        _399 = _170;
        _400 = _170;
        _401 = _169;
    }
    else
    {
        bool _246 = _199 < 8u;
        if (_246)
        {
            uint4 _251 = TileLightMask.read(uint(((uint((float(gl_WorkGroupID.y) * ceil(PER_BATCH.ScreenSize.xy * float2(0.125)).x) + float(gl_WorkGroupID.x)) * 8u) + _199)));
            uint _252 = _251.x;
            sTileLightMask[_199] = _252;
            sTileLightMaskCounts[_199] = popcount(_252);
            uint _257 = atomic_fetch_add_explicit((threadgroup atomic_uint*)&sTileLightCount, sTileLightMaskCounts[_199], memory_order_relaxed);
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        if (_246)
        {
            uint _261;
            _261 = 0u;
            for (uint _264 = 0u; _264 < _199; )
            {
                _261 += sTileLightMaskCounts[_264];
                _264++;
                continue;
            }
            int _279 = int(spvFindLSB(sTileLightMask[_199] & (~((1u << (uint(0) & 31u)) - 1u))));
            uint _281 = 0u;
            int _284 = _279;
            for (; _284 >= 0; )
            {
                sTileLightIndices[_261 + _281] = (_199 * 32u) + uint(_284);
                _281++;
                _284 = int(spvFindLSB(sTileLightMask[_199] & ((_284 < 31) ? (~((1u << (uint(_284 + 1) & 31u)) - 1u)) : 0u)));
                continue;
            }
        }
        threadgroup_barrier(mem_flags::mem_threadgroup);
        float4 _305 = DepthRT.read(uint2(_203), 0u);
        float _306 = _305.x;
        float4 _308 = NormalRT.read(uint2(_203), 0u);
        float4 _310 = SpecularRT.read(uint2(_203), 0u);
        float _312 = _308.w * 3.99609375;
        int _314 = int(floor(_312));
        float3 _318 = fast::normalize((_308.xyz * 2.0) - float3(1.0));
        float _323 = (_310.z * 2.007874011993408203125) - 1.0;
        float _326 = (_310.w * 2.007874011993408203125) - 1.0;
        float3 _327 = float3(_310.y, _323, _326);
        float3 _332;
        if (!(_314 == 0))
        {
            _332 = float3(_327.x, float2(0.0).x, float2(0.0).y);
        }
        else
        {
            _332 = _327;
        }
        float3 _337;
        _337.x = _332.x + (1.401999950408935546875 * _332.z);
        _337.y = dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), _332);
        _337.z = _332.x + (1.77199995517730712890625 * _332.y);
        float _345 = _310.x;
        bool _346 = _314 == 1;
        float3 _360;
        if (_346)
        {
            float _349 = fract(_312);
            float3 _353;
            _353.x = _349 + (1.401999950408935546875 * _326);
            _353.y = dot(float3(1.0, -0.34409999847412109375, -0.71410000324249267578125), float3(_349, _323, _326));
            _353.z = _349 + (1.77199995517730712890625 * _323);
            _360 = _353 * _353;
        }
        else
        {
            _360 = float3(0.0);
        }
        float3 _369 = float4(float2(int2(_203)) * _306, _306, 0.0) * CBPerViewGlobal.CV_ScreenToWorldBasis;
        uint _380 = uint(ClipVolumeIndexRT.read(uint2(_203), 0u).x * 255.0);
        _390 = _337 * _337;
        _391 = _345;
        _392 = 6.0 - (_345 * 6.0);
        _393 = reflect(fast::normalize(_369), _318);
        _394 = _360;
        _395 = _346;
        _396 = _318;
        _397 = _369;
        _398 = ClipVolumeIndexRT.read(uint2(_203), 0u).y;
        _399 = TiledClipVolumeInfo._m0[_380 & 63u].data;
        _400 = _380;
        _401 = int((sTileLightCount > 0u) ? sTileLightIndices[0] : 0u);
    }
    float3 _403 = select(float3(0.0), _172, bool3(_230));
    float _404 = _230 ? _171 : 0.0;
    int _405 = _230 ? _169 : 0;
    float4 _683;
    float3 _684;
    float3 _685;
    int _686;
    int _687;
    if (_230)
    {
        _683 = _191;
        _684 = _403;
        _685 = _403;
        _686 = _401;
        _687 = _405;
    }
    else
    {
        float3 _409;
        float3 _412;
        float3 _414;
        int _420;
        int _422;
        _409 = _190;
        _412 = _403;
        _414 = _403;
        _420 = _401;
        _422 = _405;
        int _423;
        float3 _410;
        float3 _413;
        float3 _415;
        float _417;
        float _419;
        float _418;
        for (float _416 = _404; uint(_422) < sTileLightCount; _423 = _422 + 1, _409 = _410, _412 = _413, _414 = _415, _416 = _417, _418 = _419, _420 = int(sTileLightIndices[min(_423, 254)]), _422 = _423)
        {
            uint _429 = uint(_420);
            if (int(TiledLightsShadeInfo._m0[_429].lightType) != 1)
            {
                break;
            }
            uint _438 = TiledLightsShadeInfo._m0[_429].stencilID & 255u;
            if (_438 == 255u)
            {
                _419 = 1.0;
            }
            else
            {
                float _463;
                bool _464;
                if ((_399 & 8u) != 0u)
                {
                    float _461;
                    bool _462;
                    if (_438 == (_399 >> 24u))
                    {
                        _461 = _398;
                        _462 = true;
                    }
                    else
                    {
                        bool _455 = _438 == ((_399 >> 16u) & 255u);
                        float _459;
                        if (_455)
                        {
                            _459 = 1.0 - _398;
                        }
                        else
                        {
                            _459 = _418;
                        }
                        _461 = _459;
                        _462 = _455 ? true : false;
                    }
                    _463 = _461;
                    _464 = _462;
                }
                else
                {
                    _463 = _418;
                    _464 = false;
                }
                float _471;
                if (_464)
                {
                    _471 = _463;
                }
                else
                {
                    _471 = float((_400 == _438) || (_400 == (TiledLightsShadeInfo._m0[_429].stencilID >> 16u)));
                }
                _419 = _471;
            }
            if ((_416 < 1.0) && (_419 > 0.0))
            {
                float3 _488 = TiledLightsShadeInfo._m0[_429].posRad.xyz - (_397 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w));
                float _492 = dot(TiledLightsShadeInfo._m0[_429].projectorMatrix[0u].xyz, _488);
                float3 _493 = _409;
                _493.x = _492;
                float _497 = dot(TiledLightsShadeInfo._m0[_429].projectorMatrix[1u].xyz, _488);
                _493.y = _497;
                float _502 = dot(TiledLightsShadeInfo._m0[_429].projectorMatrix[2u].xyz, _488);
                _493.z = _502;
                float3 _630;
                float3 _631;
                float3 _632;
                float _633;
                if (fast::max(fast::max(abs(_492), abs(_497)), abs(_502)) < 1.0)
                {
                    float3 _512 = _493 * _493;
                    float3 _513 = _512.yzx;
                    float3 _514 = _512.zxy;
                    float3 _522 = _493 * sqrt((float3(1.0) - ((_513 + _514) * 0.5)) + ((_513 * _514) * 0.3333333432674407958984375));
                    float3 _528 = _522 * 1.0;
                    float _534 = fast::clamp(fast::clamp(1.0 + dot(_528, -_528), 0.0, 1.0) / ((device float*)&TiledLightsShadeInfo._m0[_429].attenuationParams)[1], 0.0, 1.0);
                    float _554 = float(TiledLightsShadeInfo._m0[_429].resIndex & 65535u);
                    float4 _555 = float4(_396, _554);
                    float _556 = float((TiledLightsShadeInfo._m0[_429].resIndex >> 16u) & 255u);
                    float4 _558 = DiffuseCubeArray.sample(SampStateTrilinearClamp, _555.xyz, uint(rint(_555.w)), level(_556));
                    float3 _562 = float3(_558.xyz);
                    float4 _581;
                    if (_395)
                    {
                        float4 _570 = float4(-_396, _554);
                        float3 _579 = _562.xyz + (float3(DiffuseCubeArray.sample(SampStateTrilinearClamp, _570.xyz, uint(rint(_570.w)), level(_556)).xyz) * _394);
                        _581 = float4(_579.x, _579.y, _579.z, _558.w);
                    }
                    else
                    {
                        _581 = float4(_562.x, _562.y, _562.z, _558.w);
                    }
                    float _584 = ((1.0 - _416) * (((_534 * _534) * (3.0 - (2.0 * _534))) * ((device float*)&TiledLightsShadeInfo._m0[_429].attenuationParams)[0])) * _419;
                    float3 _587 = TiledLightsShadeInfo._m0[_429].color.xyz * _584;
                    float3 _596 = fast::normalize(_393);
                    float3 _602 = select((_488 + TiledLightsShadeInfo._m0[_429].shadowMatrix[0u].xyz) / _596, (_488 + TiledLightsShadeInfo._m0[_429].shadowMatrix[1u].xyz) / _596, _596 > float3(0.0));
                    float4 _615 = float4((-_488) + (_596 * fast::min(fast::min(_602.x, _602.y), _602.z)), _554);
                    _630 = _522;
                    _631 = _412 + ((float3(SpecCubeArray.sample(SampStateTrilinearClamp, _615.xyz, uint(rint(_615.w)), level(fast::max(_392, float((TiledLightsShadeInfo._m0[_429].resIndex >> 24u) & 255u)))).xyz).xyz * _587) * TiledLightsShadeInfo._m0[_429].color.w);
                    _632 = _414 + (_581.xyz * _587);
                    _633 = _416 + _584;
                }
                else
                {
                    _630 = _493;
                    _631 = _412;
                    _632 = _414;
                    _633 = _416;
                }
                _410 = _630;
                _413 = _631;
                _415 = _632;
                _417 = _633;
            }
            else
            {
                _410 = _409;
                _413 = _412;
                _415 = _414;
                _417 = _416;
            }
        }
        float4 _638 = DirectionalOccRT.read(uint2(_203), 0u);
        float3 _641 = (_638.xyz * 2.0) - float3(1.0);
        float _643 = _638.w;
        float _649 = fast::clamp(1.0 - (_643 * PER_BATCH.SSDOParams.y), 0.0, 1.0);
        float3 _658 = float3(AOColorBleedRT.sample(SampStateTrilinearClamp, _217, level(0.0)).xyz);
        float _674 = fast::clamp(1.0 - (_643 * PER_BATCH.SSDOParams.z), 0.0, 1.0);
        float _676 = fast::max(_674 * _674, 0.300000011920928955078125);
        _683 = float4(_641.x, _641.y, _641.z, _638.w);
        _684 = _412 * fast::clamp((powr(dot(-fast::normalize(_397), _396) + _676, _391) - 1.0) + _676, 0.0, 1.0);
        _685 = _414 * powr(float3(_649 * _649), float3(1.0) - fast::min(((_658 * _658) * _658) * 3.0, float3(0.699999988079071044921875)));
        _686 = _420;
        _687 = _422;
    }
    int _951;
    float3 _952;
    float3 _953;
    int _954;
    if (_230)
    {
        _951 = _686;
        _952 = _684;
        _953 = _685;
        _954 = _687;
    }
    else
    {
        float3 _691;
        float3 _694;
        int _698;
        int _700;
        _691 = _684;
        _694 = _685;
        _698 = _686;
        _700 = _687;
        int _701;
        float3 _692;
        float3 _695;
        float _697;
        float _696;
        for (; uint(_700) < sTileLightCount; _701 = _700 + 1, _691 = _692, _694 = _695, _696 = _697, _698 = int(sTileLightIndices[min(_701, 254)]), _700 = _701)
        {
            uint _707 = uint(_698);
            int _710 = int(TiledLightsShadeInfo._m0[_707].lightType);
            if (_710 != 4)
            {
                break;
            }
            uint _716 = TiledLightsShadeInfo._m0[_707].stencilID & 255u;
            if (_716 == 255u)
            {
                _697 = 1.0;
            }
            else
            {
                float _741;
                bool _742;
                if ((_399 & 8u) != 0u)
                {
                    float _739;
                    bool _740;
                    if (_716 == (_399 >> 24u))
                    {
                        _739 = _398;
                        _740 = true;
                    }
                    else
                    {
                        bool _733 = _716 == ((_399 >> 16u) & 255u);
                        float _737;
                        if (_733)
                        {
                            _737 = 1.0 - _398;
                        }
                        else
                        {
                            _737 = _696;
                        }
                        _739 = _737;
                        _740 = _733 ? true : false;
                    }
                    _741 = _739;
                    _742 = _740;
                }
                else
                {
                    _741 = _696;
                    _742 = false;
                }
                float _749;
                if (_742)
                {
                    _749 = _741;
                }
                else
                {
                    _749 = float((_400 == _716) || (_400 == (TiledLightsShadeInfo._m0[_707].stencilID >> 16u)));
                }
                _697 = _749;
            }
            if (!(_697 == 0.0))
            {
                float3 _764 = _397 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
                float3 _765 = TiledLightsShadeInfo._m0[_707].posRad.xyz - _764;
                float _902;
                float _903;
                float _904;
                float _905;
                float3 _906;
                if (_710 == 4)
                {
                    float3 _778 = (TiledLightsShadeInfo._m0[_707].projectorMatrix[0].xyz * dot(TiledLightsShadeInfo._m0[_707].projectorMatrix[0].xyz, _765)) - _765;
                    float2 _789 = fast::clamp(float2(dot(_778, TiledLightsShadeInfo._m0[_707].projectorMatrix[1].xyz), dot(_778, TiledLightsShadeInfo._m0[_707].projectorMatrix[2].xyz)), -TiledLightsShadeInfo._m0[_707].projectorMatrix[3].xy, TiledLightsShadeInfo._m0[_707].projectorMatrix[3].xy);
                    float3 _795 = _765 + ((TiledLightsShadeInfo._m0[_707].projectorMatrix[1].xyz * _789.x) + (TiledLightsShadeInfo._m0[_707].projectorMatrix[2].xyz * _789.y));
                    float3 _797 = _795 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_707].posRad)[3]);
                    float3 _802 = fast::normalize(_795);
                    float _807 = dot(-_802, TiledLightsShadeInfo._m0[_707].projectorMatrix[0u].xyz);
                    float _816 = fast::clamp(1.0 + dot(_797, -_797), 0.0, 1.0) * (1.0 - powr(fast::clamp(((device float*)&TiledLightsShadeInfo._m0[_707].projectorMatrix[3u])[3] / (_807 + 9.9999999747524270787835121154785e-07), 0.0, 1.0), ((device float*)&TiledLightsShadeInfo._m0[_707].posRad)[3]));
                    _902 = 1.0;
                    _903 = _816 * _816;
                    _904 = _807;
                    _905 = fast::clamp(dot(_396, _802), 0.0, 1.0) * fast::clamp(_807, 0.0, 1.0);
                    _906 = _802;
                }
                else
                {
                    float _848;
                    if (((device float*)&TiledLightsShadeInfo._m0[_707].attenuationParams)[0] > 0.0)
                    {
                        float _829 = length(_765);
                        float _834 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_707].posRad)[3] - _829) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_707].posRad)[3]), 0.0, 1.0);
                        float _838 = 1.0 + (fast::max(_829 - ((device float*)&TiledLightsShadeInfo._m0[_707].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_707].attenuationParams)[0]);
                        _848 = (_834 * _834) / (_838 * _838);
                    }
                    else
                    {
                        float3 _843 = _765 * (1.0 / ((device float*)&TiledLightsShadeInfo._m0[_707].posRad)[3]);
                        _848 = fast::clamp(1.0 + dot(_843, -_843), 0.0, 1.0);
                    }
                    float3 _849 = fast::normalize(_765);
                    float _900;
                    float _901;
                    if (_710 == 3)
                    {
                        float _898;
                        if (_848 > 0.0)
                        {
                            float4 _865 = float4(_764, 1.0) * TiledLightsShadeInfo._m0[_707].projectorMatrix;
                            float _866 = _865.w;
                            float2 _869 = _865.xy / float2(_866);
                            float _871 = _869.x;
                            float _897;
                            if ((_866 > 0.0) && (fast::max(abs((_871 * 2.0) - 1.0), abs((_869.y * 2.0) - 1.0)) < 1.0))
                            {
                                float3 _892 = float3(_871, _869.y, float(TiledLightsShadeInfo._m0[_707].resIndex & 65535u));
                                _897 = SpotTexArray.sample(SampStateTrilinearClamp, _892.xy, uint(rint(_892.z)), level(float((TiledLightsShadeInfo._m0[_707].resIndex >> 16u) & 255u))).x;
                            }
                            else
                            {
                                _897 = 0.0;
                            }
                            _898 = _897;
                        }
                        else
                        {
                            _898 = 0.0;
                        }
                        _900 = _898;
                        _901 = _848;
                    }
                    else
                    {
                        _900 = 1.0;
                        _901 = _848 * _848;
                    }
                    _902 = _900;
                    _903 = _901;
                    _904 = 1.0;
                    _905 = fast::clamp(dot(_396, _849), 0.0, 1.0);
                    _906 = _849;
                }
                float3 _929 = mix(float3(1.0), TiledLightsShadeInfo._m0[_707].color.xyz, select(fast::clamp(float3(_904), float3(0.0), float3(1.0)), float3(_905) * (0.300000011920928955078125 + (0.699999988079071044921875 * (1.0 - fast::clamp(dot(_906, _683.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0)))), TiledLightsShadeInfo._m0[_707].color.xyz > float3(1.0)) * ((_903 * _697) * _902));
                _692 = _691 * _929;
                _695 = _694 * _929;
            }
            else
            {
                _692 = _691;
                _695 = _694;
            }
        }
        float4 _942 = EnvBRDF.sample(SampStateTrilinearClamp, float2(dot(-fast::normalize(_397), _396), _391), level(0.0));
        _951 = _698;
        _952 = _691 * mix(_942.xxx, _942.yyy, _390);
        _953 = _694 + CausticsRT.read(uint2(_203), 0u).xyz;
        _954 = _700;
    }
    if (!_230)
    {
        float3 _958;
        float3 _961;
        float3 _967;
        float3 _969;
        _958 = _172;
        _961 = _172;
        _967 = _952;
        _969 = _953;
        int _972;
        float3 _959;
        float3 _962;
        float _964;
        float3 _968;
        float3 _970;
        float _963;
        for (int _965 = _951, _971 = _954; uint(_971) < sTileLightCount; _972 = _971 + 1, _958 = _959, _961 = _962, _963 = _964, _965 = int(sTileLightIndices[min(_972, 254)]), _967 = _968, _969 = _970, _971 = _972)
        {
            uint _978 = uint(_965);
            int _981 = int(TiledLightsShadeInfo._m0[_978].lightType);
            float3 _993 = _397 + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
            float3 _994 = TiledLightsShadeInfo._m0[_978].posRad.xyz - _993;
            float _1063;
            float3 _1064;
            if (_981 == 9)
            {
                _964 = _963;
                _1063 = float((TiledClipVolumeInfo._m0[_400].data & 4u) != 0u);
                _1064 = PER_BATCH.SunDir.xyz;
            }
            else
            {
                uint _1011 = TiledLightsShadeInfo._m0[_978].stencilID & 255u;
                float _1045;
                if (_1011 == 255u)
                {
                    _1045 = 1.0;
                }
                else
                {
                    float _1036;
                    bool _1037;
                    if ((_399 & 8u) != 0u)
                    {
                        float _1034;
                        bool _1035;
                        if (_1011 == (_399 >> 24u))
                        {
                            _1034 = _398;
                            _1035 = true;
                        }
                        else
                        {
                            bool _1028 = _1011 == ((_399 >> 16u) & 255u);
                            float _1032;
                            if (_1028)
                            {
                                _1032 = 1.0 - _398;
                            }
                            else
                            {
                                _1032 = _963;
                            }
                            _1034 = _1032;
                            _1035 = _1028 ? true : false;
                        }
                        _1036 = _1034;
                        _1037 = _1035;
                    }
                    else
                    {
                        _1036 = _963;
                        _1037 = false;
                    }
                    float _1044;
                    if (_1037)
                    {
                        _1044 = _1036;
                    }
                    else
                    {
                        _1044 = float((_400 == _1011) || (_400 == (TiledLightsShadeInfo._m0[_978].stencilID >> 16u)));
                    }
                    _1045 = _1044;
                }
                float _1046 = length(_994);
                float _1053 = fast::clamp((((device float*)&TiledLightsShadeInfo._m0[_978].posRad)[3] - _1046) * (5.0 / ((device float*)&TiledLightsShadeInfo._m0[_978].posRad)[3]), 0.0, 1.0);
                float _1057 = 1.0 + (fast::max(_1046 - ((device float*)&TiledLightsShadeInfo._m0[_978].attenuationParams)[0], 0.0) / ((device float*)&TiledLightsShadeInfo._m0[_978].attenuationParams)[0]);
                _964 = _1045;
                _1063 = ((_1053 * _1053) / (_1057 * _1057)) * _1045;
                _1064 = fast::normalize(_994);
            }
            float _1065 = dot(_396, _1064);
            float _1066 = fast::clamp(_1065, 0.0, 1.0);
            float _1068 = _1066 * fast::clamp(1.0, 0.0, 1.0);
            bool _1072 = _981 == 8;
            if ((_1063 > 0.0) && (((_1068 > 0.0) || _395) || _1072))
            {
                float _1174;
                bool _1175;
                if (_981 != 9)
                {
                    float _1172;
                    bool _1173;
                    if (_981 == 6)
                    {
                        float4 _1093 = float4(_993, 1.0) * TiledLightsShadeInfo._m0[_978].projectorMatrix;
                        float _1094 = _1093.w;
                        float2 _1097 = _1093.xy / float2(_1094);
                        float _1099 = _1097.x;
                        bool _1109 = (_1094 < 0.0) || (fast::max(abs((_1099 * 2.0) - 1.0), abs((_1097.y * 2.0) - 1.0)) > 1.0);
                        float _1126;
                        if (_1109)
                        {
                            _1126 = 1.0;
                        }
                        else
                        {
                            float3 _1121 = float3(_1099, _1097.y, float(TiledLightsShadeInfo._m0[_978].resIndex & 65535u));
                            _1126 = SpotTexArray.sample(SampStateTrilinearClamp, _1121.xy, uint(rint(_1121.z)), level(float((TiledLightsShadeInfo._m0[_978].resIndex >> 16u) & 255u))).x;
                        }
                        _1172 = _1126;
                        _1173 = _1109 ? true : false;
                    }
                    else
                    {
                        bool _1171;
                        if (_981 == 7)
                        {
                            float3 _1133 = abs(_1064);
                            float _1134 = _1133.x;
                            float _1135 = _1133.y;
                            float _1137 = _1133.z;
                            _1171 = TiledLightsShadeInfo._m0[_978].resIndex != uint((((int(_1134 > _1135) * int(_1134 > _1137)) * (0 + int(_1064.x == _1134))) + ((int(_1134 <= _1135) * int(_1135 > _1137)) * (2 + int(_1064.y == _1135)))) + ((int(_1134 <= _1137) * int(_1135 <= _1137)) * (4 + int(_1064.z == _1137))));
                        }
                        else
                        {
                            _1171 = false;
                        }
                        _1172 = 1.0;
                        _1173 = _1171;
                    }
                    _1174 = _1172;
                    _1175 = _1173;
                }
                else
                {
                    _1174 = 1.0;
                    _1175 = false;
                }
                float3 _2240;
                float3 _2241;
                float3 _2242;
                float3 _2243;
                if (!_1175)
                {
                    float _1194;
                    if (((device float*)&TiledLightsShadeInfo._m0[_978].shadowParams)[0] > 0.0)
                    {
                        uint3 _1189 = uint3(int3(int(_204), int(_211), int(TiledLightsShadeInfo._m0[_978].shadowMaskIndex)));
                        _1194 = (float4(1.0) - ShadowMaskRT.read(uint2(_1189.xy), uint(_1189.z), 0u)).x;
                    }
                    else
                    {
                        _1194 = 1.0;
                    }
                    float3 _2236;
                    float3 _2237;
                    float3 _2238;
                    float3 _2239;
                    if (_1194 > 0.0)
                    {
                        float _1205 = 1.0 - fast::clamp(dot(_1064, _683.xyz) * PER_BATCH.SSDOParams.x, 0.0, 1.0);
                        float _1209 = _1174 * ((_1063 * _1194) * (_1205 * _1205));
                        float3 _2232;
                        float3 _2233;
                        float3 _2234;
                        float3 _2235;
                        if (_1072)
                        {
                            float3 _1217 = -fast::normalize(_397);
                            float _1218 = float(TiledLightsShadeInfo._m0[_978].resIndex & 65535u);
                            float3 _1225 = float3(TiledLightsShadeInfo._m0[_978].projectorMatrix[0].x, TiledLightsShadeInfo._m0[_978].projectorMatrix[0].y, TiledLightsShadeInfo._m0[_978].projectorMatrix[0].z);
                            float3 _1229 = float3(TiledLightsShadeInfo._m0[_978].projectorMatrix[1].x, TiledLightsShadeInfo._m0[_978].projectorMatrix[1].y, TiledLightsShadeInfo._m0[_978].projectorMatrix[1].z);
                            float3 _1233 = float3(TiledLightsShadeInfo._m0[_978].projectorMatrix[2].x, TiledLightsShadeInfo._m0[_978].projectorMatrix[2].y, TiledLightsShadeInfo._m0[_978].projectorMatrix[2].z);
                            float3 _1237 = float3(TiledLightsShadeInfo._m0[_978].projectorMatrix[3].x, TiledLightsShadeInfo._m0[_978].projectorMatrix[3].y, TiledLightsShadeInfo._m0[_978].projectorMatrix[3].z);
                            uint _1239 = uint(TiledLightsShadeInfo._m0[_978].projectorMatrix[0].w);
                            bool _1241 = TiledLightsShadeInfo._m0[_978].projectorMatrix[1].w != 0.0;
                            bool _1243 = TiledLightsShadeInfo._m0[_978].projectorMatrix[2].w != 0.0;
                            float3 _1253 = _1225 - _397;
                            bool _1255 = dot(_1253, cross(_1229 - _1225, _1237 - _1225)) < 0.0;
                            bool _1256 = !_1241;
                            float3 _2110;
                            float3 _2111;
                            float3 _2112;
                            float3 _2113;
                            if ((_1255 && _1256) ? true : false)
                            {
                                _2110 = _958;
                                _2111 = _961;
                                _2112 = float3(0.0);
                                _2113 = float3(0.0);
                            }
                            else
                            {
                                float _1261 = 1.0 - _391;
                                float _1265 = fast::clamp(dot(_396, _1217), 0.0, 1.0);
                                float2 _1270 = (float2(fast::max(_1261 * _1261, 0.0199999995529651641845703125), sqrt(1.0 - _1265)) * 0.984375) + float2(0.0078125);
                                float4 _1274 = LTCTex_1.sample(SampStateTrilinearClamp, _1270, level(0.0));
                                float4 _1277 = LTCTex_2.sample(SampStateTrilinearClamp, _1270, level(0.0));
                                float3x3 _1284 = float3x3(float3(_1274.x, 0.0, _1274.z), float3(0.0, 1.0, 0.0), float3(_1274.y, 0.0, _1274.w));
                                float3 _1287 = fast::normalize(_1217 - (_396 * _1265));
                                float3 _1288 = cross(_396, _1287);
                                float3 _2098;
                                float3 _2099;
                                float3 _2100;
                                float3 _2101;
                                if (_1239 == 1u)
                                {
                                    float3x3 _1295 = float3x3(_1287, _1288, _396);
                                    float3x3 _1296 = _1295 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                    float3 _1297 = _1253 * _1296;
                                    float3 _1298 = _1229 - _397;
                                    float3 _1299 = _1298 * _1296;
                                    float3 _1300 = _1233 - _397;
                                    float3 _1302 = _1237 - _397;
                                    float3 _1303 = _1302 * _1296;
                                    float3 _1347;
                                    if (_1243)
                                    {
                                        float3 _1306 = _1299 - _1297;
                                        float3 _1307 = _1303 - _1297;
                                        float3 _1308 = cross(_1306, _1307);
                                        float _1309 = dot(_1308, _1308);
                                        float _1310 = dot(_1308, _1297);
                                        float3 _1314 = ((_1308 * _1310) / float3(_1309)) - _1297;
                                        float _1315 = dot(_1306, _1307);
                                        float _1317 = 1.0 / dot(_1306, _1306);
                                        float3 _1320 = _1307 - ((_1306 * _1315) * _1317);
                                        float _1323 = dot(_1320, _1314) / dot(_1320, _1320);
                                        float2 _1324;
                                        _1324.y = _1323;
                                        _1324.x = (dot(_1306, _1314) * _1317) - ((_1315 * _1317) * _1323);
                                        float3 _1338 = float3(float2(0.125) + (_1324 * 0.75), _1218);
                                        _1347 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _1338.xy, uint(rint(_1338.z)), level(log(2048.0 * (abs(_1310) / powr(_1309, 0.75))) / log(3.0))).x);
                                    }
                                    else
                                    {
                                        _1347 = float3(1.0);
                                    }
                                    float3 _1348 = fast::normalize(_1297);
                                    float3 _1349 = fast::normalize(_1299);
                                    float3 _1350 = fast::normalize(_1300 * _1296);
                                    float3 _1351 = fast::normalize(_1303);
                                    float _1352 = dot(_1348, _1349);
                                    float _1353 = abs(_1352);
                                    float _1361 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1353)) * _1353)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1353) * _1353));
                                    float _1372 = dot(_1349, _1350);
                                    float _1373 = abs(_1372);
                                    float _1381 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1373)) * _1373)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1373) * _1373));
                                    float _1393 = dot(_1350, _1351);
                                    float _1394 = abs(_1393);
                                    float _1402 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1394)) * _1394)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1394) * _1394));
                                    float _1414 = dot(_1351, _1348);
                                    float _1415 = abs(_1414);
                                    float _1423 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1415)) * _1415)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1415) * _1415));
                                    float3 _1434 = (((cross(_1348, _1349) * ((_1352 > 0.0) ? _1361 : ((0.5 * rsqrt(fast::max(1.0 - (_1352 * _1352), 1.0000000116860974230803549289703e-07))) - _1361))) + (cross(_1349, _1350) * ((_1372 > 0.0) ? _1381 : ((0.5 * rsqrt(fast::max(1.0 - (_1372 * _1372), 1.0000000116860974230803549289703e-07))) - _1381)))) + (cross(_1350, _1351) * ((_1393 > 0.0) ? _1402 : ((0.5 * rsqrt(fast::max(1.0 - (_1393 * _1393), 1.0000000116860974230803549289703e-07))) - _1402)))) + (cross(_1351, _1348) * ((_1414 > 0.0) ? _1423 : ((0.5 * rsqrt(fast::max(1.0 - (_1414 * _1414), 1.0000000116860974230803549289703e-07))) - _1423)));
                                    float _1435 = length(_1434);
                                    float _1436 = _1434.z;
                                    float3x3 _1451 = _1295 * _1284;
                                    float3 _1452 = _1253 * _1451;
                                    float3 _1453 = _1298 * _1451;
                                    float3 _1455 = _1302 * _1451;
                                    float3 _1499;
                                    if (_1243)
                                    {
                                        float3 _1458 = _1453 - _1452;
                                        float3 _1459 = _1455 - _1452;
                                        float3 _1460 = cross(_1458, _1459);
                                        float _1461 = dot(_1460, _1460);
                                        float _1462 = dot(_1460, _1452);
                                        float3 _1466 = ((_1460 * _1462) / float3(_1461)) - _1452;
                                        float _1467 = dot(_1458, _1459);
                                        float _1469 = 1.0 / dot(_1458, _1458);
                                        float3 _1472 = _1459 - ((_1458 * _1467) * _1469);
                                        float _1475 = dot(_1472, _1466) / dot(_1472, _1472);
                                        float2 _1476;
                                        _1476.y = _1475;
                                        _1476.x = (dot(_1458, _1466) * _1469) - ((_1467 * _1469) * _1475);
                                        float3 _1490 = float3(float2(0.125) + (_1476 * 0.75), _1218);
                                        _1499 = float3(SpotTexArray.sample(SampStateTrilinearClamp, _1490.xy, uint(rint(_1490.z)), level(log(2048.0 * (abs(_1462) / powr(_1461, 0.75))) / log(3.0))).x);
                                    }
                                    else
                                    {
                                        _1499 = float3(1.0);
                                    }
                                    float3 _1500 = fast::normalize(_1452);
                                    float3 _1501 = fast::normalize(_1453);
                                    float3 _1502 = fast::normalize(_1300 * _1451);
                                    float3 _1503 = fast::normalize(_1455);
                                    float _1504 = dot(_1500, _1501);
                                    float _1505 = abs(_1504);
                                    float _1513 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1505)) * _1505)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1505) * _1505));
                                    float _1524 = dot(_1501, _1502);
                                    float _1525 = abs(_1524);
                                    float _1533 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1525)) * _1525)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1525) * _1525));
                                    float _1545 = dot(_1502, _1503);
                                    float _1546 = abs(_1545);
                                    float _1554 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1546)) * _1546)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1546) * _1546));
                                    float _1566 = dot(_1503, _1500);
                                    float _1567 = abs(_1566);
                                    float _1575 = (0.8543984889984130859375 + ((0.4965155124664306640625 + (0.01452060043811798095703125 * _1567)) * _1567)) / (3.41759395599365234375 + ((4.1616725921630859375 + _1567) * _1567));
                                    float3 _1586 = (((cross(_1500, _1501) * ((_1504 > 0.0) ? _1513 : ((0.5 * rsqrt(fast::max(1.0 - (_1504 * _1504), 1.0000000116860974230803549289703e-07))) - _1513))) + (cross(_1501, _1502) * ((_1524 > 0.0) ? _1533 : ((0.5 * rsqrt(fast::max(1.0 - (_1524 * _1524), 1.0000000116860974230803549289703e-07))) - _1533)))) + (cross(_1502, _1503) * ((_1545 > 0.0) ? _1554 : ((0.5 * rsqrt(fast::max(1.0 - (_1545 * _1545), 1.0000000116860974230803549289703e-07))) - _1554)))) + (cross(_1503, _1500) * ((_1566 > 0.0) ? _1575 : ((0.5 * rsqrt(fast::max(1.0 - (_1566 * _1566), 1.0000000116860974230803549289703e-07))) - _1575)));
                                    float _1587 = length(_1586);
                                    _2098 = _958;
                                    _2099 = _961;
                                    _2100 = float3(_1435 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1255 ? (-_1436) : _1436) / _1435) * 0.5) + 0.5, _1435) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1347;
                                    _2101 = float3(_1587 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((((_1255 ? (-_1586.z) : _1586.z) / _1587) * 0.5) + 0.5, _1587) * 0.984375) + float2(0.0078125)), level(0.0)).w) * _1499;
                                }
                                else
                                {
                                    float3 _2094;
                                    float3 _2095;
                                    float3 _2096;
                                    float3 _2097;
                                    if (_1239 == 2u)
                                    {
                                        float3x3 _1606 = float3x3(_1287, _1288, _396);
                                        float3 _1607 = _1253 * _1606;
                                        float3 _1609 = (_1229 - _397) * _1606;
                                        float3 _1611 = (_1233 - _397) * _1606;
                                        float3 _1613 = (_1607 + _1611) * 0.5;
                                        float3 _1615 = (_1609 - _1611) * 0.5;
                                        float3 _1617 = (_1609 - _1607) * 0.5;
                                        float3 _1618 = _1613 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1619 = _1615 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float3 _1620 = _1617 * float3x3(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0));
                                        float _1622 = dot(cross(_1619, _1620), _1618);
                                        bool _1623 = _1622 < 9.9999999747524270787835121154785e-07;
                                        float3 _1634;
                                        bool _1635;
                                        if (_1256 && _1623)
                                        {
                                            _1634 = float3(0.0);
                                            _1635 = true;
                                        }
                                        else
                                        {
                                            bool _1630 = (_1241 && _1623) && (_1622 > (-9.9999999747524270787835121154785e-07));
                                            _1634 = select(_961, float3(0.0), bool3(_1630));
                                            _1635 = _1630 ? true : false;
                                        }
                                        float3 _1855;
                                        if (_1635)
                                        {
                                            _1855 = _1634;
                                        }
                                        else
                                        {
                                            float _1638 = dot(_1619, _1619);
                                            float _1639 = dot(_1620, _1620);
                                            float _1640 = dot(_1619, _1620);
                                            float _1642 = _1638 * _1639;
                                            float _1695;
                                            float _1696;
                                            float3 _1697;
                                            float3 _1698;
                                            if ((abs(_1640) / sqrt(_1642)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1649 = _1638 + _1639;
                                                float _1654 = 2.0 * sqrt(((-_1640) * _1640) + _1642);
                                                float _1657 = 0.5 * sqrt(_1649 - _1654);
                                                float _1660 = 0.5 * sqrt(_1649 + _1654);
                                                float _1661 = _1657 + _1660;
                                                float _1662 = _1657 - _1660;
                                                float _1663 = _1661 * _1661;
                                                float _1664 = _1662 * _1662;
                                                float3 _1683;
                                                float3 _1684;
                                                if (_1638 > _1639)
                                                {
                                                    float3 _1669 = _1619 * _1640;
                                                    _1683 = _1669 + (_1620 * (_1664 - _1638));
                                                    _1684 = _1669 + (_1620 * (_1663 - _1638));
                                                }
                                                else
                                                {
                                                    float3 _1676 = _1620 * _1640;
                                                    _1683 = _1676 + (_1619 * (_1664 - _1639));
                                                    _1684 = _1676 + (_1619 * (_1663 - _1639));
                                                }
                                                _1695 = 1.0 / _1664;
                                                _1696 = 1.0 / _1663;
                                                _1697 = fast::normalize(_1683);
                                                _1698 = fast::normalize(_1684);
                                            }
                                            else
                                            {
                                                float _1689 = 1.0 / _1638;
                                                float _1690 = 1.0 / _1639;
                                                _1695 = _1690;
                                                _1696 = _1689;
                                                _1697 = _1620 * sqrt(_1690);
                                                _1698 = _1619 * sqrt(_1689);
                                            }
                                            float3 _1699 = cross(_1698, _1697);
                                            float3 _1705;
                                            if (dot(_1618, _1699) < 0.0)
                                            {
                                                _1705 = _1699 * (-1.0);
                                            }
                                            else
                                            {
                                                _1705 = _1699;
                                            }
                                            float _1706 = dot(_1705, _1618);
                                            float _1708 = dot(_1698, _1618) / _1706;
                                            float _1710 = dot(_1697, _1618) / _1706;
                                            float _1711 = _1706 * _1706;
                                            float _1712 = _1696 * _1711;
                                            float _1713 = _1695 * _1711;
                                            float _1714 = _1712 * _1713;
                                            float _1716 = 1.0 + (_1708 * _1708);
                                            float _1717 = _1710 * _1710;
                                            float4 _1727 = float4(_1714, ((_1714 * (_1716 + _1717)) - _1712) - _1713, (1.0 - (_1712 * _1716)) - (_1713 * (1.0 + _1717)), 1.0);
                                            float2 _1729 = _1727.yz * float2(0.3333333432674407958984375);
                                            float _1731 = _1729.y;
                                            float _1732 = _1729.x;
                                            float _1733 = -_1731;
                                            float _1735 = (_1733 * _1731) + _1732;
                                            float _1736 = -_1732;
                                            float _1738 = (_1736 * _1731) + _1714;
                                            float _1741 = dot(float2(_1731, _1736), float4(_1727.x, _1729.x, _1729.y, _1727.w).xy);
                                            float _1751 = sqrt(dot(float2(4.0 * _1735, -_1738), float3(_1735, _1738, _1741).zy));
                                            float _1754 = precise::atan2(_1751, -((((-2.0) * _1731) * _1735) + _1738)) * 0.3333333432674407958984375;
                                            float _1757 = 2.0 * sqrt(-_1735);
                                            float _1759 = _1757 * cos(_1754);
                                            float _1762 = _1757 * cos(_1754 + 2.0943334102630615234375);
                                            float _1767 = (((_1759 + _1762) > (2.0 * _1731)) ? _1759 : _1762) - _1731;
                                            float _1768 = -_1714;
                                            float _1770 = 2.0 * _1732;
                                            float _1776 = precise::atan2(_1714 * _1751, -((_1768 * _1738) + (_1770 * _1741))) * 0.3333333432674407958984375;
                                            float _1779 = 2.0 * sqrt(-_1741);
                                            float _1781 = _1779 * cos(_1776);
                                            float _1784 = _1779 * cos(_1776 + 2.0943334102630615234375);
                                            float _1788 = (((_1781 + _1784) < _1770) ? _1781 : _1784) + _1732;
                                            float _1791 = ((-_1767) * _1788) - _1768;
                                            float _1799 = _1768 / _1788;
                                            float _1800 = ((_1732 * _1791) - (_1731 * (_1767 * _1768))) / ((_1733 * _1791) + (_1732 * _1788));
                                            float3 _1801 = float3(_1799, _1800, _1767);
                                            float3 _1816;
                                            if ((_1799 < _1800) && (_1799 < _1767))
                                            {
                                                _1816 = _1801.yxz;
                                            }
                                            else
                                            {
                                                float3 _1815;
                                                if ((_1767 < _1799) && (_1767 < _1800))
                                                {
                                                    _1815 = _1801.xzy;
                                                }
                                                else
                                                {
                                                    _1815 = _1801;
                                                }
                                                _1816 = _1815;
                                            }
                                            float _1831 = -_1816.y;
                                            float _1833 = sqrt(_1831 / _1816.z);
                                            float _1835 = sqrt(_1831 / _1816.x);
                                            float _1843 = (_1833 * _1835) * rsqrt((1.0 + (_1833 * _1833)) * (1.0 + (_1835 * _1835)));
                                            _1855 = float3(_1843 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1712 * _1708) / (_1712 - _1816.y), (_1713 * _1710) / (_1713 - _1816.y), 1.0) * transpose(float3x3(_1698, _1697, _1705))).z * 0.5) + 0.5, _1843) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        }
                                        float3 _1856 = _1613 * _1284;
                                        float3 _1857 = _1615 * _1284;
                                        float3 _1858 = _1617 * _1284;
                                        float _1860 = dot(cross(_1857, _1858), _1856);
                                        bool _1861 = _1860 < 9.9999999747524270787835121154785e-07;
                                        float3 _1872;
                                        bool _1873;
                                        if (_1256 && _1861)
                                        {
                                            _1872 = float3(0.0);
                                            _1873 = true;
                                        }
                                        else
                                        {
                                            bool _1868 = (_1241 && _1861) && (_1860 > (-9.9999999747524270787835121154785e-07));
                                            _1872 = select(_958, float3(0.0), bool3(_1868));
                                            _1873 = _1868 ? true : false;
                                        }
                                        float3 _2093;
                                        if (_1873)
                                        {
                                            _2093 = _1872;
                                        }
                                        else
                                        {
                                            float _1876 = dot(_1857, _1857);
                                            float _1877 = dot(_1858, _1858);
                                            float _1878 = dot(_1857, _1858);
                                            float _1880 = _1876 * _1877;
                                            float _1933;
                                            float _1934;
                                            float3 _1935;
                                            float3 _1936;
                                            if ((abs(_1878) / sqrt(_1880)) > 0.001000000047497451305389404296875)
                                            {
                                                float _1887 = _1876 + _1877;
                                                float _1892 = 2.0 * sqrt(((-_1878) * _1878) + _1880);
                                                float _1895 = 0.5 * sqrt(_1887 - _1892);
                                                float _1898 = 0.5 * sqrt(_1887 + _1892);
                                                float _1899 = _1895 + _1898;
                                                float _1900 = _1895 - _1898;
                                                float _1901 = _1899 * _1899;
                                                float _1902 = _1900 * _1900;
                                                float3 _1921;
                                                float3 _1922;
                                                if (_1876 > _1877)
                                                {
                                                    float3 _1907 = _1857 * _1878;
                                                    _1921 = _1907 + (_1858 * (_1902 - _1876));
                                                    _1922 = _1907 + (_1858 * (_1901 - _1876));
                                                }
                                                else
                                                {
                                                    float3 _1914 = _1858 * _1878;
                                                    _1921 = _1914 + (_1857 * (_1902 - _1877));
                                                    _1922 = _1914 + (_1857 * (_1901 - _1877));
                                                }
                                                _1933 = 1.0 / _1902;
                                                _1934 = 1.0 / _1901;
                                                _1935 = fast::normalize(_1921);
                                                _1936 = fast::normalize(_1922);
                                            }
                                            else
                                            {
                                                float _1927 = 1.0 / _1876;
                                                float _1928 = 1.0 / _1877;
                                                _1933 = _1928;
                                                _1934 = _1927;
                                                _1935 = _1858 * sqrt(_1928);
                                                _1936 = _1857 * sqrt(_1927);
                                            }
                                            float3 _1937 = cross(_1936, _1935);
                                            float3 _1943;
                                            if (dot(_1856, _1937) < 0.0)
                                            {
                                                _1943 = _1937 * (-1.0);
                                            }
                                            else
                                            {
                                                _1943 = _1937;
                                            }
                                            float _1944 = dot(_1943, _1856);
                                            float _1946 = dot(_1936, _1856) / _1944;
                                            float _1948 = dot(_1935, _1856) / _1944;
                                            float _1949 = _1944 * _1944;
                                            float _1950 = _1934 * _1949;
                                            float _1951 = _1933 * _1949;
                                            float _1952 = _1950 * _1951;
                                            float _1954 = 1.0 + (_1946 * _1946);
                                            float _1955 = _1948 * _1948;
                                            float4 _1965 = float4(_1952, ((_1952 * (_1954 + _1955)) - _1950) - _1951, (1.0 - (_1950 * _1954)) - (_1951 * (1.0 + _1955)), 1.0);
                                            float2 _1967 = _1965.yz * float2(0.3333333432674407958984375);
                                            float _1969 = _1967.y;
                                            float _1970 = _1967.x;
                                            float _1971 = -_1969;
                                            float _1973 = (_1971 * _1969) + _1970;
                                            float _1974 = -_1970;
                                            float _1976 = (_1974 * _1969) + _1952;
                                            float _1979 = dot(float2(_1969, _1974), float4(_1965.x, _1967.x, _1967.y, _1965.w).xy);
                                            float _1989 = sqrt(dot(float2(4.0 * _1973, -_1976), float3(_1973, _1976, _1979).zy));
                                            float _1992 = precise::atan2(_1989, -((((-2.0) * _1969) * _1973) + _1976)) * 0.3333333432674407958984375;
                                            float _1995 = 2.0 * sqrt(-_1973);
                                            float _1997 = _1995 * cos(_1992);
                                            float _2000 = _1995 * cos(_1992 + 2.0943334102630615234375);
                                            float _2005 = (((_1997 + _2000) > (2.0 * _1969)) ? _1997 : _2000) - _1969;
                                            float _2006 = -_1952;
                                            float _2008 = 2.0 * _1970;
                                            float _2014 = precise::atan2(_1952 * _1989, -((_2006 * _1976) + (_2008 * _1979))) * 0.3333333432674407958984375;
                                            float _2017 = 2.0 * sqrt(-_1979);
                                            float _2019 = _2017 * cos(_2014);
                                            float _2022 = _2017 * cos(_2014 + 2.0943334102630615234375);
                                            float _2026 = (((_2019 + _2022) < _2008) ? _2019 : _2022) + _1970;
                                            float _2029 = ((-_2005) * _2026) - _2006;
                                            float _2037 = _2006 / _2026;
                                            float _2038 = ((_1970 * _2029) - (_1969 * (_2005 * _2006))) / ((_1971 * _2029) + (_1970 * _2026));
                                            float3 _2039 = float3(_2037, _2038, _2005);
                                            float3 _2054;
                                            if ((_2037 < _2038) && (_2037 < _2005))
                                            {
                                                _2054 = _2039.yxz;
                                            }
                                            else
                                            {
                                                float3 _2053;
                                                if ((_2005 < _2037) && (_2005 < _2038))
                                                {
                                                    _2053 = _2039.xzy;
                                                }
                                                else
                                                {
                                                    _2053 = _2039;
                                                }
                                                _2054 = _2053;
                                            }
                                            float _2069 = -_2054.y;
                                            float _2071 = sqrt(_2069 / _2054.z);
                                            float _2073 = sqrt(_2069 / _2054.x);
                                            float _2081 = (_2071 * _2073) * rsqrt((1.0 + (_2071 * _2071)) * (1.0 + (_2073 * _2073)));
                                            _2093 = float3(_2081 * LTCTex_2.sample(SampStateTrilinearClamp, ((float2((fast::normalize(float3((_1950 * _1946) / (_1950 - _2054.y), (_1951 * _1948) / (_1951 - _2054.y), 1.0) * transpose(float3x3(_1936, _1935, _1943))).z * 0.5) + 0.5, _2081) * 0.984375) + float2(0.0078125)), level(0.0)).w);
                                        }
                                        _2094 = _2093;
                                        _2095 = _1855;
                                        _2096 = _1855;
                                        _2097 = _2093;
                                    }
                                    else
                                    {
                                        _2094 = _958;
                                        _2095 = _961;
                                        _2096 = float3(0.0);
                                        _2097 = float3(0.0);
                                    }
                                    _2098 = _2094;
                                    _2099 = _2095;
                                    _2100 = _2096;
                                    _2101 = _2097;
                                }
                                _2110 = _2098;
                                _2111 = _2099;
                                _2112 = _2101 * (((_390 * fast::clamp(dot(float3((TiledLightsShadeInfo._m0[_978].projectorMatrix[0].x + TiledLightsShadeInfo._m0[_978].projectorMatrix[1].x) * 0.5, TiledLightsShadeInfo._m0[_978].projectorMatrix[0].y, (TiledLightsShadeInfo._m0[_978].projectorMatrix[0].z + TiledLightsShadeInfo._m0[_978].projectorMatrix[2].z) * 0.5) - _397, _396), 0.0, 1.0)) * _1277.x) + ((float3(1.0) - _390) * _1277.y));
                                _2113 = _2100;
                            }
                            float3 _2115 = TiledLightsShadeInfo._m0[_978].color.xyz * _1209;
                            _2232 = _2110;
                            _2233 = _2111;
                            _2234 = _967 + ((_2115 * TiledLightsShadeInfo._m0[_978].color.w) * _2112);
                            _2235 = _969 + (_2115 * _2113);
                        }
                        else
                        {
                            float3 _2123 = -fast::normalize(_397);
                            float _2125 = 1.0 - fast::min(_391, 1.0);
                            float _2126 = _2125 * _2125;
                            float3 _2128 = fast::normalize(_2123 + _1064);
                            float _2132 = abs(dot(_396, _2123));
                            float _2133 = _2132 + 9.9999997473787516355514526367188e-06;
                            float3 _2134 = float3(_1068);
                            float3 _2136 = float3(fast::clamp(dot(_2123, _2128), 0.0, 1.0));
                            float3 _2144 = float3(0.5 * _2126) + (((_2136 * 2.0) * _2136) * _2126);
                            float _2145 = _2144.x;
                            float3 _2146 = float3(1.0) - _2134;
                            float _2147 = _2146.x;
                            float3 _2153 = float3(1.0) - fast::max(float3(_2133), float3(0.100000001490116119384765625));
                            float _2154 = _2153.x;
                            float _2165 = 1.0 - _391;
                            float _2167 = fast::max(_2165 * _2165, 0.001000000047497451305389404296875);
                            float _2168 = _2167 * _2167;
                            float _2170 = fast::clamp(dot(_396, _2128), 0.0, 1.0);
                            float _2174 = (((_2170 * _2168) - _2170) * _2170) + 1.0;
                            float _2206 = mix(0.0, 0.5, dot(_394, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)));
                            float _2207 = 1.0 + _2206;
                            float _2209 = 1.0 / (_2207 * _2207);
                            float3 _2221 = TiledLightsShadeInfo._m0[_978].color.xyz * _1209;
                            _2232 = _958;
                            _2233 = _961;
                            _2234 = _967 + (((_2221 * TiledLightsShadeInfo._m0[_978].color.w) * (mix(_390, float3(fast::clamp(dot(_390, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(_1064, _2128), 0.0, 1.0), 5.0))) * ((_2168 / (_2174 * _2174)) * (0.5 / ((_1066 * sqrt((((((-9.9999997473787516355514526367188e-06) - _2132) * _2168) + _2133) * _2133) + _2168)) + (_2133 * sqrt(((((-_1066) * _2168) + _1066) * _1066) + _2168))))))) * _1068);
                            _2235 = _969 + (_2221 * select(float3((_2134 * ((mix(1.0, _2145, (((_2147 * _2147) * _2147) * _2147) * _2147) * mix(1.0, _2145, (((_2154 * _2154) * _2154) * _2154) * _2154)) * mix(1.0, 0.662251651287078857421875, _2126))).x).xxx, (_394 * fast::clamp(((-_1065) + _2206) * _2209, 0.0, 1.0)) + float3(fast::clamp((_1065 + _2206) * _2209, 0.0, 1.0)), bool3(_395)));
                        }
                        _2236 = _2232;
                        _2237 = _2233;
                        _2238 = _2234;
                        _2239 = _2235;
                    }
                    else
                    {
                        _2236 = _958;
                        _2237 = _961;
                        _2238 = _967;
                        _2239 = _969;
                    }
                    _2240 = _2236;
                    _2241 = _2237;
                    _2242 = _2238;
                    _2243 = _2239;
                }
                else
                {
                    _2240 = _958;
                    _2241 = _961;
                    _2242 = _967;
                    _2243 = _969;
                }
                _959 = _2240;
                _962 = _2241;
                _968 = _2242;
                _970 = _2243;
            }
            else
            {
                _959 = _958;
                _962 = _961;
                _968 = _967;
                _970 = _969;
            }
        }
        float4 _2248 = DiffuseRT.read(uint2(_203), 0u);
        float3 _2249 = _2248.xyz;
        float _2255 = _2248.w * 3.99609375;
        float3 _2261 = float4(_2249 * _2249, _2255).xyz * fast::clamp(1.0 - dot(_390, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0);
        bool _2264 = _2255 > 0.0;
        float3 _2274;
        if (_2264)
        {
            _2274 = _969 * select(float3(1.0), sqrt(_2261), bool3(floor(_2255) != 1.0));
        }
        else
        {
            _2274 = float3(0.0);
        }
        DiffuseAccUAV.write(_2274.xyzz, uint2(_203));
        HDRSceneTargetUAV.write(select((_969 * _2261) + _967, _967, bool3(_2264)).xyzz, uint2(_203));
    }
}

