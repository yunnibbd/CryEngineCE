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

kernel void CollisionScreenSpaceCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], device type_RWStructuredBuffer_SBody& bodies [[buffer(1)]], constant type_g_particleParameters& g_particleParameters [[buffer(2)]], texture2d<float> depthMapTexture [[texture(0)]], sampler textureSampler [[sampler(0)]], sampler texturePointSampler [[sampler(1)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float4 _75 = g_particleParameters.c_viewProjection * float4(bodies._m0[gl_GlobalInvocationID.x].xp[0], bodies._m0[gl_GlobalInvocationID.x].xp[1], bodies._m0[gl_GlobalInvocationID.x].xp[2], 1.0);
        float3 _79 = _75.xyz / float3(_75.w);
        float2 _82 = (_79.xy * 0.5) + float2(0.5);
        float _91 = g_particleParameters.c_viewProjection[3].z / (_79.z - g_particleParameters.c_viewProjection[2].z);
        float2 _96 = float3(_82.x, 1.0 - _82.y, _91).xy;
        if (abs((_91 - (depthMapTexture.sample(texturePointSampler, _96, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - g_simulationParameters.c_h) < g_simulationParameters.c_h)
        {
            float _116 = abs(_91 - (depthMapTexture.sample(textureSampler, _96, level(0.0)).x * g_particleParameters.c_farToNearDistance));
            float4 _122 = g_particleParameters.c_viewProjection * float4(float3(bodies._m0[gl_GlobalInvocationID.x].xp) + float3(0.00999999977648258209228515625, 0.0, 0.0), 1.0);
            float3 _126 = _122.xyz / float3(_122.w);
            float2 _129 = (_126.xy * 0.5) + float2(0.5);
            float _134 = g_particleParameters.c_viewProjection[3].z / (_126.z - g_particleParameters.c_viewProjection[2].z);
            float4 _151 = g_particleParameters.c_viewProjection * float4(float3(bodies._m0[gl_GlobalInvocationID.x].xp) + float3(0.0, 0.00999999977648258209228515625, 0.0), 1.0);
            float3 _155 = _151.xyz / float3(_151.w);
            float2 _158 = (_155.xy * 0.5) + float2(0.5);
            float _163 = g_particleParameters.c_viewProjection[3].z / (_155.z - g_particleParameters.c_viewProjection[2].z);
            float4 _180 = g_particleParameters.c_viewProjection * float4(float3(bodies._m0[gl_GlobalInvocationID.x].xp) + float3(0.0, 0.0, 0.00999999977648258209228515625), 1.0);
            float3 _184 = _180.xyz / float3(_180.w);
            float2 _187 = (_184.xy * 0.5) + float2(0.5);
            float _192 = g_particleParameters.c_viewProjection[3].z / (_184.z - g_particleParameters.c_viewProjection[2].z);
            bodies._m0[gl_GlobalInvocationID.x].xp = bodies._m0[gl_GlobalInvocationID.x].x;
            bodies._m0[gl_GlobalInvocationID.x].x = float3(bodies._m0[gl_GlobalInvocationID.x].xp) - ((reflect(bodies._m0[gl_GlobalInvocationID.x].v, -fast::normalize(float3(abs(_134 - (depthMapTexture.sample(textureSampler, float3(_129.x, 1.0 - _129.y, _134).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _116, abs(_163 - (depthMapTexture.sample(textureSampler, float3(_158.x, 1.0 - _158.y, _163).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _116, abs(_192 - (depthMapTexture.sample(textureSampler, float3(_187.x, 1.0 - _187.y, _192).xy, level(0.0)).x * g_particleParameters.c_farToNearDistance)) - _116))) * g_simulationParameters.c_simulationDeltaTime) * 1.0);
        }
        bodies._m0[gl_GlobalInvocationID.x].phase = 0;
        bodies._m0[gl_GlobalInvocationID.x].lifeTime += 0.01600000075995922088623046875;
    }
}

