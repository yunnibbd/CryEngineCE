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

kernel void CorrectDivergenceErrorCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        uint _67 = uint(int(gl_GlobalInvocationID.x));
        float _74 = precise::max((bodiesTemp._m0[_67].densityPredicted - bodiesTemp._m0[_67].density) * 10.0, 0.0);
        float _80 = 1.0 / g_simulationParameters.c_h;
        float3 _88 = bodiesTemp._m0[gl_GlobalInvocationID.x].x - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _94 = uint(g_simulationParameters.c_gridSizeX);
        uint _101 = uint(g_simulationParameters.c_gridSizeY);
        uint _114 = (clamp(uint(_88.x * _80), 0u, _94) + (clamp(uint(_88.y * _80), 0u, _101) * _94)) + ((clamp(uint(_88.z * _80), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _94) * _101);
        float3 _116;
        _116 = float3(0.0);
        float3 _117;
        for (int _119 = 0; _119 < 27; _116 = _117, _119++)
        {
            int _129 = int(_114 + uint(adjescencyList._m0[uint(_119)]));
            if ((_129 > 0) && (_129 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _137 = uint(_129);
                uint _142 = grid._m0[_137].sum + grid._m0[_137].count;
                float3 _144;
                _144 = _116;
                float3 _145;
                for (uint _147 = grid._m0[_137].sum; _147 < _142; _144 = _145, _147++)
                {
                    float3 _154 = bodiesTemp._m0[gl_GlobalInvocationID.x].x - bodiesTemp._m0[_147].x;
                    float _156 = g_simulationParameters.c_h * g_simulationParameters.c_h;
                    if (dot(_154, _154) < _156)
                    {
                        uint _161 = uint(int(_147));
                        float _169 = length(_154);
                        float _170 = _156 * g_simulationParameters.c_h;
                        float _174 = g_simulationParameters.c_h - _169;
                        _145 = _144 + ((_154 * ((((-45.0) / ((3.141499996185302734375 * _170) * _170)) * (_174 * _174)) / (_169 + 0.001000000047497451305389404296875))) * ((_74 / bodiesTemp._m0[gl_GlobalInvocationID.x].density) + (precise::max((bodiesTemp._m0[_161].densityPredicted - bodiesTemp._m0[_161].density) * 10.0, 0.0) / bodiesTemp._m0[gl_GlobalInvocationID.x].density)));
                    }
                    else
                    {
                        _145 = _144;
                    }
                }
                _117 = _144;
            }
            else
            {
                _117 = _116;
            }
        }
        bodiesTemp._m0[gl_GlobalInvocationID.x].xp = bodiesTemp._m0[gl_GlobalInvocationID.x].x + ((((float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - bodiesTemp._m0[gl_GlobalInvocationID.x].x) / float3(g_simulationParameters.c_simulationDeltaTime)) + (((_116 * ((-g_simulationParameters.c_simulationDeltaTime) * g_simulationParameters.c_mass)) * g_simulationParameters.c_mass) * g_simulationParameters.c_simulationDeltaTime)) * g_simulationParameters.c_simulationDeltaTime);
    }
}

