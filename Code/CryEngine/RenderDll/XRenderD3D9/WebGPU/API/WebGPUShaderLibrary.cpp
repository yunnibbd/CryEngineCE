#include "StdAfx.h"
#include "WebGPUShaderLibrary.h"

#include <CryCore/Platform/platform.h>
#include <CrySerialization/IArchiveHost.h>
#include <CrySerialization/STL.h>
#include <CrySystem/File/CryFile.h>
#include <CrySystem/ISystem.h>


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

template<class Buffer>
static bool ReadShaderFile(const char* name, Buffer& data)
{
	const string path = string("%ENGINE%/shaders/webgpu/") + name;
	CCryFile file;
	if (!file.Open(path, "rb") && !file.Open(path, "rb", ICryPak::FOPEN_ONDISK))
		return false;
	data.resize(file.GetLength());
	if (!data.empty() && file.ReadRaw(&data[0], data.size()) == data.size())
		return true;
	data.clear();
	return false;
}

const CShaderLibrary::SVariant* CShaderLibrary::FindVariant(std::string key)
{
	auto it = m_variants.find(CanonicalName(std::move(key)));
	if (it == m_variants.end())
		return nullptr;
	SVariant& variant = it->second;
	if (variant.shader)
		return &variant;

	auto& interfaceData = m_interfaces[variant.interfaceFile];
	if (interfaceData.empty() && !ReadShaderFile(variant.interfaceFile.c_str(), interfaceData))
		return nullptr;

	auto& module = m_modules[variant.moduleFile];
	if (!module.shader)
	{
		std::string code;
		if (!ReadShaderFile(variant.moduleFile.c_str(), code))
			return nullptr;
		wgpu::ShaderSourceWGSL source{};
		source.code = code.c_str();
		wgpu::ShaderModuleDescriptor desc{};
		desc.nextInChain = &source;
		desc.label = variant.entry.c_str();
		module.shader = CDevice::GetInstance().GetDevice().CreateShaderModule(&desc);
		module.bytes = code.size();
	}
	variant.sourceSize = module.bytes;
	variant.shader = module.shader;
	variant.interfaceData = &interfaceData;
	if (variant.shader && CRendererCVars::CV_r_WebShaderUsage)
		CryLogAlways("Used WebGPU shader %s", it->first.c_str());
	return &variant;
}

bool CShaderLibrary::Load(ISystem& system)
{
	std::string data;
	SShaderIndex index;
	if (!ReadShaderFile("shaders.json", data) ||
		!system.GetArchiveHost()->LoadJsonBuffer(Serialization::SStruct(index), data.data(), data.size()) ||
		index.version != 1 || index.shaders.empty())
	{
		CryLogAlways("Missing or invalid WebGPU shader index. Package the project's CryFX variants with WebShaders.");
		return false;
	}

	std::map<std::string, SVariant> variants;
	for (const auto& item : index.shaders)
	{
		const SShaderEntry& entry = item.second;
		SVariant variant;
		variant.moduleFile = entry.file.c_str();
		variant.interfaceFile = entry.interfaceFile.c_str();
		const auto validName = [](const std::string& name, const char* suffix)
		{
			return name.size() == 64 + strlen(suffix) && name.compare(64, std::string::npos, suffix) == 0 &&
				name.find_first_not_of("0123456789abcdef") == 64;
		};
		if (!validName(variant.moduleFile, ".wgsl") || !validName(variant.interfaceFile, ".sif"))
			return false;
		variant.material = entry.material.c_str();
		variant.technique = entry.technique.c_str();
		variant.entry = entry.entry.c_str();
		variant.stage = entry.stage.c_str();
		for (const auto& b : entry.bindings)
			variant.bindings.push_back({ b.group, b.binding, b.resourceType.c_str(), b.dimension.c_str(),
				b.sampledKind.c_str(), b.storageFormat.c_str(), b.samplerType.c_str() });
		if (!variants.emplace(CanonicalName(item.first.c_str()), std::move(variant)).second)
			return false;
	}

	m_variants.swap(variants);
	m_modules.clear();
	m_interfaces.clear();
	CryLog("Loaded %" PRISIZE_T " WebGPU shader variants", m_variants.size());
	return true;
}
}
