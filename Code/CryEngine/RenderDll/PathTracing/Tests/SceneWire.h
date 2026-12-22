// Test-only serialization of an already captured CryPathTracing scene.
#pragma once
#include <CryRenderer/IPathTracer.h>
#include <fstream>
#include <stdexcept>
#include <type_traits>

namespace SceneWire
{
using namespace CryPathTracing;
static_assert(sizeof(Float3)==12 && sizeof(CryPathTracing::Vertex)==32 && sizeof(CryPathTracing::Triangle)==16 && sizeof(AreaLight)==32 && sizeof(Camera)==52);
struct Writer
{
    std::ofstream stream;
    explicit Writer(const char* path) : stream(path,std::ios::binary) {}
    template<class T> void pod(const T& item)
    {
        static_assert(std::is_trivially_copyable<T>::value);
        stream.write(reinterpret_cast<const char*>(&item),sizeof(item));
    }
    template<class T> void array(const std::vector<T>& values)
    {
        static_assert(std::is_trivially_copyable<T>::value);
        const uint32_t n=static_cast<uint32_t>(values.size());
        pod(n);
        if(n)stream.write(reinterpret_cast<const char*>(values.data()),size_t(n)*sizeof(T));
    }
};
struct Reader
{
    std::ifstream stream;
    explicit Reader(const char* path) : stream(path,std::ios::binary) {}
    template<class T> void pod(T& item)
    {
        static_assert(std::is_trivially_copyable<T>::value);
        if(!stream.read(reinterpret_cast<char*>(&item),sizeof(item)))throw std::runtime_error("Truncated snapshot");
    }
    template<class T> void array(std::vector<T>& values,uint32_t limit)
    {
        static_assert(std::is_trivially_copyable<T>::value);
        uint32_t n=0;pod(n);
        if(n>limit)throw std::runtime_error("Invalid snapshot count");
        values.resize(n);
        if(n&&!stream.read(reinterpret_cast<char*>(values.data()),size_t(n)*sizeof(T)))throw std::runtime_error("Truncated snapshot array");
    }
};

inline bool Write(const char* path,const Scene& scene)
{
    Writer w(path);
    w.pod(uint32_t(0x32535450));
    w.pod(scene.camera);w.pod(scene.sky);
    w.array(scene.vertices);w.array(scene.triangles);w.array(scene.lights);
    w.pod(uint32_t(scene.materials.size()));
    for(const auto& m:scene.materials)
    {
        w.pod(m.surface);w.pod(m.albedo);w.pod(m.emission);
        w.pod(m.roughness);w.pod(m.specular);w.pod(m.metal);w.pod(m.opacity);w.pod(m.cutoff);w.pod(m.scattering);
        w.pod(uint32_t(m.linearColour));w.pod(m.width);w.pod(m.height);w.array(m.rgba);
        const auto& s=m.softwareEmittance;
        w.pod(s.radiance);w.pod(uint32_t(s.enabled));w.pod(s.width);w.pod(s.height);w.array(s.rgba);
        const auto& o=m.optics;
        w.pod(uint32_t(o.enabled));w.pod(o.scatteringDistance);w.pod(o.ior);w.pod(o.anisotropy);w.pod(o.sheen);
        w.pod(o.normalStrength);w.pod(o.transmission);w.pod(o.thickness);
        w.pod(o.model);w.pod(uint32_t(o.strandRibbon));w.pod(o.azimuthRoughness);w.pod(o.cuticleTilt);w.pod(o.absorption);
        w.pod(o.fiberDiameter);w.pod(o.fiberScatter);w.pod(o.sheenRoughness);w.pod(o.coatWeight);w.pod(o.coatRoughness);
        w.pod(o.innerIor);w.pod(o.irisDepth);w.pod(o.pupilScale);w.pod(o.detailStrength);w.pod(o.outerIor);
        for(const auto& map:m.characterMaps)
        {
            w.pod(map.width);w.pod(map.height);w.pod(map.channel);w.array(map.rgba);
        }
    }
    w.stream.flush();
    return bool(w.stream);
}

inline Scene Read(const char* path)
{
    Reader r(path);uint32_t magic=0;r.pod(magic);
    if(magic!=0x32535450 && magic!=0x31535450)throw std::runtime_error("Unknown snapshot");
    Scene scene;
    r.pod(scene.camera);r.pod(scene.sky);
    r.array(scene.vertices,10000000);r.array(scene.triangles,10000000);r.array(scene.lights,4096);
    uint32_t count=0;r.pod(count);
    if(count>4096)throw std::runtime_error("Invalid material count");
    scene.materials.resize(count);
    for(auto& m:scene.materials)
    {
        uint32_t enabled=0;
        r.pod(m.surface);r.pod(m.albedo);r.pod(m.emission);
        r.pod(m.roughness);r.pod(m.specular);r.pod(m.metal);r.pod(m.opacity);r.pod(m.cutoff);r.pod(m.scattering);
        r.pod(enabled);m.linearColour=enabled!=0;r.pod(m.width);r.pod(m.height);r.array(m.rgba,4096*4096*4);
        auto& s=m.softwareEmittance;
        r.pod(s.radiance);r.pod(enabled);s.enabled=enabled!=0;r.pod(s.width);r.pod(s.height);r.array(s.rgba,4096*4096*4);
        auto& o=m.optics;
        r.pod(enabled);o.enabled=enabled!=0;r.pod(o.scatteringDistance);r.pod(o.ior);r.pod(o.anisotropy);r.pod(o.sheen);
        r.pod(o.normalStrength);r.pod(o.transmission);r.pod(o.thickness);
        if (magic==0x32535450)
        {
            uint32_t ribbon;r.pod(o.model);r.pod(ribbon);o.strandRibbon=ribbon!=0;
            r.pod(o.azimuthRoughness);r.pod(o.cuticleTilt);r.pod(o.absorption);r.pod(o.fiberDiameter);
            r.pod(o.fiberScatter);r.pod(o.sheenRoughness);r.pod(o.coatWeight);r.pod(o.coatRoughness);
            r.pod(o.innerIor);r.pod(o.irisDepth);r.pod(o.pupilScale);r.pod(o.detailStrength);r.pod(o.outerIor);
        }
        for(size_t i=0;i<(magic==0x32535450?m.characterMaps.size():LegacyCharacterMapCount);++i)
        {
            auto& map=m.characterMaps[i];
            r.pod(map.width);r.pod(map.height);r.pod(map.channel);r.array(map.rgba,4096*4096*4);
        }
    }
    if(r.stream.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Trailing snapshot data");
    return scene;
}
}
