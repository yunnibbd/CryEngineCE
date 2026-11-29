#pragma once

#include "WebGPUDevice.h"
#include <map>
#include <string>
#include <vector>

struct ISystem;

namespace WebGPU
{
class CShaderLibrary
{
public:
	static CShaderLibrary& GetInstance();
	bool Load(ISystem& system);

	struct SBinding
	{
		uint32_t group = 0, binding = 0;
		std::string resourceType, dimension, sampledKind, storageFormat, samplerType;
	};
	struct SVariant
	{
		std::string moduleFile, interfaceFile;
		size_t sourceSize = 0;
		std::string material;
		std::string technique;
		std::string entry;
		std::string stage;
		const std::vector<uint8_t>* interfaceData = nullptr;
		std::vector<SBinding> bindings;
		wgpu::ShaderModule shader;
	};
	const SVariant* FindVariant(std::string key);

private:
	std::map<std::string, SVariant> m_variants;
	struct SModule
	{
		wgpu::ShaderModule shader;
		size_t bytes = 0;
	};
	std::map<std::string, SModule> m_modules;
	std::map<std::string, std::vector<uint8_t>> m_interfaces;
};
}
