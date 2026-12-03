#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_MATERIAL
{
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[96];
    float4 CM_DetailTilingAndAlphaRef;
    char _m3_pad[16];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m4_pad[48];
    float _0EmittanceMapGamma_1_2_3;
    char _m5_pad[16];
    float3 _0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3;
    char _m6_pad[32];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
};

constant float3 _75 = {};
constant float4 _77 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> detailTex [[texture(2)]], texture2d<float> Bump2Tex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> BlendTex [[texture(5)]], texture2d<float> smoothness2Tex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float4 _105 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _111 = fast::clamp(powr((in.in_var_COLOR0.w * _105.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float4 _115 = normalsTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy);
    float3 _116 = float3(_115.y, _115.x, _75.z);
    float2 _117 = _115.yx;
    _116.z = sqrt(fast::clamp(1.0 + dot(_117, -_117), 0.0, 1.0));
    float2 _125 = in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _128 = Bump2Tex.sample(ssMaterialAnisoHigh, _125);
    float3 _129 = float3(_128.y, _128.x, _75.z);
    float2 _130 = _128.yx;
    _129.z = sqrt(fast::clamp(1.0 + dot(_130, -_130), 0.0, 1.0));
    float3 _137 = float3(_111);
    float3 _138 = mix(_116, _129, _137);
    float4 _158 = ((detailTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL.CM_DetailTilingAndAlphaRef.xy)).ywxz * 2.0) - float4(1.0)) * float3(PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.x, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.y, PER_MATERIAL._0DetailBumpScale_1DetailDiffuseScale_2DetailGlossScale_3.z).xxyz;
    float2 _161 = _138.xy + _158.xy;
    float _180 = mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _125).x, _111);
    float3 _206 = (mix(diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _125).xyz, _137) * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz;
    int _213 = int(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y != 0.0);
    float3 _215 = (fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0))) * float3(_161.x, _161.y, _138.z)) * 0.5) + float3(0.5);
    float4 _216 = float4(_215.x, _215.y, _215.z, float4(0.0).w);
    _216.w = 0.0;
    float3 _218 = sqrt(_206 + (_206 * _158.z));
    float4 _219 = float4(_218.x, _218.y, _218.z, float4(0.0).w);
    _219.w = 0.0;
    float4 _221;
    _221.x = _180 + (_180 * _158.w);
    float3 _222 = sqrt(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _137));
    float3 _230 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _222), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _222) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _222) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _231 = float4(_221.x, _230.x, _230.y, _230.z);
    float4 _248;
    float4 _249;
    float4 _250;
    if (_213 == 1)
    {
        float4 _245 = _219;
        _245.w = (fract(PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _246 = _216;
        _246.w = 0.0;
        _248 = _245;
        _249 = float4(_231.x, _231.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _250 = _246;
    }
    else
    {
        float4 _240;
        if (_213 == 2)
        {
            float4 _239 = _231;
            _239.z = 0.4980392158031463623046875;
            _240 = _239;
        }
        else
        {
            _240 = _231;
        }
        _248 = _219;
        _249 = _240;
        _250 = _216;
    }
    float4 _256 = _250;
    _256.w = (float(_213) + (_250.w * 0.99609375)) * 0.2502443790435791015625;
    out.out_var_SV_Target0 = _256;
    out.out_var_SV_Target1 = _248;
    out.out_var_SV_Target2 = _249;
    return out;
}

