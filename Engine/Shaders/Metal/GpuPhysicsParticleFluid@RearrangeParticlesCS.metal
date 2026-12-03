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

struct type_RWStructuredBuffer_uint
{
    uint _m0[1];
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

kernel void RearrangeParticlesCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], device type_RWStructuredBuffer_SBody& bodies [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_uint& bodiesOffsets [[buffer(3)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(4)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float _61 = 1.0 / g_simulationParameters.c_h;
        float3 _69 = bodies._m0[gl_GlobalInvocationID.x].x - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _75 = uint(g_simulationParameters.c_gridSizeX);
        uint _82 = uint(g_simulationParameters.c_gridSizeY);
        bodiesTemp._m0[grid._m0[(clamp(uint(_69.x * _61), 0u, _75) + (clamp(uint(_69.y * _61), 0u, _82) * _75)) + ((clamp(uint(_69.z * _61), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _75) * _82)].sum + bodiesOffsets._m0[gl_GlobalInvocationID.x]] = bodies._m0[gl_GlobalInvocationID.x];
    }
}

