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

struct AuxGeomThickLineVS_out
{
    float4 out_var_POSITION [[user(locn0)]];
    float2 out_var_TEXCOORD0 [[user(locn1)]];
    float4 out_var_COLOR0 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct AuxGeomThickLineVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_COLOR0 [[attribute(2)]];
};

vertex AuxGeomThickLineVS_out AuxGeomThickLineVS(AuxGeomThickLineVS_in in [[stage_in]], constant type_CBAuxGeom& CBAuxGeom [[buffer(0)]])
{
    AuxGeomThickLineVS_out out = {};
    out.out_var_POSITION = in.in_var_POSITION * CBAuxGeom.cbAuxGeom.matViewProj;
    out.out_var_TEXCOORD0 = in.in_var_TEXCOORD0;
    out.out_var_COLOR0 = in.in_var_COLOR0.zyxw;
    return out;
}

