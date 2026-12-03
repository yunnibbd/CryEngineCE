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
    float2 _0EmittanceMapGamma_1ObmDisplacement_2_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[48];
    float4 _0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular;
    float2 _0BlendMaskTiling_1SSSIndex_2_3;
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

constant float3 _86 = {};

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
    float3 in_var_TEXCOORD4 [[user(locn5)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> Diffuse2Tex [[texture(0)]], texture2d<float> normalsTex [[texture(1)]], texture2d<float> Height2Tex [[texture(2)]], texture2d<float> Bump2Tex [[texture(3)]], texture2d<float> smoothnessTex [[texture(4)]], texture2d<float> BlendTex [[texture(5)]], texture2d<float> smoothness2Tex [[texture(6)]], texture2d<float> diffuseTex [[texture(7)]], texture2d<float> heightTex [[texture(8)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float3x3 _104 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float4 _122 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _128 = fast::clamp(powr((in.in_var_COLOR0.w * _122.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float3 _129 = -fast::normalize(in.in_var_TEXCOORD4 * _104);
    float _130 = -PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z;
    float3 _135;
    _135 = float3(in.in_var_TEXCOORD0.xy, 0.0);
    for (int _138 = 0; _138 < 2; )
    {
        float2 _147 = normalsTex.sample(ssMaterialAnisoHigh, _135.xy).yx;
        float _152 = sqrt(fast::clamp(1.0 + dot(_147, -_147), 0.0, 1.0));
        float4 _156 = heightTex.sample(ssMaterialTrilinear, _135.xy);
        float _157 = _156.x;
        float2 _158 = _135.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        float2 _163 = Bump2Tex.sample(ssMaterialAnisoHigh, _158).yx;
        _135 += (_129 * (((PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2_3.y * ((_157 + ((Height2Tex.sample(ssMaterialTrilinear, _158) - float4(_157)) * _128).x) + _130)) - _135.z) * (_152 + (_128 * (sqrt(fast::clamp(1.0 + dot(_163, -_163), 0.0, 1.0)) - _152)))));
        _138++;
        continue;
    }
    float4 _191 = normalsTex.sample(ssMaterialAnisoHigh, _135.xy);
    float3 _192 = float3(_191.y, _191.x, _86.z);
    float2 _193 = _191.yx;
    _192.z = sqrt(fast::clamp(1.0 + dot(_193, -_193), 0.0, 1.0));
    float2 _201 = _135.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _204 = Bump2Tex.sample(ssMaterialAnisoHigh, _201);
    float3 _205 = float3(_204.y, _204.x, _86.z);
    float2 _206 = _204.yx;
    _205.z = sqrt(fast::clamp(1.0 + dot(_206, -_206), 0.0, 1.0));
    float3 _213 = float3(_128);
    int2 _254 = int2(gl_FragCoord.xy);
    float3 _264 = fast::normalize(_104 * mix(_192, _205, _213)) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _271 = (_264.xy * rsqrt((8.0 * _264.z) + 8.0)) + float2(0.5);
    bool _276 = (_254.x & 1) == (_254.y & 1);
    float3 _277 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, _135.xy).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _201).xyz, _213) * PER_MATERIAL.MatDifColor.xyz);
    float3 _285 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _277), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _277) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _277) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _289 = select(_285.xz, _285.xy, bool2(_276));
    float4 _290 = float4(_289.x, _289.y, float4(0.0).z, float4(0.0).w);
    _290.z = _276 ? mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _135.xy).x, smoothness2Tex.sample(ssMaterialTrilinear, _201).x, _128) : _271.x;
    _290.w = _276 ? dot(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _213), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _271.y;
    out.out_var_SV_Target0 = _290;
    return out;
}

