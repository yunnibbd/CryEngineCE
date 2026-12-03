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

struct type_PER_MATERIAL
{
    char _m0_pad[496];
    float4x4 CM_MatrixTCM;
    char _m1_pad[48];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m2_pad[48];
    float4 _0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias;
    float _0SelfShadowStrength_1_2_3;
    float4 _0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade;
    float3 _0_1_2NormalMapBumpiness_3;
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

constant float _94 = {};
constant float4 _95 = {};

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

vertex TerrainVS_out TerrainVS(TerrainVS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> terrainElevTex [[texture(0)]], sampler ssMaterialTrilinearClamp [[sampler(0)]])
{
    TerrainVS_out out = {};
    float4 _106 = float4(in.in_var_POSITION.xy, in.in_var_TEXCOORD0.x, 1.0);
    float4 _97 = in.in_var_COLOR.zyxw;
    float3 _110 = (in.in_var_NORMAL.xyz * 2.0) - float3(1.0);
    float4x4 _121 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _121[0] = CBPerDraw.CD_WorldMatrix[0];
    _121[1] = CBPerDraw.CD_WorldMatrix[1];
    _121[2] = CBPerDraw.CD_WorldMatrix[2];
    _121[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    _121[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    _121[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float4 _141 = _106 * _121;
    float4 _142 = _141 * CBPerViewGlobal.CV_ViewProjZeroMatr;
    float _146 = (-((in.in_var_NORMAL.w != 0.0) ? 0.0005000000237487256526947021484375 : (-0.004999999888241291046142578125))) * (CBPerViewGlobal.CV_NearFarClipDist.x * 4.0);
    _142.z = _142.z + _146;
    float4 _185;
    if (CBPerDraw.CD_BlendTerrainColInfo.w < 0.0)
    {
        float4 _179 = _106;
        _179.z = (float4(in.in_var_TEXCOORD0.x * CBPerDraw.CD_WorldMatrix[0].x) + terrainElevTex.sample(ssMaterialTrilinearClamp, float4((CBPerDraw.CD_BlendTerrainColInfo.zz * (float3(_141.xy, _94) + float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, _94)).yx) + CBPerDraw.CD_BlendTerrainColInfo.xy, 0.0, 0.0).xy, level(0.0))).x;
        float4 _181 = (_179 * _121) * CBPerViewGlobal.CV_ViewProjZeroMatr;
        _181.z = _181.z + _146;
        _185 = _181;
    }
    else
    {
        _185 = _142;
    }
    float3 _186 = float3(CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w, CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w);
    float3 _188 = _141.xyz + _186;
    float3 _196 = float3((CBPerDraw.CD_BlendTerrainColInfo.zz * _188.yx) + CBPerDraw.CD_BlendTerrainColInfo.xy, 1.0);
    float4 _197 = float4(_196.x, _196.y, _196.z, float4(0.0).w);
    float4 _208;
    if (CBPerDraw.CD_BlendTerrainColInfo.w >= 0.0)
    {
        float4 _207 = _197;
        _207.z = fast::clamp((length(_186 - _188.xyz) * 0.001302083372138440608978271484375) - 1.0, 0.0, 1.0);
        _208 = _207;
    }
    else
    {
        _208 = _197;
    }
    float2 _220 = (((_185.xy * float2(1.0, -1.0)) + _185.ww) * 0.5).xy * float2(CBPerViewGlobal.CV_HPosScale.xy);
    float3 _223 = _188.xyz - _186;
    float2 _230 = _188.xy - CBPerDraw.CD_TerrainLayerInfo[3].xy;
    float2 _237 = float3(_230.x, _230.y, _188.z) * float2x3(CBPerDraw.CD_TerrainLayerInfo[0].xyz, CBPerDraw.CD_TerrainLayerInfo[1].xyz);
    float4 _238 = float4(_237.x, _237.y, _95.z, _95.w);
    _238.z = 0.0;
    _238.w = 1.0;
    float3 _244 = fast::normalize(CBPerDraw.CD_TerrainLayerInfo[0].xyz);
    float3 _245 = fast::normalize(CBPerDraw.CD_TerrainLayerInfo[1].xyz);
    float3 _246 = _110.xyz;
    float3 _253 = fast::normalize(_244 - (_246 * dot(_244, _246)));
    float3 _255 = fast::normalize(_245 - (_246 * dot(_245, _246)));
    float4 _256 = float4(_255.x, _255.y, _255.z, float4(0.0).w);
    int _260 = int(_97.w * 255.0);
    spvUnsafeArray<int, 3> _98;
    _98[2] = (_260 >> 4) & 15;
    _98[1] = _260 & 15;
    _98[0] = (15 - _98[1]) - _98[2];
    float _272;
    _272 = 0.0;
    float _273;
    for (int _275 = 0; _275 < 3; _272 = _273, _275++)
    {
        uint _281 = uint(2 - _275);
        float _288;
        if (_97[_281] > 0.4980392158031463623046875)
        {
            _288 = _97[_281] - 0.501960813999176025390625;
        }
        else
        {
            _288 = _97[_281];
        }
        _273 = precise::max(_272, (fast::clamp(1.0 - abs((_288 * 255.0) - CBPerDraw.CD_TerrainLayerInfo[2].w), 0.0, 1.0) * 0.066666670143604278564453125) * float(_98[_275]));
    }
    float3 _300 = abs(_246);
    float _301 = _300.x;
    float _302 = _300.y;
    float _304 = _300.z;
    float _323;
    if ((_301 >= _302) && (_301 >= _304))
    {
        _323 = _272 * CBPerDraw.CD_TerrainLayerInfo[2].x;
    }
    else
    {
        float _320;
        if ((_302 >= _301) && (_302 >= _304))
        {
            _320 = _272 * CBPerDraw.CD_TerrainLayerInfo[2].y;
        }
        else
        {
            _320 = _272 * CBPerDraw.CD_TerrainLayerInfo[2].z;
        }
        _323 = _320;
    }
    _256.w = _323 * (1.0 - powr(precise::min(length(_223) / precise::max(0.001000000047497451305389404296875, CBPerDraw.CD_TerrainLayerInfo[0].w), 1.0), 4.0));
    out.gl_Position = _185;
    out.out_var_TEXCOORD0 = _208;
    out.out_var_TEXCOORD1 = float4(_110.x, _110.y, _110.z, in.in_var_NORMAL.w);
    out.out_var_TEXCOORD2 = float4(_223.x, _223.y, _223.z, float4(0.0).w);
    out.out_var_TEXCOORD3 = PER_MATERIAL.CM_MatrixTCM * _238;
    out.out_var_TEXCOORD4 = float4(_253.x, _253.y, _253.z, float4(0.0).w);
    out.out_var_TEXCOORD5 = _256;
    out.out_var_TEXCOORD6_centroid = float4(_220.x, _220.y, _185.z, _185.w);
    return out;
}

