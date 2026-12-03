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
    float4 _0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing;
    float4 IrisColor;
    float2 _0CorneaRefraction_1CorneaSmoothness_2_3;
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

constant float3 _89 = {};

struct EyePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct EyePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment EyePS_out EyePS(EyePS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> corneaBumpTex [[texture(0)]], texture2d_array<float> sunShadowMask [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> Fwd_EyeOverlayTex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], texture2d<float> heightTex [[texture(6)]], sampler ssFwdBilinearWrap [[sampler(0)]], sampler ssMaterialTrilinear [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]])
{
    EyePS_out out = {};
    float3 _101 = cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w;
    float3x3 _103 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, _101);
    float4 _113 = smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy);
    float4 _119 = diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _125 = -fast::normalize(in.in_var_TEXCOORD3.xyz);
    float3 _126 = _125 * _103;
    uint2 _133 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float2 _139 = in.in_var_TEXCOORD0.xy * float2(float(_133.x), float(_133.y));
    float2 _140 = dfdx(_139);
    float2 _141 = dfdy(_139);
    float2 _144 = abs(_140) + abs(_141);
    float _148 = log2(precise::max(_144.x, _144.y));
    float2 _151 = float2(in.in_var_TEXCOORD0.xy);
    float2 _162 = (float2(_126.xy) * (PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.x * 10.0)) / float2(_126.z * (-8.0));
    float4 _166 = float4(_151 + _162, 0.0, _148);
    float4 _174;
    float _177;
    float _179;
    float _179_copy;
    float _183;
    _174 = _166;
    _177 = 0.875;
    _179 = heightTex.sample(ssMaterialTrilinear, _166.xy, level(_148)).x;
    _183 = heightTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x;
    float4 _175;
    float _178;
    float _180;
    for (int _181 = 0; _181 < 8; _174 = _175, _177 = _178, _179_copy = _179, _179 = _180, _181++, _183 = _179_copy)
    {
        if (_179 >= _177)
        {
            break;
        }
        _178 = _177 - 0.125;
        float2 _191 = _174.xy + _162;
        _175 = float4(_191.x, _191.y, _174.z, _174.w);
        _180 = heightTex.sample(ssMaterialTrilinear, _191.xy, level(_174.w)).x;
    }
    float _198 = _177 + 0.125;
    float _199 = _177 - _179;
    float _200 = _198 - _183;
    float2 _201 = _162 * 8.0;
    float4 _207 = float4(_201, _201 + _151);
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
    float2 _250 = _209.xy - _151;
    float4 _254 = corneaBumpTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _255 = float3(_254.y, _254.x, _89.z);
    float2 _256 = _254.yx;
    _255.z = sqrt(fast::clamp(1.0 + dot(_256, -_256), 0.0, 1.0));
    float3 _264 = fast::normalize(_103 * _255);
    float2 _280 = in.in_var_TEXCOORD0.xy + (_250 + float2(((refract(_126, _255, 0.75) * PER_MATERIAL._0CorneaRefraction_1CorneaSmoothness_2_3.x) * diffuseTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy + _250)).w).xy));
    float4 _284 = diffuseTex.sample(ssMaterialAnisoHigh, _280);
    float _285 = _284.w;
    float3 _293 = _284.xyz;
    float4 _307 = normalsTex.sample(ssMaterialAnisoHigh, _280);
    float3 _308 = float3(_307.y, _307.x, _89.z);
    float2 _309 = _307.yx;
    _308.z = sqrt(fast::clamp(1.0 + dot(_309, -_309), 0.0, 1.0));
    float2 _324 = (-corneaBumpTex.sample(ssMaterialAnisoHigh, _280).yx) * 4.0;
    float3 _325 = float3(_324.x, _324.y, _89.z);
    float2 _326 = _324.xy;
    _325.z = sqrt(fast::clamp(1.0 + dot(_326, -_326), 0.0, 1.0));
    float2 _348 = (in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) * CBPerViewGlobal.CV_ScreenSize.xy;
    int3 _354 = int4(int(_348.x), int(_348.y), 0, 0).xyz;
    float3 _359 = CBPerViewGlobal.CV_SunColor.xyz * (1.0 - sunShadowMask.read(uint2(_354.xy), uint(_354.z), 0).x);
    float _360 = dot(CBPerViewGlobal.CV_SunLightDir.xyz, _101);
    float _366 = 1.0 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.z;
    float3 _373 = CBPerViewGlobal.CV_SunLightDir.xyz * _103;
    float _386 = 1.0 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.y;
    float _397 = exp2((10.0 * mix(PER_MATERIAL.MatSpecColor.w * _113.x, PER_MATERIAL._0CorneaRefraction_1CorneaSmoothness_2_3.y, _119.w)) + 1.0);
    float2 _409 = float2(_373.xy) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.x;
    float4 _417 = heightTex.sample(ssMaterialTrilinear, float4(_280, 0.0, _148).xy, level(_148));
    float _418 = _417.x;
    float3 _463 = (float3(mix(fast::clamp((_360 + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.y) / (_386 * _386), 0.0, 1.0), ((powr(fast::clamp((dot(fast::normalize(_103 * _308), CBPerViewGlobal.CV_SunLightDir.xyz) + PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.z) / _366, 0.0, 1.0), 2.0) * 3.0) / (2.0 * _366)) * mix(1.0, 0.5 + (fast::clamp(powr(dot(_373, fast::normalize(_325)), 8.0), 0.0, 1.0) * 2.0), powr(fast::clamp(_360 + 0.20000000298023223876953125, 0.0, 1.0), 0.20000000298023223876953125)), _285)) * (1.0 - (fast::clamp((precise::max(precise::max(precise::max(_418, heightTex.sample(ssMaterialTrilinear, float4(_280 + (_409 * 1.0), 0.0, _148).xy, level(_148)).x), heightTex.sample(ssMaterialTrilinear, float4(_280 + (_409 * 0.66600000858306884765625), 0.0, _148).xy, level(_148)).x), heightTex.sample(ssMaterialTrilinear, float4(_280 + (_409 * 0.333000004291534423828125), 0.0, _148).xy, level(_148)).x) - _418) * PER_MATERIAL._0IrisDepth_1ScleraSSS_2IrisSSS_3IrisShadowing.w, 0.0, 1.0) * _285))) * _359;
    float4 _470 = Fwd_EyeOverlayTex.sample(ssFwdBilinearWrap, (in.in_var_TEXCOORD4.xy * (1.0 / in.in_var_TEXCOORD4.w)));
    float3 _478 = ((_463 * (float3(1.0) - (_470.xxx * float3(0.85000002384185791015625, 0.949999988079071044921875, 1.0)))) * (mix(fast::clamp(float3((PER_MATERIAL.IrisColor * 2.0).xyz) * _293, float3(0.0), float3(1.0)), _293, float3(powr(1.0 - _285, 8.0))) * PER_MATERIAL.MatDifColor.xyz)) + ((((PER_MATERIAL.MatSpecColor.xyz * (((_397 * 0.125) + 0.25) * powr(fast::clamp(dot(_264, fast::normalize(_125 + CBPerViewGlobal.CV_SunLightDir.xyz)), 0.0, 1.0), _397))) * dot(CBPerViewGlobal.CV_SunLightDir.xyz, _264)) * _359) * _470.y);
    out.out_var_SV_Target0 = float4(_478.x, _478.y, _478.z, float4(0.0, 0.0, 0.0, 1.0).w);
    return out;
}

