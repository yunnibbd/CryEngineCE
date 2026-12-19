// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.


#pragma once
#include "VKBase.hpp"

namespace NCryVulkan
{
	class CShader : public CDeviceObject
	{
	public:
		CShader(CDevice* pDevice);
		virtual ~CShader();

		VkResult Init(const void* pShaderCode, size_t shaderCodeSize);
		VkShaderModule GetVulkanShader() const { return m_shaderHandle; }
#if CRY_RENDERER_DESKTOP_SCENE_REUSE
		bool UsesMaterialDescriptorSet() const { return m_usesMaterialDescriptorSet; }
#endif
		void SetDebugName(const char* szName) { /*TODO*/ }
		const char* GetDebugName() { /*TODO*/ return ""; }

	private:
		VkShaderModule m_shaderHandle;
#if CRY_RENDERER_DESKTOP_SCENE_REUSE
		bool m_usesMaterialDescriptorSet = true;
#endif
	};

}
