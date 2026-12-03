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

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
    float4 CD_BlendTerrainColInfo;
    float4x4 CD_TerrainLayerInfo;
};

constant float _91 = {};
constant float4 _92 = {};

struct TerrainVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 out_var_TEXCOORD3 [[user(locn3)]];
    float4 out_var_TEXCOORD4 [[user(locn4)]];
    float4 out_var_TEXCOORD5 [[user(locn5)]];
    float4 out_var_TEXCOORD6_centroid [[user(locn6)]];
    float4 gl_Position [[position]];
};

struct TerrainVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR [[attribute(2)]];
    float4 in_var_NORMAL [[attribute(3)]];
};

vertex TerrainVS_out TerrainVS(TerrainVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CBPerDraw& CBPerDraw [[buffer(1)]], texture2d<float> terrainElevTex [[texture(0)]], sampler ssMaterialTrilinearClamp [[sampler(0)]])
{
    TerrainVS_out out = {};
    float4 _103 = float4(in.in_var_POSITION.xy, in.in_var_TEXCOORD0.x, 1.0);
    float4 _94 = in.in_var_COLOR.zyxw;
    float3 _107 = (in.in_var_NORMAL.xyz * 2.0) - float3(1.0);
    float4x4 _118 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _118[0] = CBPerDraw.CD_WorldMatrix[0];
    _118[1] = CBPerDraw.CD_WorldMatrix[1];
    _118[2] = CBPerDraw.CD_WorldMatrix[2];
    _118[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _118[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _118[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _138 = _103 * _118;
    float4 _139 = _138 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float _143 = (-((in.in_var_NORMAL.w != 0.0) ? 0.0005000000237487256526947021484375 : (-0.004999999888241291046142578125))) * (CBPerViewGlobal.CV_NearFarClipDist.x * 4.0);
    _139.z = _139.z + _143;
    float4 _182;
    if (CBPerDraw.CD_BlendTerrainColInfo.w < 0.0)
    {
        float4 _176 = _103;
        _176.z = (float4(in.in_var_TEXCOORD0.x * CBPerDraw.CD_WorldMatrix[0].x) + terrainElevTex.sample(ssMaterialTrilinearClamp, float4((CBPerDraw.CD_BlendTerrainColInfo.zz * (float3(_138.xy, _91) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _91)).yx) + CBPerDraw.CD_BlendTerrainColInfo.xy, 0.0, 0.0).xy, level(0.0))).x;
        float4 _178 = (_176 * _118) * CBPerViewGlobal.CV_ViewProjZeroMatr;
        _178.z = _178.z + _143;
        _182 = _178;
    }
    else
    {
        _182 = _139;
    }
    float3 _183 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _185 = _138.xyz + _183;
    float3 _193 = float3((CBPerDraw.CD_BlendTerrainColInfo.zz * _185.yx) + CBPerDraw.CD_BlendTerrainColInfo.xy, 1.0);
    float4 _194 = float4(_193.x, _193.y, _193.z, float4(0.0).w);
    float4 _205;
    if (CBPerDraw.CD_BlendTerrainColInfo.w >= 0.0)
    {
        float4 _204 = _194;
        _204.z = fast::clamp((length(_183 - _185.xyz) * 0.001302083372138440608978271484375) - 1.0, 0.0, 1.0);
        _205 = _204;
    }
    else
    {
        _205 = _194;
    }
    float2 _217 = (((_182.xy * float2(1.0, -1.0)) + _182.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _220 = _185.xyz - _183;
    float2 _227 = _185.xy - CBPerDraw.CD_TerrainLayerInfo[3].xy;
    float2 _234 = float3(_227.x, _227.y, _185.z) * float2x3(CBPerDraw.CD_TerrainLayerInfo[0].xyz, CBPerDraw.CD_TerrainLayerInfo[1].xyz);
    float4 _235 = float4(_234.x, _234.y, _92.z, _92.w);
    _235.z = 0.0;
    _235.w = 1.0;
    float3 _238 = fast::normalize(CBPerDraw.CD_TerrainLayerInfo[0].xyz);
    float3 _239 = fast::normalize(CBPerDraw.CD_TerrainLayerInfo[1].xyz);
    float3 _240 = _107.xyz;
    float3 _247 = fast::normalize(_238 - (_240 * dot(_238, _240)));
    float3 _249 = fast::normalize(_239 - (_240 * dot(_239, _240)));
    float4 _250 = float4(_249.x, _249.y, _249.z, float4(0.0).w);
    int _254 = int(_94.w * 255.0);
    spvUnsafeArray<int, 3> _95;
    _95[2] = (_254 >> 4) & 15;
    _95[1] = _254 & 15;
    _95[0] = (15 - _95[1]) - _95[2];
    float _266;
    _266 = 0.0;
    float _267;
    for (int _269 = 0; _269 < 3; _266 = _267, _269++)
    {
        uint _275 = uint(2 - _269);
        float _282;
        if (_94[_275] > 0.4980392158031463623046875)
        {
            _282 = _94[_275] - 0.501960813999176025390625;
        }
        else
        {
            _282 = _94[_275];
        }
        _267 = precise::max(_266, (fast::clamp(1.0 - abs((_282 * 255.0) - CBPerDraw.CD_TerrainLayerInfo[2].w), 0.0, 1.0) * 0.066666670143604278564453125) * float(_95[_269]));
    }
    float3 _294 = abs(_240);
    float _295 = _294.x;
    float _296 = _294.y;
    float _298 = _294.z;
    float _317;
    if ((_295 >= _296) && (_295 >= _298))
    {
        _317 = _266 * CBPerDraw.CD_TerrainLayerInfo[2].x;
    }
    else
    {
        float _314;
        if ((_296 >= _295) && (_296 >= _298))
        {
            _314 = _266 * CBPerDraw.CD_TerrainLayerInfo[2].y;
        }
        else
        {
            _314 = _266 * CBPerDraw.CD_TerrainLayerInfo[2].z;
        }
        _317 = _314;
    }
    _250.w = _317 * (1.0 - powr(precise::min(length(_220) / precise::max(0.001000000047497451305389404296875, CBPerDraw.CD_TerrainLayerInfo[0].w), 1.0), 4.0));
    out.gl_Position = _182;
    out.out_var_TEXCOORD0 = _205;
    out.out_var_TEXCOORD1 = float4(_107.x, _107.y, _107.z, in.in_var_NORMAL.w);
    out.out_var_TEXCOORD2 = float4(_220.x, _220.y, _220.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = _235;
    out.out_var_TEXCOORD4 = float4(_247.x, _247.y, _247.z, float4(0.0).w);
    out.out_var_TEXCOORD5 = _250;
    out.out_var_TEXCOORD6_centroid = float4(_217.x, _217.y, _182.z, _182.w);
    return out;
}

