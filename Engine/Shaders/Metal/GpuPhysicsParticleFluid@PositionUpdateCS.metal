#pragma clang diagnostic ignored "-Wunused-variable"

#include <metal_stdlib>
#include <simd/simd.h>
#include <metal_atomic>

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

struct type_ACSBuffer_counter
{
    int counter;
};

kernel void PositionUpdateCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], device type_RWStructuredBuffer_SBody& bodies [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_ACSBuffer_counter& counter_var_bodies [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    do
    {
        if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
        {
            if (bodiesTemp._m0[gl_GlobalInvocationID.x].lifeTime > 3.0)
            {
                break;
            }
            bool _113;
            do
            {
                if (bodiesTemp._m0[gl_GlobalInvocationID.x].x.x < g_simulationParameters.c_worldOffsetX)
                {
                    _113 = false;
                    break;
                }
                if (bodiesTemp._m0[gl_GlobalInvocationID.x].x.y < g_simulationParameters.c_worldOffsetY)
                {
                    _113 = false;
                    break;
                }
                if (bodiesTemp._m0[gl_GlobalInvocationID.x].x.z < g_simulationParameters.c_worldOffsetZ)
                {
                    _113 = false;
                    break;
                }
                if (bodiesTemp._m0[gl_GlobalInvocationID.x].x.x >= (g_simulationParameters.c_worldOffsetX + (float(g_simulationParameters.c_gridSizeX) * g_simulationParameters.c_h)))
                {
                    _113 = false;
                    break;
                }
                if (bodiesTemp._m0[gl_GlobalInvocationID.x].x.y >= (g_simulationParameters.c_worldOffsetY + (float(g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_h)))
                {
                    _113 = false;
                    break;
                }
                if (bodiesTemp._m0[gl_GlobalInvocationID.x].x.z >= (g_simulationParameters.c_worldOffsetZ + (float(g_simulationParameters.c_gridSizeZ) * g_simulationParameters.c_h)))
                {
                    _113 = false;
                    break;
                }
                _113 = true;
                break;
            } while(false);
            if (!_113)
            {
                break;
            }
            int _118 = atomic_fetch_add_explicit((device atomic_int*)&counter_var_bodies.counter, 1, memory_order_relaxed);
            uint _119 = uint(_118);
            bodies._m0[_119] = bodiesTemp._m0[gl_GlobalInvocationID.x];
            bodies._m0[_119].v = (float3(bodies._m0[_119].xp) - bodies._m0[_119].x) / float3(g_simulationParameters.c_simulationDeltaTime);
            float _134 = length(bodies._m0[_119].v);
            if (_134 > g_simulationParameters.c_maxVelocity)
            {
                bodies._m0[_119].v *= (g_simulationParameters.c_maxVelocity / _134);
                bodies._m0[_119].xp = bodies._m0[_119].x + (bodies._m0[_119].v * g_simulationParameters.c_simulationDeltaTime);
            }
            bodies._m0[_119].x = float3(bodies._m0[_119].xp);
            bodies._m0[_119].v += (((bodies._m0[_119].v * (-g_simulationParameters.c_atmosphericDrag)) * (1.0 - (bodies._m0[_119].density / g_simulationParameters.c_r0))) * g_simulationParameters.c_simulationDeltaTime);
            ((device float*)&bodies._m0[_119].v)[2] -= (g_simulationParameters.c_simulationDeltaTime * g_simulationParameters.c_gravityConstant);
            bodies._m0[_119].xp = bodies._m0[_119].x + (bodies._m0[_119].v * g_simulationParameters.c_simulationDeltaTime);
        }
        break;
    } while(false);
}

