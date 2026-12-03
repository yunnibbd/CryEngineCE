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
    float3 _0EmittanceMapGamma_1_2PomDisplacement_3;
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

constant float _96 = {};
constant float3 _97 = {};
constant float _98 = {};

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
    uint2 _117 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _119 = float(_117.x);
    float _121 = float(_117.y);
    float2 _122 = float2(_119, _121);
    float3x3 _129 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _132 = fast::normalize((in.in_var_TEXCOORD4 * _129) * float3((float2(1.0) / _122) * precise::min(_119, _121), 1.0));
    float4 _148 = BlendTex.sample(ssMaterialTrilinear, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0BlendMaskTiling_1SSSIndex_2_3.x));
    float _154 = fast::clamp(powr((in.in_var_COLOR0.w * _148.x) * (1.0 + PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.x), PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.z), 0.0, 1.0);
    float2 _155 = in.in_var_TEXCOORD0.xy * _122;
    float2 _160 = abs(dfdx(_155)) + abs(dfdy(_155));
    float2 _172 = (float2(_132.xy) * PER_MATERIAL._0EmittanceMapGamma_1_2PomDisplacement_3.z) / float2(_132.z * (-15.0));
    float2 _176 = in.in_var_TEXCOORD0.xy - (_172 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float4 _180 = heightTex.sample(ssMaterialTrilinear, _176);
    float _181 = _180.x;
    float2 _191 = _176 + _172;
    float4 _194 = float4(_191, 0.0, log2(precise::max(_160.x, _160.y)));
    float4 _198 = heightTex.sample(ssMaterialTrilinear, _191);
    float _199 = _198.x;
    float4 _211;
    float _214;
    float _216;
    float _216_copy;
    float _220;
    _211 = _194;
    _214 = 0.933333337306976318359375;
    _216 = _199 + (_154 * (Height2Tex.sample(ssMaterialTrilinear, (_194.xy * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _199));
    _220 = _181 + (_154 * (Height2Tex.sample(ssMaterialTrilinear, (_176 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y)).x - _181));
    float4 _212;
    float _215;
    float _217;
    for (int _218 = 0; _218 < 15; _211 = _212, _214 = _215, _216_copy = _216, _216 = _217, _218++, _220 = _216_copy)
    {
        if (_216 >= _214)
        {
            break;
        }
        _215 = _214 - 0.066666670143604278564453125;
        float2 _228 = _211.xy + _172;
        _212 = float4(_228.x, _228.y, _211.z, _211.w);
        float2 _231 = _228.xy;
        float4 _234 = heightTex.sample(ssMaterialTrilinear, _231, level(_211.w));
        float _235 = _234.x;
        _217 = _235 + (_154 * (Height2Tex.sample(ssMaterialTrilinear, float4(_231 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y, _98, _211.w).xy, level(_211.w)).x - _235));
    }
    float _248 = _214 + 0.066666670143604278564453125;
    float _249 = _214 - _216;
    float _250 = _248 - _220;
    float2 _251 = _172 * 15.0;
    float4 _257 = float4(_251, _251 + _176);
    float4 _259;
    _259 = _211;
    float4 _260;
    float _263;
    float _265;
    float _267;
    float _269;
    float _271;
    float _262 = _214;
    float _264 = _248;
    float _266 = _250;
    float _268 = _249;
    float _270 = 1.0;
    int _272 = 0;
    for (; _272 < 10; _259 = _260, _262 = _263, _264 = _265, _266 = _267, _268 = _269, _270 = _271, _272++)
    {
        if (abs(_270) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _285 = ((_264 * _268) - (_262 * _266)) / (_268 - _266);
        float2 _290 = (_257.xy * (-_285)) + _257.zw;
        _260 = float4(_290.x, _290.y, _259.z, _259.w);
        float2 _293 = _290.xy;
        float4 _296 = heightTex.sample(ssMaterialTrilinear, _293, level(_259.w));
        float _297 = _296.x;
        float2 _299 = _293 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
        _271 = _285 - (_297 + (_154 * (heightTex.sample(ssMaterialTrilinear, float4(_299, _98, _259.w).xy, level(_259.w)).x - _297)));
        bool _311 = _271 < 0.0;
        _263 = _311 ? _285 : _262;
        _265 = _311 ? _264 : _285;
        _267 = _311 ? _266 : _271;
        _269 = _311 ? _271 : _268;
    }
    float2 _316 = float3(_259.xy, _96).xy;
    float4 _319 = normalsTex.sample(ssMaterialAnisoHigh, _316);
    float3 _320 = float3(_319.y, _319.x, _97.z);
    float2 _321 = _319.yx;
    _320.z = sqrt(fast::clamp(1.0 + dot(_321, -_321), 0.0, 1.0));
    float2 _329 = _316 * PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.y;
    float4 _332 = Bump2Tex.sample(ssMaterialAnisoHigh, _329);
    float3 _333 = float3(_332.y, _332.x, _97.z);
    float2 _334 = _332.yx;
    _333.z = sqrt(fast::clamp(1.0 + dot(_334, -_334), 0.0, 1.0));
    float3 _341 = float3(_154);
    int2 _382 = int2(gl_FragCoord.xy);
    float3 _392 = fast::normalize(_129 * mix(_320, _333, _341)) * float3x3(CBPerViewGlobal.CV_ViewMatr[0].xyz, CBPerViewGlobal.CV_ViewMatr[1].xyz, CBPerViewGlobal.CV_ViewMatr[2].xyz);
    float2 _399 = (_392.xy * rsqrt((8.0 * _392.z) + 8.0)) + float2(0.5);
    bool _404 = (_382.x & 1) == (_382.y & 1);
    float3 _405 = sqrt(mix(diffuseTex.sample(ssMaterialAnisoHigh, _316).xyz, Diffuse2Tex.sample(ssMaterialAnisoHigh, _329).xyz, _341) * PER_MATERIAL.MatDifColor.xyz);
    float3 _413 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _405), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _405) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _405) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float2 _417 = select(_413.xz, _413.xy, bool2(_404));
    float4 _418 = float4(_417.x, _417.y, float4(0.0).z, float4(0.0).w);
    _418.z = _404 ? mix(PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _316).x, smoothness2Tex.sample(ssMaterialTrilinear, _329).x, _154) : _399.x;
    _418.w = _404 ? dot(mix(PER_MATERIAL.MatSpecColor.xyz, float3(PER_MATERIAL._0BlendFactor_1BlendLayer2Tiling_2BlendFalloff_3BlendLayer2Specular.w), _341), float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) : _399.y;
    out.out_var_SV_Target0 = _418;
    return out;
}

