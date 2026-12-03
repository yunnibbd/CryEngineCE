#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_PER_BATCH
{
    float4 selectionColor;
    float ghostAlpha;
    float4 highlightColor;
};

struct SelectionSilhouettePS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

struct SelectionSilhouettePS_in
{
    float4 in_var_TEXCOORD0 [[user(locn0)]];
    float4 in_var_TEXCOORD1 [[user(locn1)]];
    float4 in_var_TEXCOORD2 [[user(locn2)]];
};

fragment SelectionSilhouettePS_out SelectionSilhouettePS(SelectionSilhouettePS_in in [[stage_in]], constant type_PER_BATCH& PER_BATCH [[buffer(0)]], texture2d<float> SelSil_Source [[texture(0)]], sampler SelSil_Sampler [[sampler(0)]])
{
    SelectionSilhouettePS_out out = {};
    float4 _57 = SelSil_Source.sample(SelSil_Sampler, float2(in.in_var_TEXCOORD0.xy));
    uint _59 = as_type<uint>(_57.x);
    bool _62 = (_59 & 2u) != 0u;
    bool _64 = (_59 & 1u) != 0u;
    bool _66 = (_59 & 4u) != 0u;
    float4 _71 = SelSil_Source.sample(SelSil_Sampler, in.in_var_TEXCOORD1.xy);
    float4 _78 = SelSil_Source.sample(SelSil_Sampler, in.in_var_TEXCOORD1.zw);
    float4 _85 = SelSil_Source.sample(SelSil_Sampler, in.in_var_TEXCOORD2.xy);
    float4 _92 = SelSil_Source.sample(SelSil_Sampler, in.in_var_TEXCOORD2.zw);
    uint4 _95 = uint4(as_type<uint>(_71.x), as_type<uint>(_78.x), as_type<uint>(_85.x), as_type<uint>(_92.x));
    uint4 _96 = _95 >> uint4(8u);
    uint4 _97 = uint4(_59 >> 8u);
    bool4 _98 = _96 != _97;
    float4 _224;
    if (any(_98))
    {
        bool4 _103 = _96 > _97;
        bool4 _105 = (_95 & uint4(2u)) != uint4(0u);
        bool4 _107 = (_95 & uint4(1u)) != uint4(0u);
        bool4 _109 = (_95 & uint4(4u)) != uint4(0u);
        float4 _204;
        if (any(bool4(_105.x && _98.x, _105.y && _98.y, _105.z && _98.z, _105.w && _98.w)))
        {
            float4 _145;
            if (_62)
            {
                bool4 _118 = bool4(_103.x && _105.x, _103.y && _105.y, _103.z && _105.z, _103.w && _105.w);
                float4 _138;
                if (any(_118))
                {
                    float4 _124 = PER_BATCH.highlightColor;
                    bool4 _125 = not(_109);
                    _124.w = (any(bool4(_118.x && _125.x, _118.y && _125.y, _118.z && _125.z, _118.w && _125.w)) || (!_66)) ? 1.0 : PER_BATCH.ghostAlpha;
                    _138 = _124;
                }
                else
                {
                    float4 _137;
                    if (!_66)
                    {
                        _137 = PER_BATCH.highlightColor;
                    }
                    else
                    {
                        _137 = float4(0.0);
                    }
                    _138 = _137;
                }
                _145 = _138;
            }
            else
            {
                float4 _140 = PER_BATCH.highlightColor;
                _140.w = any(bool4(_109.x && _105.x, _109.y && _105.y, _109.z && _105.z, _109.w && _105.w)) ? PER_BATCH.ghostAlpha : 1.0;
                _145 = _140;
            }
            _204 = _145;
        }
        else
        {
            float4 _203;
            if (any(bool4(_107.x && _98.x, _107.y && _98.y, _107.z && _98.z, _107.w && _98.w)) && (!_62))
            {
                float4 _183;
                if (_64)
                {
                    bool4 _156 = bool4(_103.x && _107.x, _103.y && _107.y, _103.z && _107.z, _103.w && _107.w);
                    float4 _176;
                    if (any(_156))
                    {
                        float4 _162 = PER_BATCH.selectionColor;
                        bool4 _163 = not(_109);
                        _162.w = (any(bool4(_156.x && _163.x, _156.y && _163.y, _156.z && _163.z, _156.w && _163.w)) || (!_66)) ? 1.0 : PER_BATCH.ghostAlpha;
                        _176 = _162;
                    }
                    else
                    {
                        float4 _175;
                        if (!_66)
                        {
                            _175 = PER_BATCH.selectionColor;
                        }
                        else
                        {
                            _175 = float4(0.0);
                        }
                        _176 = _175;
                    }
                    _183 = _176;
                }
                else
                {
                    float4 _178 = PER_BATCH.selectionColor;
                    _178.w = any(bool4(_109.x && _107.x, _109.y && _107.y, _109.z && _107.z, _109.w && _107.w)) ? PER_BATCH.ghostAlpha : 1.0;
                    _183 = _178;
                }
                _203 = _183;
            }
            else
            {
                float4 _202;
                if (_64)
                {
                    float4 _192;
                    if (!_66)
                    {
                        _192 = PER_BATCH.selectionColor;
                    }
                    else
                    {
                        _192 = float4(0.0);
                    }
                    _202 = _192;
                }
                else
                {
                    float4 _201;
                    if (_62)
                    {
                        float4 _200;
                        if (!_66)
                        {
                            _200 = PER_BATCH.highlightColor;
                        }
                        else
                        {
                            _200 = float4(0.0);
                        }
                        _201 = _200;
                    }
                    else
                    {
                        _201 = float4(0.0);
                    }
                    _202 = _201;
                }
                _203 = _202;
            }
            _204 = _203;
        }
        _224 = _204;
    }
    else
    {
        float4 _223;
        if (_64)
        {
            float4 _213;
            if (!_66)
            {
                _213 = PER_BATCH.selectionColor;
            }
            else
            {
                _213 = float4(0.0);
            }
            _223 = _213;
        }
        else
        {
            float4 _222;
            if (_62)
            {
                float4 _221;
                if (!_66)
                {
                    _221 = PER_BATCH.highlightColor;
                }
                else
                {
                    _221 = float4(0.0);
                }
                _222 = _221;
            }
            else
            {
                _222 = float4(0.0);
            }
            _223 = _222;
        }
        _224 = _223;
    }
    out.out_var_SV_Target0 = _224;
    return out;
}

