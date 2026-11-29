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
	void Prepare(const CDevice& device);

	struct SBinding
	{
		uint32_t group = 0, binding = 0;
		std::string resourceType, dimension, sampledKind, storageFormat, samplerType;
	};
	struct SVariant
	{
		std::string source;
		std::string material;
		std::string technique;
		std::string entry;
		std::string stage;
		std::vector<uint8_t> interfaceData;
		std::vector<SBinding> bindings;
		wgpu::ShaderModule shader;
	};
	const SVariant* FindVariant(std::string key) const;

private:
	std::map<std::string, SVariant> m_variants;
	uint32_t m_generation = 0;
};
}
