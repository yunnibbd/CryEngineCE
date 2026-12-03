#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_g_particleParameters
{
    float4x4 c_viewProjection;
    float4 c_emitterOrientation;
    packed_float3 c_emitterPosition;
    float c_deltaTime;
    packed_float3 c_physAccel;
    float c_currentTime;
    packed_float3 c_physWind;
    float c_farToNearDistance;
    packed_float3 c_cameraPosition;
    float c_minDrawAngle;
    float c_lifeTime;
    int c_numParticles;
    int c_numNewBorns;
    int c_numKilled;
    int c_sortMode;
    int c_managerSlot;
};

struct type_g_motionParameters
{
    packed_float3 c_uniformAcceleration;
    float g_motionParameters_pad0;
    packed_float3 c_uniformWind;
    float g_motionParameters_pad1;
    float c_gravity;
    float c_drag;
    float c_windMultiplier;
};

struct type_g_effectorCurlParameters
{
    packed_float3 c_curl_scale;
    float c_curl_speed;
    float c_curl_size;
    float c_curl_rate;
    int c_curl_octaves;
};

struct type_g_pixelSizeParameters
{
    float4 c_pixelsize_projectionPlane;
    float c_pixelsize_min;
    float c_pixelsize_invMin;
    float c_pixelsize_max;
    float c_pixelsize_minDrawPixels;
    int c_pixelsize_affectOpacity;
};

struct SDefaultParticleData
{
    packed_float3 position;
    uint color;
    packed_float3 velocity;
    uint auxData;
};

struct type_RWStructuredBuffer_SDefaultParticleData
{
    SDefaultParticleData _m0[1];
};

struct type_StructuredBuffer_float
{
    float _m0[1];
};

struct type_StructuredBuffer_v3float
{
    float3 _m0[1];
};

constant float4 _127 = {};

