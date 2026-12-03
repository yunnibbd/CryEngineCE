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

struct type_PER_BATCH
{
    float4 g_vSrcRTSize;
};

constant float4 _72 = {};

struct DXTCompressPS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct DXTCompressPS_in
{
    float2 in_var_TEXCOORD0 [[user(locn0)]];
};

fragment DXTCompressPS_out DXTCompressPS(DXTCompressPS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> texCompress [[texture(0)]], sampler ssCompress [[sampler(0)]])
{
    DXTCompressPS_out out = {};
    spvUnsafeArray<float3, 16> _75;
    for (int _78 = 0; _78 < 16; )
    {
        _75[_78] = texCompress.sample(ssCompress, (in.in_var_TEXCOORD0 + (float2(fmod(float(_78), 4.0), rint(float(_78 / 4))) * PER_BATCH.g_vSrcRTSize.zw))).xyz;
        _78++;
        continue;
    }
    spvUnsafeArray<float3, 16> _74 = _75;
    float3 _105;
    float3 _108;
    _105 = _74[0];
    _108 = _74[0];
    for (int _110 = 1; _110 < 16; )
    {
        _105 = precise::min(_105, _74[_110]);
        _108 = precise::max(_108, _74[_110]);
        _110++;
        continue;
    }
    float3 _117 = _108 - _105;
    float _118 = _117.y;
    float _119 = _117.x;
    float3 _127 = select(select(float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), bool3(_118 > _119)), float3(0.0, 0.0, 1.0), bool3(_117.z > precise::max(_119, _118)));
    float3 _131;
    float3 _134;
    _131 = float3(0.0);
    _134 = float3(0.0);
    for (int _136 = 0; _136 < 16; )
    {
        _131 += (_74[_136] * dot(_74[_136], _127));
        _134 += _74[_136];
        _136++;
        continue;
    }
    float _146 = dot(_134, _127);
    float3 _155 = ((_131 * 16.0) - (_134 * _146)) / float3((16.0 * dot(_131, _127)) - (_146 * _146));
    float3 _158 = (_134 - (_155 * _146)) * float3(0.0625);
    bool3 _165 = _105 != _108;
    float3 _169 = rint(select(_105, fast::clamp(_158 + (_155 * dot(_108, _127)), float3(0.0), float3(1.0)), _165) * float3(31.0, 63.0, 31.0));
    float _170 = dot(_169, float3(2048.0, 32.0, 1.0));
    float4 _171;
    _171.x = _170;
    float3 _173 = rint(select(_105, fast::clamp(_158 + (_155 * dot(_105, _127)), float3(0.0), float3(1.0)), _165) * float3(31.0, 63.0, 31.0));
    float _174 = dot(_173, float3(2048.0, 32.0, 1.0));
    _171.y = _174;
    float4 _671;
    if (_170 < _174)
    {
        float4 _180;
        _180.x = _174;
        _180.y = _170;
        float3 _182 = _173 * float3(0.0322580635547637939453125, 0.01587301678955554962158203125, 0.0322580635547637939453125);
        float3 _183 = _169 * float3(0.0322580635547637939453125, 0.01587301678955554962158203125, 0.0322580635547637939453125);
        float3 _184 = mix(_182, _183, float3(0.3333333432674407958984375));
        float3 _185 = mix(_182, _183, float3(0.666666686534881591796875));
        float3 _190 = _75[0] - _182;
        float3 _192 = _75[1] - _182;
        float3 _194 = _75[2] - _182;
        float3 _196 = _75[3] - _182;
        float4 _198 = float4(dot(_190, _190), dot(_192, _192), dot(_194, _194), dot(_196, _196));
        float3 _199 = _75[0] - _183;
        float3 _201 = _75[1] - _183;
        float3 _203 = _75[2] - _183;
        float3 _205 = _75[3] - _183;
        float4 _207 = float4(dot(_199, _199), dot(_201, _201), dot(_203, _203), dot(_205, _205));
        float3 _208 = _75[0] - _184;
        float3 _210 = _75[1] - _184;
        float3 _212 = _75[2] - _184;
        float3 _214 = _75[3] - _184;
        float4 _216 = float4(dot(_208, _208), dot(_210, _210), dot(_212, _212), dot(_214, _214));
        float3 _217 = _75[0] - _185;
        float3 _219 = _75[1] - _185;
        float3 _221 = _75[2] - _185;
        float3 _223 = _75[3] - _185;
        float4 _225 = float4(dot(_217, _217), dot(_219, _219), dot(_221, _221), dot(_223, _223));
        float4 _227 = float4(_198 > _225);
        float3 _248 = _75[4] - _182;
        float3 _250 = _75[5] - _182;
        float3 _252 = _75[6] - _182;
        float3 _254 = _75[7] - _182;
        float4 _256 = float4(dot(_248, _248), dot(_250, _250), dot(_252, _252), dot(_254, _254));
        float3 _257 = _75[4] - _183;
        float3 _259 = _75[5] - _183;
        float3 _261 = _75[6] - _183;
        float3 _263 = _75[7] - _183;
        float4 _265 = float4(dot(_257, _257), dot(_259, _259), dot(_261, _261), dot(_263, _263));
        float3 _266 = _75[4] - _184;
        float3 _268 = _75[5] - _184;
        float3 _270 = _75[6] - _184;
        float3 _272 = _75[7] - _184;
        float4 _274 = float4(dot(_266, _266), dot(_268, _268), dot(_270, _270), dot(_272, _272));
        float3 _275 = _75[4] - _185;
        float3 _277 = _75[5] - _185;
        float3 _279 = _75[6] - _185;
        float3 _281 = _75[7] - _185;
        float4 _283 = float4(dot(_275, _275), dot(_277, _277), dot(_279, _279), dot(_281, _281));
        float4 _285 = float4(_256 > _283);
        float3 _307 = _75[8] - _182;
        float3 _309 = _75[9] - _182;
        float3 _311 = _75[10] - _182;
        float3 _313 = _75[11] - _182;
        float4 _315 = float4(dot(_307, _307), dot(_309, _309), dot(_311, _311), dot(_313, _313));
        float3 _316 = _75[8] - _183;
        float3 _318 = _75[9] - _183;
        float3 _320 = _75[10] - _183;
        float3 _322 = _75[11] - _183;
        float4 _324 = float4(dot(_316, _316), dot(_318, _318), dot(_320, _320), dot(_322, _322));
        float3 _325 = _75[8] - _184;
        float3 _327 = _75[9] - _184;
        float3 _329 = _75[10] - _184;
        float3 _331 = _75[11] - _184;
        float4 _333 = float4(dot(_325, _325), dot(_327, _327), dot(_329, _329), dot(_331, _331));
        float3 _334 = _75[8] - _185;
        float3 _336 = _75[9] - _185;
        float3 _338 = _75[10] - _185;
        float3 _340 = _75[11] - _185;
        float4 _342 = float4(dot(_334, _334), dot(_336, _336), dot(_338, _338), dot(_340, _340));
        float4 _344 = float4(_315 > _342);
        float _360 = dot((_344 * float4(_333 > _342)) + (fast::clamp((float4(_324 > _333) * float4(_315 > _333)) + (_344 * float4(_324 > _342)), float4(0.0), float4(1.0)) * 2.0), float4(1.0, 4.0, 16.0, 64.0));
        float2 _361 = float2(dot((_227 * float4(_216 > _225)) + (fast::clamp((float4(_207 > _216) * float4(_198 > _216)) + (_227 * float4(_207 > _225)), float4(0.0), float4(1.0)) * 2.0), float4(1.0, 4.0, 16.0, 64.0)) + dot((_285 * float4(_274 > _283)) + (fast::clamp((float4(_265 > _274) * float4(_256 > _274)) + (_285 * float4(_265 > _283)), float4(0.0), float4(1.0)) * 2.0), float4(256.0, 1024.0, 4096.0, 16384.0)), _360);
        float3 _366 = _75[12] - _182;
        float3 _368 = _75[13] - _182;
        float3 _370 = _75[14] - _182;
        float3 _372 = _75[15] - _182;
        float4 _374 = float4(dot(_366, _366), dot(_368, _368), dot(_370, _370), dot(_372, _372));
        float3 _375 = _75[12] - _183;
        float3 _377 = _75[13] - _183;
        float3 _379 = _75[14] - _183;
        float3 _381 = _75[15] - _183;
        float4 _383 = float4(dot(_375, _375), dot(_377, _377), dot(_379, _379), dot(_381, _381));
        float3 _384 = _75[12] - _184;
        float3 _386 = _75[13] - _184;
        float3 _388 = _75[14] - _184;
        float3 _390 = _75[15] - _184;
        float4 _392 = float4(dot(_384, _384), dot(_386, _386), dot(_388, _388), dot(_390, _390));
        float3 _393 = _75[12] - _185;
        float3 _395 = _75[13] - _185;
        float3 _397 = _75[14] - _185;
        float3 _399 = _75[15] - _185;
        float4 _401 = float4(dot(_393, _393), dot(_395, _395), dot(_397, _397), dot(_399, _399));
        float4 _403 = float4(_374 > _401);
        _361.y = _360 + dot((_403 * float4(_392 > _401)) + (fast::clamp((float4(_383 > _392) * float4(_374 > _392)) + (_403 * float4(_383 > _401)), float4(0.0), float4(1.0)) * 2.0), float4(256.0, 1024.0, 4096.0, 16384.0));
        _671 = float4(_180.x, _180.y, _361.x, _361.y);
    }
    else
    {
        float4 _670;
        if (_170 == _174)
        {
            float4 _427 = _171;
            _427.y = 0.0;
            _670 = float4(_427.x, _427.y, float2(0.0).x, float2(0.0).y);
        }
        else
        {
            float3 _429 = _169 * float3(0.0322580635547637939453125, 0.01587301678955554962158203125, 0.0322580635547637939453125);
            float3 _430 = _173 * float3(0.0322580635547637939453125, 0.01587301678955554962158203125, 0.0322580635547637939453125);
            float3 _431 = mix(_429, _430, float3(0.3333333432674407958984375));
            float3 _432 = mix(_429, _430, float3(0.666666686534881591796875));
            float3 _437 = _75[0] - _429;
            float3 _439 = _75[1] - _429;
            float3 _441 = _75[2] - _429;
            float3 _443 = _75[3] - _429;
            float4 _445 = float4(dot(_437, _437), dot(_439, _439), dot(_441, _441), dot(_443, _443));
            float3 _446 = _75[0] - _430;
            float3 _448 = _75[1] - _430;
            float3 _450 = _75[2] - _430;
            float3 _452 = _75[3] - _430;
            float4 _454 = float4(dot(_446, _446), dot(_448, _448), dot(_450, _450), dot(_452, _452));
            float3 _455 = _75[0] - _431;
            float3 _457 = _75[1] - _431;
            float3 _459 = _75[2] - _431;
            float3 _461 = _75[3] - _431;
            float4 _463 = float4(dot(_455, _455), dot(_457, _457), dot(_459, _459), dot(_461, _461));
            float3 _464 = _75[0] - _432;
            float3 _466 = _75[1] - _432;
            float3 _468 = _75[2] - _432;
            float3 _470 = _75[3] - _432;
            float4 _472 = float4(dot(_464, _464), dot(_466, _466), dot(_468, _468), dot(_470, _470));
            float4 _474 = float4(_445 > _472);
            float3 _495 = _75[4] - _429;
            float3 _497 = _75[5] - _429;
            float3 _499 = _75[6] - _429;
            float3 _501 = _75[7] - _429;
            float4 _503 = float4(dot(_495, _495), dot(_497, _497), dot(_499, _499), dot(_501, _501));
            float3 _504 = _75[4] - _430;
            float3 _506 = _75[5] - _430;
            float3 _508 = _75[6] - _430;
            float3 _510 = _75[7] - _430;
            float4 _512 = float4(dot(_504, _504), dot(_506, _506), dot(_508, _508), dot(_510, _510));
            float3 _513 = _75[4] - _431;
            float3 _515 = _75[5] - _431;
            float3 _517 = _75[6] - _431;
            float3 _519 = _75[7] - _431;
            float4 _521 = float4(dot(_513, _513), dot(_515, _515), dot(_517, _517), dot(_519, _519));
            float3 _522 = _75[4] - _432;
            float3 _524 = _75[5] - _432;
            float3 _526 = _75[6] - _432;
            float3 _528 = _75[7] - _432;
            float4 _530 = float4(dot(_522, _522), dot(_524, _524), dot(_526, _526), dot(_528, _528));
            float4 _532 = float4(_503 > _530);
            float3 _554 = _75[8] - _429;
            float3 _556 = _75[9] - _429;
            float3 _558 = _75[10] - _429;
            float3 _560 = _75[11] - _429;
            float4 _562 = float4(dot(_554, _554), dot(_556, _556), dot(_558, _558), dot(_560, _560));
            float3 _563 = _75[8] - _430;
            float3 _565 = _75[9] - _430;
            float3 _567 = _75[10] - _430;
            float3 _569 = _75[11] - _430;
            float4 _571 = float4(dot(_563, _563), dot(_565, _565), dot(_567, _567), dot(_569, _569));
            float3 _572 = _75[8] - _431;
            float3 _574 = _75[9] - _431;
            float3 _576 = _75[10] - _431;
            float3 _578 = _75[11] - _431;
            float4 _580 = float4(dot(_572, _572), dot(_574, _574), dot(_576, _576), dot(_578, _578));
            float3 _581 = _75[8] - _432;
            float3 _583 = _75[9] - _432;
            float3 _585 = _75[10] - _432;
            float3 _587 = _75[11] - _432;
            float4 _589 = float4(dot(_581, _581), dot(_583, _583), dot(_585, _585), dot(_587, _587));
            float4 _591 = float4(_562 > _589);
            float _607 = dot((_591 * float4(_580 > _589)) + (fast::clamp((float4(_571 > _580) * float4(_562 > _580)) + (_591 * float4(_571 > _589)), float4(0.0), float4(1.0)) * 2.0), float4(1.0, 4.0, 16.0, 64.0));
            float2 _608 = float2(dot((_474 * float4(_463 > _472)) + (fast::clamp((float4(_454 > _463) * float4(_445 > _463)) + (_474 * float4(_454 > _472)), float4(0.0), float4(1.0)) * 2.0), float4(1.0, 4.0, 16.0, 64.0)) + dot((_532 * float4(_521 > _530)) + (fast::clamp((float4(_512 > _521) * float4(_503 > _521)) + (_532 * float4(_512 > _530)), float4(0.0), float4(1.0)) * 2.0), float4(256.0, 1024.0, 4096.0, 16384.0)), _607);
            float3 _613 = _75[12] - _429;
            float3 _615 = _75[13] - _429;
            float3 _617 = _75[14] - _429;
            float3 _619 = _75[15] - _429;
            float4 _621 = float4(dot(_613, _613), dot(_615, _615), dot(_617, _617), dot(_619, _619));
            float3 _622 = _75[12] - _430;
            float3 _624 = _75[13] - _430;
            float3 _626 = _75[14] - _430;
            float3 _628 = _75[15] - _430;
            float4 _630 = float4(dot(_622, _622), dot(_624, _624), dot(_626, _626), dot(_628, _628));
            float3 _631 = _75[12] - _431;
            float3 _633 = _75[13] - _431;
            float3 _635 = _75[14] - _431;
            float3 _637 = _75[15] - _431;
            float4 _639 = float4(dot(_631, _631), dot(_633, _633), dot(_635, _635), dot(_637, _637));
            float3 _640 = _75[12] - _432;
            float3 _642 = _75[13] - _432;
            float3 _644 = _75[14] - _432;
            float3 _646 = _75[15] - _432;
            float4 _648 = float4(dot(_640, _640), dot(_642, _642), dot(_644, _644), dot(_646, _646));
            float4 _650 = float4(_621 > _648);
            _608.y = _607 + dot((_650 * float4(_639 > _648)) + (fast::clamp((float4(_630 > _639) * float4(_621 > _639)) + (_650 * float4(_630 > _648)), float4(0.0), float4(1.0)) * 2.0), float4(256.0, 1024.0, 4096.0, 16384.0));
            _670 = float4(_171.x, _171.y, _608.x, _608.y);
        }
        _671 = _670;
    }
    out.out_var_SV_Target0 = _671;
    return out;
}

