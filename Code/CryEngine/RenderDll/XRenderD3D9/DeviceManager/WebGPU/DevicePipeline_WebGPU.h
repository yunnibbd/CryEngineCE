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

struct SPreparedRenderPipeline;

class CGraphicsPSO final : public CDeviceGraphicsPSO
{
public:
	CGraphicsPSO();
	~CGraphicsPSO() override;
	EInitResult Init(const CDeviceGraphicsPSODesc& desc) override;
	bool IsValid() const override;
	wgpu::RenderPipeline GetPipeline(float bias, float slope, float clamp, wgpu::IndexFormat format) const;
	const CShaderLibrary::SVariant* vs = nullptr;
	const CShaderLibrary::SVariant* ps = nullptr;
	std::vector<uint32> vertexSlots;
private:
	struct SPipelineState;
	std::unique_ptr<SPipelineState> m_variantState;
	std::shared_ptr<SPreparedRenderPipeline> m_pipeline;
	mutable std::map<std::tuple<int32, float, float, wgpu::IndexFormat>, std::shared_ptr<SPreparedRenderPipeline>> m_variants;
};

class CComputePSO final : public CDeviceComputePSO
{
public:
	bool Init(const CDeviceComputePSODesc& desc) override;
	wgpu::ComputePipeline pipeline;
	const CShaderLibrary::SVariant* cs = nullptr;
};
}
