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

constant float _92 = {};
constant float3 _93 = {};
constant float4 _95 = {};
constant float _96 = {};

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
    uint2 _125 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _127 = float(_125.x);
    float _129 = float(_125.y);
    float2 _130 = float2(_127, _129);
    float3 _136 = float3((float2(1.0) / _130) * precise::min(_127, _129), 1.0);
    float3x3 _137 = float3x3(in.in_var_TEXCOORD4.xyz, in.in_var_TEXCOORD5.xyz, in.in_var_TEXCOORD1.xyz);
    float3 _140 = fast::normalize((float3(in.in_var_TEXCOORD2.xyz) * _137) * _136);
    float _141 = PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.z * in.in_var_TEXCOORD5.w;
    float2 _142 = in.in_var_TEXCOORD3.xy * _130;
    float2 _147 = abs(dfdx(_142)) + abs(dfdy(_142));
    float2 _159 = (float2(_140.xy) * _141) / float2(_140.z * (-15.0));
    float2 _163 = in.in_var_TEXCOORD3.xy - (_159 * ((1.0 - PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.w) * 15.0));
    float2 _169 = _163 + _159;
    float4 _179;
    float _182;
    float _184;
    float _184_copy;
    float _188;
    _179 = float4(_169, 0.0, log2(precise::max(_147.x, _147.y)));
    _182 = 0.933333337306976318359375;
    _184 = heightTex.sample(ssMaterialTrilinear, _169).x;
    _188 = heightTex.sample(ssMaterialTrilinear, _163).x;
    float4 _180;
    float _183;
    float _185;
    for (int _186 = 0; _186 < 15; _179 = _180, _182 = _183, _184_copy = _184, _184 = _185, _186++, _188 = _184_copy)
    {
        if (_184 >= _182)
        {
            break;
        }
        _183 = _182 - 0.066666670143604278564453125;
        float2 _196 = _179.xy + _159;
        _180 = float4(_196.x, _196.y, _179.z, _179.w);
        _185 = heightTex.sample(ssMaterialTrilinear, _196.xy, level(_179.w)).x;
    }
    float _203 = _182 + 0.066666670143604278564453125;
    float _204 = _182 - _184;
    float _205 = _203 - _188;
    float2 _206 = _159 * 15.0;
    float4 _212 = float4(_206, _206 + _163);
    float4 _214;
    _214 = _179;
    float4 _215;
    float _218;
    float _220;
    float _222;
    float _224;
    float _226;
    float _217 = _182;
    float _219 = _203;
    float _221 = _205;
    float _223 = _204;
    float _225 = 1.0;
    int _227 = 0;
    for (; _227 < 10; _214 = _215, _217 = _218, _219 = _220, _221 = _222, _223 = _224, _225 = _226, _227++)
    {
        if (abs(_225) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _240 = ((_219 * _223) - (_217 * _221)) / (_223 - _221);
        float2 _245 = (_212.xy * (-_240)) + _212.zw;
        _215 = float4(_245.x, _245.y, _214.z, _214.w);
        _226 = _240 - heightTex.sample(ssMaterialTrilinear, _245.xy, level(_214.w)).x;
        bool _253 = _226 < 0.0;
        _218 = _253 ? _240 : _217;
        _220 = _253 ? _219 : _240;
        _222 = _253 ? _221 : _226;
        _224 = _253 ? _226 : _223;
    }
    float2 _257 = float3(_214.xy, _92).xy;
    float2 _267 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _137) * _136).xy) * _141;
    float4 _272 = heightTex.sample(ssMaterialTrilinear, float2(_214.xy));
    float4 _279 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 1.0)));
    float4 _287 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 0.875)));
    float4 _295 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 0.75)));
    float4 _303 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 0.625)));
    float4 _311 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 0.5)));
    float4 _319 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 0.375)));
    float4 _327 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 0.25)));
    float4 _335 = heightTex.sample(ssMaterialTrilinear, (_257 + (_267 * 0.125)));
    float4 _344 = diffuseTex.sample(ssMaterialAnisoHigh, _257);
    float4 _349 = terrainBaseTex.sample(ssMaterialBilinearClamp, in.in_var_TEXCOORD0.xy);
    float4 _362 = diffuseTex.sample(ssMaterialAnisoHigh, float4(_214.xy, 0.0, PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z).xy, bias(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.z));
    float3 _367 = sqrt((_349 * CBPerViewGlobal.CV_TerrainInfo.x).xyz).xyz;
    float3 _379 = fast::clamp(_367 + ((_344.xyz - float3(_362.xyz)) * mix(float3(PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.w * PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), float3(PER_MATERIAL._0DetailTextureStrength_1ObmDisplacement_2PomDisplacement_3HeightBias.x), _367)), float3(0.0), float3(1.0));
    float4 _388 = normalsTex.sample(ssMaterialAnisoHigh, _257);
    float3 _389 = float3(_388.y, _388.x, _93.z);
    float2 _390 = _388.yx;
    _389.z = sqrt(fast::clamp(1.0 + dot(_390, -_390), 0.0, 1.0));
    int _415 = (!(in.in_var_TEXCOORD1.w != 0.0)) ? 0 : 2;
    float3 _417 = (fast::normalize(_137 * mix(float3(0.0, 0.0, 1.0), _389, float3(PER_MATERIAL._0_1_2NormalMapBumpiness_3.z))) * 0.5) + float3(0.5);
    float4 _418 = float4(_417.x, _417.y, _417.z, float4(0.0).w);
    float3 _419 = sqrt((_379 * _379) * PER_MATERIAL.MatDifColor.xyz);
    float4 _420 = float4(_419.x, _419.y, _419.z, float4(0.0).w);
    float4 _421;
    _421.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _257).x;
    float3 _422 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _427 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _422), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _422) * 0.4980392158031463623046875) + 0.4980392158031463623046875, _96);
    float4 _428 = float4(_421.x, _427.x, _427.y, _427.z);
    float4 _441;
    if (_415 == 1)
    {
        _441 = float4(_428.x, _428.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
    }
    else
    {
        float4 _439;
        if (_415 == 2)
        {
            float4 _438 = _428;
            _438.z = (fast::clamp((precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _279.x), _287.x), _295.x), _303.x), _311.x), _319.x), _327.x), _335.x) - _272.x) * PER_MATERIAL._0SelfShadowStrength_1_2_3, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _439 = _438;
        }
        else
        {
            _439 = _428;
        }
        _441 = _439;
    }
    float4 _443 = fast::clamp(float4(in.in_var_TEXCOORD5.w), float4(0.0), float4(1.0));
    float _444 = _443.x;
    float _463 = fast::clamp(powr((_444 * fast::clamp(fast::clamp((_444 * 2.0) - 1.0, 0.0, 1.0) + heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD3.xy).x, 0.0, 1.0)) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.x), PER_MATERIAL._0BlendFactor_1BlendFalloff_2DetailTextureHighPassRange_3DetailTextureStrengthFade.y), 0.0, 1.0);
    _418.w = _463;
    _420.w = _463;
    float4 _466 = _441;
    _466.w = _463;
    out.out_var_SV_Target0 = _418;
    out.out_var_SV_Target1 = _420;
    out.out_var_SV_Target2 = _466;
    return out;
}

