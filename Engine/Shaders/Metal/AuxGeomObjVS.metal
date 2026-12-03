#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct anon_cbAuxGeomObject
{
    float4x4 matViewProj;
    float4 auxGeomObjColor;
    float2 auxGeomObjShading;
    float3 globalLightLocal;
};

struct type_CBAuxGeomObject
{
    anon_cbAuxGeomObject cbAuxGeomObject;
};

struct AuxGeomObjVS_out
{
    float4 out_var_COLOR0 [[user(locn0)]];
    float4 gl_Position [[position]];
};

struct AuxGeomObjVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float3 in_var_TEXCOORD0 [[attribute(1)]];
};

vertex AuxGeomObjVS_out AuxGeomObjVS(AuxGeomObjVS_in in [[stage_in]], constant type_CBAuxGeomObject& CBAuxGeomObject [[buffer(0)]])
{
    AuxGeomObjVS_out out = {};
    out.gl_Position = in.in_var_POSITION * CBAuxGeomObject.cbAuxGeomObject.matViewProj;
    out.out_var_COLOR0 = float4(CBAuxGeomObject.cbAuxGeomObject.auxGeomObjColor.xyz * ((CBAuxGeomObject.cbAuxGeomObject.auxGeomObjShading.x * dot(in.in_var_TEXCOORD0, CBAuxGeomObject.cbAuxGeomObject.globalLightLocal)) + CBAuxGeomObject.cbAuxGeomObject.auxGeomObjShading.y), CBAuxGeomObject.cbAuxGeomObject.auxGeomObjColor.w);
    return out;
}

