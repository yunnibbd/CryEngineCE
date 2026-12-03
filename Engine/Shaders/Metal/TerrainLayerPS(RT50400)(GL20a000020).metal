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

constant float3 _91 = {};

struct TerrainLayerPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct TerrainLayerPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
    float4 in_var_TEXCOORD5 [[user(locn5)]];
};

fragment TerrainLayerPS_out TerrainLayerPS(TerrainLayerPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texturecube<float> Fwd_GlobalProbe [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> terrainBaseTex [[texture(3)]], texture2d<float> diffuseTex [[texture(4)]], texture2d<float> heightTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialTrilinearClamp [[sampler(2)]], sampler ssMaterialAnisoHigh [[sampler(3)]])
{
    TerrainLayerPS_out out = {};
    uint2 _111 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _113 = float(_111.x);
    float _115 = float(_111.y);
    float3x3 _123 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float _127 = PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.y * in.in_var_TEXCOORD5.w;
    float3 _128 = -fast::normalize((in.in_var_TEXCOORD2.xyz * _123) * float3((float2(1.0) / float2(_113, _115)) * precise::min(_113, _115), 1.0));
    float _129 = -PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w;
    float3 _134;
    _134 = float3(in.in_var_TEXCOORD3.xy, 0.0);
    for (int _137 = 0; _137 < 2; )
    {
        float2 _146 = normalsTex.sample(ssMaterialAnisoHigh, _134.xy).yx;
        _134 += (_128 * (((_127 * (heightTex.sample(ssMaterialTrilinear, _134.xy).x + _129)) - _134.z) * sqrt(fast::clamp(1.0 + dot(_146, -_146), 0.0, 1.0))));
        _137++;
        continue;
    }
    float3 _192 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _204 = fast::clamp(_192 + ((diffuseTex.sample(ssMaterialAnisoHigh, _134.xy).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(_134.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _192)), float3(0.0), float3(1.0));
    float4 _213 = normalsTex.sample(ssMaterialAnisoHigh, _134.xy);
    float3 _214 = float3(_213.y, _213.x, _91.z);
    float2 _215 = _213.yx;
    _214.z = sqrt(fast::clamp(1.0 + dot(_215, -_215), 0.0, 1.0));
    float _230 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _134.xy).x;
    float3 _238 = fast::normalize(_123 * mix(float3(0.0, 0.0, 1.0), _214, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float3 _245 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _247 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _249 = fast::clamp(dot(_238, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _251 = 1.0 - precise::min(_230, 1.0);
    float _252 = _251 * _251;
    float3 _254 = fast::normalize(_247 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _258 = abs(dot(_238, _247));
    float _259 = _258 + 9.9999997473787516355514526367188e-06;
    float3 _260 = float3(_249);
    float3 _262 = float3(fast::clamp(dot(_247, _254), 0.0, 1.0));
    float3 _270 = float3(0.5 * _252) + (((_262 * 2.0) * _262) * _252);
    float _271 = _270.x;
    float3 _272 = float3(1.0) - _260;
    float _273 = _272.x;
    float3 _279 = float3(1.0) - precise::max(float3(_259), float3(0.100000001490116119384765625));
    float _280 = _279.x;
    float _290 = 1.0 - _230;
    float _292 = precise::max(_290 * _290, 0.001000000047497451305389404296875);
    float _293 = _292 * _292;
    float _295 = fast::clamp(dot(_238, _254), 0.0, 1.0);
    float _299 = (((_295 * _293) - _295) * _295) + 1.0;
    float3 _371 = (((_245 * (_260 * ((mix(1.0, _271, (((_273 * _273) * _273) * _273) * _273) * mix(1.0, _271, (((_280 * _280) * _280) * _280) * _280)) * mix(1.0, 0.662251651287078857421875, _252))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _238, level(8.0)).xyz)) * (((_204 * _204) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _254), 0.0, 1.0), 5.0))) * ((_293 / (_299 * _299)) * (0.5 / ((_249 * sqrt((((((-9.9999997473787516355514526367188e-06) - _258) * _293) + _259) * _259) + _293)) + (_259 * sqrt(((((-_249) * _293) + _249) * _249) + _293)))))) * _249) * _245) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_247, _238), level(6.0 - (_230 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_247, _238), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _230))))));
    float4 _372 = float4(_371.x, _371.y, _371.z, float4(0.0).w);
    float4 _375 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _376 = _375.x;
    _372.w = fast::clamp(powr((_376 * fast::clamp(fast::clamp((_376 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_372.x, _372.y, _372.z, _372.w);
    return out;
}

