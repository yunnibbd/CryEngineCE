#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_g_simulationParameters
{
    float c_simulationDeltaTime;
    float c_stiffness;
    float c_gravityConstant;
    float c_h;
    float c_r0;
    float c_mass;
    float c_maxVelocity;
    float c_maxForce;
    float c_atmosphericDrag;
    float c_cohesion;
    float c_baroclinity;
    float c_worldOffsetX;
    float c_worldOffsetY;
    float c_worldOffsetZ;
    float c_particleInfluence;
    float c_pad1;
    int c_numberOfIterations;
    int c_gridSizeX;
    int c_gridSizeY;
    int c_gridSizeZ;
    int c_numberOfBodies;
    int c_numberBodiesInject;
    int c_pad3;
    int c_pad4;
};

struct type_StructuredBuffer_int
{
    int _m0[1];
};

struct SBody
{
    float3 x;
    float3 v;
    packed_float3 xp;
    float density;
    float densityPredicted;
    float alpha;
    char _m6_pad[8];
    packed_float3 vorticity;
    int phase;
    float lifeTime;
    char _m0_final_padding[12];
};

struct type_RWStructuredBuffer_SBody
{
    SBody _m0[1];
};

struct SGridCell
{
    uint count;
    uint sum;
    uint blockSum;
};

struct type_RWStructuredBuffer_SGridCell
{
    SGridCell _m0[1];
};

kernel void PredictDensityCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float3 _74 = float3(g_simulationParameters.c_simulationDeltaTime);
        float3 _75 = (float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - bodiesTemp._m0[gl_GlobalInvocationID.x].x) / _74;
        float _80 = 1.0 / g_simulationParameters.c_h;
        float3 _88 = bodiesTemp._m0[gl_GlobalInvocationID.x].x - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _94 = uint(g_simulationParameters.c_gridSizeX);
        uint _101 = uint(g_simulationParameters.c_gridSizeY);
        uint _114 = (clamp(uint(_88.x * _80), 0u, _94) + (clamp(uint(_88.y * _80), 0u, _101) * _94)) + ((clamp(uint(_88.z * _80), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _94) * _101);
        float3 _116;
        float _119;
        float _121;
        float _123;
        _116 = float3(0.0);
        _119 = 0.0;
        _121 = 0.0;
        _123 = 0.0;
        float3 _117;
        float _120;
        float _122;
        float _124;
        for (int _125 = 0; _125 < 27; _116 = _117, _119 = _120, _121 = _122, _123 = _124, _125++)
        {
            int _135 = int(_114 + uint(adjescencyList._m0[uint(_125)]));
            if ((_135 > 0) && (_135 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _143 = uint(_135);
                uint _148 = grid._m0[_143].sum + grid._m0[_143].count;
                float _150;
                float3 _153;
                float _155;
                float _157;
                _150 = _119;
                _153 = _116;
                _155 = _123;
                _157 = _121;
                float _151;
                float3 _154;
                float _156;
                float _158;
                for (uint _159 = grid._m0[_143].sum; _159 < _148; _150 = _151, _153 = _154, _155 = _156, _157 = _158, _159++)
                {
                    float3 _166 = bodiesTemp._m0[gl_GlobalInvocationID.x].x - bodiesTemp._m0[_159].x;
                    float _167 = dot(_166, _166);
                    float _168 = g_simulationParameters.c_h * g_simulationParameters.c_h;
                    if (_167 < _168)
                    {
                        float _178 = length(_166);
                        float _179 = _168 * g_simulationParameters.c_h;
                        float _183 = g_simulationParameters.c_h - _178;
                        float3 _188 = _166 * ((((-45.0) / ((3.141499996185302734375 * _179) * _179)) * (_183 * _183)) / (_178 + 0.001000000047497451305389404296875));
                        float _197 = _168 - _167;
                        float3 _203 = _188 * g_simulationParameters.c_mass;
                        _151 = _150 + dot(_203, _203);
                        _154 = _153 + _203;
                        _156 = _155 + (g_simulationParameters.c_mass * ((1.56672763824462890625 / ((_179 * _179) * _179)) * ((_197 * _197) * _197)));
                        _158 = _157 + ((_75 - ((float3(bodiesTemp._m0[_159].xp) - bodiesTemp._m0[_159].x) / _74)) * _188).x;
                    }
                    else
                    {
                        _151 = _150;
                        _154 = _153;
                        _156 = _155;
                        _158 = _157;
                    }
                }
                _117 = _153;
                _120 = _150;
                _122 = _157;
                _124 = _155;
            }
            else
            {
                _117 = _116;
                _120 = _119;
                _122 = _121;
                _124 = _123;
            }
        }
        bodiesTemp._m0[gl_GlobalInvocationID.x].density = _123;
        bodiesTemp._m0[gl_GlobalInvocationID.x].densityPredicted = _123 + ((_121 * g_simulationParameters.c_simulationDeltaTime) * g_simulationParameters.c_mass);
        bodiesTemp._m0[gl_GlobalInvocationID.x].alpha = precise::max(_119 + dot(_116, _116), 9.9999997473787516355514526367188e-06);
    }
}

