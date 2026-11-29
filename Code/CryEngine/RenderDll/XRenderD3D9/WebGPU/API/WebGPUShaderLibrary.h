#pragma once

#include "WebGPUDevice.h"
#include <map>
#include <string>

struct ISystem;

namespace WebGPU
{
class CShaderLibrary
{
public:
	bool Load(ISystem& system);
	void Prepare(const CDevice& device);
	wgpu::ShaderModule Find(const char* material, const char* entry) const;

private:
	struct SVariant
	{
		std::string source;
		std::string material;
		std::string technique;
		std::string entry;
		wgpu::ShaderModule shader;
	};

	std::map<std::string, SVariant> m_variants;
	uint32_t m_generation = 0;
};
}
