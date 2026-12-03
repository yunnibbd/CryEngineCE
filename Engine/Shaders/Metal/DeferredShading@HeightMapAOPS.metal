#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 HMAO_TexToWorldScale;
    float4 PS_NearFarClipDist;
    float4 HMAO_TexToWorldTranslation;
    float4 HMAO_Params;
    float4x4 HMAO_Transform;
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

struct HeightMapAOPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct HeightMapAOPS_in
{
    float4 in_var_TEXCOORD1 [[user(locn1)]];
};

fragment HeightMapAOPS_out HeightMapAOPS(HeightMapAOPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(1)]], texture2d<float> HMAO_AODepth [[texture(0)]], texture2d<float> HMAO_sceneDepth [[texture(1)]], sampler HMAO_AOZSampler [[sampler(0)]], float4 gl_FragCoord [[position]])
{
    HeightMapAOPS_out out = {};
    float4 _90 = HMAO_sceneDepth.read(uint2(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy), 0);
    float _91 = _90.x;
    float _92 = _90.y;
    float _97 = dot(fract((gl_FragCoord.xy - float2(0.5)) * float2(0.20000000298023223876953125)), float2(1.0, 0.20000000298023223876953125));
    float _100 = 7.5 * PER_BATCH.HMAO_Params.y;
    float _101 = 6.283100128173828125 * _97;
    float _102 = sin(_101);
    float _103 = cos(_101);
    float3 _110 = float3(in.in_var_TEXCOORD1.xyz);
    float3 _115 = (_110 * _91) + CBPerViewGlobal.CV_WorldViewPosition.xyz;
    float _120 = precise::min((_91 * PER_BATCH.PS_NearFarClipDist.y) * 0.0333333350718021392822265625, 3.0);
    float2x2 _121 = float2x2(float2(_103, _102), float2(-_102, _103));
    float _127 = PER_BATCH.HMAO_TexToWorldTranslation.z - _115.z;
    float4 _133 = float4(_115, 1.0) * PER_BATCH.HMAO_Transform;
    float _135;
    float _138;
    _135 = 0.0;
    _138 = 0.0;
    for (int _140 = 0; _140 < 16; )
    {
        uint _144 = uint(_140);
        uint _149 = (_144 << 16u) | (_144 >> 16u);
        uint _154 = ((_149 & 1431655765u) << 1u) | ((_149 & 2863311530u) >> 1u);
        uint _159 = ((_154 & 858993459u) << 2u) | ((_154 & 3435973836u) >> 2u);
        uint _164 = ((_159 & 252645135u) << 4u) | ((_159 & 4042322160u) >> 4u);
        float2 _176 = (_121 * ((float2(float(_144) * 0.0625, float(((_164 & 16711935u) << 8u) | ((_164 & 4278255360u) >> 8u)) * 2.3283064365386962890625e-10) * 2.0) - float2(1.0))) * _100;
        float2 _177 = _133.xy;
        float2 _178 = _177 + _176;
        float3 _194 = float3(PER_BATCH.HMAO_TexToWorldScale.xyz);
        float3 _195 = float3(_176, HMAO_AODepth.sample(HMAO_AOZSampler, float4(_178, 0.0, _120).xy, level(_120)).x) * _194;
        float _196 = _127 - 0.5;
        float _198 = _195.z + _196;
        float3 _199 = _195;
        _199.z = _198;
        float2 _200 = _177 - _176;
        float3 _212 = float3(-_176, HMAO_AODepth.sample(HMAO_AOZSampler, float4(_200, 0.0, _120).xy, level(_120)).x) * _194;
        float _214 = _212.z + _196;
        float3 _215 = _212;
        _215.z = _214;
        _135 += precise::max(0.0, precise::min(3.141499996185302734375, acos(fast::normalize(_199).z) + acos(fast::normalize(_215).z)));
        _138 += (_198 + _214);
        _140++;
        continue;
    }
    float _234 = fast::clamp(cos(_135 * 0.03125) * (1.0 - fast::clamp(((_138 * 0.03125) - 25.0) * 0.1500000059604644775390625, 0.0, 1.0)), 0.0, 1.0);
    float _362;
    if (PER_BATCH.HMAO_Params.z > 0.0)
    {
        float _241 = 6.283100128173828125 * (_97 + 0.25);
        float _242 = sin(_241);
        float _243 = cos(_241);
        float3 _248 = (_110 * _92) + CBPerViewGlobal.CV_WorldViewPosition.xyz;
        float _251 = precise::min((_92 * PER_BATCH.PS_NearFarClipDist.y) * 0.0333333350718021392822265625, 3.0);
        float2x2 _252 = float2x2(float2(_243, _242), float2(-_242, _243));
        float _256 = PER_BATCH.HMAO_TexToWorldTranslation.z - _248.z;
        float4 _260 = float4(_248, 1.0) * PER_BATCH.HMAO_Transform;
        float _262;
        float _265;
        _262 = 0.0;
        _265 = 0.0;
        for (int _267 = 0; _267 < 16; )
        {
            uint _271 = uint(_267);
            uint _276 = (_271 << 16u) | (_271 >> 16u);
            uint _281 = ((_276 & 1431655765u) << 1u) | ((_276 & 2863311530u) >> 1u);
            uint _286 = ((_281 & 858993459u) << 2u) | ((_281 & 3435973836u) >> 2u);
            uint _291 = ((_286 & 252645135u) << 4u) | ((_286 & 4042322160u) >> 4u);
            float2 _303 = (_252 * ((float2(float(_271) * 0.0625, float(((_291 & 16711935u) << 8u) | ((_291 & 4278255360u) >> 8u)) * 2.3283064365386962890625e-10) * 2.0) - float2(1.0))) * _100;
            float2 _304 = _260.xy;
            float2 _305 = _304 + _303;
            float3 _321 = float3(PER_BATCH.HMAO_TexToWorldScale.xyz);
            float3 _322 = float3(_303, HMAO_AODepth.sample(HMAO_AOZSampler, float4(_305, 0.0, _251).xy, level(_251)).x) * _321;
            float _323 = _256 - 0.5;
            float _325 = _322.z + _323;
            float3 _326 = _322;
            _326.z = _325;
            float2 _327 = _304 - _303;
            float3 _339 = float3(-_303, HMAO_AODepth.sample(HMAO_AOZSampler, float4(_327, 0.0, _251).xy, level(_251)).x) * _321;
            float _341 = _339.z + _323;
            float3 _342 = _339;
            _342.z = _341;
            _262 += precise::max(0.0, precise::min(3.141499996185302734375, acos(fast::normalize(_326).z) + acos(fast::normalize(_342).z)));
            _265 += (_325 + _341);
            _267++;
            continue;
        }
        _362 = fast::clamp(cos(_262 * 0.03125) * (1.0 - fast::clamp(((_265 * 0.03125) - 25.0) * 0.1500000059604644775390625, 0.0, 1.0)), 0.0, 1.0);
    }
    else
    {
        _362 = _234;
    }
    float4 _368 = float4(0.0);
    _368.x = fast::clamp(1.0 - (_234 * PER_BATCH.HMAO_Params.x), 0.0, 1.0);
    _368.y = fast::clamp(1.0 - (_362 * PER_BATCH.HMAO_Params.x), 0.0, 1.0);
    out.out_var_SV_Target0 = _368;
    return out;
}

