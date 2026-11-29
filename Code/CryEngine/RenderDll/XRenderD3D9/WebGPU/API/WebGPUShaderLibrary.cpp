#include "WebGPUShaderLibrary.h"

#include <CryCore/Platform/platform.h>
#include <CrySerialization/IArchiveHost.h>
#include <CrySerialization/STL.h>
#include <CryString/CryPath.h>
#include <CrySystem/ISystem.h>

#include <cstdio>
#include <fstream>
#include <iterator>
#include <string_view>

namespace WebGPU
{
namespace
{
struct SShaderEntry
{
	string file;
	string material;
	string technique;
	string entry;

	void Serialize(Serialization::IArchive& ar)
	{
		ar(file, "file");
		ar(material, "material");
		ar(technique, "technique");
		ar(entry, "entry");
	}
};

struct SShaderIndex
{
	uint32 version = 0;
	std::map<string, SShaderEntry> shaders;

	void Serialize(Serialization::IArchive& ar)
	{
		ar(version, "version");
		ar(shaders, "shaders");
	}
};
}

bool CShaderLibrary::Load(ISystem& system)
{
	const string directory = PathUtil::Make(system.GetRootFolder(), "engine/shaders/webgpu/");
	const string indexPath = directory + "shaders.json";
	if (!std::ifstream(indexPath.c_str()))
		return true; // Projects with no shaders have no library.

	SShaderIndex index;
	if (!system.GetArchiveHost()->LoadJsonFile(Serialization::SStruct(index), indexPath, true) || index.version != 1)
		return false;

	std::map<std::string, SVariant> variants;
	for (const auto& item : index.shaders)
	{
		const SShaderEntry& entry = item.second;
		const std::string file = entry.file.c_str();
		if (file.size() != 69 || file.compare(64, 5, ".wgsl") != 0 ||
			file.substr(0, 64).find_first_not_of("0123456789abcdef") != std::string::npos)
			return false;

		std::ifstream stream(directory.c_str() + file, std::ios::binary);
		if (!stream)
			return false;
		SVariant variant;
		variant.source.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
		variant.material = entry.material.c_str();
		variant.technique = entry.technique.c_str();
		variant.entry = entry.entry.c_str();
		variants.emplace(item.first.c_str(), std::move(variant));
	}

	m_variants.swap(variants);
	m_generation = 0;
	return true;
}

void CShaderLibrary::Prepare(const CDevice& device)
{
	if (device.GetState() != CDevice::EState::Ready || m_generation == device.GetGeneration())
		return;

	m_generation = device.GetGeneration();
	for (auto& item : m_variants)
	{
		SVariant& variant = item.second;
		wgpu::ShaderSourceWGSL source;
		source.code = variant.source.c_str();
		wgpu::ShaderModuleDescriptor description;
		description.nextInChain = &source;
		description.label = item.first.c_str();
		variant.shader = device.GetDevice().CreateShaderModule(&description);
		const std::string label = variant.material + " / " + variant.technique;
		variant.shader.GetCompilationInfo(wgpu::CallbackMode::AllowSpontaneous,
			[label](wgpu::CompilationInfoRequestStatus status, const wgpu::CompilationInfo* info)
			{
				if (status != wgpu::CompilationInfoRequestStatus::Success || !info)
				{
					std::fprintf(stderr, "WebGPU shader validation failed for %s\n", label.c_str());
					return;
				}
				for (size_t i = 0; i < info->messageCount; ++i)
				{
					const auto& message = info->messages[i];
					if (message.type == wgpu::CompilationMessageType::Error)
					{
						const std::string_view problem(message.message);
						std::fprintf(stderr, "WebGPU shader %s: %.*s\n", label.c_str(),
							int(problem.size()), problem.data());
					}
				}
			});
	}
}

wgpu::ShaderModule CShaderLibrary::Find(const char* material, const char* entry) const
{
	for (const auto& item : m_variants)
	{
		if (item.second.material == material && item.second.entry == entry)
			return item.second.shader;
	}
	return {};
}
}
