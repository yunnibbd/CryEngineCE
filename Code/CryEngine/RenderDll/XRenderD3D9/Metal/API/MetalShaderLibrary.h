// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "MetalDevice.hpp"
#include <map>
#include <mutex>
#include <string>
#include <vector>

struct ISystem;

namespace NCryMetal
{
class CShaderLibrary
{
public:
	enum class EResourceType : unsigned
	{
		Buffer,
		Texture,
		Sampler
	};

	struct SBinding
	{
		unsigned      shaderRegister = 0;
		unsigned      metalIndex = 0;
		EResourceType type = EResourceType::Buffer;
	};

	struct SVariant
	{
		std::string                  moduleFile, interfaceFile, entry;
		std::vector<SBinding>        bindings;
		NS::SharedPtr<MTL::Function> function;
		MTL::Size                    groupSize = MTL::Size(1, 1, 1);
		const std::vector<uint8_t>*  pInterfaceData = nullptr;
	};

	static CShaderLibrary& GetInstance();
	bool Load(ISystem& system);
	const SVariant* FindVariant(std::string name);

private:
	std::mutex m_lock;
	const char* m_shaderDirectory = nullptr;
	std::map<std::string, SVariant> m_variants;
	std::map<std::string, NS::SharedPtr<MTL::Library>> m_modules;
	std::map<std::string, std::vector<uint8_t>> m_interfaces;
};
}
