// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

namespace NCryMetal
{
constexpr unsigned FirstVertexBufferIndex = 16;

void ReleaseGraphicsPipelines();

class CResourceSet final : public CDeviceResourceSet
{
public:
	using CDeviceResourceSet::CDeviceResourceSet;
	std::vector<SResourceBinding> resources;

protected:
	bool UpdateImpl(const CDeviceResourceSetDesc& desc, CDeviceResourceSetDesc::EDirtyFlags dirtyFlags) override;
};

class CGraphicsPSO final : public CDeviceGraphicsPSO
{
public:
	EInitResult Init(const CDeviceGraphicsPSODesc& desc) override;

	NS::SharedPtr<MTL::RenderPipelineState> pipeline;
	NS::SharedPtr<MTL::DepthStencilState> depthStencil;
	const CShaderLibrary::SVariant* pVertex = nullptr;
	const CShaderLibrary::SVariant* pPixel = nullptr;
	std::vector<uint32> vertexSlots;
	MTL::PrimitiveType topology = MTL::PrimitiveTypeTriangle;
	MTL::CullMode cullMode = MTL::CullModeNone;
	MTL::Winding winding = MTL::WindingClockwise;
	MTL::DepthClipMode depthClip = MTL::DepthClipModeClip;
	MTL::TriangleFillMode fillMode = MTL::TriangleFillModeFill;
	float depthBias = 0.0f;
	float slopeBias = 0.0f;
	float biasClamp = 0.0f;
};

class CComputePSO final : public CDeviceComputePSO
{
public:
	bool Init(const CDeviceComputePSODesc& desc) override;

	NS::SharedPtr<MTL::ComputePipelineState> pipeline;
	const CShaderLibrary::SVariant* pCompute = nullptr;
};
}
