#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vMotionBlurParams;
};

constant float _60 = {};

struct MotionBlurPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct MotionBlurPS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment MotionBlurPS_out MotionBlurPS(MotionBlurPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> MoBlur_VelTiles [[texture(0)]], texture2d<float> MoBlur_Vel [[texture(1)]], texture2d<float> MoBlur_Targ [[texture(2)]], sampler MoBlur_TargSampler [[sampler(0)]], sampler MoBlur_VelSampler [[sampler(1)]], float4 gl_FragCoord [[position]])
{
    MotionBlurPS_out out = {};
    int2 _66 = int2(fmod(gl_FragCoord.xy, float2(2.0)));
    float _75 = ((-0.25) + (0.5 * float(_66.x))) * ((-1.0) + (2.0 * float(_66.y)));
    float2 _111 = (float3(MoBlur_VelTiles.sample(MoBlur_VelSampler, float4(in.in_var_TEXCOORD0.xy + ((((abs(fract(gl_FragCoord.xy * PER_BATCH.vMotionBlurParams.xy) - float2(0.5)) * 2.0) * select(float2(0.0, 1.0), float2(1.0, 0.0), bool2(_75 < 0.0))) * (fract(float3(29156.4765625, 38273.5625, 47843.75390625) * sin(dot(in.in_var_TEXCOORD0.xy, float2(34.483001708984375, 89.63700103759765625)))).x - 0.5)) * PER_BATCH.vMotionBlurParams.xy), 0.0, 0.0).xy, level(0.0)).xy, _60).xy - float2(0.4980392158031463623046875)) * 2.0;
    float2 _117 = ((_111 * _111) * select(float2(-1.0), float2(1.0), _111 > float2(0.0))).xy * 0.16666667163372039794921875;
    float4 _125 = MoBlur_Vel.sample(MoBlur_VelSampler, float4(in.in_var_TEXCOORD0.xy, 0.0, 0.0).xy, level(0.0));
    float _126 = _125.z;
    float _128 = (_126 * _126) * 0.03125;
    float _130 = _125.w * 255.0;
    float2 _131 = _117 * _75;
    float2 _139 = float4(in.in_var_TEXCOORD0.xy + _131, 0.0, 0.0).xy;
    float4 _141 = MoBlur_Vel.sample(MoBlur_VelSampler, _139, level(0.0));
    float _142 = _141.z;
    float _144 = (_142 * _142) * 0.03125;
    float _146 = _141.w * 255.0;
    float2 _152 = float4(in.in_var_TEXCOORD0.xy - _131, 0.0, 0.0).xy;
    float4 _154 = MoBlur_Vel.sample(MoBlur_VelSampler, _152, level(0.0));
    float _155 = _154.z;
    float _157 = (_155 * _155) * 0.03125;
    float _159 = _154.w * 255.0;
    float _161 = 1.0 / length(_117);
    float _179 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_159 - _130)), float2(0.0), float2(1.0)), fast::clamp(float2(1.0) + (float2(_128, _157) * _161), float2(0.0), float2(1.0)));
    bool2 _182 = bool2(_146 > _159, _157 > _144);
    float _184 = all(_182) ? _179 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_146 - _130)), float2(0.0), float2(1.0)), fast::clamp(float2(1.0) + (float2(_128, _144) * _161), float2(0.0), float2(1.0)));
    float2 _207 = _117 * (1.0 + _75);
    float2 _215 = float4(in.in_var_TEXCOORD0.xy + _207, 0.0, 0.0).xy;
    float4 _217 = MoBlur_Vel.sample(MoBlur_VelSampler, _215, level(0.0));
    float _218 = _217.z;
    float _220 = (_218 * _218) * 0.03125;
    float _222 = _217.w * 255.0;
    float2 _228 = float4(in.in_var_TEXCOORD0.xy - _207, 0.0, 0.0).xy;
    float4 _230 = MoBlur_Vel.sample(MoBlur_VelSampler, _228, level(0.0));
    float _231 = _230.z;
    float _233 = (_231 * _231) * 0.03125;
    float _235 = _230.w * 255.0;
    float _251 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_235 - _130)), float2(0.0), float2(1.0)), fast::clamp(float2(_128, _233) * _161, float2(0.0), float2(1.0)));
    bool2 _254 = bool2(_222 > _235, _233 > _220);
    float _256 = all(_254) ? _251 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_222 - _130)), float2(0.0), float2(1.0)), fast::clamp(float2(_128, _220) * _161, float2(0.0), float2(1.0)));
    float2 _280 = _117 * (2.0 + _75);
    float2 _288 = float4(in.in_var_TEXCOORD0.xy + _280, 0.0, 0.0).xy;
    float4 _290 = MoBlur_Vel.sample(MoBlur_VelSampler, _288, level(0.0));
    float _291 = _290.z;
    float _293 = (_291 * _291) * 0.03125;
    float _295 = _290.w * 255.0;
    float2 _301 = float4(in.in_var_TEXCOORD0.xy - _280, 0.0, 0.0).xy;
    float4 _303 = MoBlur_Vel.sample(MoBlur_VelSampler, _301, level(0.0));
    float _304 = _303.z;
    float _306 = (_304 * _304) * 0.03125;
    float _308 = _303.w * 255.0;
    float _326 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_308 - _130)), float2(0.0), float2(1.0)), fast::clamp((float2(_128, _306) * _161) + float2(-1.0), float2(0.0), float2(1.0)));
    bool2 _329 = bool2(_295 > _308, _306 > _293);
    float _331 = all(_329) ? _326 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_295 - _130)), float2(0.0), float2(1.0)), fast::clamp((float2(_128, _293) * _161) + float2(-1.0), float2(0.0), float2(1.0)));
    out.out_var_SV_Target0 = ((((((float4(MoBlur_Targ.sample(MoBlur_TargSampler, _139, level(0.0)).xyz, 1.0) * _184) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _152, level(0.0)).xyz, 1.0) * (any(_182) ? _179 : _184))) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _215, level(0.0)).xyz, 1.0) * _256)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _228, level(0.0)).xyz, 1.0) * (any(_254) ? _251 : _256))) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _288, level(0.0)).xyz, 1.0) * _331)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _301, level(0.0)).xyz, 1.0) * (any(_329) ? _326 : _331))) * 0.16666667163372039794921875;
    return out;
}

