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

kernel void CalcDensityCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float _66 = 1.0 / g_simulationParameters.c_h;
        float3 _74 = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _80 = uint(g_simulationParameters.c_gridSizeX);
        uint _87 = uint(g_simulationParameters.c_gridSizeY);
        uint _100 = (clamp(uint(_74.x * _66), 0u, _80) + (clamp(uint(_74.y * _66), 0u, _87) * _80)) + ((clamp(uint(_74.z * _66), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _80) * _87);
        float _102;
        _102 = 0.0;
        float _103;
        for (int _105 = 0; _105 < 27; _102 = _103, _105++)
        {
            int _115 = int(_100 + uint(adjescencyList._m0[uint(_105)]));
            if ((_115 > 0) && (_115 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _123 = uint(_115);
                uint _128 = grid._m0[_123].sum + grid._m0[_123].count;
                float _130;
                _130 = _102;
                float _131;
                for (uint _133 = grid._m0[_123].sum; _133 < _128; _130 = _131, _133++)
                {
                    float3 _140 = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - float3(bodiesTemp._m0[_133].xp);
                    float _141 = dot(_140, _140);
                    float _142 = g_simulationParameters.c_h * g_simulationParameters.c_h;
                    if (_141 < _142)
                    {
                        float _148 = _142 * g_simulationParameters.c_h;
                        float _152 = _142 - _141;
                        _131 = _130 + (g_simulationParameters.c_mass * ((1.56672763824462890625 / ((_148 * _148) * _148)) * ((_152 * _152) * _152)));
                    }
                    else
                    {
                        _131 = _130;
                    }
                }
                _103 = _130;
            }
            else
            {
                _103 = _102;
            }
        }
        bodiesTemp._m0[gl_GlobalInvocationID.x].density = _102;
    }
}

