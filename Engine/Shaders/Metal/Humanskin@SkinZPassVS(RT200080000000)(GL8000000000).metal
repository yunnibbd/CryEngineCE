#include <metal_stdlib>
#include <simd/simd.h>

using namespace metal;

struct type_CBPerViewGlobal
{
    float4x4 CV_ViewProjZeroMatr;
    float4 CV_AnimGenParams;
    float4x4 CV_ViewProjMatr;
    float4x4 CV_ViewProjNearestMatr;
    float4x4 CV_InvViewProj;
    float4x4 CV_PrevViewProjMatr;
    float4x4 CV_PrevViewProjNearestMatr;
    float3x4 CV_ScreenToWorldBasis;
    float4 CV_TessInfo;
    float4 CV_WorldViewPosition;
    float4 CV_CameraRightVector;
    float4 CV_CameraFrontVector;
    float4 CV_CameraUpVector;
    float4 CV_ScreenSize;
    float4 CV_HPosScale;
    float4 CV_ProjRatio;
    float4 CV_NearestScaled;
    float4 CV_NearFarClipDist;
    float4 CV_SunLightDir;
    float4 CV_SunColor;
    float4 CV_SkyColor;
    float4 CV_FogColor;
    float4 CV_TerrainInfo;
    float4 CV_DecalZFightingRemedy;
    float4x4 CV_FrustumPlaneEquation;
    float4 CV_WindGridOffset;
    float4x4 CV_ViewMatr;
    float4x4 CV_InvViewMatr;
    float4x4 CV_ProjMatr;
    float4x4 CV_ProjMatrUnjittered;
};

struct type_CB_SkinQuat_Cur
{
    float2x4 _g_SkinQuat_Cur[768];
};

struct type_CBPerDraw
{
    float3x4 CD_WorldMatrix;
    float3x4 CD_PrevWorldMatrix;
    float4 CD_CustomData;
    float4 CD_CustomData1;
    float4 CD_CustomData2;
    float4 CD_SkinningInfo;
    float4 CD_WrinklesMask0;
    float4 CD_WrinklesMask1;
    float4 CD_WrinklesMask2;
};

struct SSkinExtraBlendWeights
{
    uint BlendWeights;
    uint BlendIndices[2];
};

struct type_StructuredBuffer_SSkinExtraBlendWeights
{
    SSkinExtraBlendWeights _m0[1];
};

constant float4 _88 = {};

struct SkinZPassVS_out
{
    float4 out_var_TEXCOORD0 [[user(locn0)]];
    float4 out_var_TEXCOORD1 [[user(locn1)]];
    float4 out_var_TEXCOORD2 [[user(locn2)]];
    float4 gl_Position [[position]];
};

struct SkinZPassVS_in
{
    float4 in_var_POSITION [[attribute(0)]];
    float2 in_var_TEXCOORD0 [[attribute(1)]];
    float4 in_var_TANGENT [[attribute(3)]];
    float4 in_var_BLENDWEIGHT [[attribute(4)]];
    int4 in_var_BLENDINDICES [[attribute(5)]];
};

