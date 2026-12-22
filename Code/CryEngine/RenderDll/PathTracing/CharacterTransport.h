#pragma once
#include <CryRenderer/IPathTracer.h>
#include <algorithm>
#include <cmath>

namespace CryPathTracing::CharacterTransport
{
using ctVec=Float3;
using ctUInt=uint32_t;
inline ctVec ctV(float x,float y,float z) { return {x,y,z}; }
inline ctVec operator+(ctVec a,ctVec b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline ctVec operator-(ctVec a,ctVec b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline ctVec operator-(ctVec a) { return {-a.x,-a.y,-a.z}; }
inline ctVec operator*(ctVec a,float b) { return {a.x*b,a.y*b,a.z*b}; }
inline ctVec operator*(ctVec a,ctVec b) { return {a.x*b.x,a.y*b.y,a.z*b.z}; }
inline float ctDot(ctVec a,ctVec b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline ctVec ctCross(ctVec a,ctVec b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
inline float ctMin(float a,float b) { return std::min(a,b); }
inline float ctMax(float a,float b) { return std::max(a,b); }
inline float ctClamp(float x,float a,float b) { return std::clamp(x,a,b); }
inline float ctSqrt(float x) { return std::sqrt(x); }
inline float ctExp(float x) { return std::exp(x); }
inline float ctLog(float x) { return std::log(x); }
inline float ctPow(float x,float y) { return std::pow(x,y); }
inline float ctSin(float x) { return std::sin(x); }
inline float ctCos(float x) { return std::cos(x); }
inline float ctAsin(float x) { return std::asin(x); }
inline float ctAtan2(float y,float x) { return std::atan2(y,x); }
inline float ctAbs(float x) { return std::abs(x); }
inline float ctFloor(float x) { return std::floor(x); }
#include "CharacterTransport.hlsli"

static_assert(ctHair==uint32_t(CharacterModel::Hair) && ctCornea==uint32_t(CharacterModel::Cornea) &&
              ctCotton==uint32_t(CharacterModel::Cotton) && ctEyelash==uint32_t(CharacterModel::Eyelash));

inline CTMaterial Make(Surface surface,const CharacterOptics& o,Float3 base,Float3 spec,float roughness,float metal,
                       float offset=0.f,float scatter=1.f)
{
    return {uint32_t(ResolveCharacterModel(surface,o.model)),base,ctMix(spec,base,metal),o.absorption,
            roughness,metal,o.anisotropy,o.azimuthRoughness,o.cuticleTilt,o.ior,o.innerIor,o.outerIor,o.fiberDiameter,o.fiberScatter,
            o.sheen,o.sheenRoughness,o.transmission,o.thickness,o.coatWeight,o.coatRoughness,offset,scatter};
}
}
