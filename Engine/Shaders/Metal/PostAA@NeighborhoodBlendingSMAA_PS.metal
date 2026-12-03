#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct NeighborhoodBlendingSMAA_PS_out
{
    float4 out_var_SV_Target0 [[color(0)]];
};

fragment NeighborhoodBlendingSMAA_PS_out NeighborhoodBlendingSMAA_PS(texture2d<float> NbrBlndSMAA_Trg [[texture(0)]], texture2d<float> NbrBlndSMAA_Wgt [[texture(1)]], float4 gl_FragCoord [[position]])
{
    NeighborhoodBlendingSMAA_PS_out out = {};
    float4 _141;
    do
    {
        int3 _58 = int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0);
        int2 _59 = _58.xy;
        float4 _61 = NbrBlndSMAA_Wgt.read(uint2(_59), 0);
        float4 _63 = NbrBlndSMAA_Wgt.read(uint2(_59) + uint2(int2(0, 1)), 0);
        float _64 = _63.y;
        float4 _66 = NbrBlndSMAA_Wgt.read(uint2(_59) + uint2(int2(1, 0)), 0);
        float _67 = _66.w;
        float _68 = _61.x;
        float _69 = _61.z;
        if (dot(float4(_68, _64, _69, _67), float4(1.0)) < 9.9999997473787516355514526367188e-06)
        {
            _141 = NbrBlndSMAA_Trg.read(uint2(_59), 0);
            break;
        }
        else
        {
            float _78 = (_67 > _69) ? _67 : (-_69);
            float _81 = (_64 > _68) ? _64 : (-_68);
            float2 _82 = float2(_78, _81);
            float2 _91;
            if (abs(_78) > abs(_81))
            {
                float2 _90 = _82;
                _90.y = 0.0;
                _91 = _90;
            }
            else
            {
                float2 _89 = _82;
                _89.x = 0.0;
                _91 = _89;
            }
            float4 _93 = NbrBlndSMAA_Trg.read(uint2(_59), 0);
            int3 _99 = _58 + int3(int2(sign(_91)), 0);
            float4 _103 = NbrBlndSMAA_Trg.read(uint2(_99.xy), _99.z);
            float3 _105 = fast::clamp(_93.xyz, float3(0.0), float3(1.0));
            float3 _111 = select(powr((_105 + float3(0.054999999701976776123046875)) * float3(0.947867333889007568359375), float3(2.400000095367431640625)), _105 * float3(0.077399380505084991455078125), _105 <= float3(0.040449999272823333740234375));
            float3 _114 = fast::clamp(_103.xyz, float3(0.0), float3(1.0));
            float3 _120 = select(powr((_114 + float3(0.054999999701976776123046875)) * float3(0.947867333889007568359375), float3(2.400000095367431640625)), _114 * float3(0.077399380505084991455078125), _114 <= float3(0.040449999272823333740234375));
            float _123 = abs(_91.x);
            float _125 = abs(_91.y);
            float4 _129 = mix(float4(_111.x, _111.y, _111.z, _93.w), float4(_120.x, _120.y, _120.z, _103.w), float4((_123 > _125) ? _123 : _125));
            float3 _131 = fast::clamp(_129.xyz, float3(0.0), float3(1.0));
            float3 _137 = select((powr(_131, float3(0.4166666567325592041015625)) * 1.05499994754791259765625) - float3(0.054999999701976776123046875), _131 * 12.9200000762939453125, _131 < float3(0.003130800090730190277099609375));
            _141 = float4(_137.x, _137.y, _137.z, _129.w);
            break;
        }
        break; // unreachable workaround
    } while(false);
    out.out_var_SV_Target0 = _141;
    return out;
}

