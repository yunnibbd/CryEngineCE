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

kernel void CorrectDensityErrorCS(constant type_g_simulationParameters& g_simulationParameters [[buffer(0)]], const device type_StructuredBuffer_int& adjescencyList [[buffer(1)]], device type_RWStructuredBuffer_SBody& bodiesTemp [[buffer(2)]], device type_RWStructuredBuffer_SGridCell& grid [[buffer(3)]], uint3 gl_GlobalInvocationID [[thread_position_in_grid]])
{
    if (gl_GlobalInvocationID.x < uint(g_simulationParameters.c_numberOfBodies))
    {
        float _80 = 1.0 / g_simulationParameters.c_h;
        float3 _88 = bodiesTemp._m0[gl_GlobalInvocationID.x].x - float3(g_simulationParameters.c_worldOffsetX, g_simulationParameters.c_worldOffsetY, g_simulationParameters.c_worldOffsetZ);
        uint _94 = uint(g_simulationParameters.c_gridSizeX);
        uint _101 = uint(g_simulationParameters.c_gridSizeY);
        uint _114 = (clamp(uint(_88.x * _80), 0u, _94) + (clamp(uint(_88.y * _80), 0u, _101) * _94)) + ((clamp(uint(_88.z * _80), 0u, uint(g_simulationParameters.c_gridSizeZ)) * _94) * _101);
        float3 _116;
        float3 _119;
        float3 _121;
        float3 _123;
        _116 = float3(0.0);
        _119 = float3(0.0);
        _121 = float3(0.0);
        _123 = float3(0.0);
        float3 _117;
        float3 _120;
        float3 _122;
        float3 _124;
        for (int _125 = 0; _125 < 27; _116 = _117, _119 = _120, _121 = _122, _123 = _124, _125++)
        {
            int _135 = int(_114 + uint(adjescencyList._m0[uint(_125)]));
            if ((_135 > 0) && (_135 < ((g_simulationParameters.c_gridSizeX * g_simulationParameters.c_gridSizeY) * g_simulationParameters.c_gridSizeZ)))
            {
                uint _143 = uint(_135);
                uint _148 = grid._m0[_143].sum + grid._m0[_143].count;
                float3 _150;
                float3 _153;
                float3 _155;
                float3 _157;
                _150 = _121;
                _153 = _123;
                _155 = _116;
                _157 = _119;
                float3 _151;
                float3 _154;
                float3 _156;
                float3 _158;
                for (uint _159 = grid._m0[_143].sum; _159 < _148; _150 = _151, _153 = _154, _155 = _156, _157 = _158, _159++)
                {
                    float3 _166 = bodiesTemp._m0[gl_GlobalInvocationID.x].x - bodiesTemp._m0[_159].x;
                    float _167 = dot(_166, _166);
                    float _168 = g_simulationParameters.c_h * g_simulationParameters.c_h;
                    if (_167 < _168)
                    {
                        float _172 = length(_166);
                        float _173 = _168 * g_simulationParameters.c_h;
                        float _177 = g_simulationParameters.c_h - _172;
                        float3 _182 = _166 * ((((-45.0) / ((3.141499996185302734375 * _173) * _173)) * (_177 * _177)) / (_172 + 0.001000000047497451305389404296875));
                        float _229 = _173 * _173;
                        float _230 = _229 * _173;
                        float _232 = _168 - _167;
                        float _242 = sqrt(_167);
                        float _274;
                        do
                        {
                            if ((_242 > g_simulationParameters.c_h) || (_242 < 0.0))
                            {
                                _274 = 0.0;
                                break;
                            }
                            float _250 = 10.1862163543701171875 / _230;
                            if ((_242 > (g_simulationParameters.c_h * 0.5)) && (_242 <= g_simulationParameters.c_h))
                            {
                                float _257 = g_simulationParameters.c_h - _242;
                                _274 = (_250 * ((_257 * _257) * _257)) * ((_242 * _242) * _242);
                                break;
                            }
                            float _264 = g_simulationParameters.c_h - _242;
                            _274 = _250 * (((2.0 * ((_264 * _264) * _264)) * ((_242 * _242) * _242)) - (_229 * 0.015625));
                            break;
                        } while(false);
                        _151 = (_150 + (cross(float3(bodiesTemp._m0[_159].vorticity), _166) * ((1.56672763824462890625 / _230) * ((_232 * _232) * _232)))) + ((_166 * (((g_simulationParameters.c_cohesion * g_simulationParameters.c_mass) * g_simulationParameters.c_mass) * _274)) / float3(_242 + 9.9999997473787516355514526367188e-06));
                        _154 = _153 + (_182 * ((precise::max((bodiesTemp._m0[uint(int(gl_GlobalInvocationID.x))].densityPredicted - g_simulationParameters.c_r0) * g_simulationParameters.c_stiffness, 0.0) / (bodiesTemp._m0[gl_GlobalInvocationID.x].density * bodiesTemp._m0[gl_GlobalInvocationID.x].density)) + (precise::max((bodiesTemp._m0[uint(int(_159))].densityPredicted - g_simulationParameters.c_r0) * g_simulationParameters.c_stiffness, 0.0) / (bodiesTemp._m0[_159].density * bodiesTemp._m0[_159].density))));
                        _156 = _155 + (_182 * (g_simulationParameters.c_mass / bodiesTemp._m0[_159].density));
                        _158 = _157 + ((_182 * (g_simulationParameters.c_mass / bodiesTemp._m0[_159].density)) * abs(bodiesTemp._m0[_159].v));
                    }
                    else
                    {
                        _151 = _150;
                        _154 = _153;
                        _156 = _155;
                        _158 = _157;
                    }
                }
                _117 = _155;
                _120 = _157;
                _122 = _150;
                _124 = _153;
            }
            else
            {
                _117 = _116;
                _120 = _119;
                _122 = _121;
                _124 = _123;
            }
        }
        bodiesTemp._m0[gl_GlobalInvocationID.x].xp = bodiesTemp._m0[gl_GlobalInvocationID.x].x + (((((float3(bodiesTemp._m0[gl_GlobalInvocationID.x].xp) - bodiesTemp._m0[gl_GlobalInvocationID.x].x) / float3(g_simulationParameters.c_simulationDeltaTime)) + (_123 * ((-g_simulationParameters.c_simulationDeltaTime) * g_simulationParameters.c_mass))) + (_121 * g_simulationParameters.c_simulationDeltaTime)) * g_simulationParameters.c_simulationDeltaTime);
        bodiesTemp._m0[gl_GlobalInvocationID.x].vorticity = float3(bodiesTemp._m0[gl_GlobalInvocationID.x].vorticity) + ((((float3(bodiesTemp._m0[gl_GlobalInvocationID.x].vorticity) * _119) * 0.100000001490116119384765625) + (cross(_116, float3(0.0, 0.0, g_simulationParameters.c_gravityConstant)) * g_simulationParameters.c_baroclinity)) * g_simulationParameters.c_simulationDeltaTime);
    }
}

