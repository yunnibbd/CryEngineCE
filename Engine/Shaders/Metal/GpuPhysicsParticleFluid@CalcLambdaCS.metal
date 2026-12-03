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

kernel void CalcLambdaCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float _72 = 1.0 / g_simulationParameters.c_h;
        float3 _80 = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _86 = uint(g_simulationParameters.c_gridSizeX);
        uint _93 = uint(g_simulationParameters.c_gridSizeY);
        uint _106 = (clamp(uint(_80.x * _72), 0u, _86) + (clamp(uint(_80.y * _72), 0u, _93) * _86)) + ((clamp(uint(_80.z * _72), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _86) * _93);
        float _108;
        float3 _111;
        float _113;
        _108 = 0.0;
        _111 = float3(0.0);
        _113 = 0.0;
        float _109;
        float3 _112;
        float _114;
        for (int _115 = 0; _115 < 27; _108 = _109, _111 = _112, _113 = _114, _115++)
        {
            int _125 = int(_106 + uint(adjescencyList._m0[uint(_115)]));
            if ((_125 > 0) && (_125 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _133 = uint(_125);
                uint _138 = grid._m0[_133].sum + grid._m0[_133].count;
                float3 _140;
                float _143;
                float _145;
                _140 = _111;
                _143 = _113;
                _145 = _108;
                float3 _141;
                float _144;
                float _146;
                for (uint _147 = grid._m0[_133].sum; _147 < _138; _140 = _141, _143 = _144, _145 = _146, _147++)
                {
                    float3 _154 = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - float3(bodiesTemp._m0[_147].xp);
                    float _155 = dot(_154, _154);
                    float _156 = g_simulationParameters.c_h * g_simulationParameters.c_h;
                    if (_155 < _156)
                    {
                        float _160 = length(_154);
                        float _161 = _156 * g_simulationParameters.c_h;
                        float _165 = g_simulationParameters.c_h - _160;
                        float3 _176 = (_154 * ((((-45.0) / ((3.141499996185302734375 * _161) * _161)) * (_165 * _165)) / (_160 + 0.001000000047497451305389404296875))) * (g_simulationParameters.c_mass / g_simulationParameters.c_r0);
                        float _182 = _156 - _155;
                        _141 = _140 + _176;
                        _144 = _143 + (g_simulationParameters.c_mass * ((1.56672763824462890625 / ((_161 * _161) * _161)) * ((_182 * _182) * _182)));
                        _146 = _145 + dot(_176, _176);
                    }
                    else
                    {
                        _141 = _140;
                        _144 = _143;
                        _146 = _145;
                    }
                }
                _109 = _145;
                _112 = _140;
                _114 = _143;
            }
            else
            {
                _109 = _108;
                _112 = _111;
                _114 = _113;
            }
        }
        bodiesTemp._m0[gl_GlobalInvocationID.x].density = (1.0 - (_113 / g_simulationParameters.c_r0)) / ((_108 + dot(_111, _111)) + 0.00999999977648258209228515625);
    }
}

