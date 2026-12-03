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
    char _m0_pad[448];
    float4 MatDifColor;
    float4 MatSpecColor;
    char _m2_pad[128];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float3 _0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3;
    float4 _0_1_2HeightBias_3SelfShadowStrength;
    char _m5_pad[64];
    float2 _0_1SSSIndex_2_3;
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
};

constant float _127 = {};
constant float3 _128 = {};
constant float4 _130 = {};

constant spvUnsafeArray<float, 4> _116 = spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 });
constant spvUnsafeArray<float, 4> _117 = spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 });
constant spvUnsafeArray<float, 4> _118 = spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 });
constant spvUnsafeArray<float, 4> _119 = spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 });
constant spvUnsafeArray<spvUnsafeArray<float, 4>, 4> _120 = spvUnsafeArray<spvUnsafeArray<float, 4>, 4>({ spvUnsafeArray<float, 4>({ 0.0, 0.75, 0.1875, 0.9375 }), spvUnsafeArray<float, 4>({ 0.5, 0.25, 0.6875, 0.4375 }), spvUnsafeArray<float, 4>({ 0.125, 0.875, 0.0625, 0.8125 }), spvUnsafeArray<float, 4>({ 0.625, 0.375, 0.5625, 0.3125 }) });

struct Common_ZPassPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
    float4 out_var_SV_Target1 [[color(1)]];
    float4 out_var_SV_Target2 [[color(2)]];
    float4 out_var_SV_Target3 [[color(3)]];
};

struct Common_ZPassPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_COLOR0 [[user(locn4)]];
    float3 in_var_TEXCOORD4 [[user(locn5)]];
    float3 in_var_TEXCOORD5 [[user(locn6)]];
};

