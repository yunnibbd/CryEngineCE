#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 vMotionBlurParams;
};

constant float _72 = {};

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
    int2 _78 = int2(fmod(gl_FragCoord.xy, float2(2.0)));
    float _87 = ((-0.25) + (0.5 * float(_78.x))) * ((-1.0) + (2.0 * float(_78.y)));
    float2 _123 = (float3(MoBlur_VelTiles.sample(MoBlur_VelSampler, float4(in.in_var_TEXCOORD0.xy + ((((abs(fract(gl_FragCoord.xy * PER_BATCH.vMotionBlurParams.xy) - float2(0.5)) * 2.0) * select(float2(0.0, 1.0), float2(1.0, 0.0), bool2(_87 < 0.0))) * (fract(float3(29156.4765625, 38273.5625, 47843.75390625) * sin(dot(in.in_var_TEXCOORD0.xy, float2(34.483001708984375, 89.63700103759765625)))).x - 0.5)) * PER_BATCH.vMotionBlurParams.xy), 0.0, 0.0).xy, level(0.0)).xy, _72).xy - float2(0.4980392158031463623046875)) * 2.0;
    float2 _129 = ((_123 * _123) * select(float2(-1.0), float2(1.0), _123 > float2(0.0))).xy * 0.071428574621677398681640625;
    float4 _137 = MoBlur_Vel.sample(MoBlur_VelSampler, float4(in.in_var_TEXCOORD0.xy, 0.0, 0.0).xy, level(0.0));
    float _138 = _137.z;
    float _140 = (_138 * _138) * 0.03125;
    float _142 = _137.w * 255.0;
    float2 _143 = _129 * _87;
    float2 _151 = float4(in.in_var_TEXCOORD0.xy + _143, 0.0, 0.0).xy;
    float4 _153 = MoBlur_Vel.sample(MoBlur_VelSampler, _151, level(0.0));
    float _154 = _153.z;
    float _156 = (_154 * _154) * 0.03125;
    float _158 = _153.w * 255.0;
    float2 _164 = float4(in.in_var_TEXCOORD0.xy - _143, 0.0, 0.0).xy;
    float4 _166 = MoBlur_Vel.sample(MoBlur_VelSampler, _164, level(0.0));
    float _167 = _166.z;
    float _169 = (_167 * _167) * 0.03125;
    float _171 = _166.w * 255.0;
    float _173 = 1.0 / length(_129);
    float _191 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_171 - _142)), float2(0.0), float2(1.0)), fast::clamp(float2(1.0) + (float2(_140, _169) * _173), float2(0.0), float2(1.0)));
    bool2 _194 = bool2(_158 > _171, _169 > _156);
    float _196 = all(_194) ? _191 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_158 - _142)), float2(0.0), float2(1.0)), fast::clamp(float2(1.0) + (float2(_140, _156) * _173), float2(0.0), float2(1.0)));
    float2 _219 = _129 * (1.0 + _87);
    float2 _227 = float4(in.in_var_TEXCOORD0.xy + _219, 0.0, 0.0).xy;
    float4 _229 = MoBlur_Vel.sample(MoBlur_VelSampler, _227, level(0.0));
    float _230 = _229.z;
    float _232 = (_230 * _230) * 0.03125;
    float _234 = _229.w * 255.0;
    float2 _240 = float4(in.in_var_TEXCOORD0.xy - _219, 0.0, 0.0).xy;
    float4 _242 = MoBlur_Vel.sample(MoBlur_VelSampler, _240, level(0.0));
    float _243 = _242.z;
    float _245 = (_243 * _243) * 0.03125;
    float _247 = _242.w * 255.0;
    float _263 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_247 - _142)), float2(0.0), float2(1.0)), fast::clamp(float2(_140, _245) * _173, float2(0.0), float2(1.0)));
    bool2 _266 = bool2(_234 > _247, _245 > _232);
    float _268 = all(_266) ? _263 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_234 - _142)), float2(0.0), float2(1.0)), fast::clamp(float2(_140, _232) * _173, float2(0.0), float2(1.0)));
    float2 _292 = _129 * (2.0 + _87);
    float2 _300 = float4(in.in_var_TEXCOORD0.xy + _292, 0.0, 0.0).xy;
    float4 _302 = MoBlur_Vel.sample(MoBlur_VelSampler, _300, level(0.0));
    float _303 = _302.z;
    float _305 = (_303 * _303) * 0.03125;
    float _307 = _302.w * 255.0;
    float2 _313 = float4(in.in_var_TEXCOORD0.xy - _292, 0.0, 0.0).xy;
    float4 _315 = MoBlur_Vel.sample(MoBlur_VelSampler, _313, level(0.0));
    float _316 = _315.z;
    float _318 = (_316 * _316) * 0.03125;
    float _320 = _315.w * 255.0;
    float _338 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_320 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _318) * _173) + float2(-1.0), float2(0.0), float2(1.0)));
    bool2 _341 = bool2(_307 > _320, _318 > _305);
    float _343 = all(_341) ? _338 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_307 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _305) * _173) + float2(-1.0), float2(0.0), float2(1.0)));
    float2 _367 = _129 * (3.0 + _87);
    float2 _375 = float4(in.in_var_TEXCOORD0.xy + _367, 0.0, 0.0).xy;
    float4 _377 = MoBlur_Vel.sample(MoBlur_VelSampler, _375, level(0.0));
    float _378 = _377.z;
    float _380 = (_378 * _378) * 0.03125;
    float _382 = _377.w * 255.0;
    float2 _388 = float4(in.in_var_TEXCOORD0.xy - _367, 0.0, 0.0).xy;
    float4 _390 = MoBlur_Vel.sample(MoBlur_VelSampler, _388, level(0.0));
    float _391 = _390.z;
    float _393 = (_391 * _391) * 0.03125;
    float _395 = _390.w * 255.0;
    float _413 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_395 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _393) * _173) + float2(-2.0), float2(0.0), float2(1.0)));
    bool2 _416 = bool2(_382 > _395, _393 > _380);
    float _418 = all(_416) ? _413 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_382 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _380) * _173) + float2(-2.0), float2(0.0), float2(1.0)));
    float4 _440 = (((((((float4(MoBlur_Targ.sample(MoBlur_TargSampler, _151, level(0.0)).xyz, 1.0) * _196) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _164, level(0.0)).xyz, 1.0) * (any(_194) ? _191 : _196))) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _227, level(0.0)).xyz, 1.0) * _268)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _240, level(0.0)).xyz, 1.0) * (any(_266) ? _263 : _268))) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _300, level(0.0)).xyz, 1.0) * _343)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _313, level(0.0)).xyz, 1.0) * (any(_341) ? _338 : _343))) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _375, level(0.0)).xyz, 1.0) * _418)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _388, level(0.0)).xyz, 1.0) * (any(_416) ? _413 : _418));
    float2 _442 = _129 * (4.0 + _87);
    float2 _450 = float4(in.in_var_TEXCOORD0.xy + _442, 0.0, 0.0).xy;
    float4 _452 = MoBlur_Vel.sample(MoBlur_VelSampler, _450, level(0.0));
    float _453 = _452.z;
    float _455 = (_453 * _453) * 0.03125;
    float _457 = _452.w * 255.0;
    float2 _463 = float4(in.in_var_TEXCOORD0.xy - _442, 0.0, 0.0).xy;
    float4 _465 = MoBlur_Vel.sample(MoBlur_VelSampler, _463, level(0.0));
    float _466 = _465.z;
    float _468 = (_466 * _466) * 0.03125;
    float _470 = _465.w * 255.0;
    float _488 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_470 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _468) * _173) + float2(-3.0), float2(0.0), float2(1.0)));
    bool2 _491 = bool2(_457 > _470, _468 > _455);
    float _493 = all(_491) ? _488 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_457 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _455) * _173) + float2(-3.0), float2(0.0), float2(1.0)));
    float2 _517 = _129 * (5.0 + _87);
    float2 _525 = float4(in.in_var_TEXCOORD0.xy + _517, 0.0, 0.0).xy;
    float4 _527 = MoBlur_Vel.sample(MoBlur_VelSampler, _525, level(0.0));
    float _528 = _527.z;
    float _530 = (_528 * _528) * 0.03125;
    float _532 = _527.w * 255.0;
    float2 _538 = float4(in.in_var_TEXCOORD0.xy - _517, 0.0, 0.0).xy;
    float4 _540 = MoBlur_Vel.sample(MoBlur_VelSampler, _538, level(0.0));
    float _541 = _540.z;
    float _543 = (_541 * _541) * 0.03125;
    float _545 = _540.w * 255.0;
    float _563 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_545 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _543) * _173) + float2(-4.0), float2(0.0), float2(1.0)));
    bool2 _566 = bool2(_532 > _545, _543 > _530);
    float _568 = all(_566) ? _563 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_532 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _530) * _173) + float2(-4.0), float2(0.0), float2(1.0)));
    float2 _592 = _129 * (6.0 + _87);
    float2 _600 = float4(in.in_var_TEXCOORD0.xy + _592, 0.0, 0.0).xy;
    float4 _602 = MoBlur_Vel.sample(MoBlur_VelSampler, _600, level(0.0));
    float _603 = _602.z;
    float _605 = (_603 * _603) * 0.03125;
    float _607 = _602.w * 255.0;
    float2 _613 = float4(in.in_var_TEXCOORD0.xy - _592, 0.0, 0.0).xy;
    float4 _615 = MoBlur_Vel.sample(MoBlur_VelSampler, _613, level(0.0));
    float _616 = _615.z;
    float _618 = (_616 * _616) * 0.03125;
    float _620 = _615.w * 255.0;
    float _638 = dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_620 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _618) * _173) + float2(-5.0), float2(0.0), float2(1.0)));
    bool2 _641 = bool2(_607 > _620, _618 > _605);
    float _643 = all(_641) ? _638 : dot(fast::clamp(float2(0.5) + (float2(1.0, -1.0) * (_607 - _142)), float2(0.0), float2(1.0)), fast::clamp((float2(_140, _605) * _173) + float2(-5.0), float2(0.0), float2(1.0)));
    out.out_var_SV_Target0 = ((((((_440 + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _450, level(0.0)).xyz, 1.0) * _493)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _463, level(0.0)).xyz, 1.0) * (any(_491) ? _488 : _493))) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _525, level(0.0)).xyz, 1.0) * _568)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _538, level(0.0)).xyz, 1.0) * (any(_566) ? _563 : _568))) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _600, level(0.0)).xyz, 1.0) * _643)) + (float4(MoBlur_Targ.sample(MoBlur_TargSampler, _613, level(0.0)).xyz, 1.0) * (any(_641) ? _638 : _643))) * 0.071428574621677398681640625;
    return out;
}

