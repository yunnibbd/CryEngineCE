#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct STiledLightVolumeInfo
{
    float4x4 worldMat;
    float4 volumeTypeInfo;
    float4 volumeParams0;
    float4 volumeParams1;
    float4 volumeParams2;
    float4 volumeParams3;
};

struct type_StructuredBuffer_STiledLightVolumeInfo
{
    STiledLightVolumeInfo _m0[1];
};

struct anon_cbVolumeLightListGen
{
    float4x4 matViewProj;
    uint lightIndexOffset;
    uint numVertices;
    float4 screenScale;
    float4 viewerPos;
    float4 worldBasisX;
    float4 worldBasisY;
    float4 worldBasisZ;
};

struct type_CBVolumeLightListGen
{
    anon_cbVolumeLightListGen cbVolumeLightListGen;
};

struct VolumeLightListGenVS_out
{
    uint out_var_TEXCOORD0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

vertex VolumeLightListGenVS_out VolumeLightListGenVS(const device type_StructuredBuffer_STiledLightVolumeInfo& TiledLightsVolumeInfo [[buffer(0)]], constant type_CBVolumeLightListGen& CBVolumeLightListGen [[buffer(1)]], texture_buffer<float> VolumeVertexData [[texture(0)]], uint gl_VertexIndex [[vertex_id]])
{
    VolumeLightListGenVS_out out = {};
    uint _40 = (gl_VertexIndex / CBVolumeLightListGen.cbVolumeLightListGen.numVertices) + CBVolumeLightListGen.cbVolumeLightListGen.lightIndexOffset;
    out.gl_Position = CBVolumeLightListGen.cbVolumeLightListGen.matViewProj * (TiledLightsVolumeInfo._m0[_40].worldMat * VolumeVertexData.read(uint((gl_VertexIndex % CBVolumeLightListGen.cbVolumeLightListGen.numVertices))));
    out.out_var_TEXCOORD0 = _40;
    return out;
}

