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
    char _m0_pad[464];
    float4 MatSpecColor;
    float4 MatEmissiveColor;
    char _m2_pad[112];
    float3 _0bendDetailFrequency_1bendDetailLeafAmplitude_2bendDetailBranchAmplitude_3;
    char _m3_pad[48];
    float2 _0BumpScale_1BackLightScale_2_3;
    float3 _0Layer1ReflectivityScale_1_2Layer2ReflectivityScale_3;
    float4 _0Layer1Thickness_1Layer1Smoothness_2Layer2Smoothness_3Layer2Thickness;
    char _m6_pad[16];
    float4 _0Layer0ReflectivityScale_1EmittanceMapGamma_2_3BumpMapTile;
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

struct layer_properties_t
{
    float roughness;
    spvUnsafeArray<float2, 3> eta;
    float tau;
    float3 albedo;
};

constant float2 _82 = {};
constant float3 _92 = {};
constant float2 _93 = {};

struct MultiLayeredMaterialsPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MultiLayeredMaterialsPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
    float4 in_var_TEXCOORD3 [[user(locn3)]];
    float4 in_var_TEXCOORD4 [[user(locn4)]];
};

fragment MultiLayeredMaterialsPS_out MultiLayeredMaterialsPS(MultiLayeredMaterialsPS_in in [[stage_in]], constant type_PER_MATERIAL& PER_MATERIAL [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> emittanceTex [[texture(0)]], texture2d_array<float> Fwd_SunShadowMask [[texture(1)]], texture2d<float> normalsTex [[texture(2)]], texture2d<float> smoothnessTex [[texture(3)]], texture2d<float> reflectivity0Tex [[texture(4)]], texture2d<float> diffuseTex [[texture(5)]], sampler ssMaterialTrilinear [[sampler(0)]], sampler ssMaterialAnisoHigh [[sampler(1)]])
{
    MultiLayeredMaterialsPS_out out = {};
    float4 _123 = normalsTex.sample(ssMaterialAnisoHigh, (in.in_var_TEXCOORD0.xy * PER_MATERIAL._0Layer0ReflectivityScale_1EmittanceMapGamma_2_3BumpMapTile.w));
    float3 _124 = float3(_123.y, _123.x, _92.z);
    float2 _125 = _123.yx;
    _124.z = sqrt(fast::clamp(1.0 + dot(_125, -_125), 0.0, 1.0));
    float3 _133 = fast::normalize(float3x3(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz, cross(in.in_var_TEXCOORD1.xyz, in.in_var_TEXCOORD2.xyz) * in.in_var_TEXCOORD1.w) * _124);
    float _141 = 1.0 - PER_MATERIAL._0Layer0ReflectivityScale_1EmittanceMapGamma_2_3BumpMapTile.x;
    float _143 = 1.0 + PER_MATERIAL._0Layer0ReflectivityScale_1EmittanceMapGamma_2_3BumpMapTile.x;
    float _148 = sqrt(reflectivity0Tex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x * precise::min((_141 * _141) / (_143 * _143), 0.9900000095367431640625));
    float2 _153;
    _153.x = precise::max((1.0 + _148) / (1.0 - _148), 1.00100004673004150390625);
    float _167 = 1.0 - (PER_MATERIAL.MatSpecColor.w * smoothnessTex.sample(ssMaterialTrilinear, in.in_var_TEXCOORD0.xy).x);
    float2 _172 = (in.in_var_TEXCOORD4.xy / float2(in.in_var_TEXCOORD4.w)) * CBPerViewGlobal.CV_ScreenSize.xy;
    int3 _178 = int4(int(_172.x), int(_172.y), 0, 0).xyz;
    spvUnsafeArray<float2, 3> _191 = spvUnsafeArray<float2, 3>({ _153, _82, _82 });
    spvUnsafeArray<layer_properties_t, 1> _193 = spvUnsafeArray<layer_properties_t, 1>({ layer_properties_t{ _167 * _167, _191, 0.0, diffuseTex.sample(ssMaterialAnisoHigh, in.in_var_TEXCOORD0.xy).xyz } });
    spvUnsafeArray<layer_properties_t, 1> _95 = _193;
    float _195 = precise::max(0.0, dot(CBPerViewGlobal.CV_SunLightDir.xyz, _133));
    float3 _208;
    float3 _212;
    float3 _218;
    _208 = -fast::normalize(in.in_var_TEXCOORD3.xyz);
    _212 = CBPerViewGlobal.CV_SunLightDir.xyz;
    _218 = float3(0.0);
    float _198;
    float _201;
    float _203;
    float _205;
    float _207;
    float3 _209;
    float _211;
    float3 _213;
    float _215;
    bool _217;
    float3 _219;
    float _197 = 0.0;
    float _200 = 1.0;
    float _202 = 1.0;
    float _204 = 0.0;
    float _206 = 0.0;
    float _210 = 1.0;
    float _214 = _195;
    bool _216 = false;
    int _220 = 0;
    for (; _220 >= 0; _197 = _198, _200 = _201, _202 = _203, _204 = _205, _206 = _207, _208 = _209, _210 = _211, _212 = _213, _214 = _215, _216 = _217, _218 = _219, _220--)
    {
        bool _232 = _220 == 0;
        if ((_232 || (_95[_220].tau > 0.0)) && (!_216))
        {
            float _241 = precise::min(1.0, _95[_220].tau * 40.0);
            float _244 = (_220 > 0) ? mix(_210, _95[_220].eta[0].x, _241) : _95[_220].eta[0].x;
            float _245 = _210 / _244;
            bool _251 = (1.0 - ((_245 * _245) * (1.0 - (_214 * _214)))) < 0.0;
            float3 _254 = -refract(-_212, _133, _245);
            float _256 = precise::max(0.0, dot(_254, _133));
            float _258 = powr(fast::clamp(_95[_220].roughness, 0.0, 1.0), 1.10000002384185791015625);
            float _260 = _258 / (1.0 - _258);
            float _281;
            float _282;
            float _283;
            float _284;
            float _285;
            if (_251)
            {
                _281 = 0.0;
                _282 = 1.0;
                _283 = 1.0;
                _284 = 1.0;
                _285 = 1.0;
            }
            else
            {
                float _264 = _245 * _214;
                float _267 = (_264 - _256) / (_264 + _256);
                float _268 = _245 * _256;
                float _271 = (_214 - _268) / (_268 + _214);
                float2 _273 = -float2(_267, _271);
                float _276 = _273.x;
                float _278 = _273.y;
                _281 = _241 * _260;
                _282 = _278 * _278;
                _283 = _276 * _276;
                _284 = _271 * _271;
                _285 = _267 * _267;
            }
            float _286 = mix(_285, _284, 0.5);
            float _287 = mix(_283, _282, 0.5);
            float _288 = 1.0 - _286;
            float _289 = 1.0 - _287;
            float3 _292 = -refract(-_208, _133, _245);
            float _294 = (_206 + _260) + _204;
            float _295 = _202 * _200;
            float3 _298 = mix(float3(_285), float3(_284), float3(0.5));
            float _307 = _232 ? 0.0 : exp((-_95[_220].tau) / precise::max(9.9999999392252902907785028219223e-09, _214));
            float _338;
            float _339;
            float _340;
            float _341;
            float _342;
            if (true && (!_251))
            {
                float _317 = (((_260 + _204) * _197) * _286) / (1.0 - (_197 * _286));
                float _326 = 1.0 / (1.0 - ((_307 * _197) * _286));
                _338 = _287 + (((((_307 * _307) * _197) * _288) * _289) * _326);
                _339 = ((_307 * _200) * _289) * _326;
                _340 = ((_307 * _202) * _288) * _326;
                _341 = (_281 + _204) + _317;
                _342 = (_206 + _281) + _317;
            }
            else
            {
                _338 = _197;
                _339 = _200;
                _340 = _202;
                _341 = _204;
                _342 = _206;
            }
            float _359;
            do
            {
                if (!((as_type<uint>(_294) & 2139095040u) != 2139095040u))
                {
                    _359 = 1.0;
                    break;
                }
                _359 = powr(_294 / (1.0 + _294), 0.90909087657928466796875);
                break;
            } while(false);
            float _361 = precise::max(_359 * _359, 9.9999999600419720025001879548654e-12);
            float _362 = _361 * _361;
            float _366 = precise::max(0.0, dot(_133, fast::normalize(_292 + _254)));
            float _370 = ((_362 - 1.0) * (_366 * _366)) + 1.0;
            float _376 = precise::max(0.0, dot(_133, _254));
            float _378 = precise::max(0.0, dot(_133, _292));
            float _379 = 1.0 - _362;
            _198 = _338;
            _201 = _339;
            _203 = _340;
            _205 = _341;
            _207 = _342;
            _209 = _292;
            _211 = _244;
            _213 = _254;
            _215 = _256;
            _217 = _251;
            _219 = _218 + (((((_298 * _295) / (float3(1.0) - (_298 * _197))) * precise::max(0.0, (1.0 / ((_378 + sqrt((_379 * (_378 * _378)) + _362)) * (_376 + sqrt((_379 * (_376 * _376)) + _362)))) * (_362 / precise::max(9.9999999600419720025001879548654e-12, 3.141499996185302734375 * (_370 * _370))))) + (((_95[_220].albedo * (1.0 - (_307 * _307))) * _295).xyz * float3(0.318319261074066162109375))) * _195);
        }
        else
        {
            _198 = _197;
            _201 = _200;
            _203 = _202;
            _205 = _204;
            _207 = _206;
            _209 = _208;
            _211 = _210;
            _213 = _212;
            _215 = _214;
            _217 = _216;
            _219 = _218;
        }
    }
    float3 _406 = (PER_MATERIAL.MatEmissiveColor.xyz * PER_MATERIAL.MatEmissiveColor.w) * 0.100000001490116119384765625;
    float3 _431;
    if (dot(_406, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)) > 0.0)
    {
        float4 _417 = emittanceTex.sample(ssMaterialAnisoHigh, float2(in.in_var_TEXCOORD0.xy));
        float3 _418 = _417.xyz;
        _431 = _406 * ((_418 * powr(precise::max(dot(_418, float3(0.2125999927520751953125, 0.715200006961822509765625, 0.072200000286102294921875)), 9.9999999747524270787835121154785e-07), PER_MATERIAL._0Layer0ReflectivityScale_1EmittanceMapGamma_2_3BumpMapTile.y - 1.0)).xyz * _417.w).xyz;
    }
    else
    {
        _431 = _406;
    }
    float3 _432 = (_218 * (CBPerViewGlobal.CV_SunColor.xyz * (1.0 - Fwd_SunShadowMask.read(uint2(_178.xy), uint(_178.z), 0).x)).x) + _431;
    out.out_var_SV_Target0 = float4(_432.x, _432.y, _432.z, float4(0.0).w);
    return out;
}

