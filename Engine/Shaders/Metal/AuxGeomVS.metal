#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbAuxGeom
{
    float4x4 matViewProj;
    float2 invScreenDim;
};

struct type_CBAuxGeom
{
    anon_cbAuxGeom cbAuxGeom;
};

struct AuxGeomVS_out
{
    float4 out_var_COLOR0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct AuxGeomVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float4 in_var_COLOR0 [[attribute(2)]];
};

vertex AuxGeomVS_out AuxGeomVS(AuxGeomVS_in in [[stage_in]], constant type_CBAuxGeom& CBAuxGeom [[buffer(0)]])
{
    AuxGeomVS_out out = {};
    out.gl_Position = in.in_var_POSITION * CBAuxGeom.cbAuxGeom.matViewProj;
    out.out_var_COLOR0 = in.in_var_COLOR0.zyxw;
    return out;
}

