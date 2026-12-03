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

kernel void DeltaPosCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float _74 = g_simulationParameters.c_h * g_simulationParameters.c_h;
        float _75 = _74 * g_simulationParameters.c_h;
        float _78 = 1.56672763824462890625 / ((_75 * _75) * _75);
        float _79 = _74 - ((0.0900000035762786865234375 * g_simulationParameters.c_h) * g_simulationParameters.c_h);
        float _82 = _78 * ((_79 * _79) * _79);
        float _84 = 1.0 / g_simulationParameters.c_h;
        float3 _92 = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _98 = uint(g_simulationParameters.c_gridSizeX);
        uint _105 = uint(g_simulationParameters.c_gridSizeY);
        uint _118 = (clamp(uint(_92.x * _84), 0u, _98) + (clamp(uint(_92.y * _84), 0u, _105) * _98)) + ((clamp(uint(_92.z * _84), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _98) * _105);
        float3 _120;
        _120 = float3(0.0);
        float3 _121;
        for (int _123 = 0; _123 < 27; _120 = _121, _123++)
        {
            int _133 = int(_118 + uint(adjescencyList._m0[uint(_123)]));
            if ((_133 > 0) && (_133 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _141 = uint(_133);
                uint _146 = grid._m0[_141].sum + grid._m0[_141].count;
                float3 _148;
                _148 = _120;
                float3 _149;
                for (uint _151 = grid._m0[_141].sum; _151 < _146; _148 = _149, _151++)
                {
                    float3 _158 = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - float3(bodiesTemp._m0[_151].xp);
                    float _159 = dot(_158, _158);
                    if (_159 < _74)
                    {
                        float _163 = _74 - _159;
                        float _167 = (_78 * ((_163 * _163) * _163)) / _82;
                        float _178 = length(_158);
                        float _182 = g_simulationParameters.c_h - _178;
                        _149 = _148 + ((_158 * ((((-45.0) / ((3.141499996185302734375 * _75) * _75)) * (_182 * _182)) / (_178 + 0.001000000047497451305389404296875))) * ((bodiesTemp._m0[gl_GlobalInvocationID.x].density + bodiesTemp._m0[_151].density) + (((((-0.5) * _167) * _167) * _167) * _167)));
                    }
                    else
                    {
                        _149 = _148;
                    }
                }
                _121 = _148;
            }
            else
            {
                _121 = _120;
            }
        }
        bodiesTemp._m0[gl_GlobalInvocationID.x].xp = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) + (_120 / float3(g_simulationParameters.c_r0 * 10.0));
    }
}

