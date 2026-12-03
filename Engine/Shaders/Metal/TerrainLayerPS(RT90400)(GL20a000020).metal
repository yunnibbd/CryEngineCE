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

constant float _98 = {};
constant float3 _99 = {};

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
    uint2 _120 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _122 = float(_120.x);
    float _124 = float(_120.y);
    float2 _125 = float2(_122, _124);
    float3x3 _132 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float3 _135 = fast::normalize((in.in_var_TEXCOORD2.xyz * _132) * float3((float2(1.0) / _125) * precise::min(_122, _124), 1.0));
    float2 _137 = in.in_var_TEXCOORD3.xy * _125;
    float2 _142 = abs(dfdx(_137)) + abs(dfdy(_137));
    float2 _154 = (float2(_135.xy) * (PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.z * in.in_var_TEXCOORD5.w)) / float2(_135.z * (-15.0));
    float2 _158 = in.in_var_TEXCOORD3.xy - (_154 * ((1.0 - PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w) * 15.0));
    float2 _164 = _158 + _154;
    float4 _174;
    float _177;
    float _179;
    float _179_copy;
    float _183;
    _174 = float4(_164, 0.0, log2(precise::max(_142.x, _142.y)));
    _177 = 0.933333337306976318359375;
    _179 = heightTex.sample(ssMaterialTrilinear, _164).x;
    _183 = heightTex.sample(ssMaterialTrilinear, _158).x;
    float4 _175;
    float _178;
    float _180;
    for (int _181 = 0; _181 < 15; _174 = _175, _177 = _178, _179_copy = _179, _179 = _180, _181++, _183 = _179_copy)
    {
        if (_179 >= _177)
        {
            break;
        }
        _178 = _177 - 0.066666670143604278564453125;
        float2 _191 = _174.xy + _154;
        _175 = float4(_191.x, _191.y, _174.z, _174.w);
        _180 = heightTex.sample(ssMaterialTrilinear, _191.xy, level(_174.w)).x;
    }
    float _198 = _177 + 0.066666670143604278564453125;
    float _199 = _177 - _179;
    float _200 = _198 - _183;
    float2 _201 = _154 * 15.0;
    float4 _207 = float4(_201, _201 + _158);
    float4 _209;
    _209 = _174;
    float4 _210;
    float _213;
    float _215;
    float _217;
    float _219;
    float _221;
    float _212 = _177;
    float _214 = _198;
    float _216 = _200;
    float _218 = _199;
    float _220 = 1.0;
    int _222 = 0;
    for (; _222 < 10; _209 = _210, _212 = _213, _214 = _215, _216 = _217, _218 = _219, _220 = _221, _222++)
    {
        if (abs(_220) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _235 = ((_214 * _218) - (_212 * _216)) / (_218 - _216);
        float2 _240 = (_207.xy * (-_235)) + _207.zw;
        _210 = float4(_240.x, _240.y, _209.z, _209.w);
        _221 = _235 - heightTex.sample(ssMaterialTrilinear, _240.xy, level(_209.w)).x;
        bool _248 = _221 < 0.0;
        _213 = _248 ? _235 : _212;
        _215 = _248 ? _214 : _235;
        _217 = _248 ? _216 : _221;
        _219 = _248 ? _221 : _218;
    }
    float2 _252 = float3(_209.xy, _98).xy;
    float3 _279 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _291 = fast::clamp(_279 + ((diffuseTex.sample(ssMaterialAnisoHigh, _252).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(_209.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _279)), float3(0.0), float3(1.0));
    float4 _300 = normalsTex.sample(ssMaterialAnisoHigh, _252);
    float3 _301 = float3(_300.y, _300.x, _99.z);
    float2 _302 = _300.yx;
    _301.z = sqrt(fast::clamp(1.0 + dot(_302, -_302), 0.0, 1.0));
    float _317 = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _252).x;
    float3 _325 = fast::normalize(_132 * mix(float3(0.0, 0.0, 1.0), _301, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z)));
    float3 _332 = CBPerViewGlobal.CV_SunColor.xyz * 1.0;
    float3 _334 = fast::normalize(-in.in_var_TEXCOORD2.xyz);
    float _336 = fast::clamp(dot(_325, CBPerViewGlobal.CV_SunLightDir.xyz), 0.0, 1.0);
    float _338 = 1.0 - precise::min(_317, 1.0);
    float _339 = _338 * _338;
    float3 _341 = fast::normalize(_334 + CBPerViewGlobal.CV_SunLightDir.xyz);
    float _345 = abs(dot(_325, _334));
    float _346 = _345 + 9.9999997473787516355514526367188e-06;
    float3 _347 = float3(_336);
    float3 _349 = float3(fast::clamp(dot(_334, _341), 0.0, 1.0));
    float3 _357 = float3(0.5 * _339) + (((_349 * 2.0) * _349) * _339);
    float _358 = _357.x;
    float3 _359 = float3(1.0) - _347;
    float _360 = _359.x;
    float3 _366 = float3(1.0) - precise::max(float3(_346), float3(0.100000001490116119384765625));
    float _367 = _366.x;
    float _377 = 1.0 - _317;
    float _379 = precise::max(_377 * _377, 0.001000000047497451305389404296875);
    float _380 = _379 * _379;
    float _382 = fast::clamp(dot(_325, _341), 0.0, 1.0);
    float _386 = (((_382 * _380) - _382) * _382) + 1.0;
    float3 _458 = (((_332 * (_347 * ((mix(1.0, _358, (((_360 * _360) * _360) * _360) * _360) * mix(1.0, _358, (((_367 * _367) * _367) * _367) * _367)) * mix(1.0, 0.662251651287078857421875, _339))).x) + float3(Fwd_GlobalProbe.sample(ssMaterialTrilinear, _325, level(8.0)).xyz)) * (((_291 * _291) * PER_MATERIAL.MatDifColor.xyz) * fast::clamp(1.0 - dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 0.0, 1.0))) + ((((mix(PER_MATERIAL.MatSpecColor.xyz, float3(fast::clamp(dot(PER_MATERIAL.MatSpecColor.xyz, float3(0.3333300054073333740234375)) * 50.0, 0.0, 1.0)), float3(powr(1.0 - fast::clamp(dot(CBPerViewGlobal.CV_SunLightDir.xyz, _341), 0.0, 1.0), 5.0))) * ((_380 / (_386 * _386)) * (0.5 / ((_336 * sqrt((((((-9.9999997473787516355514526367188e-06) - _345) * _380) + _346) * _346) + _380)) + (_346 * sqrt(((((-_336) * _380) + _336) * _336) + _380)))))) * _336) * _332) + (float3(Fwd_GlobalProbe.sample(ssMaterialTrilinearClamp, reflect(-_334, _325), level(6.0 - (_317 * 6.0))).xyz) * mix(PER_MATERIAL.MatSpecColor.xyz, float3(1.0), float3(powr(1.0 - fast::clamp(fast::clamp(dot(_334, _325), 0.0, 1.0), 0.0, 1.0), 5.0) / (40.0 - (39.0 * _317))))));
    float4 _459 = float4(_458.x, _458.y, _458.z, float4(0.0).w);
    float4 _461 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _462 = _461.x;
    _459.w = fast::clamp(powr((_462 * fast::clamp(fast::clamp((_462 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = float4(_459.x, _459.y, _459.z, _459.w);
    return out;
}

