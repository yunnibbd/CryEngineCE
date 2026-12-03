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

struct type_g_particleParameters
{
    float4x4 c_viewProjection;
    float4 c_emitterOrientation;
    packed_float3 c_emitterPosition;
    float c_deltaTime;
    packed_float3 c_physAccel;
    float c_currentTime;
    packed_float3 c_physWind;
    float c_farToNearDistance;
    packed_float3 c_cameraPosition;
    float c_minDrawAngle;
    float c_lifeTime;
    int c_numParticles;
    int c_numNewBorns;
    int c_numKilled;
    int c_sortMode;
    int c_managerSlot;
};

struct SDefaultParticleData
{
    packed_float3 position;
    uint color;
    packed_float3 velocity;
    uint auxData;
};

struct type_RWStructuredBuffer_SDefaultParticleData
{
    SDefaultParticleData _m0[1];
};

kernel void EvolveExternalParticlesCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], constant type_g_particleParameters& g_particleParameters [[buffer(4)]], device type_RWStructuredBuffer_SDefaultParticleData& externalParticleData [[buffer(5)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    int _67 = int(gl_GlobalInvocationID.x);
    if (_67 < g_particleParameters.c_numParticles)
    {
        uint _73 = uint(_67);
        float3 _75 = float3(externalParticleData._m0[_73].position);
        float _78 = 1.0 / g_simulationParameters.c_h;
        float3 _86 = _75 - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _92 = uint(g_simulationParameters.c_gridSizeX);
        uint _99 = uint(g_simulationParameters.c_gridSizeY);
        uint _112 = (clamp(uint(_86.x * _78), 0u, _92) + (clamp(uint(_86.y * _78), 0u, _99) * _92)) + ((clamp(uint(_86.z * _78), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _92) * _99);
        float3 _114;
        float _117;
        _114 = float3(0.0);
        _117 = 0.0;
        float3 _115;
        float _118;
        for (int _119 = 0; _119 < 27; _114 = _115, _117 = _118, _119++)
        {
            int _129 = int(_112 + uint(adjescencyList._m0[uint(_119)]));
            if ((_129 > 0) && (_129 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _137 = uint(_129);
                uint _142 = grid._m0[_137].sum + grid._m0[_137].count;
                float3 _144;
                float _147;
                _144 = _114;
                _147 = _117;
                float3 _145;
                float _148;
                for (uint _149 = grid._m0[_137].sum; _149 < _142; _144 = _145, _147 = _148, _149++)
                {
                    float3 _155 = bodiesTemp._m0[_149].x;
                    float3 _156 = _75 - _155;
                    float _157 = dot(_156, _156);
                    float _158 = g_simulationParameters.c_h * g_simulationParameters.c_h;
                    if (_157 < _158)
                    {
                        float _162 = _158 * g_simulationParameters.c_h;
                        float _166 = _158 - _157;
                        float _169 = (1.56672763824462890625 / ((_162 * _162) * _162)) * ((_166 * _166) * _166);
                        float3 _172 = bodiesTemp._m0[_149].v;
                        bodiesTemp._m0[_149].phase = 1;
                        bodiesTemp._m0[_149].lifeTime = 0.0;
                        _145 = _144 + (_172 * _169);
                        _148 = _147 + _169;
                    }
                    else
                    {
                        _145 = _144;
                        _148 = _147;
                    }
                }
                _115 = _144;
                _118 = _147;
            }
            else
            {
                _115 = _114;
                _118 = _117;
            }
        }
        if (_117 > 0.0)
        {
            externalParticleData._m0[_73].velocity = float3(externalParticleData._m0[_73].velocity) + (((_114 / float3(_117)) - float3(externalParticleData._m0[_73].velocity)) * g_simulationParameters.c_particleInfluence);
        }
        else
        {
            externalParticleData._m0[_73].velocity = float3(0.0);
        }
    }
}

