#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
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

constant float3 _81 = {};
constant float4 _83 = {};
constant float _84 = {};

struct TerrainGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct TerrainGBufferPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> terrainBaseTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    TerrainGBufferPS_out out = {};
    uint2 _112 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _114 = float(_112.x);
    float _116 = float(_112.y);
    float3 _123 = float3((float2(1.0) / float2(_114, _116)) * precise::min(_114, _116), 1.0);
    float3x3 _124 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float _128 = PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.y * in.in_var_TEXCOORD5.w;
    float3 _129 = -fast::normalize((float3(in.in_var_TEXCOORD2.xyz) * _124) * _123);
    float _130 = -PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w;
    float3 _135;
    _135 = float3(in.in_var_TEXCOORD3.xy, 0.0);
    for (int _138 = 0; _138 < 2; )
    {
        float2 _147 = normalsTex.sample(ssMaterialAnisoHigh, _135.xy).yx;
        _135 += (_129 * (((_128 * (heightTex.sample(ssMaterialTrilinear, _135.xy).x + _130)) - _135.z) * sqrt(fast::clamp(1.0 + dot(_147, -_147), 0.0, 1.0))));
        _138++;
        continue;
    }
    float2 _174 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _124) * _123).xy) * _128;
    float4 _181 = heightTex.sample(ssMaterialTrilinear, float2(_135.xy));
    float _182 = _181.x;
    float4 _188 = heightTex.sample(ssMaterialTrilinear, (_135.xy + (_174 * 1.0)));
    float4 _196 = heightTex.sample(ssMaterialTrilinear, (_135.xy + (_174 * 0.66600000858306884765625)));
    float4 _204 = heightTex.sample(ssMaterialTrilinear, (_135.xy + (_174 * 0.333000004291534423828125)));
    float4 _213 = diffuseTex.sample(ssMaterialAnisoHigh, _135.xy);
    float4 _218 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _231 = diffuseTex.sample(ssMaterialAnisoHigh, float4(_135.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _236 = sqrt((_218 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _248 = fast::clamp(_236 + ((_213.xyz - float3(_231.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _236)), float3(0.0), float3(1.0));
    float4 _257 = normalsTex.sample(ssMaterialAnisoHigh, _135.xy);
    float3 _258 = float3(_257.y, _257.x, _81.z);
    float2 _259 = _257.yx;
    _258.z = sqrt(fast::clamp(1.0 + dot(_259, -_259), 0.0, 1.0));
    int _284 = (!(in.in_var_TEXCOORD1.w != 0.0)) ? 0 : 2;
    float3 _286 = (fast::normalize(_124 * mix(float3(0.0, 0.0, 1.0), _258, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z))) * 0.5) + float3(0.5);
    float4 _287 = float4(_286.x, _286.y, _286.z, float4(0.0).w);
    float3 _288 = sqrt((_248 * _248) * PER_MATERIAL.MatDifColor.xyz);
    float4 _289 = float4(_288.x, _288.y, _288.z, float4(0.0).w);
    float4 _290;
    _290.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _135.xy).x;
    float3 _291 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _296 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _291), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _291) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _84);
    float4 _297 = float4(_290.x, _296.x, _296.y, _296.z);
    float4 _310;
    if (_284 == 1)
    {
        _310 = float4(_297.x, _297.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    }
    else
    {
        float4 _308;
        if (_284 == 2)
        {
            float4 _307 = _297;
            _307.z = (fast::clamp((precise::max(precise::max(precise::max(_182, _188.x), _196.x), _204.x) - _182) * PER_MATERIAL._0SelfShadowStrength_1_2_3, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _308 = _307;
        }
        else
        {
            _308 = _297;
        }
        _310 = _308;
    }
    float4 _313 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _314 = _313.x;
    float _333 = fast::clamp(powr((_314 * fast::clamp(fast::clamp((_314 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    _287.w = _333;
    _289.w = _333;
    float4 _336 = _310;
    _336.w = _333;
    out.out_var_SV_Target0 = _287;
    out.out_var_SV_Target1 = _289;
    out.out_var_SV_Target2 = _336;
    return out;
}

