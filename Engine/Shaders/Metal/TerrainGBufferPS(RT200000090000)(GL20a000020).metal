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

constant float _91 = {};
constant float3 _92 = {};

struct TerrainGBufferPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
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

fragment TerrainGBufferPS_out TerrainGBufferPS(TerrainGBufferPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> smoothnessTex [[texture(1)]], texture2d<float> terrainBaseTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialBilinearClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]])
{
    TerrainGBufferPS_out out = {};
    uint2 _117 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _119 = float(_117.x);
    float _121 = float(_117.y);
    float2 _122 = float2(_119, _121);
    float3x3 _129 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float3 _132 = fast::normalize((float3(in.in_var_TEXCOORD2.xyz) * _129) * float3((float2(1.0) / _122) * precise::min(_119, _121), 1.0));
    float2 _134 = in.in_var_TEXCOORD3.xy * _122;
    float2 _139 = abs(dfdx(_134)) + abs(dfdy(_134));
    float2 _151 = (float2(_132.xy) * (PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.z * in.in_var_TEXCOORD5.w)) / float2(_132.z * (-15.0));
    float2 _155 = in.in_var_TEXCOORD3.xy - (_151 * ((1.0 - PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w) * 15.0));
    float2 _161 = _155 + _151;
    float4 _171;
    float _174;
    float _176;
    float _176_copy;
    float _180;
    _171 = float4(_161, 0.0, log2(precise::max(_139.x, _139.y)));
    _174 = 0.933333337306976318359375;
    _176 = heightTex.sample(ssMaterialTrilinear, _161).x;
    _180 = heightTex.sample(ssMaterialTrilinear, _155).x;
    float4 _172;
    float _175;
    float _177;
    for (int _178 = 0; _178 < 15; _171 = _172, _174 = _175, _176_copy = _176, _176 = _177, _178++, _180 = _176_copy)
    {
        if (_176 >= _174)
        {
            break;
        }
        _175 = _174 - 0.066666670143604278564453125;
        float2 _188 = _171.xy + _151;
        _172 = float4(_188.x, _188.y, _171.z, _171.w);
        _177 = heightTex.sample(ssMaterialTrilinear, _188.xy, level(_171.w)).x;
    }
    float _195 = _174 + 0.066666670143604278564453125;
    float _196 = _174 - _176;
    float _197 = _195 - _180;
    float2 _198 = _151 * 15.0;
    float4 _204 = float4(_198, _198 + _155);
    float4 _206;
    _206 = _171;
    float4 _207;
    float _210;
    float _212;
    float _214;
    float _216;
    float _218;
    float _209 = _174;
    float _211 = _195;
    float _213 = _197;
    float _215 = _196;
    float _217 = 1.0;
    int _219 = 0;
    for (; _219 < 10; _206 = _207, _209 = _210, _211 = _212, _213 = _214, _215 = _216, _217 = _218, _219++)
    {
        if (abs(_217) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _232 = ((_211 * _215) - (_209 * _213)) / (_215 - _213);
        float2 _237 = (_204.xy * (-_232)) + _204.zw;
        _207 = float4(_237.x, _237.y, _206.z, _206.w);
        _218 = _232 - heightTex.sample(ssMaterialTrilinear, _237.xy, level(_206.w)).x;
        bool _245 = _218 < 0.0;
        _210 = _245 ? _232 : _209;
        _212 = _245 ? _211 : _232;
        _214 = _245 ? _213 : _218;
        _216 = _245 ? _218 : _215;
    }
    float2 _249 = float3(_206.xy, _91).xy;
    float3 _276 = sqrt((terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy) * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _288 = fast::clamp(_276 + ((diffuseTex.sample(ssMaterialAnisoHigh, _249).xyz - float3(diffuseTex.sample(ssMaterialAnisoHigh, float4(_206.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z)).xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _276)), float3(0.0), float3(1.0));
    float4 _297 = normalsTex.sample(ssMaterialAnisoHigh, _249);
    float3 _298 = float3(_297.y, _297.x, _92.z);
    float2 _299 = _297.yx;
    _298.z = sqrt(fast::clamp(1.0 + dot(_299, -_299), 0.0, 1.0));
    int2 _321 = int2(gl_FragCoord.xy);
    float3 _331 = fast::normalize(_129 * mix(float3(0.0, 0.0, 1.0), _298, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z))) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    bool _343 = (_321.x & 1) == (_321.y & 1);
    float3 _344 = sqrt((_288 * _288) * PER_MATERIAL.MatDifColor.xyz);
    float3 _352 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _344), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _344) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _344) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _356 = select(_352.xz, _352.xy, bool2(_343));
    float4 _357 = float4(_356.x, _356.y, float4(0.0).z, float4(0.0).w);
    _357.z = _343 ? (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _249).x) : ((_331.xy * rsqrt((8.0 * _331.z) + 8.0)) + float2(0.5)).x;
    float4 _362 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _363 = _362.x;
    _357.w = fast::clamp(powr((_363 * fast::clamp(fast::clamp((_363 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    out.out_var_SV_Target0 = _357;
    return out;
}

