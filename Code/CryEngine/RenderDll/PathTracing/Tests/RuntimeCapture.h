#pragma once

// Enabled only in the dedicated scene-replay test renderer. The runtime
// captures the same scene, deformation palettes, lights and cameras it submits.
#include "SceneWire.h"
#include <CryRenderer/IRealtimePathTracer.h>
#include <atomic>
#include <cstdlib>
#include <cstdio>
#include <string>

namespace RuntimeCapture
{
inline std::atomic<unsigned> next{0};
// A capture-only consumer lets a Windows authoring device record the actual
// render view even if its VRAM cannot hold the full hardware replay. Timing
// and film from this consumer are deliberately excluded from GPU acceptance.
class CaptureConsumer final : public CryPathTracing::IRealtimePathTracer
{
	CryPathTracing::LiveStats stats;
	std::vector<uint8_t> film;
public:
	bool Open(const CryPathTracing::Scene&,const CryPathTracing::LiveGeometry& geometry,const CryPathTracing::Settings& settings,
		const uint8_t*,CryPathTracing::ISharedFilm*) override
	{
		stats.width=settings.width;stats.height=settings.height;stats.linearFilm=geometry.linearFilm;
		const char label[]="QA capture-only consumer";
		memcpy(stats.device.adapter,label,sizeof(label));
		film.resize(size_t(stats.width)*stats.height*(stats.linearFilm?8:4));
		return true;
	}
	void SetEnvironment(const CryPathTracing::LiveEnvironment&) override {}
	bool SetLights(const std::vector<CryPathTracing::AreaLight>&,bool) override {return true;}
	bool SubmitFrame(const CryPathTracing::Camera&,const std::vector<CryPathTracing::Float4>&,bool) override {return true;}
	bool FinishFrame(const uint8_t*& pixels) override {pixels=film.data();++stats.frame;stats.history=1;return true;}
	bool Render(const CryPathTracing::Camera&,const std::vector<CryPathTracing::Float4>&,bool,CryPathTracing::Image&) override {return false;}
	const CryPathTracing::LiveStats& Stats() const override {return stats;}
};
inline std::string directory()
{
	const char* value=std::getenv("CRY_PT_CAPTURE_DIR");
	return value?value:"";
}
inline std::string name(unsigned id,const char* extension)
{
	return directory()+"/scene-"+std::to_string(id)+extension;
}
inline unsigned Scene(const CryPathTracing::Scene& scene,const CryPathTracing::LiveGeometry& geometry)
{
	if(directory().empty())return 0;
	const unsigned id=++next;
	if(!SceneWire::Write(name(id,".ptscene").c_str(),scene))return 0;
	SceneWire::Writer writer(name(id,".geometry").c_str());
	writer.pod(uint32_t(0x31475450));
	writer.pod(geometry.staticTriangles);
	writer.pod(uint32_t(geometry.hasSun));
	writer.array(geometry.bind);writer.array(geometry.palette);writer.array(geometry.parts);
	writer.stream.flush();
	return writer.stream?id:0;
}
inline void Frame(unsigned id,int& previous,const CryPathTracing::Camera& camera,
	const std::vector<CryPathTracing::Float4>& palette,const std::vector<CryPathTracing::AreaLight>& lights,bool sun)
{
	if(!id)return;
	int current=-1;
	std::ifstream request(directory()+"/request.txt");
	if(!(request>>current) || current<0 || current>=48 || current==previous)return;
	const auto path=name(id,("-"+std::to_string(current)+".frame").c_str());
	const auto temporary=path+".tmp";
	SceneWire::Writer writer(temporary.c_str());
	writer.pod(uint32_t(0x31465450));writer.pod(camera);writer.pod(uint32_t(sun));
	writer.array(lights);writer.array(palette);
	writer.stream.close();
	if(writer.stream && std::rename(temporary.c_str(),path.c_str())==0)previous=current;
}
}
