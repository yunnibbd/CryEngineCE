// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "MetalShaderLibrary.h"
#include <CrySerialization/IArchiveHost.h>
#include <CrySerialization/STL.h>
#include <CrySystem/File/CryFile.h>

namespace NCryMetal
{
namespace
{
constexpr const char* ShaderDirectory = "%ENGINE%/shaders/metal/";

std::string CanonicalName(std::string name)
{
	for (char& c : name)
		if (c >= 'A' && c <= 'Z')
			c += 'a' - 'A';
	return name;
}

struct SBindingEntry
{
	unsigned reg = 0, index = 0, type = 0;
	void Serialize(Serialization::IArchive& archive)
	{
		archive(reg, "register");
		archive(index, "index");
		archive(type, "type");
	}
};

struct SShaderEntry
{
	string file, interfaceFile, entry;
	unsigned groupX = 1, groupY = 1, groupZ = 1;
	std::vector<SBindingEntry> bindings;

	void Serialize(Serialization::IArchive& archive)
	{
		archive(file, "file");
		archive(interfaceFile, "interface");
		archive(entry, "entry");
		archive(groupX, "groupX");
		archive(groupY, "groupY");
		archive(groupZ, "groupZ");
		archive(bindings, "bindings");
	}
};

struct SShaderIndex
{
	unsigned version = 0;
	string effects;
	std::map<string, SShaderEntry> shaders;
	void Serialize(Serialization::IArchive& archive)
	{
		archive(version, "version");
		archive(effects, "effects");
		archive(shaders, "shaders");
	}
};

template<class Buffer>
bool ReadShaderFile(const std::string& name, Buffer& data)
{
	if (name.empty() || name.find_first_of("/\\:") != std::string::npos)
		return false;

	CCryFile file;
	if (!file.Open((string(ShaderDirectory) + name.c_str()).c_str(), "rb"))
		return false;

	data.resize(file.GetLength());
	if (!data.empty() && file.ReadRaw(data.data(), data.size()) == data.size())
		return true;
	data.clear();
	return false;
}
}

CShaderLibrary& CShaderLibrary::GetInstance()
{
	static CShaderLibrary library;
	return library;
}

bool CShaderLibrary::Load(ISystem& system)
{
	std::lock_guard<std::mutex> guard(m_lock);
	if (!m_variants.empty())
		return true;

	std::string data;
	SShaderIndex index;
	if (!ReadShaderFile("shaders.json", data) ||
	    !system.GetArchiveHost()->LoadJsonBuffer(Serialization::SStruct(index), data.data(), data.size()) ||
	    index.version != 1 || index.shaders.empty())
	{
		CryLogAlways("Metal shader index missing or invalid at %s", ShaderDirectory);
		return false;
	}
	if (!index.effects.empty() &&
	    (index.effects != "metalshaders.pak" ||
	     !gEnv->pCryPak->OpenPack("%ENGINE%/", (string(ShaderDirectory) + index.effects).c_str())))
	{
		CryLogAlways("Metal shader token pak could not be mounted");
		return false;
	}

	std::map<std::string, SVariant> variants;
	for (const auto& shader : index.shaders)
	{
		const auto& entry = shader.second;
		SVariant variant;
		variant.moduleFile = entry.file.c_str();
		variant.interfaceFile = entry.interfaceFile.c_str();
		variant.entry = entry.entry.c_str();
		variant.groupSize = MTL::Size(entry.groupX, entry.groupY, entry.groupZ);
		variant.bindings.reserve(entry.bindings.size());
		for (const auto& binding : entry.bindings)
		{
			if (binding.type > static_cast<unsigned>(EResourceType::Sampler))
				return false;
			variant.bindings.push_back({ binding.reg, binding.index, static_cast<EResourceType>(binding.type) });
		}
		if (!variants.emplace(CanonicalName(shader.first.c_str()), std::move(variant)).second)
			return false;
	}

	m_variants.swap(variants);
	CryLogAlways("Metal shader index contains %u permutations", static_cast<unsigned>(m_variants.size()));
	return !m_variants.empty();
}

const CShaderLibrary::SVariant* CShaderLibrary::FindVariant(std::string name)
{
	std::lock_guard<std::mutex> guard(m_lock);
	auto permutation = m_variants.find(CanonicalName(std::move(name)));
	if (permutation == m_variants.end())
		return nullptr;

	SVariant& variant = permutation->second;
	if (variant.function)
		return &variant;

	auto& reflection = m_interfaces[variant.interfaceFile];
	if (reflection.empty() && !ReadShaderFile(variant.interfaceFile, reflection))
		return nullptr;

	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	auto& library = m_modules[variant.moduleFile];
	if (!library)
	{
		auto* pDevice = CDevice::GetInstance().GetMetalDevice();
		NS::Error* pError = nullptr;
		if (variant.moduleFile.size() >= 9 && variant.moduleFile.compare(variant.moduleFile.size() - 9, 9, ".metallib") == 0)
		{
			std::vector<uint8_t> code;
			if (!ReadShaderFile(variant.moduleFile, code))
				return nullptr;
			dispatch_data_t data = dispatch_data_create(code.data(), code.size(), nullptr, DISPATCH_DATA_DESTRUCTOR_DEFAULT);
			library = NS::TransferPtr(pDevice->newLibrary(data, &pError));
			dispatch_release(data);
		}
		else
		{
			std::string source;
			if (!ReadShaderFile(variant.moduleFile, source))
				return nullptr;
			auto options = NS::TransferPtr(MTL::CompileOptions::alloc()->init());
			options->setPreserveInvariance(true);
			library = NS::TransferPtr(pDevice->newLibrary(NS::String::string(source.c_str(), NS::UTF8StringEncoding), options.get(), &pError));
		}
		if (!library)
		{
			CryLogAlways("Metal failed to load shader library %s: %s", variant.moduleFile.c_str(),
				pError ? pError->localizedDescription()->utf8String() : "unknown error");
			return nullptr;
		}
	}

	variant.function = NS::TransferPtr(library->newFunction(NS::String::string(variant.entry.c_str(), NS::UTF8StringEncoding)));
	variant.pInterfaceData = &reflection;
	return variant.function ? &variant : nullptr;
}
}