fragment Common_ZPassPS_out Common_ZPassPS(Common_ZPassPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], texture2d<float> normalsTex [[texture(0)]], texture2d<float> normalsFittingTex [[texture(1)]], texture2d<float> smoothnessTex [[texture(2)]], texture2d<float> diffuseTex [[texture(3)]], texture2d<float> heightTex [[texture(4)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssPointClamp [[sampler(1)]], sampler ssMaterialAnisoHigh [[sampler(2)]], float4 gl_FragCoord [[position]], bool gl_FrontFacing [[front_facing]])
{
    Common_ZPassPS_out out = {};
    float2 out_var_SV_Target3 = {};
    uint2 _154 = uint2(normalsTex.get_width(), normalsTex.get_height());
    float _156 = float(_154.x);
    float _158 = float(_154.y);
    float2 _159 = float2(_156, _158);
    float3 _165 = float3((float2(1.0) / _159) * precise::min(_156, _158), 1.0);
    float3x3 _166 = float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, in.in_var_TEXCOORD3.xyz * (gl_FrontFacing ? 1.0 : (-1.0)));
    float3 _169 = fast::normalize((in.in_var_TEXCOORD4 * _166) * _165);
    float2 _171 = in.in_var_TEXCOORD0.xy * _159;
    float2 _176 = abs(dfdx(_171)) + abs(dfdy(_171));
    float2 _188 = (float2(_169.xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z) / float2(_169.z * (-15.0));
    float2 _192 = in.in_var_TEXCOORD0.xy - (_188 * ((1.0 - PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.z) * 15.0));
    float2 _198 = _192 + _188;
    float4 _208;
    float _211;
    float _213;
    float _213_copy;
    float _217;
    _208 = float4(_198, 0.0, log2(precise::max(_176.x, _176.y)));
    _211 = 0.933333337306976318359375;
    _213 = heightTex.sample(ssMaterialTrilinear, _198).x;
    _217 = heightTex.sample(ssMaterialTrilinear, _192).x;
    float4 _209;
    float _212;
    float _214;
    for (int _215 = 0; _215 < 15; _208 = _209, _211 = _212, _213_copy = _213, _213 = _214, _215++, _217 = _213_copy)
    {
        if (_213 >= _211)
        {
            break;
        }
        _212 = _211 - 0.066666670143604278564453125;
        float2 _225 = _208.xy + _188;
        _209 = float4(_225.x, _225.y, _208.z, _208.w);
        _214 = heightTex.sample(ssMaterialTrilinear, _225.xy, level(_208.w)).x;
    }
    float _232 = _211 + 0.066666670143604278564453125;
    float _233 = _211 - _213;
    float _234 = _232 - _217;
    float2 _235 = _188 * 15.0;
    float4 _241 = float4(_235, _235 + _192);
    float4 _243;
    _243 = _208;
    float4 _244;
    float _247;
    float _249;
    float _251;
    float _253;
    float _255;
    float _246 = _211;
    float _248 = _232;
    float _250 = _234;
    float _252 = _233;
    float _254 = 1.0;
    int _256 = 0;
    for (; _256 < 10; _243 = _244, _246 = _247, _248 = _249, _250 = _251, _252 = _253, _254 = _255, _256++)
    {
        if (abs(_254) <= 0.00999999977648258209228515625)
        {
            break;
        }
        float _269 = ((_248 * _252) - (_246 * _250)) / (_252 - _250);
        float2 _274 = (_241.xy * (-_269)) + _241.zw;
        _244 = float4(_274.x, _274.y, _243.z, _243.w);
        _255 = _269 - heightTex.sample(ssMaterialTrilinear, _274.xy, level(_243.w)).x;
        bool _282 = _255 < 0.0;
        _247 = _282 ? _269 : _246;
        _249 = _282 ? _248 : _269;
        _251 = _282 ? _250 : _255;
        _253 = _282 ? _255 : _252;
    }
    int2 _289 = int2(gl_FragCoord.xy);
    if ((float((CBPerDraw.CD_CustomData.w > 0.0) ? 1 : (-1)) * (_120[_289.y & 3][_289.x & 3] - abs(CBPerDraw.CD_CustomData.w))) < 0.0)
    {
        discard_fragment();
    }
    float2 _306 = float3(_243.xy, _127).xy;
    float4 _309 = normalsTex.sample(ssMaterialAnisoHigh, _306);
    float3 _310 = float3(_309.y, _309.x, _128.z);
    float2 _311 = _309.yx;
    _310.z = sqrt(fast::clamp(1.0 + dot(_311, -_311), 0.0, 1.0));
    float2 _355 = float2(fast::normalize((CBPerViewGlobal.CV_SunLightDir.xyz * _166) * _165).xy) * PER_MATERIAL._0EmittanceMapGamma_1ObmDisplacement_2PomDisplacement_3.z;
    float4 _359 = heightTex.sample(ssMaterialTrilinear, _306);
    float4 _366 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 1.0)));
    float4 _374 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 0.875)));
    float4 _382 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 0.75)));
    float4 _390 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 0.625)));
    float4 _398 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 0.5)));
    float4 _406 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 0.375)));
    float4 _414 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 0.25)));
    float4 _422 = heightTex.sample(ssMaterialTrilinear, (_306 + (_355 * 0.125)));
    int _429 = (PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w > 0.0) ? 2 : int(PER_MATERIAL._0_1SSSIndex_2_3.y != 0.0);
    float3 _431 = (fast::normalize(_166 * _310) * 0.5) + float3(0.5);
    float4 _432 = float4(_431.x, _431.y, _431.z, float4(0.0).w);
    _432.w = 0.0;
    float3 _439 = fast::normalize(((_432.xyz * 2.0) - float3(1.0)).xyz).xyz;
    float3 _440 = abs(_439);
    float _441 = _440.z;
    float _443 = _440.y;
    float _445 = precise::max(_441, precise::max(_440.x, _443));
    float2 _454 = select(_440.xy, select(_440.xz, _440.yz, bool2(_443 < _445)), bool2(_441 < _445));
    float2 _460 = select(_454, _454.yx, bool2(_454.x < _454.y));
    float _461 = _460.x;
    float3 _477 = (((_439 / float3(_445)).xyz * normalsFittingTex.sample(ssPointClamp, float4(_461, _460.y / _461, 0.0, 0.0).xy, level(0.0)).w).xyz * 0.5) + float3(0.5);
    float4 _478 = float4(_477.x, _477.y, _477.z, _432.w);
    float3 _479 = sqrt((diffuseTex.sample(ssMaterialAnisoHigh, _306).xyz * in.in_var_COLOR0.xyz) * PER_MATERIAL.MatDifColor.xyz);
    float4 _480 = float4(_479.x, _479.y, _479.z, float4(0.0).w);
    _480.w = 0.0;
    float4 _482;
    _482.x = PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, _306).x;
    float3 _483 = sqrt(PER_MATERIAL.MatSpecColor.xyz);
    float3 _491 = float3(dot(float3(0.2989999949932098388671875, 0.58700001239776611328125, 0.114000000059604644775390625), _483), (dot(float3(-0.16869999468326568603515625, -0.33120000362396240234375, 0.5), _483) * 0.4980392158031463623046875) + 0.4980392158031463623046875, (dot(float3(0.5, -0.4185999929904937744140625, -0.081299997866153717041015625), _483) * 0.4980392158031463623046875) + 0.4980392158031463623046875);
    float4 _492 = float4(_482.x, _491.x, _491.y, _491.z);
    float4 _511;
    float4 _512;
    float4 _513;
    if (_429 == 1)
    {
        float4 _508 = _480;
        _508.w = (fract(PER_MATERIAL._0_1SSSIndex_2_3.y) > 0.00999999977648258209228515625) ? (PER_MATERIAL._0_1SSSIndex_2_3.y * 0.2502443790435791015625) : 0.0;
        float4 _509 = _478;
        _509.w = 0.0;
        _511 = _508;
        _512 = float4(_492.x, _492.y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).y, float3(0.0, 0.4980392158031463623046875, 0.4980392158031463623046875).z);
        _513 = _509;
    }
    else
    {
        float4 _503;
        if (_429 == 2)
        {
            float4 _502 = _492;
            _502.z = (fast::clamp((precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(precise::max(0.0, _366.x), _374.x), _382.x), _390.x), _398.x), _406.x), _414.x), _422.x) - _359.x) * PER_MATERIAL._0_1_2HeightBias_3SelfShadowStrength.w, 0.0, 1.0) * 0.4980392158031463623046875) + 0.4980392158031463623046875;
            _503 = _502;
        }
        else
        {
            _503 = _492;
        }
        _511 = _480;
        _512 = _503;
        _513 = _478;
    }
    float4 _519 = _513;
    _519.w = (float(_429) + (_513.w * 0.99609375)) * 0.2502443790435791015625;
    float2 _531 = ((in.in_var_TEXCOORD5.xy / float2(in.in_var_TEXCOORD5.z)) - (gl_FragCoord.xy * (CBPerViewGlobal.CV_ScreenSize.zw * 2.0))) * 1.0;
    out.out_var_SV_Target0 = _519;
    out.out_var_SV_Target1 = _511;
    out.out_var_SV_Target2 = _512;
    out_var_SV_Target3 = ((sqrt(abs(_531)) * select(float2(-1.0), float2(1.0), _531 > float2(0.0))) * 0.5) + float2(0.4980392158031463623046875);
    out.out_var_SV_Target3.xy = out_var_SV_Target3;
    return out;
}

