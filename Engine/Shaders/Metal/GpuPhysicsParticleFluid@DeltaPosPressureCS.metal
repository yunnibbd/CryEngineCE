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

kernel void DeltaPosPressureCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float _96 = precise::max(powr(bodiesTemp._m0[gl_GlobalInvocationID.x].densityPredicted / g_simulationParameters.c_r0, 1.0) - 1.0, 0.0);
        float _100 = 1.0 / g_simulationParameters.c_h;
        float3 _108 = bodiesTemp._m0[gl_GlobalInvocationID.x].x - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _114 = uint(g_simulationParameters.c_gridSizeX);
        uint _121 = uint(g_simulationParameters.c_gridSizeY);
        uint _134 = (clamp(uint(_108.x * _100), 0u, _114) + (clamp(uint(_108.y * _100), 0u, _121) * _114)) + ((clamp(uint(_108.z * _100), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _114) * _121);
        float3 _136;
        float3 _139;
        float3 _141;
        _136 = float3(0.0);
        _139 = float3(0.0);
        _141 = float3(0.0);
        float3 _137;
        float3 _140;
        float3 _142;
        for (int _143 = 0; _143 < 27; _136 = _137, _139 = _140, _141 = _142, _143++)
        {
            int _153 = int(_134 + uint(adjescencyList._m0[uint(_143)]));
            if ((_153 > 0) && (_153 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _161 = uint(_153);
                uint _166 = grid._m0[_161].sum + grid._m0[_161].count;
                float3 _168;
                float3 _171;
                float3 _173;
                _168 = _141;
                _171 = _136;
                _173 = _139;
                float3 _169;
                float3 _172;
                float3 _174;
                for (uint _175 = grid._m0[_161].sum; _175 < _166; _168 = _169, _171 = _172, _173 = _174, _175++)
                {
                    float3 _182 = bodiesTemp._m0[_175].x - bodiesTemp._m0[gl_GlobalInvocationID.x].x;
                    float _183 = dot(_182, _182);
                    float _184 = g_simulationParameters.c_h * g_simulationParameters.c_h;
                    if (_183 < _184)
                    {
                        float _188 = length(_182);
                        float _189 = _184 * g_simulationParameters.c_h;
                        float _193 = g_simulationParameters.c_h - _188;
                        float3 _198 = _182 * ((((-45.0) / ((3.141499996185302734375 * _189) * _189)) * (_193 * _193)) / (_188 + 0.001000000047497451305389404296875));
                        float _220 = sqrt(_183);
                        float _231 = g_simulationParameters.c_h - _220;
                        float _241 = _189 * _189;
                        float _242 = _241 * _189;
                        float _244 = _184 - _183;
                        float _283;
                        do
                        {
                            if ((_220 > g_simulationParameters.c_h) || (_220 < 0.0))
                            {
                                _283 = 0.0;
                                break;
                            }
                            float _261 = 10.1862163543701171875 / _242;
                            if ((_220 > (g_simulationParameters.c_h * 0.5)) && (_220 <= g_simulationParameters.c_h))
                            {
                                _283 = (_261 * ((_231 * _231) * _231)) * ((_220 * _220) * _220);
                                break;
                            }
                            _283 = _261 * (((2.0 * ((_231 * _231) * _231)) * ((_220 * _220) * _220)) - (_241 * 0.015625));
                            break;
                        } while(false);
                        _169 = ((_168 + (_182 * ((((((g_simulationParameters.c_mass * ((-14.324367523193359375) / ((_184 * _184) * _184))) * (0.5 * (g_simulationParameters.c_stiffness * (_96 + precise::max(powr(bodiesTemp._m0[_175].densityPredicted / g_simulationParameters.c_r0, 1.0) - 1.0, 0.0))))) / bodiesTemp._m0[_175].densityPredicted) * _231) * _231) / (_220 + 0.001000000047497451305389404296875)))) + (cross(float3(bodiesTemp._m0[_175].vorticity), _182) * ((1.56672763824462890625 / _242) * ((_244 * _244) * _244)))) + ((_182 * (((g_simulationParameters.c_cohesion * g_simulationParameters.c_mass) * g_simulationParameters.c_mass) * _283)) / float3(_220 + 9.9999997473787516355514526367188e-06));
                        _172 = _171 + (_198 * (g_simulationParameters.c_mass / bodiesTemp._m0[_175].density));
                        _174 = _173 + ((_198 * (g_simulationParameters.c_mass / bodiesTemp._m0[_175].density)) * abs(bodiesTemp._m0[_175].v));
                    }
                    else
                    {
                        _169 = _168;
                        _172 = _171;
                        _174 = _173;
                    }
                }
                _137 = _171;
                _140 = _173;
                _142 = _168;
            }
            else
            {
                _137 = _136;
                _140 = _139;
                _142 = _141;
            }
        }
        float _290 = length(_141);
        float3 _298;
        if (_290 > g_simulationParameters.c_maxForce)
        {
            _298 = _141 * (g_simulationParameters.c_maxForce / _290);
        }
        else
        {
            _298 = _141;
        }
        bodiesTemp._m0[gl_GlobalInvocationID.x].xp = bodiesTemp._m0[gl_GlobalInvocationID.x].x + ((((float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - bodiesTemp._m0[gl_GlobalInvocationID.x].x) / float3(g_simulationParameters.c_simulationDeltaTime)) + (_298 * g_simulationParameters.c_simulationDeltaTime)) * g_simulationParameters.c_simulationDeltaTime);
        bodiesTemp._m0[gl_GlobalInvocationID.x].vorticity = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].vorticity) + ((((float3(bodiesTemp._m0[gl_GlobalInvocationID.x].vorticity) * _139) * 0.100000001490116119384765625) + (cross(_136, float3(0.0, 0.0, g_simulationParameters.c_gravityConstant)) * g_simulationParameters.c_baroclinity)) * g_simulationParameters.c_simulationDeltaTime);
    }
}