vertex SkinZPassVS_out SkinZPassVS(SkinZPassVS_in in [[stage_in]], constant type_CBPerViewGlobal& CBPerViewGlobal [[buffer(0)]], constant type_CB_SkinQuat_Cur& CB_SkinQuat_Cur [[buffer(1)]], constant type_CBPerDraw& CBPerDraw [[buffer(2)]], const device type_StructuredBuffer_SSkinExtraBlendWeights& SkinExtraBlendWeights [[buffer(3)]], uint gl_VertexIndex [[vertex_id]])
{
    SkinZPassVS_out out = {};
    float4 _97 = float4(in.in_var_POSITION.xyz, 1.0);
    bool _104 = CBPerDraw.CD_SkinningInfo.w != 0.0;
    float4 _141;
    int4 _142;
    if (_104)
    {
        _141 = float4(float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 8u) & 255u) * 0.0039215688593685626983642578125, float((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 16u) & 255u) * 0.0039215688593685626983642578125, float(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendWeights >> 24u) * 0.0039215688593685626983642578125);
        _142 = int4(uint4(int4(int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[0] >> 16u) & 65535u), int(SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] & 65535u), int((SkinExtraBlendWeights._m0[gl_VertexIndex].BlendIndices[1] >> 16u) & 65535u))));
    }
    else
    {
        _141 = float4(0.0);
        _142 = int4(0);
    }
    float4x4 _148 = float4x4(float4(1.0, 0.0, 0.0, 0.0), float4(0.0, 1.0, 0.0, 0.0), float4(0.0, 0.0, 1.0, 0.0), float4(0.0, 0.0, 0.0, 1.0));
    _148[0] = CBPerDraw.CD_WorldMatrix[0];
    _148[1] = CBPerDraw.CD_WorldMatrix[1];
    _148[2] = CBPerDraw.CD_WorldMatrix[2];
    _148[0].w = CBPerDraw.CD_WorldMatrix[0].w - CBPerViewGlobal.CV_ScreenToWorldBasis[0u].w;
    float4x4 _162 = _148;
    _162[1].w = CBPerDraw.CD_WorldMatrix[1].w - CBPerViewGlobal.CV_ScreenToWorldBasis[1u].w;
    float4x4 _167 = _162;
    _167[2].w = CBPerDraw.CD_WorldMatrix[2].w - CBPerViewGlobal.CV_ScreenToWorldBasis[2u].w;
    float3 _170 = _97.xyz + CBPerDraw.CD_SkinningInfo.xyz;
    float4 _177 = CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][0u] * in.in_var_BLENDWEIGHT.x;
    float _191 = float((dot(_177, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u]) < 0.0) ? (-1) : 1);
    float4 _193 = _177 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][0u] * in.in_var_BLENDWEIGHT.y) * _191);
    float _209 = float((dot(_193, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u]) < 0.0) ? (-1) : 1);
    float4 _211 = _193 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][0u] * in.in_var_BLENDWEIGHT.z) * _209);
    float _227 = float((dot(_211, CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u]) < 0.0) ? (-1) : 1);
    float4 _229 = _211 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][0u] * in.in_var_BLENDWEIGHT.w) * _227);
    float4 _234 = (((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.x][1u] * in.in_var_BLENDWEIGHT.x) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.y][1u] * in.in_var_BLENDWEIGHT.y) * _191)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.z][1u] * in.in_var_BLENDWEIGHT.z) * _209)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[in.in_var_BLENDINDICES.w][1u] * in.in_var_BLENDWEIGHT.w) * _227);
    float4 _301;
    float4 _302;
    if (_104)
    {
        float _245 = float((dot(_229, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.x][0u]) < 0.0) ? (-1) : 1);
        float4 _247 = _229 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.x][0u] * _141.x) * _245);
        float _261 = float((dot(_247, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.y][0u]) < 0.0) ? (-1) : 1);
        float4 _263 = _247 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.y][0u] * _141.y) * _261);
        float _277 = float((dot(_263, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.z][0u]) < 0.0) ? (-1) : 1);
        float4 _279 = _263 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.z][0u] * _141.z) * _277);
        float _293 = float((dot(_279, CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.w][0u]) < 0.0) ? (-1) : 1);
        _301 = (((_234 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.x][1u] * _141.x) * _245)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.y][1u] * _141.y) * _261)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.z][1u] * _141.z) * _277)) + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.w][1u] * _141.w) * _293);
        _302 = _279 + ((CB_SkinQuat_Cur._g_SkinQuat_Cur[_142.w][0u] * _141.w) * _293);
    }
    else
    {
        _301 = _234;
        _302 = _229;
    }
    float _304 = rsqrt(dot(_302, _302));
    float4 _305 = _302 * _304;
    float4 _306 = _301 * _304;
    float3 _307 = _305.xyz;
    float _309 = _305.w;
    float3 _327 = ((cross(_307, (_170 * _309) + cross(_307, _170)) * 2.0) + _170) + ((float3(((_306 * _309) - (_305 * _306.w)).xyz) + cross(_307, _306.xyz)) * 2.0);
    float3 _334 = cross(_307, in.in_var_TANGENT.xyz);
    float4 _335 = float4(_334.x, _334.y, _334.z, _88.w);
    _335.w = -dot(_307, in.in_var_TANGENT.xyz);
    float4 _340 = (in.in_var_TANGENT * _309) + _335;
    float3 _348 = -float3(((_305 * in.in_var_TANGENT.w) + _340).xyz).xyz;
    float _350 = _348.x;
    float4 _353 = float4(_350, _348.yz, _340.w);
    float4 _354 = _353 + _353;
    float3 _356 = float3(-1.0, 0.0, 1.0) * _354.w;
    float3 _361 = _354.xyz;
    float3x3 _378 = float3x3(_148[0].xyz, _162[1].xyz, _167[2].xyz);
    float3 _382 = fast::normalize(((_361 * _348.y) + ((_353.zwx * _356.zzx) + float3(0.0, -1.0, 0.0))) * _378);
    out.gl_Position = (float4(_327.x, _327.y, _327.z, _97.w) * _167) * CBPerViewGlobal.CV_ViewProjZeroMatr;
    out.out_var_TEXCOORD0 = float4(in.in_var_TEXCOORD0, 0.0, 1.0);
    out.out_var_TEXCOORD1 = float4(fast::normalize(((_361 * _350) + ((_353.wzy * _356.zxz) + float3(-1.0, 0.0, 0.0))) * _378), float(int(sign(in.in_var_TANGENT.w))));
    out.out_var_TEXCOORD2 = float4(_382.x, _382.y, _382.z, float4(0.0).w);
    return out;
}

