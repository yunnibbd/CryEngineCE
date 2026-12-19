// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "VKShader.hpp"
#include "VkSpirvHelper.hpp"


namespace NCryVulkan
{

	CShader::CShader(CDevice* pDevice)
		: CDeviceObject(pDevice)
		, m_shaderHandle(VK_NULL_HANDLE)
	{}
	
	CShader::~CShader()
	{
		vkDestroyShaderModule(GetDevice()->GetVkDevice(), m_shaderHandle, nullptr);
	}

	VkResult CShader::Init(const void* pShaderCode, size_t shaderCodeSize)
	{
		bool stripReflections = false;
		if (CRendererCVars::CV_r_VkShaderCompiler && strcmp(CRendererCVars::CV_r_VkShaderCompiler->GetString(), STR_VK_SHADER_COMPILER_GLSLANG) == 0)
			stripReflections = true;

		std::vector<uint32> shaderCode((shaderCodeSize + 3) / 4);
		memcpy(shaderCode.data(), pShaderCode, shaderCodeSize);
#if CRY_RENDERER_DESKTOP_SCENE_REUSE
		// Inspect the actual descriptor-set indices in the compiled module.
		// Even an unused declaration counts. Unknown or malformed modules must
		// keep their original material binding.
		if (shaderCodeSize % sizeof(uint32) == 0 && shaderCode.size() >= VkSpvHelper::SpirvHeaderLength && shaderCode[0] == spv::MagicNumber)
		{
			bool valid = true;
			bool usesMaterial = false;
			for (size_t i = VkSpvHelper::SpirvHeaderLength; i < shaderCode.size();)
			{
				const uint32 length = shaderCode[i] >> 16;
				const uint32 opcode = shaderCode[i] & 0xffff;
				if (!length || length > shaderCode.size() - i)
				{
					valid = false;
					break;
				}
				if (opcode == spv::OpDecorate && length >= 4)
				{
					usesMaterial |= shaderCode[i + 2] == spv::DecorationDescriptorSet && shaderCode[i + 3] == EResourceLayoutSlot_PerMaterialRS;
				}
				else if (opcode == spv::OpDecorateId && length >= 3 && shaderCode[i + 2] == spv::DecorationDescriptorSet)
					valid = false;
				i += length;
			}
			m_usesMaterialDescriptorSet = !valid || usesMaterial;
		}
#endif
		if (stripReflections)
		{
			CRY_VERIFY(VkSpvHelper::StripGoogleExtensionsFromShader(shaderCode));
			shaderCodeSize = static_cast<uint32_t>(shaderCode.size());
		}

		CRY_ASSERT(shaderCodeSize > 0);

		VkShaderModuleCreateInfo shaderCreateInfo = {};
		shaderCreateInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		shaderCreateInfo.flags = 0;
		shaderCreateInfo.pCode = reinterpret_cast<const uint32*>(shaderCode.data());
		shaderCreateInfo.codeSize = shaderCodeSize;
		shaderCreateInfo.pNext = nullptr;

		return vkCreateShaderModule(GetDevice()->GetVkDevice(), &shaderCreateInfo, nullptr, &m_shaderHandle);
	}
}
