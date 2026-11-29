// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#pragma once

namespace WebGPU
{
struct SBoundResource
{
	uint32 stages = 0;
	wgpu::BindGroupEntry entry;
};

class CResourceSet final : public CDeviceResourceSet
{
public:
	using CDeviceResourceSet::CDeviceResourceSet;
	std::vector<SBoundResource> resources;
protected:
	bool UpdateImpl(const CDeviceResourceSetDesc& desc, CDeviceResourceSetDesc::EDirtyFlags dirtyFlags) override;
};

class CGraphicsPSO final : public CDeviceGraphicsPSO
{
public:
	CGraphicsPSO();
	~CGraphicsPSO() override;
	EInitResult Init(const CDeviceGraphicsPSODesc& desc) override;
	wgpu::RenderPipeline GetPipeline(float bias, float slope, float clamp, wgpu::IndexFormat format) const;
	wgpu::RenderPipeline pipeline;
	const CShaderLibrary::SVariant* vs = nullptr;
	const CShaderLibrary::SVariant* ps = nullptr;
	std::vector<uint32> vertexSlots;
private:
	struct SPipelineState;
	std::unique_ptr<SPipelineState> m_variantState;
	mutable std::map<std::tuple<float, float, float, wgpu::IndexFormat>, wgpu::RenderPipeline> m_variants;
};

class CComputePSO final : public CDeviceComputePSO
{
public:
	bool Init(const CDeviceComputePSODesc& desc) override;
	wgpu::ComputePipeline pipeline;
	const CShaderLibrary::SVariant* cs = nullptr;
};
}