kernel void FeatureUpdateCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], constant type_g_motionParameters& g_motionParameters [[buffer(1)]], constant type_g_effectorCurlParameters& g_effectorCurlParameters [[buffer(2)]], constant type_g_pixelSizeParameters& g_pixelSizeParameters [[buffer(3)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(4)]], const device type_StructuredBuffer_float& sizeTable [[buffer(5)]], const device type_StructuredBuffer_v3float& colorTable [[buffer(6)]], const device type_StructuredBuffer_float& opacityTable [[buffer(7)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _131 = int(gl_GlobalInvocationID.x);
    if (_131 < g_particleParameters.c_numParticles)
    {
        uint _137 = uint(_131);
        uint _139 = defaultParticleData._m0[_137].auxData;
        float _144 = (float((_139 >> 12u) & 16777215u) * 1.9073486328125e-06) - 1.0;
        float _151 = (_144 >= 0.0) ? g_particleParameters.c_deltaTime : (-(_144 * g_particleParameters.c_deltaTime));
        float _153 = precise::min(1.0, precise::max(0.0, _144));
        float _154 = _153 * 15.0;
        int _155 = int(_154);
        float _159 = _154 - float(_155);
        float _160 = 1.0 - _159;
        uint _161 = uint(_155);
        float _163 = opacityTable._m0[_161];
        uint _165 = uint(min((_155 + 1), 15));
        float _167 = opacityTable._m0[_165];
        float3 _171 = colorTable._m0[_161];
        float3 _174 = colorTable._m0[_165];
        float3 _176 = (_171 * _160) + (_174 * _159);
        float _178 = sizeTable._m0[_161];
        float _181 = sizeTable._m0[_165];
        float _183 = (_160 * _178) + (_159 * _181);
        float3 _197 = float3(defaultParticleData._m0[_137].velocity);
        float3 _198 = float3(defaultParticleData._m0[_137].position);
        float3 _201 = _198 - float3(g_particleParameters.c_cameraPosition);
        float3 _216 = float3(defaultParticleData._m0[_137].position);
        float _223 = precise::max(0.0009765625, dot(g_pixelSizeParameters.c_pixelsize_projectionPlane.xyz, _216) + g_pixelSizeParameters.c_pixelsize_projectionPlane.w);
        float _244 = 1.0 / precise::max(3.0517578125e-05, g_effectorCurlParameters.c_curl_size);
        uint _249 = uint(g_effectorCurlParameters.c_curl_octaves);
        float4 _262 = float4(defaultParticleData._m0[_137].position[0] * _244, defaultParticleData._m0[_137].position[1] * _244, defaultParticleData._m0[_137].position[2] * _244, g_particleParameters.c_currentTime * g_effectorCurlParameters.c_curl_rate);
        float _267;
        _267 = 0.0;
        float _264 = 1.0;
        uint _269 = 0u;
        for (; _269 < _249; )
        {
            float _268 = _264 + _267;
            _264 = 0.5 * _264;
            _267 = _268;
            _269++;
            continue;
        }
        float _273 = 1.0 / _267;
        float3 _280;
        _280 = float3(0.0);
        float _275 = _273;
        float _278 = 1.0;
        uint _282 = 0u;
        for (; _282 < _249; )
        {
            float4 _286 = _262 * _278;
            float4 _290 = floor(_286 + float4(dot(_286, float4(0.309017002582550048828125))));
            float4 _294 = (_286 - _290) + float4(dot(_290, float4(0.13819660246372222900390625)));
            float3 _297 = step(_294.yzw, _294.xxx);
            float3 _300 = step(_294.zww, _294.yyz);
            float4 _306;
            _306.x = (_297.x + _297.y) + _297.z;
            float3 _307 = float3(1.0) - _297;
            float4 _308 = float4(_306.x, _307.x, _307.y, _307.z);
            _308.y = _307.x + (_300.x + _300.y);
            float2 _318 = _308.zw + (float2(1.0) - _300.xy);
            float4 _319 = float4(_308.x, _308.y, _318.x, _318.y);
            float _320 = _300.z;
            _319.z = _318.x + _320;
            _319.w = _318.y + (1.0 - _320);
            float4 _328 = fast::clamp(_319, float4(0.0), float4(1.0));
            float4 _330 = fast::clamp(_319 - float4(1.0), float4(0.0), float4(1.0));
            float4 _332 = fast::clamp(_319 - float4(2.0), float4(0.0), float4(1.0));
            float4 _334 = (_294 - _332) + float4(0.13819660246372222900390625);
            float4 _336 = (_294 - _330) + float4(0.2763932049274444580078125);
            float4 _338 = (_294 - _328) + float4(0.4145897924900054931640625);
            float4 _339 = _294 + float4(-0.447213590145111083984375);
            float4 _343 = _290 - (floor(_290 * 0.00346020772121846675872802734375) * 289.0);
            float _344 = _343.w;
            float _347 = ((_344 * 34.0) + 1.0) * _344;
            float _352 = _343.z;
            float _353 = (_347 - (floor(_347 * 0.00346020772121846675872802734375) * 289.0)) + _352;
            float _356 = ((_353 * 34.0) + 1.0) * _353;
            float _361 = _343.y;
            float _362 = (_356 - (floor(_356 * 0.00346020772121846675872802734375) * 289.0)) + _361;
            float _365 = ((_362 * 34.0) + 1.0) * _362;
            float _370 = _343.x;
            float _371 = (_365 - (floor(_365 * 0.00346020772121846675872802734375) * 289.0)) + _370;
            float _374 = ((_371 * 34.0) + 1.0) * _371;
            float4 _384 = float4(_344) + float4(_332.w, _330.w, _328.w, 1.0);
            float4 _387 = ((_384 * 34.0) + float4(1.0)) * _384;
            float4 _398 = ((_387 - (floor(_387 * 0.00346020772121846675872802734375) * 289.0)) + float4(_352)) + float4(_332.z, _330.z, _328.z, 1.0);
            float4 _401 = ((_398 * 34.0) + float4(1.0)) * _398;
            float4 _412 = ((_401 - (floor(_401 * 0.00346020772121846675872802734375) * 289.0)) + float4(_361)) + float4(_332.y, _330.y, _328.y, 1.0);
            float4 _415 = ((_412 * 34.0) + float4(1.0)) * _412;
            float4 _426 = ((_415 - (floor(_415 * 0.00346020772121846675872802734375) * 289.0)) + float4(_370)) + float4(_332.x, _330.x, _328.x, 1.0);
            float4 _429 = ((_426 * 34.0) + float4(1.0)) * _426;
            float4 _433 = _429 - (floor(_429 * 0.00346020772121846675872802734375) * 289.0);
            float3 _439 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * (_374 - (floor(_374 * 0.00346020772121846675872802734375) * 289.0))) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _440 = float4(_439.x, _439.y, _439.z, _127.w);
            float _444 = 1.5 - dot(abs(_439.xyz), float3(1.0));
            _440.w = _444;
            float3 _454 = _440.xyz - float3(int3(sign(_440.xyz)) * int3(int(_444 < 0.0)));
            float4 _455 = float4(_454.x, _454.y, _454.z, _440.w);
            float3 _462 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _433.x) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _463 = float4(_462.x, _462.y, _462.z, _127.w);
            float _467 = 1.5 - dot(abs(_462.xyz), float3(1.0));
            _463.w = _467;
            float3 _477 = _463.xyz - float3(int3(sign(_463.xyz)) * int3(int(_467 < 0.0)));
            float4 _478 = float4(_477.x, _477.y, _477.z, _463.w);
            float3 _485 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _433.y) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _486 = float4(_485.x, _485.y, _485.z, _127.w);
            float _490 = 1.5 - dot(abs(_485.xyz), float3(1.0));
            _486.w = _490;
            float3 _500 = _486.xyz - float3(int3(sign(_486.xyz)) * int3(int(_490 < 0.0)));
            float4 _501 = float4(_500.x, _500.y, _500.z, _486.w);
            float3 _508 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _433.z) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _509 = float4(_508.x, _508.y, _508.z, _127.w);
            float _513 = 1.5 - dot(abs(_508.xyz), float3(1.0));
            _509.w = _513;
            float3 _523 = _509.xyz - float3(int3(sign(_509.xyz)) * int3(int(_513 < 0.0)));
            float4 _524 = float4(_523.x, _523.y, _523.z, _509.w);
            float3 _531 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _433.w) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _532 = float4(_531.x, _531.y, _531.z, _127.w);
            float _536 = 1.5 - dot(abs(_531.xyz), float3(1.0));
            _532.w = _536;
            float3 _546 = _532.xyz - float3(int3(sign(_532.xyz)) * int3(int(_536 < 0.0)));
            float4 _547 = float4(_546.x, _546.y, _546.z, _532.w);
            float4 _554 = float4(1.792842864990234375) - (float4(dot(_455, _455), dot(_478, _478), dot(_501, _501), dot(_524, _524)) * 0.8537347316741943359375);
            float4 _556 = _455 * _554.x;
            float4 _558 = _478 * _554.y;
            float4 _560 = _501 * _554.z;
            float4 _562 = _524 * _554.w;
            float4 _566 = _547 * (1.792842864990234375 - (0.8537347316741943359375 * dot(_547, _547)));
            float3 _572 = precise::max(float3(0.60000002384185791015625) - float3(dot(_294, _294), dot(_334, _334), dot(_336, _336)), float3(0.0));
            float2 _577 = precise::max(float2(0.60000002384185791015625) - float2(dot(_338, _338), dot(_339, _339)), float2(0.0));
            float3 _578 = _572 * _572;
            float2 _579 = _577 * _577;
            float3 _580 = _578 * _578;
            float2 _581 = _579 * _579;
            float3 _587 = _578 * _572;
            float2 _588 = _579 * _577;
            float4 _623 = (((((((((((_294 * dot(_556, _294)) * _587.x) + ((_334 * dot(_558, _334)) * _587.y)) + ((_336 * dot(_560, _336)) * _587.z)) + ((_338 * dot(_562, _338)) * _588.x)) + ((_339 * dot(_566, _339)) * _588.y)) * (-6.0)) + (_556 * _580.x)) + (_558 * _580.y)) + (_560 * _580.z)) + (_562 * _581.x)) + (_566 * _581.y);
            float4 _625 = float4(_623.x, _623.y, _623.z, _127.w) * 49.0;
            float4 _626 = _286 + float4(149.0, 311.0, 191.0, 491.0);
            float4 _630 = floor(_626 + float4(dot(_626, float4(0.309017002582550048828125))));
            float4 _634 = (_626 - _630) + float4(dot(_630, float4(0.13819660246372222900390625)));
            float3 _637 = step(_634.yzw, _634.xxx);
            float3 _640 = step(_634.zww, _634.yyz);
            float4 _646;
            _646.x = (_637.x + _637.y) + _637.z;
            float3 _647 = float3(1.0) - _637;
            float4 _648 = float4(_646.x, _647.x, _647.y, _647.z);
            _648.y = _647.x + (_640.x + _640.y);
            float2 _658 = _648.zw + (float2(1.0) - _640.xy);
            float4 _659 = float4(_648.x, _648.y, _658.x, _658.y);
            float _660 = _640.z;
            _659.z = _658.x + _660;
            _659.w = _658.y + (1.0 - _660);
            float4 _668 = fast::clamp(_659, float4(0.0), float4(1.0));
            float4 _670 = fast::clamp(_659 - float4(1.0), float4(0.0), float4(1.0));
            float4 _672 = fast::clamp(_659 - float4(2.0), float4(0.0), float4(1.0));
            float4 _674 = (_634 - _672) + float4(0.13819660246372222900390625);
            float4 _676 = (_634 - _670) + float4(0.2763932049274444580078125);
            float4 _678 = (_634 - _668) + float4(0.4145897924900054931640625);
            float4 _679 = _634 + float4(-0.447213590145111083984375);
            float4 _683 = _630 - (floor(_630 * 0.00346020772121846675872802734375) * 289.0);
            float _684 = _683.w;
            float _687 = ((_684 * 34.0) + 1.0) * _684;
            float _692 = _683.z;
            float _693 = (_687 - (floor(_687 * 0.00346020772121846675872802734375) * 289.0)) + _692;
            float _696 = ((_693 * 34.0) + 1.0) * _693;
            float _701 = _683.y;
            float _702 = (_696 - (floor(_696 * 0.00346020772121846675872802734375) * 289.0)) + _701;
            float _705 = ((_702 * 34.0) + 1.0) * _702;
            float _710 = _683.x;
            float _711 = (_705 - (floor(_705 * 0.00346020772121846675872802734375) * 289.0)) + _710;
            float _714 = ((_711 * 34.0) + 1.0) * _711;
            float4 _724 = float4(_684) + float4(_672.w, _670.w, _668.w, 1.0);
            float4 _727 = ((_724 * 34.0) + float4(1.0)) * _724;
            float4 _738 = ((_727 - (floor(_727 * 0.00346020772121846675872802734375) * 289.0)) + float4(_692)) + float4(_672.z, _670.z, _668.z, 1.0);
            float4 _741 = ((_738 * 34.0) + float4(1.0)) * _738;
            float4 _752 = ((_741 - (floor(_741 * 0.00346020772121846675872802734375) * 289.0)) + float4(_701)) + float4(_672.y, _670.y, _668.y, 1.0);
            float4 _755 = ((_752 * 34.0) + float4(1.0)) * _752;
            float4 _766 = ((_755 - (floor(_755 * 0.00346020772121846675872802734375) * 289.0)) + float4(_710)) + float4(_672.x, _670.x, _668.x, 1.0);
            float4 _769 = ((_766 * 34.0) + float4(1.0)) * _766;
            float4 _773 = _769 - (floor(_769 * 0.00346020772121846675872802734375) * 289.0);
            float3 _779 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * (_714 - (floor(_714 * 0.00346020772121846675872802734375) * 289.0))) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _780 = float4(_779.x, _779.y, _779.z, _127.w);
            float _784 = 1.5 - dot(abs(_779.xyz), float3(1.0));
            _780.w = _784;
            float3 _794 = _780.xyz - float3(int3(sign(_780.xyz)) * int3(int(_784 < 0.0)));
            float4 _795 = float4(_794.x, _794.y, _794.z, _780.w);
            float3 _802 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _773.x) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _803 = float4(_802.x, _802.y, _802.z, _127.w);
            float _807 = 1.5 - dot(abs(_802.xyz), float3(1.0));
            _803.w = _807;
            float3 _817 = _803.xyz - float3(int3(sign(_803.xyz)) * int3(int(_807 < 0.0)));
            float4 _818 = float4(_817.x, _817.y, _817.z, _803.w);
            float3 _825 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _773.y) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _826 = float4(_825.x, _825.y, _825.z, _127.w);
            float _830 = 1.5 - dot(abs(_825.xyz), float3(1.0));
            _826.w = _830;
            float3 _840 = _826.xyz - float3(int3(sign(_826.xyz)) * int3(int(_830 < 0.0)));
            float4 _841 = float4(_840.x, _840.y, _840.z, _826.w);
            float3 _848 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _773.z) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _849 = float4(_848.x, _848.y, _848.z, _127.w);
            float _853 = 1.5 - dot(abs(_848.xyz), float3(1.0));
            _849.w = _853;
            float3 _863 = _849.xyz - float3(int3(sign(_849.xyz)) * int3(int(_853 < 0.0)));
            float4 _864 = float4(_863.x, _863.y, _863.z, _849.w);
            float3 _871 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _773.w) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _872 = float4(_871.x, _871.y, _871.z, _127.w);
            float _876 = 1.5 - dot(abs(_871.xyz), float3(1.0));
            _872.w = _876;
            float3 _886 = _872.xyz - float3(int3(sign(_872.xyz)) * int3(int(_876 < 0.0)));
            float4 _887 = float4(_886.x, _886.y, _886.z, _872.w);
            float4 _894 = float4(1.792842864990234375) - (float4(dot(_795, _795), dot(_818, _818), dot(_841, _841), dot(_864, _864)) * 0.8537347316741943359375);
            float4 _896 = _795 * _894.x;
            float4 _898 = _818 * _894.y;
            float4 _900 = _841 * _894.z;
            float4 _902 = _864 * _894.w;
            float4 _906 = _887 * (1.792842864990234375 - (0.8537347316741943359375 * dot(_887, _887)));
            float3 _912 = precise::max(float3(0.60000002384185791015625) - float3(dot(_634, _634), dot(_674, _674), dot(_676, _676)), float3(0.0));
            float2 _917 = precise::max(float2(0.60000002384185791015625) - float2(dot(_678, _678), dot(_679, _679)), float2(0.0));
            float3 _918 = _912 * _912;
            float2 _919 = _917 * _917;
            float3 _920 = _918 * _918;
            float2 _921 = _919 * _919;
            float3 _927 = _918 * _912;
            float2 _928 = _919 * _917;
            float4 _963 = (((((((((((_634 * dot(_896, _634)) * _927.x) + ((_674 * dot(_898, _674)) * _927.y)) + ((_676 * dot(_900, _676)) * _927.z)) + ((_678 * dot(_902, _678)) * _928.x)) + ((_679 * dot(_906, _679)) * _928.y)) * (-6.0)) + (_896 * _920.x)) + (_898 * _920.y)) + (_900 * _920.z)) + (_902 * _921.x)) + (_906 * _921.y);
            float4 _965 = float4(_963.x, _963.y, _963.z, _127.w) * 49.0;
            float4 _966 = _286 + float4(233.0, 197.0, 43.0, 59.0);
            float4 _970 = floor(_966 + float4(dot(_966, float4(0.309017002582550048828125))));
            float4 _974 = (_966 - _970) + float4(dot(_970, float4(0.13819660246372222900390625)));
            float3 _977 = step(_974.yzw, _974.xxx);
            float3 _980 = step(_974.zww, _974.yyz);
            float4 _986;
            _986.x = (_977.x + _977.y) + _977.z;
            float3 _987 = float3(1.0) - _977;
            float4 _988 = float4(_986.x, _987.x, _987.y, _987.z);
            _988.y = _987.x + (_980.x + _980.y);
            float2 _998 = _988.zw + (float2(1.0) - _980.xy);
            float4 _999 = float4(_988.x, _988.y, _998.x, _998.y);
            float _1000 = _980.z;
            _999.z = _998.x + _1000;
            _999.w = _998.y + (1.0 - _1000);
            float4 _1008 = fast::clamp(_999, float4(0.0), float4(1.0));
            float4 _1010 = fast::clamp(_999 - float4(1.0), float4(0.0), float4(1.0));
            float4 _1012 = fast::clamp(_999 - float4(2.0), float4(0.0), float4(1.0));
            float4 _1014 = (_974 - _1012) + float4(0.13819660246372222900390625);
            float4 _1016 = (_974 - _1010) + float4(0.2763932049274444580078125);
            float4 _1018 = (_974 - _1008) + float4(0.4145897924900054931640625);
            float4 _1019 = _974 + float4(-0.447213590145111083984375);
            float4 _1023 = _970 - (floor(_970 * 0.00346020772121846675872802734375) * 289.0);
            float _1024 = _1023.w;
            float _1027 = ((_1024 * 34.0) + 1.0) * _1024;
            float _1032 = _1023.z;
            float _1033 = (_1027 - (floor(_1027 * 0.00346020772121846675872802734375) * 289.0)) + _1032;
            float _1036 = ((_1033 * 34.0) + 1.0) * _1033;
            float _1041 = _1023.y;
            float _1042 = (_1036 - (floor(_1036 * 0.00346020772121846675872802734375) * 289.0)) + _1041;
            float _1045 = ((_1042 * 34.0) + 1.0) * _1042;
            float _1050 = _1023.x;
            float _1051 = (_1045 - (floor(_1045 * 0.00346020772121846675872802734375) * 289.0)) + _1050;
            float _1054 = ((_1051 * 34.0) + 1.0) * _1051;
            float4 _1064 = float4(_1024) + float4(_1012.w, _1010.w, _1008.w, 1.0);
            float4 _1067 = ((_1064 * 34.0) + float4(1.0)) * _1064;
            float4 _1078 = ((_1067 - (floor(_1067 * 0.00346020772121846675872802734375) * 289.0)) + float4(_1032)) + float4(_1012.z, _1010.z, _1008.z, 1.0);
            float4 _1081 = ((_1078 * 34.0) + float4(1.0)) * _1078;
            float4 _1092 = ((_1081 - (floor(_1081 * 0.00346020772121846675872802734375) * 289.0)) + float4(_1041)) + float4(_1012.y, _1010.y, _1008.y, 1.0);
            float4 _1095 = ((_1092 * 34.0) + float4(1.0)) * _1092;
            float4 _1106 = ((_1095 - (floor(_1095 * 0.00346020772121846675872802734375) * 289.0)) + float4(_1050)) + float4(_1012.x, _1010.x, _1008.x, 1.0);
            float4 _1109 = ((_1106 * 34.0) + float4(1.0)) * _1106;
            float4 _1113 = _1109 - (floor(_1109 * 0.00346020772121846675872802734375) * 289.0);
            float3 _1119 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * (_1054 - (floor(_1054 * 0.00346020772121846675872802734375) * 289.0))) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1120 = float4(_1119.x, _1119.y, _1119.z, _127.w);
            float _1124 = 1.5 - dot(abs(_1119.xyz), float3(1.0));
            _1120.w = _1124;
            float3 _1134 = _1120.xyz - float3(int3(sign(_1120.xyz)) * int3(int(_1124 < 0.0)));
            float4 _1135 = float4(_1134.x, _1134.y, _1134.z, _1120.w);
            float3 _1142 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1113.x) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1143 = float4(_1142.x, _1142.y, _1142.z, _127.w);
            float _1147 = 1.5 - dot(abs(_1142.xyz), float3(1.0));
            _1143.w = _1147;
            float3 _1157 = _1143.xyz - float3(int3(sign(_1143.xyz)) * int3(int(_1147 < 0.0)));
            float4 _1158 = float4(_1157.x, _1157.y, _1157.z, _1143.w);
            float3 _1165 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1113.y) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1166 = float4(_1165.x, _1165.y, _1165.z, _127.w);
            float _1170 = 1.5 - dot(abs(_1165.xyz), float3(1.0));
            _1166.w = _1170;
            float3 _1180 = _1166.xyz - float3(int3(sign(_1166.xyz)) * int3(int(_1170 < 0.0)));
            float4 _1181 = float4(_1180.x, _1180.y, _1180.z, _1166.w);
            float3 _1188 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1113.z) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1189 = float4(_1188.x, _1188.y, _1188.z, _127.w);
            float _1193 = 1.5 - dot(abs(_1188.xyz), float3(1.0));
            _1189.w = _1193;
            float3 _1203 = _1189.xyz - float3(int3(sign(_1189.xyz)) * int3(int(_1193 < 0.0)));
            float4 _1204 = float4(_1203.x, _1203.y, _1203.z, _1189.w);
            float3 _1211 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1113.w) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1212 = float4(_1211.x, _1211.y, _1211.z, _127.w);
            float _1216 = 1.5 - dot(abs(_1211.xyz), float3(1.0));
            _1212.w = _1216;
            float3 _1226 = _1212.xyz - float3(int3(sign(_1212.xyz)) * int3(int(_1216 < 0.0)));
            float4 _1227 = float4(_1226.x, _1226.y, _1226.z, _1212.w);
            float4 _1234 = float4(1.792842864990234375) - (float4(dot(_1135, _1135), dot(_1158, _1158), dot(_1181, _1181), dot(_1204, _1204)) * 0.8537347316741943359375);
            float4 _1236 = _1135 * _1234.x;
            float4 _1238 = _1158 * _1234.y;
            float4 _1240 = _1181 * _1234.z;
            float4 _1242 = _1204 * _1234.w;
            float4 _1246 = _1227 * (1.792842864990234375 - (0.8537347316741943359375 * dot(_1227, _1227)));
            float3 _1252 = precise::max(float3(0.60000002384185791015625) - float3(dot(_974, _974), dot(_1014, _1014), dot(_1016, _1016)), float3(0.0));
            float2 _1257 = precise::max(float2(0.60000002384185791015625) - float2(dot(_1018, _1018), dot(_1019, _1019)), float2(0.0));
            float3 _1258 = _1252 * _1252;
            float2 _1259 = _1257 * _1257;
            float3 _1260 = _1258 * _1258;
            float2 _1261 = _1259 * _1259;
            float3 _1267 = _1258 * _1252;
            float2 _1268 = _1259 * _1257;
            float4 _1303 = (((((((((((_974 * dot(_1236, _974)) * _1267.x) + ((_1014 * dot(_1238, _1014)) * _1267.y)) + ((_1016 * dot(_1240, _1016)) * _1267.z)) + ((_1018 * dot(_1242, _1018)) * _1268.x)) + ((_1019 * dot(_1246, _1019)) * _1268.y)) * (-6.0)) + (_1236 * _1260.x)) + (_1238 * _1260.y)) + (_1240 * _1260.z)) + (_1242 * _1261.x)) + (_1246 * _1261.y);
            float4 _1305 = float4(_1303.x, _1303.y, _1303.z, _127.w) * 49.0;
            float3 _1316 = float3(_965.z - _1305.y, _1305.x - _625.z, _625.y - _965.x) * _275;
            _275 *= 0.5;
            _278 *= 2.0;
            _280 = _1316 + _280;
            _282++;
            continue;
        }
        float3 _1336 = (((((float3(g_particleParameters.c_physWind) * g_motionParameters.c_windMultiplier) + float3(g_motionParameters.c_uniformWind)) + (float3(_280.x * g_effectorCurlParameters.c_curl_scale[0], _280.y * g_effectorCurlParameters.c_curl_scale[1], _280.z * g_effectorCurlParameters.c_curl_scale[2]) * g_effectorCurlParameters.c_curl_speed)) - _197) * g_motionParameters.c_drag) + ((float3(g_particleParameters.c_physAccel) * g_motionParameters.c_gravity) + float3(g_motionParameters.c_uniformAcceleration));
        defaultParticleData._m0[_137].position = ((_1336 * ((_151 * _151) * 0.5)) + (_197 * _151)) + float3(defaultParticleData._m0[_137].position);
        defaultParticleData._m0[_137].velocity = (_1336 * _151) + _197;
        float _1349 = (_151 * (1.0 / g_particleParameters.c_lifeTime)) + _153;
        defaultParticleData._m0[_137].color = ((uint(_176.z * 255.0) | (uint(_176.y * 255.0) << 8u)) | (uint(_176.x * 255.0) << 16u)) | (uint((((_160 * _163) + (_159 * _167)) * fast::clamp(((((_183 * _183) * 4.0) * (1.0 / (((dot(_201, _201) + 0.001000000047497451305389404296875) * g_particleParameters.c_minDrawAngle) * g_particleParameters.c_minDrawAngle))) - 1.0) * 4.0, 0.0, 1.0)) * 255.0) << 24u);
        defaultParticleData._m0[_137].auxData = ((uint((precise::min(1.0, _1349) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, (fast::clamp((1.0 / (_223 * g_pixelSizeParameters.c_pixelsize_minDrawPixels)) * _183, g_pixelSizeParameters.c_pixelsize_min, g_pixelSizeParameters.c_pixelsize_max) * _223) * g_pixelSizeParameters.c_pixelsize_minDrawPixels) * 2047.989990234375) << 1u)) | uint(int((_1349 >= 1.0) ? true : false) & 1);
    }
}

