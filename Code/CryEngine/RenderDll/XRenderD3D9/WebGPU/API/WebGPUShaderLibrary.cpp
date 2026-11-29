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
struct SBindingEntry
{
	uint32 group = 0, binding = 0;
	string resourceType, dimension, sampledKind, storageFormat, samplerType;
	void Serialize(Serialization::IArchive& ar)
	{
		ar(group, "group"); ar(binding, "binding"); ar(resourceType, "resource_type");
		ar(dimension, "dim"); ar(sampledKind, "sampled_kind"); ar(storageFormat, "image_format");
		ar(samplerType, "sampler_type");
	}
};
struct SShaderEntry
{
	string file;
	string material;
	string technique;
	string entry;
	string stage, interfaceFile;
	std::vector<SBindingEntry> bindings;

	void Serialize(Serialization::IArchive& ar)
	{
		ar(file, "file");
		ar(material, "material");
		ar(technique, "technique");
		ar(entry, "entry");
		ar(stage, "stage");
		ar(interfaceFile, "interface");
		ar(bindings, "bindings");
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

CShaderLibrary& CShaderLibrary::GetInstance()
{
	static CShaderLibrary shaders;
	return shaders;
}

static std::string CanonicalName(std::string name)
{
	for (char& c : name)
		if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
	return name;
}

const CShaderLibrary::SVariant* CShaderLibrary::FindVariant(std::string key) const
{
	const auto it = m_variants.find(CanonicalName(std::move(key)));
	return it == m_variants.end() ? nullptr : &it->second;
}

bool CShaderLibrary::Load(ISystem& system)
{
	const string directory = PathUtil::Make(system.GetRootFolder(), "engine/shaders/webgpu/");
	const string indexPath = directory + "shaders.json";
	if (!std::ifstream(indexPath.c_str()))
	{
		CryLogAlways("WebGPU shader index missing: %s. Package the project's CryFX variants with WebShaders.", indexPath.c_str());
		return false;
	}

	SShaderIndex index;
	if (!system.GetArchiveHost()->LoadJsonFile(Serialization::SStruct(index), indexPath, true) || index.version != 1 || index.shaders.empty())
	{
		CryLogAlways("WebGPU shader index is empty or invalid: %s", indexPath.c_str());
		return false;
	}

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
		{
			CryLogAlways("WebGPU shader '%s' is missing module %s", item.first.c_str(), file.c_str());
			return false;
		}
		SVariant variant;
		variant.source.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
		variant.material = entry.material.c_str();
		variant.technique = entry.technique.c_str();
		variant.entry = entry.entry.c_str();
		variant.stage = entry.stage.c_str();
		for (const auto& b : entry.bindings)
			variant.bindings.push_back({ b.group, b.binding, b.resourceType.c_str(), b.dimension.c_str(),
				b.sampledKind.c_str(), b.storageFormat.c_str(), b.samplerType.c_str() });
		if (!entry.interfaceFile.empty())
		{
			const std::string name = entry.interfaceFile.c_str();
			if (name.size() != 68 || name.compare(64, 4, ".sif") || name.substr(0, 64).find_first_not_of("0123456789abcdef") != std::string::npos)
				return false;
			std::ifstream layout(directory.c_str() + name, std::ios::binary);
			if (!layout)
			{
				CryLogAlways("WebGPU shader '%s' is missing interface %s", item.first.c_str(), name.c_str());
				return false;
			}
			variant.interfaceData.assign(std::istreambuf_iterator<char>(layout), std::istreambuf_iterator<char>());
		}
		if (!variants.emplace(CanonicalName(item.first.c_str()), std::move(variant)).second)
			return false;
	}

	m_variants.swap(variants);
	CryLog("Loaded %" PRISIZE_T " WebGPU shader variants", m_variants.size());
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
		wgpu::ShaderSourceWGSL source{};
		source.code = variant.source.c_str();
		wgpu::ShaderModuleDescriptor description{};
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

}
