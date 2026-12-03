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

struct type_g_collisionParameters
{
    float c_collision_offset;
    float c_collision_radius;
    float c_collision_restitution;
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

constant float4 _145 = {};

kernel void FeatureUpdateCS(constant type_g_particleParameters& g_particleParameters [[buffer(0)]], constant type_g_motionParameters& g_motionParameters [[buffer(1)]], constant type_g_effectorCurlParameters& g_effectorCurlParameters [[buffer(2)]], constant type_g_pixelSizeParameters& g_pixelSizeParameters [[buffer(3)]], constant type_g_collisionParameters& g_collisionParameters [[buffer(4)]], device type_RWStructuredBuffer_SDefaultParticleData& defaultParticleData [[buffer(5)]], const device type_StructuredBuffer_float& sizeTable [[buffer(6)]], const device type_StructuredBuffer_v3float& colorTable [[buffer(7)]], const device type_StructuredBuffer_float& opacityTable [[buffer(8)]], texture2d<float> depthMapTexture [[texture(0)]], sampler textureSampler [[sampler(0)]], sampler texturePointSampler [[sampler(1)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _149 = int(gl_GlobalInvocationID.x);
    if (_149 < g_particleParameters.c_numParticles)
    {
        uint _155 = uint(_149);
        uint _157 = defaultParticleData._m0[_155].auxData;
        float _162 = (float((_157 >> 12u) & 16777215u) * 1.9073486328125e-06) - 1.0;
        float _169 = (_162 >= 0.0) ? g_particleParameters.c_deltaTime : (-(_162 * g_particleParameters.c_deltaTime));
        float _171 = precise::min(1.0, precise::max(0.0, _162));
        float _172 = _171 * 15.0;
        int _173 = int(_172);
        float _177 = _172 - float(_173);
        float _178 = 1.0 - _177;
        uint _179 = uint(_173);
        float _181 = opacityTable._m0[_179];
        uint _183 = uint(min((_173 + 1), 15));
        float _185 = opacityTable._m0[_183];
        float3 _189 = colorTable._m0[_179];
        float3 _192 = colorTable._m0[_183];
        float3 _194 = (_189 * _178) + (_192 * _177);
        float _196 = sizeTable._m0[_179];
        float _199 = sizeTable._m0[_183];
        float _201 = (_178 * _196) + (_177 * _199);
        float3 _216 = float3(defaultParticleData._m0[_155].position);
        float3 _219 = _216 - float3(g_particleParameters.c_cameraPosition);
        float3 _234 = float3(defaultParticleData._m0[_155].position);
        float _241 = precise::max(0.0009765625, dot(g_pixelSizeParameters.c_pixelsize_projectionPlane.xyz, _234) + g_pixelSizeParameters.c_pixelsize_projectionPlane.w);
        float4 _263 = g_particleParameters.c_viewProjection * float4(defaultParticleData._m0[_155].position[0], defaultParticleData._m0[_155].position[1], defaultParticleData._m0[_155].position[2], 1.0);
        float3 _267 = _263.xyz / float3(_263.w);
        float2 _270 = (_267.xy * 0.5) + float2(0.5);
        float _279 = g_particleParameters.c_viewProjection[3].z / (_267.z - g_particleParameters.c_viewProjection[2].z);
        float3 _424;
        if (abs((_279 - (depthMapTexture.sample(texturePointSampler, float3(_270.x, 1.0 - _270.y, _279).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - g_collisionParameters.c_collision_offset) < g_collisionParameters.c_collision_radius)
        {
            float4 _304 = g_particleParameters.c_viewProjection * float4(defaultParticleData._m0[_155].position[0], defaultParticleData._m0[_155].position[1], defaultParticleData._m0[_155].position[2], 1.0);
            float3 _308 = _304.xyz / float3(_304.w);
            float2 _311 = (_308.xy * 0.5) + float2(0.5);
            float _316 = g_particleParameters.c_viewProjection[3].z / (_308.z - g_particleParameters.c_viewProjection[2].z);
            float _327 = abs(_316 - (depthMapTexture.sample(textureSampler, float3(_311.x, 1.0 - _311.y, _316).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance));
            float4 _333 = g_particleParameters.c_viewProjection * float4(float3(defaultParticleData._m0[_155].position) + float3(0.00999999977648258209228515625, 0.0, 0.0), 1.0);
            float3 _337 = _333.xyz / float3(_333.w);
            float2 _340 = (_337.xy * 0.5) + float2(0.5);
            float _345 = g_particleParameters.c_viewProjection[3].z / (_337.z - g_particleParameters.c_viewProjection[2].z);
            float4 _362 = g_particleParameters.c_viewProjection * float4(float3(defaultParticleData._m0[_155].position) + float3(0.0, 0.00999999977648258209228515625, 0.0), 1.0);
            float3 _366 = _362.xyz / float3(_362.w);
            float2 _369 = (_366.xy * 0.5) + float2(0.5);
            float _374 = g_particleParameters.c_viewProjection[3].z / (_366.z - g_particleParameters.c_viewProjection[2].z);
            float4 _391 = g_particleParameters.c_viewProjection * float4(float3(defaultParticleData._m0[_155].position) + float3(0.0, 0.0, 0.00999999977648258209228515625), 1.0);
            float3 _395 = _391.xyz / float3(_391.w);
            float2 _398 = (_395.xy * 0.5) + float2(0.5);
            float _403 = g_particleParameters.c_viewProjection[3].z / (_395.z - g_particleParameters.c_viewProjection[2].z);
            _424 = reflect(float3(defaultParticleData._m0[_155].velocity), fast::normalize(float3(abs(_345 - (depthMapTexture.sample(textureSampler, float3(_340.x, 1.0 - _340.y, _345).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _327, abs(_374 - (depthMapTexture.sample(textureSampler, float3(_369.x, 1.0 - _369.y, _374).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _327, abs(_403 - (depthMapTexture.sample(textureSampler, float3(_398.x, 1.0 - _398.y, _403).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _327))) * g_collisionParameters.c_collision_restitution;
        }
        else
        {
            _424 = float3(defaultParticleData._m0[_155].velocity);
        }
        float _433 = 1.0 / precise::max(3.0517578125e-05, g_effectorCurlParameters.c_curl_size);
        uint _438 = uint(g_effectorCurlParameters.c_curl_octaves);
        float4 _451 = float4(defaultParticleData._m0[_155].position[0] * _433, defaultParticleData._m0[_155].position[1] * _433, defaultParticleData._m0[_155].position[2] * _433, g_particleParameters.c_currentTime * g_effectorCurlParameters.c_curl_rate);
        float _456;
        _456 = 0.0;
        float _453 = 1.0;
        uint _458 = 0u;
        for (; _458 < _438; )
        {
            float _457 = _453 + _456;
            _453 = 0.5 * _453;
            _456 = _457;
            _458++;
            continue;
        }
        float _462 = 1.0 / _456;
        float3 _469;
        _469 = float3(0.0);
        float _464 = _462;
        float _467 = 1.0;
        uint _471 = 0u;
        for (; _471 < _438; )
        {
            float4 _475 = _451 * _467;
            float4 _479 = floor(_475 + float4(dot(_475, float4(0.309017002582550048828125))));
            float4 _483 = (_475 - _479) + float4(dot(_479, float4(0.13819660246372222900390625)));
            float3 _486 = step(_483.yzw, _483.xxx);
            float3 _489 = step(_483.zww, _483.yyz);
            float4 _495;
            _495.x = (_486.x + _486.y) + _486.z;
            float3 _496 = float3(1.0) - _486;
            float4 _497 = float4(_495.x, _496.x, _496.y, _496.z);
            _497.y = _496.x + (_489.x + _489.y);
            float2 _507 = _497.zw + (float2(1.0) - _489.xy);
            float4 _508 = float4(_497.x, _497.y, _507.x, _507.y);
            float _509 = _489.z;
            _508.z = _507.x + _509;
            _508.w = _507.y + (1.0 - _509);
            float4 _517 = fast::clamp(_508, float4(0.0), float4(1.0));
            float4 _519 = fast::clamp(_508 - float4(1.0), float4(0.0), float4(1.0));
            float4 _521 = fast::clamp(_508 - float4(2.0), float4(0.0), float4(1.0));
            float4 _523 = (_483 - _521) + float4(0.13819660246372222900390625);
            float4 _525 = (_483 - _519) + float4(0.2763932049274444580078125);
            float4 _527 = (_483 - _517) + float4(0.4145897924900054931640625);
            float4 _528 = _483 + float4(-0.447213590145111083984375);
            float4 _532 = _479 - (floor(_479 * 0.00346020772121846675872802734375) * 289.0);
            float _533 = _532.w;
            float _536 = ((_533 * 34.0) + 1.0) * _533;
            float _541 = _532.z;
            float _542 = (_536 - (floor(_536 * 0.00346020772121846675872802734375) * 289.0)) + _541;
            float _545 = ((_542 * 34.0) + 1.0) * _542;
            float _550 = _532.y;
            float _551 = (_545 - (floor(_545 * 0.00346020772121846675872802734375) * 289.0)) + _550;
            float _554 = ((_551 * 34.0) + 1.0) * _551;
            float _559 = _532.x;
            float _560 = (_554 - (floor(_554 * 0.00346020772121846675872802734375) * 289.0)) + _559;
            float _563 = ((_560 * 34.0) + 1.0) * _560;
            float4 _573 = float4(_533) + float4(_521.w, _519.w, _517.w, 1.0);
            float4 _576 = ((_573 * 34.0) + float4(1.0)) * _573;
            float4 _587 = ((_576 - (floor(_576 * 0.00346020772121846675872802734375) * 289.0)) + float4(_541)) + float4(_521.z, _519.z, _517.z, 1.0);
            float4 _590 = ((_587 * 34.0) + float4(1.0)) * _587;
            float4 _601 = ((_590 - (floor(_590 * 0.00346020772121846675872802734375) * 289.0)) + float4(_550)) + float4(_521.y, _519.y, _517.y, 1.0);
            float4 _604 = ((_601 * 34.0) + float4(1.0)) * _601;
            float4 _615 = ((_604 - (floor(_604 * 0.00346020772121846675872802734375) * 289.0)) + float4(_559)) + float4(_521.x, _519.x, _517.x, 1.0);
            float4 _618 = ((_615 * 34.0) + float4(1.0)) * _615;
            float4 _622 = _618 - (floor(_618 * 0.00346020772121846675872802734375) * 289.0);
            float3 _628 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * (_563 - (floor(_563 * 0.00346020772121846675872802734375) * 289.0))) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _629 = float4(_628.x, _628.y, _628.z, _145.w);
            float _633 = 1.5 - dot(abs(_628.xyz), float3(1.0));
            _629.w = _633;
            float3 _643 = _629.xyz - float3(int3(sign(_629.xyz)) * int3(int(_633 < 0.0)));
            float4 _644 = float4(_643.x, _643.y, _643.z, _629.w);
            float3 _651 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _622.x) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _652 = float4(_651.x, _651.y, _651.z, _145.w);
            float _656 = 1.5 - dot(abs(_651.xyz), float3(1.0));
            _652.w = _656;
            float3 _666 = _652.xyz - float3(int3(sign(_652.xyz)) * int3(int(_656 < 0.0)));
            float4 _667 = float4(_666.x, _666.y, _666.z, _652.w);
            float3 _674 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _622.y) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _675 = float4(_674.x, _674.y, _674.z, _145.w);
            float _679 = 1.5 - dot(abs(_674.xyz), float3(1.0));
            _675.w = _679;
            float3 _689 = _675.xyz - float3(int3(sign(_675.xyz)) * int3(int(_679 < 0.0)));
            float4 _690 = float4(_689.x, _689.y, _689.z, _675.w);
            float3 _697 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _622.z) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _698 = float4(_697.x, _697.y, _697.z, _145.w);
            float _702 = 1.5 - dot(abs(_697.xyz), float3(1.0));
            _698.w = _702;
            float3 _712 = _698.xyz - float3(int3(sign(_698.xyz)) * int3(int(_702 < 0.0)));
            float4 _713 = float4(_712.x, _712.y, _712.z, _698.w);
            float3 _720 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _622.w) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _721 = float4(_720.x, _720.y, _720.z, _145.w);
            float _725 = 1.5 - dot(abs(_720.xyz), float3(1.0));
            _721.w = _725;
            float3 _735 = _721.xyz - float3(int3(sign(_721.xyz)) * int3(int(_725 < 0.0)));
            float4 _736 = float4(_735.x, _735.y, _735.z, _721.w);
            float4 _743 = float4(1.792842864990234375) - (float4(dot(_644, _644), dot(_667, _667), dot(_690, _690), dot(_713, _713)) * 0.8537347316741943359375);
            float4 _745 = _644 * _743.x;
            float4 _747 = _667 * _743.y;
            float4 _749 = _690 * _743.z;
            float4 _751 = _713 * _743.w;
            float4 _755 = _736 * (1.792842864990234375 - (0.8537347316741943359375 * dot(_736, _736)));
            float3 _761 = precise::max(float3(0.60000002384185791015625) - float3(dot(_483, _483), dot(_523, _523), dot(_525, _525)), float3(0.0));
            float2 _766 = precise::max(float2(0.60000002384185791015625) - float2(dot(_527, _527), dot(_528, _528)), float2(0.0));
            float3 _767 = _761 * _761;
            float2 _768 = _766 * _766;
            float3 _769 = _767 * _767;
            float2 _770 = _768 * _768;
            float3 _776 = _767 * _761;
            float2 _777 = _768 * _766;
            float4 _812 = (((((((((((_483 * dot(_745, _483)) * _776.x) + ((_523 * dot(_747, _523)) * _776.y)) + ((_525 * dot(_749, _525)) * _776.z)) + ((_527 * dot(_751, _527)) * _777.x)) + ((_528 * dot(_755, _528)) * _777.y)) * (-6.0)) + (_745 * _769.x)) + (_747 * _769.y)) + (_749 * _769.z)) + (_751 * _770.x)) + (_755 * _770.y);
            float4 _814 = float4(_812.x, _812.y, _812.z, _145.w) * 49.0;
            float4 _815 = _475 + float4(149.0, 311.0, 191.0, 491.0);
            float4 _819 = floor(_815 + float4(dot(_815, float4(0.309017002582550048828125))));
            float4 _823 = (_815 - _819) + float4(dot(_819, float4(0.13819660246372222900390625)));
            float3 _826 = step(_823.yzw, _823.xxx);
            float3 _829 = step(_823.zww, _823.yyz);
            float4 _835;
            _835.x = (_826.x + _826.y) + _826.z;
            float3 _836 = float3(1.0) - _826;
            float4 _837 = float4(_835.x, _836.x, _836.y, _836.z);
            _837.y = _836.x + (_829.x + _829.y);
            float2 _847 = _837.zw + (float2(1.0) - _829.xy);
            float4 _848 = float4(_837.x, _837.y, _847.x, _847.y);
            float _849 = _829.z;
            _848.z = _847.x + _849;
            _848.w = _847.y + (1.0 - _849);
            float4 _857 = fast::clamp(_848, float4(0.0), float4(1.0));
            float4 _859 = fast::clamp(_848 - float4(1.0), float4(0.0), float4(1.0));
            float4 _861 = fast::clamp(_848 - float4(2.0), float4(0.0), float4(1.0));
            float4 _863 = (_823 - _861) + float4(0.13819660246372222900390625);
            float4 _865 = (_823 - _859) + float4(0.2763932049274444580078125);
            float4 _867 = (_823 - _857) + float4(0.4145897924900054931640625);
            float4 _868 = _823 + float4(-0.447213590145111083984375);
            float4 _872 = _819 - (floor(_819 * 0.00346020772121846675872802734375) * 289.0);
            float _873 = _872.w;
            float _876 = ((_873 * 34.0) + 1.0) * _873;
            float _881 = _872.z;
            float _882 = (_876 - (floor(_876 * 0.00346020772121846675872802734375) * 289.0)) + _881;
            float _885 = ((_882 * 34.0) + 1.0) * _882;
            float _890 = _872.y;
            float _891 = (_885 - (floor(_885 * 0.00346020772121846675872802734375) * 289.0)) + _890;
            float _894 = ((_891 * 34.0) + 1.0) * _891;
            float _899 = _872.x;
            float _900 = (_894 - (floor(_894 * 0.00346020772121846675872802734375) * 289.0)) + _899;
            float _903 = ((_900 * 34.0) + 1.0) * _900;
            float4 _913 = float4(_873) + float4(_861.w, _859.w, _857.w, 1.0);
            float4 _916 = ((_913 * 34.0) + float4(1.0)) * _913;
            float4 _927 = ((_916 - (floor(_916 * 0.00346020772121846675872802734375) * 289.0)) + float4(_881)) + float4(_861.z, _859.z, _857.z, 1.0);
            float4 _930 = ((_927 * 34.0) + float4(1.0)) * _927;
            float4 _941 = ((_930 - (floor(_930 * 0.00346020772121846675872802734375) * 289.0)) + float4(_890)) + float4(_861.y, _859.y, _857.y, 1.0);
            float4 _944 = ((_941 * 34.0) + float4(1.0)) * _941;
            float4 _955 = ((_944 - (floor(_944 * 0.00346020772121846675872802734375) * 289.0)) + float4(_899)) + float4(_861.x, _859.x, _857.x, 1.0);
            float4 _958 = ((_955 * 34.0) + float4(1.0)) * _955;
            float4 _962 = _958 - (floor(_958 * 0.00346020772121846675872802734375) * 289.0);
            float3 _968 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * (_903 - (floor(_903 * 0.00346020772121846675872802734375) * 289.0))) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _969 = float4(_968.x, _968.y, _968.z, _145.w);
            float _973 = 1.5 - dot(abs(_968.xyz), float3(1.0));
            _969.w = _973;
            float3 _983 = _969.xyz - float3(int3(sign(_969.xyz)) * int3(int(_973 < 0.0)));
            float4 _984 = float4(_983.x, _983.y, _983.z, _969.w);
            float3 _991 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _962.x) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _992 = float4(_991.x, _991.y, _991.z, _145.w);
            float _996 = 1.5 - dot(abs(_991.xyz), float3(1.0));
            _992.w = _996;
            float3 _1006 = _992.xyz - float3(int3(sign(_992.xyz)) * int3(int(_996 < 0.0)));
            float4 _1007 = float4(_1006.x, _1006.y, _1006.z, _992.w);
            float3 _1014 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _962.y) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1015 = float4(_1014.x, _1014.y, _1014.z, _145.w);
            float _1019 = 1.5 - dot(abs(_1014.xyz), float3(1.0));
            _1015.w = _1019;
            float3 _1029 = _1015.xyz - float3(int3(sign(_1015.xyz)) * int3(int(_1019 < 0.0)));
            float4 _1030 = float4(_1029.x, _1029.y, _1029.z, _1015.w);
            float3 _1037 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _962.z) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1038 = float4(_1037.x, _1037.y, _1037.z, _145.w);
            float _1042 = 1.5 - dot(abs(_1037.xyz), float3(1.0));
            _1038.w = _1042;
            float3 _1052 = _1038.xyz - float3(int3(sign(_1038.xyz)) * int3(int(_1042 < 0.0)));
            float4 _1053 = float4(_1052.x, _1052.y, _1052.z, _1038.w);
            float3 _1060 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _962.w) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1061 = float4(_1060.x, _1060.y, _1060.z, _145.w);
            float _1065 = 1.5 - dot(abs(_1060.xyz), float3(1.0));
            _1061.w = _1065;
            float3 _1075 = _1061.xyz - float3(int3(sign(_1061.xyz)) * int3(int(_1065 < 0.0)));
            float4 _1076 = float4(_1075.x, _1075.y, _1075.z, _1061.w);
            float4 _1083 = float4(1.792842864990234375) - (float4(dot(_984, _984), dot(_1007, _1007), dot(_1030, _1030), dot(_1053, _1053)) * 0.8537347316741943359375);
            float4 _1085 = _984 * _1083.x;
            float4 _1087 = _1007 * _1083.y;
            float4 _1089 = _1030 * _1083.z;
            float4 _1091 = _1053 * _1083.w;
            float4 _1095 = _1076 * (1.792842864990234375 - (0.8537347316741943359375 * dot(_1076, _1076)));
            float3 _1101 = precise::max(float3(0.60000002384185791015625) - float3(dot(_823, _823), dot(_863, _863), dot(_865, _865)), float3(0.0));
            float2 _1106 = precise::max(float2(0.60000002384185791015625) - float2(dot(_867, _867), dot(_868, _868)), float2(0.0));
            float3 _1107 = _1101 * _1101;
            float2 _1108 = _1106 * _1106;
            float3 _1109 = _1107 * _1107;
            float2 _1110 = _1108 * _1108;
            float3 _1116 = _1107 * _1101;
            float2 _1117 = _1108 * _1106;
            float4 _1152 = (((((((((((_823 * dot(_1085, _823)) * _1116.x) + ((_863 * dot(_1087, _863)) * _1116.y)) + ((_865 * dot(_1089, _865)) * _1116.z)) + ((_867 * dot(_1091, _867)) * _1117.x)) + ((_868 * dot(_1095, _868)) * _1117.y)) * (-6.0)) + (_1085 * _1109.x)) + (_1087 * _1109.y)) + (_1089 * _1109.z)) + (_1091 * _1110.x)) + (_1095 * _1110.y);
            float4 _1154 = float4(_1152.x, _1152.y, _1152.z, _145.w) * 49.0;
            float4 _1155 = _475 + float4(233.0, 197.0, 43.0, 59.0);
            float4 _1159 = floor(_1155 + float4(dot(_1155, float4(0.309017002582550048828125))));
            float4 _1163 = (_1155 - _1159) + float4(dot(_1159, float4(0.13819660246372222900390625)));
            float3 _1166 = step(_1163.yzw, _1163.xxx);
            float3 _1169 = step(_1163.zww, _1163.yyz);
            float4 _1175;
            _1175.x = (_1166.x + _1166.y) + _1166.z;
            float3 _1176 = float3(1.0) - _1166;
            float4 _1177 = float4(_1175.x, _1176.x, _1176.y, _1176.z);
            _1177.y = _1176.x + (_1169.x + _1169.y);
            float2 _1187 = _1177.zw + (float2(1.0) - _1169.xy);
            float4 _1188 = float4(_1177.x, _1177.y, _1187.x, _1187.y);
            float _1189 = _1169.z;
            _1188.z = _1187.x + _1189;
            _1188.w = _1187.y + (1.0 - _1189);
            float4 _1197 = fast::clamp(_1188, float4(0.0), float4(1.0));
            float4 _1199 = fast::clamp(_1188 - float4(1.0), float4(0.0), float4(1.0));
            float4 _1201 = fast::clamp(_1188 - float4(2.0), float4(0.0), float4(1.0));
            float4 _1203 = (_1163 - _1201) + float4(0.13819660246372222900390625);
            float4 _1205 = (_1163 - _1199) + float4(0.2763932049274444580078125);
            float4 _1207 = (_1163 - _1197) + float4(0.4145897924900054931640625);
            float4 _1208 = _1163 + float4(-0.447213590145111083984375);
            float4 _1212 = _1159 - (floor(_1159 * 0.00346020772121846675872802734375) * 289.0);
            float _1213 = _1212.w;
            float _1216 = ((_1213 * 34.0) + 1.0) * _1213;
            float _1221 = _1212.z;
            float _1222 = (_1216 - (floor(_1216 * 0.00346020772121846675872802734375) * 289.0)) + _1221;
            float _1225 = ((_1222 * 34.0) + 1.0) * _1222;
            float _1230 = _1212.y;
            float _1231 = (_1225 - (floor(_1225 * 0.00346020772121846675872802734375) * 289.0)) + _1230;
            float _1234 = ((_1231 * 34.0) + 1.0) * _1231;
            float _1239 = _1212.x;
            float _1240 = (_1234 - (floor(_1234 * 0.00346020772121846675872802734375) * 289.0)) + _1239;
            float _1243 = ((_1240 * 34.0) + 1.0) * _1240;
            float4 _1253 = float4(_1213) + float4(_1201.w, _1199.w, _1197.w, 1.0);
            float4 _1256 = ((_1253 * 34.0) + float4(1.0)) * _1253;
            float4 _1267 = ((_1256 - (floor(_1256 * 0.00346020772121846675872802734375) * 289.0)) + float4(_1221)) + float4(_1201.z, _1199.z, _1197.z, 1.0);
            float4 _1270 = ((_1267 * 34.0) + float4(1.0)) * _1267;
            float4 _1281 = ((_1270 - (floor(_1270 * 0.00346020772121846675872802734375) * 289.0)) + float4(_1230)) + float4(_1201.y, _1199.y, _1197.y, 1.0);
            float4 _1284 = ((_1281 * 34.0) + float4(1.0)) * _1281;
            float4 _1295 = ((_1284 - (floor(_1284 * 0.00346020772121846675872802734375) * 289.0)) + float4(_1239)) + float4(_1201.x, _1199.x, _1197.x, 1.0);
            float4 _1298 = ((_1295 * 34.0) + float4(1.0)) * _1295;
            float4 _1302 = _1298 - (floor(_1298 * 0.00346020772121846675872802734375) * 289.0);
            float3 _1308 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * (_1243 - (floor(_1243 * 0.00346020772121846675872802734375) * 289.0))) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1309 = float4(_1308.x, _1308.y, _1308.z, _145.w);
            float _1313 = 1.5 - dot(abs(_1308.xyz), float3(1.0));
            _1309.w = _1313;
            float3 _1323 = _1309.xyz - float3(int3(sign(_1309.xyz)) * int3(int(_1313 < 0.0)));
            float4 _1324 = float4(_1323.x, _1323.y, _1323.z, _1309.w);
            float3 _1331 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1302.x) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1332 = float4(_1331.x, _1331.y, _1331.z, _145.w);
            float _1336 = 1.5 - dot(abs(_1331.xyz), float3(1.0));
            _1332.w = _1336;
            float3 _1346 = _1332.xyz - float3(int3(sign(_1332.xyz)) * int3(int(_1336 < 0.0)));
            float4 _1347 = float4(_1346.x, _1346.y, _1346.z, _1332.w);
            float3 _1354 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1302.y) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1355 = float4(_1354.x, _1354.y, _1354.z, _145.w);
            float _1359 = 1.5 - dot(abs(_1354.xyz), float3(1.0));
            _1355.w = _1359;
            float3 _1369 = _1355.xyz - float3(int3(sign(_1355.xyz)) * int3(int(_1359 < 0.0)));
            float4 _1370 = float4(_1369.x, _1369.y, _1369.z, _1355.w);
            float3 _1377 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1302.z) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1378 = float4(_1377.x, _1377.y, _1377.z, _145.w);
            float _1382 = 1.5 - dot(abs(_1377.xyz), float3(1.0));
            _1378.w = _1382;
            float3 _1392 = _1378.xyz - float3(int3(sign(_1378.xyz)) * int3(int(_1382 < 0.0)));
            float4 _1393 = float4(_1392.x, _1392.y, _1392.z, _1378.w);
            float3 _1400 = (floor(fract(float3(0.003401360474526882171630859375, 0.02040816284716129302978515625, 0.14285714924335479736328125) * _1302.w) * 7.0) * 0.14285714924335479736328125) - float3(1.0);
            float4 _1401 = float4(_1400.x, _1400.y, _1400.z, _145.w);
            float _1405 = 1.5 - dot(abs(_1400.xyz), float3(1.0));
            _1401.w = _1405;
            float3 _1415 = _1401.xyz - float3(int3(sign(_1401.xyz)) * int3(int(_1405 < 0.0)));
            float4 _1416 = float4(_1415.x, _1415.y, _1415.z, _1401.w);
            float4 _1423 = float4(1.792842864990234375) - (float4(dot(_1324, _1324), dot(_1347, _1347), dot(_1370, _1370), dot(_1393, _1393)) * 0.8537347316741943359375);
            float4 _1425 = _1324 * _1423.x;
            float4 _1427 = _1347 * _1423.y;
            float4 _1429 = _1370 * _1423.z;
            float4 _1431 = _1393 * _1423.w;
            float4 _1435 = _1416 * (1.792842864990234375 - (0.8537347316741943359375 * dot(_1416, _1416)));
            float3 _1441 = precise::max(float3(0.60000002384185791015625) - float3(dot(_1163, _1163), dot(_1203, _1203), dot(_1205, _1205)), float3(0.0));
            float2 _1446 = precise::max(float2(0.60000002384185791015625) - float2(dot(_1207, _1207), dot(_1208, _1208)), float2(0.0));
            float3 _1447 = _1441 * _1441;
            float2 _1448 = _1446 * _1446;
            float3 _1449 = _1447 * _1447;
            float2 _1450 = _1448 * _1448;
            float3 _1456 = _1447 * _1441;
            float2 _1457 = _1448 * _1446;
            float4 _1492 = (((((((((((_1163 * dot(_1425, _1163)) * _1456.x) + ((_1203 * dot(_1427, _1203)) * _1456.y)) + ((_1205 * dot(_1429, _1205)) * _1456.z)) + ((_1207 * dot(_1431, _1207)) * _1457.x)) + ((_1208 * dot(_1435, _1208)) * _1457.y)) * (-6.0)) + (_1425 * _1449.x)) + (_1427 * _1449.y)) + (_1429 * _1449.z)) + (_1431 * _1450.x)) + (_1435 * _1450.y);
            float4 _1494 = float4(_1492.x, _1492.y, _1492.z, _145.w) * 49.0;
            float3 _1505 = float3(_1154.z - _1494.y, _1494.x - _814.z, _814.y - _1154.x) * _464;
            _464 *= 0.5;
            _467 *= 2.0;
            _469 = _1505 + _469;
            _471++;
            continue;
        }
        float3 _1525 = (((((float3(g_particleParameters.c_physWind) * g_motionParameters.c_windMultiplier) + float3(g_motionParameters.c_uniformWind)) + (float3(_469.x * g_effectorCurlParameters.c_curl_scale[0], _469.y * g_effectorCurlParameters.c_curl_scale[1], _469.z * g_effectorCurlParameters.c_curl_scale[2]) * g_effectorCurlParameters.c_curl_speed)) - _424) * g_motionParameters.c_drag) + ((float3(g_particleParameters.c_physAccel) * g_motionParameters.c_gravity) + float3(g_motionParameters.c_uniformAcceleration));
        defaultParticleData._m0[_155].position = ((_1525 * ((_169 * _169) * 0.5)) + (_424 * _169)) + float3(defaultParticleData._m0[_155].position);
        defaultParticleData._m0[_155].velocity = (_1525 * _169) + _424;
        float _1538 = (_169 * (1.0 / g_particleParameters.c_lifeTime)) + _171;
        defaultParticleData._m0[_155].color = ((uint(_194.z * 255.0) | (uint(_194.y * 255.0) << 8u)) | (uint(_194.x * 255.0) << 16u)) | (uint((((_178 * _181) + (_177 * _185)) * fast::clamp(((((_201 * _201) * 4.0) * (1.0 / (((dot(_219, _219) + 0.001000000047497451305389404296875) * g_particleParameters.c_minDrawAngle) * g_particleParameters.c_minDrawAngle))) - 1.0) * 4.0, 0.0, 1.0)) * 255.0) << 24u);
        defaultParticleData._m0[_155].auxData = ((uint((precise::min(1.0, _1538) + 1.0) * 524288.0) << 12u) | (uint(precise::min(1.0, (fast::clamp((1.0 / (_241 * g_pixelSizeParameters.c_pixelsize_minDrawPixels)) * _201, g_pixelSizeParameters.c_pixelsize_min, g_pixelSizeParameters.c_pixelsize_max) * _241) * g_pixelSizeParameters.c_pixelsize_minDrawPixels) * 2047.989990234375) << 1u)) | uint(int((_1538 >= 1.0) ? true : false) & 1);
    }
}

