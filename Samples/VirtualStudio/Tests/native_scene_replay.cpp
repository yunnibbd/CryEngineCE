// Native render-view capture playback using the production Vulkan live backend.
#include "../../../Code/CryEngine/RenderDll/PathTracing/Tests/SceneWire.h"
#include <CryRenderer/IRealtimePathTracer.h>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <iostream>

using namespace CryPathTracing;
using Clock=std::chrono::steady_clock;
using U=uint32_t;

struct Frame
{
	Camera camera;
	U sun=0;
	std::vector<AreaLight> lights;
	std::vector<Float4> palette;
};

int main(int argc,char** argv)
{
	try
	{
		if(argc!=8)return 2;
		Scene scene=SceneWire::Read(argv[1]);
		SceneWire::Reader input(argv[2]);
		U magic=0,sun=0,count=0;
		LiveGeometry geometry;
		input.pod(magic);input.pod(geometry.staticTriangles);input.pod(sun);
		if(magic!=0x314d5450)throw std::runtime_error("Invalid native playback stream");
		geometry.hasSun=sun!=0;geometry.dynamicLights=true;geometry.rigidInstances=true;
		input.array(geometry.bind,10000000);input.array(geometry.palette,30000000);input.array(geometry.parts,128);
		input.pod(count);
		if(count!=48 || geometry.bind.empty() || geometry.parts.empty())throw std::runtime_error("Incomplete native animation capture");
		std::vector<Frame> frames(count);
		for(auto& frame:frames)
		{
			input.pod(frame.camera);input.pod(frame.sun);input.array(frame.lights,16);input.array(frame.palette,30000000);
			if(frame.palette.size()!=geometry.palette.size())throw std::runtime_error("Dynamic palette topology changed during capture");
		}
		if(input.stream.peek()!=std::char_traits<char>::eof())throw std::runtime_error("Unexpected playback data");
		Settings settings;
		settings.width=std::stoul(argv[4]);settings.height=std::stoul(argv[5]);settings.samples=std::stoul(argv[6]);
		settings.bounces=4;settings.exposure=0.f;
		const U cycles=std::stoul(argv[7]);
		const std::filesystem::path output(argv[3]);
		std::filesystem::create_directories(output);
		geometry.palette=frames.front().palette;
		const auto opening=Clock::now();
		auto live=CreateRealtimePathTracer();
		if(!live || !live->Open(scene,geometry,settings))throw std::runtime_error("Vulkan hardware session failed to open");
		LiveOptions options;options.adaptive=false;options.refineStill=true;options.spatialGI=true;
		live->Configure(options);live->SetEnvironment(LiveEnvironment{});
		const bool reblur=live->SetDenoiser(LiveDenoiser::Reblur);
		if(!reblur && !live->SetDenoiser(LiveDenoiser::BuiltIn))throw std::runtime_error("No live denoiser");
		auto milliseconds=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
		const auto& first=live->Stats();
		const std::string adapter=first.device.adapter;
		if(first.device.vendor!=0x10de || adapter.find("RTX 4090")==std::string::npos)throw std::runtime_error("Unexpected device: "+adapter);
		std::cerr<<"Adapter "<<adapter<<", scene triangles "<<scene.triangles.size()<<", static "<<geometry.staticTriangles
			<<", dynamic parts "<<geometry.parts.size()<<", materials "<<scene.materials.size()<<", lights "<<frames.front().lights.size()
			<<", denoiser "<<(reblur?"REBLUR":"built-in")<<", open_ms "<<milliseconds(opening,Clock::now())<<'\n';
		std::ofstream csv(output/"frames.csv"),clip(output/"clip.rgba",std::ios::binary);
		csv<<"phase,iteration,pose,frame,wall_ms,pose_ms,submit_ms,finish_ms,structure_ms,trace_ms,filter_ms,copy_ms,spatial_ms,wait_ms,dirty_parts,skinned_vertices,updated_blas,rebuilt_blas,updated_triangles,palette_bytes,refits,builds,resets,history,width,height,working_bytes\n";
		csv<<std::fixed<<std::setprecision(6);
		const size_t filmBytes=size_t(settings.width)*settings.height*4;
		auto render=[&](bool moving,U iteration,bool measure)
		{
			const U index=iteration%count;
			const auto& frame=frames[index];
			const auto begin=Clock::now();
			const Camera camera=moving?frame.camera:frames.front().camera;
			if(!live->SetLights(frame.lights,frame.sun!=0))throw std::runtime_error("Dynamic light update failed");
			const auto packed=Clock::now();
			if(!live->SubmitFrame(camera,frame.palette,true))throw std::runtime_error("Hardware frame submission failed");
			const auto submitted=Clock::now();
			const uint8_t* pixels=nullptr;
			if(!live->FinishFrame(pixels) || !pixels)throw std::runtime_error("Hardware frame completion failed");
			const auto end=Clock::now();const auto& s=live->Stats();
			if(s.device.result||s.width!=settings.width||s.height!=settings.height||s.traceMs<=0)throw std::runtime_error("Invalid completed hardware frame");
			if(measure)
				csv<<(moving?"pan":"fixed")<<','<<iteration<<','<<index<<','<<s.frame<<','<<milliseconds(begin,end)<<','<<milliseconds(begin,packed)<<','
					<<milliseconds(packed,submitted)<<','<<milliseconds(submitted,end)<<','<<s.structureMs<<','<<s.traceMs<<','<<s.filterMs<<','<<s.copyMs<<','<<s.spatialMs<<','<<s.waitMs<<','
					<<s.dirtyParts<<','<<s.skinnedVertices<<','<<s.updatedBlas<<','<<s.rebuiltBlas<<','<<s.updatedTriangles<<','<<s.paletteBytes<<','<<s.refits<<','<<s.builds<<','<<s.resets<<','
					<<s.history<<','<<s.width<<','<<s.height<<','<<s.workingBytes<<'\n';
			return pixels;
		};
		for(bool moving:{false,true})
		{
			for(U i=0;i<count;++i)render(moving,i,false);
			const auto begin=Clock::now();
			for(U i=0;i<cycles*count;++i)render(moving,i,true);
			std::cerr<<(moving?"pan":"fixed")<<" measured "<<cycles*count<<" frames, FPS "<<cycles*count*1000./milliseconds(begin,Clock::now())<<'\n';
			for(U i=0;i<count;++i)
			{
				const auto* pixels=render(moving,i,false);
				clip.write(reinterpret_cast<const char*>(pixels),filmBytes);
				if(i==12||i==36)
				{
					std::ofstream shot(output/(std::string(moving?"pan":"fixed")+"-pose"+std::to_string(i)+".rgba"),std::ios::binary);
					shot.write(reinterpret_cast<const char*>(pixels),filmBytes);
					if(!shot)throw std::runtime_error("Screenshot write failed");
				}
			}
		}
		// A native scene contains bind-space dynamic vertices. Accumulate a
		// reference directly through its live deformation path and fixed camera.
		const uint8_t* settled=nullptr;
		for(U frame=0;frame<64;++frame)settled=render(false,0,false);
		std::ofstream reference(output/"settled.rgba",std::ios::binary);
		reference.write(reinterpret_cast<const char*>(settled),filmBytes);
		if(!reference)throw std::runtime_error("Settled reference write failed");
		if(!csv||!clip)throw std::runtime_error("Incomplete replay output");
		std::cerr<<"PASS native full scene Vulkan replay, frames "<<live->Stats().frame<<'\n';
		return 0;
	}
	catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
