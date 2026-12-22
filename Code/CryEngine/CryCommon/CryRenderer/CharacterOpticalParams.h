#pragma once

#include <CryRenderer/IShader.h>
#include <CryRenderer/IPathTracer.h>
#include <cmath>

namespace CryPathTracing
{
// Material PublicParams metadata. ShaderResources already persists these
// values in .mtl; the raster shader never binds these synthetic parameters.
struct OpticalParameter
{
    const char* name;
    const char* label;
    float minimum, maximum, step;
    float CharacterOptics::* value;
};
static constexpr OpticalParameter OpticalParameters[]={
    {"PTIOR","Index of refraction",1,3,.005f,&CharacterOptics::ior},
    {"PTInnerIOR","Aqueous / interior IOR",1,3,.005f,&CharacterOptics::innerIor},
    {"PTOuterIOR","Exterior IOR",1,3,.005f,&CharacterOptics::outerIor},
    {"PTAnisotropy","Fiber anisotropy",0,1,.01f,&CharacterOptics::anisotropy},
    {"PTAzimuthRoughness","Hair azimuth roughness",.035f,1,.005f,&CharacterOptics::azimuthRoughness},
    {"PTCuticleTilt","Hair cuticle tilt (rad)",-.25f,.25f,.005f,&CharacterOptics::cuticleTilt},
    {"PTFiberDiameter","Hair fiber diameter (m)",.000001f,.01f,.000005f,&CharacterOptics::fiberDiameter},
    {"PTFiberScatter","Dense fiber scattering",0,1,.01f,&CharacterOptics::fiberScatter},
    {"PTSheen","Textile sheen",0,1,.01f,&CharacterOptics::sheen},
    {"PTSheenRoughness","Sheen roughness",.035f,1,.005f,&CharacterOptics::sheenRoughness},
    {"PTTransmission","Thin transmission",0,1,.01f,&CharacterOptics::transmission},
    {"PTThickness","Optical thickness (m)",0,1,.0001f,&CharacterOptics::thickness},
    {"PTCoatWeight","Clear / tear coat",0,1,.01f,&CharacterOptics::coatWeight},
    {"PTCoatRoughness","Coat roughness",.025f,1,.005f,&CharacterOptics::coatRoughness},
    {"PTIrisDepth","Iris depth (m)",0,.02f,.0001f,&CharacterOptics::irisDepth},
    {"PTPupilScale","Pupil radius scale",.25f,4,.01f,&CharacterOptics::pupilScale},
    {"PTNormalStrength","Normal strength",0,4,.01f,&CharacterOptics::normalStrength},
    {"PTDetailStrength","Detail normal strength",0,4,.01f,&CharacterOptics::detailStrength},
};

template<class Parameters>
float OpticalParam(const Parameters& params,const char* name,float fallback)
{
    for (const auto& p : params)
    {
        if (strcmp(p.m_Name,name)!=0) continue;
        float v=fallback;
        if (p.m_Type==eType_FLOAT) v=p.m_Value.m_Float;
        else if (p.m_Type==eType_INT) v=float(p.m_Value.m_Int);
        // MaterialHelpers loads unknown .mtl PublicParams as a float tuple.
        else if (p.m_Type==eType_UNKNOWN) v=p.m_Value.m_Color[0];
        return std::isfinite(v)?v:fallback;
    }
    return fallback;
}

template<class Parameters>
CharacterModel OpticalModel(const Parameters& params)
{
    const float v=OpticalParam(params,"PTModel",0);
    return v>=1 && v<=float(CharacterModel::Eyelash)?static_cast<CharacterModel>(int(v)):CharacterModel::Automatic;
}

template<class Parameters>
void ApplyOpticalParams(CharacterOptics& o,const Parameters& params)
{
    for (const auto& p : OpticalParameters)
    {
        const float v=OpticalParam(params,p.name,-1);
        if (v>=p.minimum && v<=p.maximum) o.*(p.value)=v;
    }
    o.strandRibbon=OpticalParam(params,"PTStrandRibbon",0)>.5f;
    auto absorption=[&](const char* name) {
        const float v=OpticalParam(params,name,0);
        return v>=0 && v<=1.e7f?v:0.f;
    };
    o.absorption={absorption("PTAbsorptionR"),absorption("PTAbsorptionG"),absorption("PTAbsorptionB")};
}

template<class A,class B>
bool OpticalParamsChanged(const A& a,const B& b)
{
    auto has=[](const auto& params) {
        for (const auto& p:params)
            if (p.m_Name[0]=='P' && p.m_Name[1]=='T') return true;
        return false;
    };
    if (!has(a) && !has(b)) return false;
    for (const auto& p : OpticalParameters)
        if (OpticalParam(a,p.name,-1)!=OpticalParam(b,p.name,-1)) return true;
    for (const char* name : {"PTModel","PTStrandRibbon","PTAbsorptionR","PTAbsorptionG","PTAbsorptionB",
                             "PTFlowMap","PTDetailMap","PTEyeMask"})
        if (OpticalParam(a,name,0)!=OpticalParam(b,name,0)) return true;
    return false;
}

inline bool OpticalEditorShader(const char* name)
{
    return !stricmp(name,"Illum") || !stricmp(name,"Hair") || !stricmp(name,"Eye") ||
           !stricmp(name,"HumanSkin") || !stricmp(name,"Cloth") || !stricmp(name,"Fabric") || !stricmp(name,"Glass");
}

inline bool IsDefaultOpticalParam(const SShaderParam& p)
{
    if (p.m_Type!=eType_FLOAT) return false;
    for (const auto& definition : OpticalParameters)
        if (!strcmp(p.m_Name,definition.name)) return p.m_Value.m_Float==-1.f;
    for (const char* name : {"PTModel","PTStrandRibbon","PTAbsorptionR","PTAbsorptionG","PTAbsorptionB",
                             "PTFlowMap","PTDetailMap","PTEyeMask"})
        if (!strcmp(p.m_Name,name)) return p.m_Value.m_Float==0.f;
    return false;
}

inline void AppendOpticalEditorParams(const char* shaderName,SInputShaderResources& resource)
{
    if (!OpticalEditorShader(shaderName)) return;
    auto append=[&](const char* name,const char* label,float value,float lo,float hi,float step,const char* help)
    {
        SShaderParam p;
        cry_strcpy(p.m_Name,name);
        p.m_Type=eType_FLOAT;
        p.m_Value.m_Float=value;
        p.m_Script.Format("string UIName = \"Path tracing: %s\"; string UIHelp = \"%s\"; float UIMin = %g; float UIMax = %g; float UIStep = %g;",
                          label,help,lo,hi,step);
        resource.m_ShaderParams.push_back(p);
    };
    append("PTModel","Optical model",0,0,15,1,
        "0 Auto, 1 Hair, 2 Eye atlas, 3 Iris, 4 Sclera, 5 Pupil, 6 Cornea, 7 Tear, 8 Cotton, 9 Satin, 10 Velvet, 11 Leather, 12 Sheer, 13 Knit, 14 Denim, 15 Eyelash.");
    for (const auto& p : OpticalParameters)
        append(p.name,p.label,-1,-1,p.maximum,p.step,"-1 uses the optical model default. Path tracing only.");
    append("PTStrandRibbon","Single strand UV",0,0,1,1,"U spans an individual fiber. Leave off for textured hair cards.");
    append("PTAbsorptionR","Absorption R (1/m)",0,0,100000,1,"Zero RGB derives extinction from base color.");
    append("PTAbsorptionG","Absorption G (1/m)",0,0,100000,1,"Zero RGB derives extinction from base color.");
    append("PTAbsorptionB","Absorption B (1/m)",0,0,100000,1,"Zero RGB derives extinction from base color.");
    append("PTFlowMap","Custom secondary flow map",0,0,1,1,"Use Custom Secondary as a linear RG direction map for fabric.");
    append("PTDetailMap","Detail normal map",0,0,1,1,"Use Detail as the textile micro-normal map.");
    append("PTEyeMask","Custom secondary eye mask",0,0,1,1,"Use Custom Secondary as iris, pupil, radial distance and wetness RGBA.");
}
}
