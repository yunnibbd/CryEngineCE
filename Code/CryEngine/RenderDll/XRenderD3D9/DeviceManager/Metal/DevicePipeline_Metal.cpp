// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DevicePipeline_Metal.h"

namespace
{
using TColorFormats = std::array<MTL::PixelFormat, CDeviceRenderPassDesc::MaxRendertargetCount>;
using TGraphicsPipelineKey = std::tuple<uintptr_t, uintptr_t, uintptr_t, uint64, bool, TColorFormats, MTL::PixelFormat, NS::UInteger>;

std::map<TGraphicsPipelineKey, NS::SharedPtr<MTL::RenderPipelineState>> g_graphicsPipelines;
CryCriticalSection g_pipelineLock;

MTL::VertexFormat VertexFormat(DXGI_FORMAT format)
{
	switch (format)
	{
	case DXGI_FORMAT_R32_FLOAT: return MTL::VertexFormatFloat;
	case DXGI_FORMAT_R32G32_FLOAT: return MTL::VertexFormatFloat2;
	case DXGI_FORMAT_R32G32B32_FLOAT: return MTL::VertexFormatFloat3;
	case DXGI_FORMAT_R32G32B32A32_FLOAT: return MTL::VertexFormatFloat4;
	case DXGI_FORMAT_R16G16_FLOAT: return MTL::VertexFormatHalf2;
	case DXGI_FORMAT_R16G16B16A16_FLOAT: return MTL::VertexFormatHalf4;
	case DXGI_FORMAT_R8G8B8A8_UNORM: return MTL::VertexFormatUChar4Normalized;
	case DXGI_FORMAT_R8G8B8A8_SNORM: return MTL::VertexFormatChar4Normalized;
	case DXGI_FORMAT_R8G8B8A8_UINT: return MTL::VertexFormatUChar4;
	case DXGI_FORMAT_R8G8B8A8_SINT: return MTL::VertexFormatChar4;
	case DXGI_FORMAT_R16G16_UNORM: return MTL::VertexFormatUShort2Normalized;
	case DXGI_FORMAT_R16G16_SNORM: return MTL::VertexFormatShort2Normalized;
	case DXGI_FORMAT_R16G16B16A16_UNORM: return MTL::VertexFormatUShort4Normalized;
	case DXGI_FORMAT_R16G16B16A16_SNORM: return MTL::VertexFormatShort4Normalized;
	case DXGI_FORMAT_R16G16B16A16_UINT: return MTL::VertexFormatUShort4;
	case DXGI_FORMAT_R16G16B16A16_SINT: return MTL::VertexFormatShort4;
	case DXGI_FORMAT_R32_UINT: return MTL::VertexFormatUInt;
	case DXGI_FORMAT_R32G32_UINT: return MTL::VertexFormatUInt2;
	case DXGI_FORMAT_R32G32B32A32_UINT: return MTL::VertexFormatUInt4;
	default: return MTL::VertexFormatInvalid;
	}
}

MTL::BlendFactor Blend(D3D11_BLEND value)
{
	switch (value)
	{
	case D3D11_BLEND_ZERO: return MTL::BlendFactorZero;
	case D3D11_BLEND_ONE: return MTL::BlendFactorOne;
	case D3D11_BLEND_SRC_COLOR: return MTL::BlendFactorSourceColor;
	case D3D11_BLEND_INV_SRC_COLOR: return MTL::BlendFactorOneMinusSourceColor;
	case D3D11_BLEND_SRC_ALPHA: return MTL::BlendFactorSourceAlpha;
	case D3D11_BLEND_INV_SRC_ALPHA: return MTL::BlendFactorOneMinusSourceAlpha;
	case D3D11_BLEND_DEST_COLOR: return MTL::BlendFactorDestinationColor;
	case D3D11_BLEND_INV_DEST_COLOR: return MTL::BlendFactorOneMinusDestinationColor;
	case D3D11_BLEND_DEST_ALPHA: return MTL::BlendFactorDestinationAlpha;
	case D3D11_BLEND_INV_DEST_ALPHA: return MTL::BlendFactorOneMinusDestinationAlpha;
	case D3D11_BLEND_SRC_ALPHA_SAT: return MTL::BlendFactorSourceAlphaSaturated;
	case D3D11_BLEND_BLEND_FACTOR: return MTL::BlendFactorBlendColor;
	case D3D11_BLEND_INV_BLEND_FACTOR: return MTL::BlendFactorOneMinusBlendColor;
	default: return MTL::BlendFactorOne;
	}
}

MTL::BlendOperation BlendOperation(D3D11_BLEND_OP value)
{
	return value >= D3D11_BLEND_OP_ADD && value <= D3D11_BLEND_OP_MAX
		? static_cast<MTL::BlendOperation>(value - D3D11_BLEND_OP_ADD) : MTL::BlendOperationAdd;
}

MTL::CompareFunction Compare(D3D11_COMPARISON_FUNC value)
{
	return value >= D3D11_COMPARISON_NEVER && value <= D3D11_COMPARISON_ALWAYS
		? static_cast<MTL::CompareFunction>(value - D3D11_COMPARISON_NEVER) : MTL::CompareFunctionAlways;
}

MTL::StencilOperation StencilOperation(D3D11_STENCIL_OP value)
{
	return value >= D3D11_STENCIL_OP_KEEP && value <= D3D11_STENCIL_OP_DECR
		? static_cast<MTL::StencilOperation>(value - D3D11_STENCIL_OP_KEEP) : MTL::StencilOperationKeep;
}

MTL::ColorWriteMask WriteMask(uint8 mask)
{
	// D3D and Metal enumerate the RGBA bits in opposite order.
	return static_cast<MTL::ColorWriteMask>(((mask & 1) << 3) | ((mask & 2) << 1) | ((mask & 4) >> 1) | ((mask & 8) >> 3));
}

void SetStencil(MTL::StencilDescriptor& target, const D3D11_DEPTH_STENCILOP_DESC& source, uint8 readMask, uint8 writeMask)
{
	target.setStencilCompareFunction(Compare(source.StencilFunc));
	target.setStencilFailureOperation(StencilOperation(source.StencilFailOp));
	target.setDepthFailureOperation(StencilOperation(source.StencilDepthFailOp));
	target.setDepthStencilPassOperation(StencilOperation(source.StencilPassOp));
	target.setReadMask(readMask);
	target.setWriteMask(writeMask);
}
}

CDeviceGraphicsPSOPtr CDeviceObjectFactory::CreateGraphicsPSOImpl(const CDeviceGraphicsPSODesc& desc) const
{
	auto result = std::make_shared<NCryMetal::CGraphicsPSO>();
	result->Init(desc);
	return result;
}

CDeviceComputePSOPtr CDeviceObjectFactory::CreateComputePSOImpl(const CDeviceComputePSODesc& desc) const
{
	auto result = std::make_shared<NCryMetal::CComputePSO>();
	result->Init(desc);
	return result;
}

CDeviceResourceSetPtr CDeviceObjectFactory::CreateResourceSet(CDeviceResourceSet::EFlags flags) const
{
	return std::make_shared<NCryMetal::CResourceSet>(flags);
}

CDeviceResourceLayoutPtr CDeviceObjectFactory::CreateResourceLayoutImpl(const SDeviceResourceLayoutDesc& desc) const
{
	return std::make_shared<CDeviceResourceLayout>(desc.GetRequiredResourceBindings());
}

CDeviceInputLayout* CDeviceObjectFactory::CreateInputLayout(const SInputLayout& layout, const SShaderBlob* pShader)
{
	Spirv::CShaderReflection reflection;
	if (!pShader || !reflection.Read(pShader->m_pShaderData, pShader->m_nDataSize))
		return nullptr;

	D3D11_SHADER_DESC signature;
	reflection.GetDesc(&signature);
	auto* pResult = new CDeviceInputLayout();
	pResult->locations.reserve(layout.m_Declaration.size());
	for (const auto& element : layout.m_Declaration)
	{
		int location = -1;
		for (UINT i = 0; i < signature.InputParameters; ++i)
		{
			D3D11_SIGNATURE_PARAMETER_DESC input;
			reflection.GetInputParameterDesc(i, &input);
			if (input.SemanticIndex == element.SemanticIndex && !stricmp(input.SemanticName, element.SemanticName))
			{
				location = input.Register;
				break;
			}
		}
		pResult->locations.push_back(location);
	}
	return pResult;
}

namespace NCryMetal
{
bool CResourceSet::UpdateImpl(const CDeviceResourceSetDesc& desc, CDeviceResourceSetDesc::EDirtyFlags)
{
	std::vector<SResourceBinding> compiled;
	compiled.reserve(desc.GetResources().size());
	for (const auto& item : desc.GetResources())
	{
		const auto& point = item.first;
		const auto& resource = item.second;
		if (!resource.IsValid())
			return false;

		SResourceBinding binding;
		binding.stages = point.stages;
		binding.shaderRegister = point.slotNumber;
		using Slot = SResourceBindPoint::ESlotType;
		if (point.slotType == Slot::ConstantBuffer)
		{
			buffer_size_t offset, size;
			auto* pBuffer = resource.pConstantBuffer->GetD3D(&offset, &size);
			if (!pBuffer)
				return false;
			binding.buffer = pBuffer->buffer;
			binding.offset = offset;
		}
		else if (point.slotType == Slot::Sampler)
		{
			auto* pSampler = CDeviceObjectFactory::LookupSamplerState(resource.samplerState).second;
			if (!pSampler)
				return false;
			binding.shaderRegister += 256;
			binding.sampler = pSampler->sampler;
		}
		else
		{
			CDeviceResource* pObject = uint8(point.flags & SResourceBindPoint::EFlags::IsTexture)
				? static_cast<CDeviceResource*>(resource.pTexture->GetDevTexture())
				: static_cast<CDeviceResource*>(resource.pBuffer->GetDevBuffer());
			if (!pObject)
				return false;
			const bool bUav = point.slotType == Slot::UnorderedAccessView;
			auto* pView = bUav ? pObject->LookupUAV(resource.view) : pObject->LookupSRV(resource.view);
			if (!pView)
				return false;
			binding.shaderRegister += bUav ? 384 : 128;
			binding.texture = pView->texture;
			if (pView->resource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
			{
				binding.buffer = static_cast<CBuffer*>(pView->resource.get())->buffer;
				binding.offset = pView->offset;
			}
		}
		compiled.push_back(std::move(binding));
	}
	resources = std::move(compiled);
	return true;
}

CDeviceGraphicsPSO::EInitResult CGraphicsPSO::Init(const CDeviceGraphicsPSODesc& pso)
{
	pipeline.reset();
	depthStencil.reset();
	m_isValid = false;
	++m_updateCount;
	vertexSlots.clear();
	SDeviceObjectHelpers::THwShaderInfo shaders = {};
	const auto stages = SDeviceObjectHelpers::GetShaderInstanceInfo(shaders, pso.m_pShader, pso.m_technique,
		pso.m_ShaderFlags_RT, pso.m_ShaderFlags_MD, pso.m_ShaderFlags_MDV, nullptr, false);
	m_pHwShaderInstances.fill(nullptr);
	if (!(stages & EShaderStage_Vertex) || (stages & ~(EShaderStage_Vertex | EShaderStage_Pixel)) || !pso.m_pRenderPass)
		return EInitResult::Failure;
	for (uint32 stage = 0; stage < eHWSC_Num; ++stage)
		m_pHwShaderInstances[stage] = shaders[stage].pHwShaderInstance;

	auto* pVS = static_cast<CShader*>(shaders[eHWSC_Vertex].pDeviceShader);
	auto* pPS = static_cast<CShader*>(shaders[eHWSC_Pixel].pDeviceShader);
	if (!pVS)
		return EInitResult::Failure;
	pVertex = &pVS->variant;
	pPixel = pPS ? &pPS->variant : nullptr;
	switch (pso.m_PrimitiveType)
	{
	case eptPointList: topology = MTL::PrimitiveTypePoint; break;
	case eptLineList: topology = MTL::PrimitiveTypeLine; break;
	case eptLineStrip: topology = MTL::PrimitiveTypeLineStrip; break;
	case eptTriangleList: topology = MTL::PrimitiveTypeTriangle; break;
	case eptTriangleStrip: topology = MTL::PrimitiveTypeTriangleStrip; break;
	default: return EInitResult::ErrorShadersAndTopologyCombination;
	}

	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	auto desc = NS::TransferPtr(MTL::RenderPipelineDescriptor::alloc()->init());
	desc->setVertexFunction(pVertex->function.get());
	if (pPixel)
		desc->setFragmentFunction(pPixel->function.get());
	D3D11_RASTERIZER_DESC raster;
	D3D11_BLEND_DESC blend;
	D3D11_DEPTH_STENCIL_DESC depth;
	pso.FillDescs(raster, blend, depth);
	winding = raster.FrontCounterClockwise ? MTL::WindingCounterClockwise : MTL::WindingClockwise;
	depthClip = pso.m_bDepthClip ? MTL::DepthClipModeClip : MTL::DepthClipModeClamp;
	cullMode = raster.CullMode == D3D11_CULL_FRONT ? MTL::CullModeFront
		: (raster.CullMode == D3D11_CULL_BACK ? MTL::CullModeBack : MTL::CullModeNone);
	fillMode = raster.FillMode == D3D11_FILL_WIREFRAME ? MTL::TriangleFillModeLines : MTL::TriangleFillModeFill;
	depthBias = static_cast<float>(raster.DepthBias);
	slopeBias = raster.SlopeScaledDepthBias;
	biasClamp = raster.DepthBiasClamp;
	desc->setAlphaToCoverageEnabled(blend.AlphaToCoverageEnable != 0);

	const CDeviceObjectFactory::SInputLayoutPair* pInputLayout = nullptr;
	if (pso.m_VertexFormat != EDefaultInputLayouts::Empty && pso.m_VertexFormat != EDefaultInputLayouts::Unspecified)
	{
		auto* pInstance = static_cast<CHWShader_D3D::SHWSInstance*>(shaders[eHWSC_Vertex].pHwShaderInstance);
		const auto streamMask = pso.CombineVertexStreamMasks(pInstance->m_VStreamMask_Decl, pso.m_ObjectStreamMask);
		const auto* pPermutation = CDeviceObjectFactory::GetOrCreateInputLayout(&pInstance->m_Shader, streamMask, pso.m_VertexFormat);
		if (!pPermutation || !pPermutation->second)
			return EInitResult::Failure;
		pInputLayout = pPermutation;
		auto* pVertexDesc = MTL::VertexDescriptor::vertexDescriptor();
		const auto& layout = pPermutation->first;
		for (size_t stream = 0; stream < layout.m_Strides.size(); ++stream)
		{
			const uint32 streamSlot = layout.m_firstSlot + stream;
			const auto metalSlot = FirstVertexBufferIndex + vertexSlots.size();
			bool bUsed = false;
			for (size_t i = 0; i < layout.m_Declaration.size(); ++i)
			{
				const auto& element = layout.m_Declaration[i];
				const int location = pPermutation->second->locations[i];
				if (element.InputSlot != streamSlot || location < 0)
					continue;
				const auto format = VertexFormat(element.Format);
				if (format == MTL::VertexFormatInvalid || metalSlot >= 31)
					return EInitResult::Failure;
				auto* pAttribute = pVertexDesc->attributes()->object(location);
				pAttribute->setFormat(format);
				pAttribute->setOffset(element.AlignedByteOffset);
				pAttribute->setBufferIndex(metalSlot);
				auto* pLayout = pVertexDesc->layouts()->object(metalSlot);
				pLayout->setStride(layout.m_Strides[stream]);
				pLayout->setStepFunction(element.InputSlotClass == D3D11_INPUT_PER_INSTANCE_DATA
					? MTL::VertexStepFunctionPerInstance : MTL::VertexStepFunctionPerVertex);
				pLayout->setStepRate(element.InputSlotClass == D3D11_INPUT_PER_INSTANCE_DATA
					? std::max(1u, element.InstanceDataStepRate) : 1u);
				bUsed = true;
			}
			if (bUsed)
				vertexSlots.push_back(streamSlot);
		}
		desc->setVertexDescriptor(pVertexDesc);
	}

	const auto& pass = *pso.m_pRenderPass;
	desc->setRasterSampleCount(pass.m_SampleCount);
	for (size_t i = 0; i < pass.m_RenderTargetFormats.size(); ++i)
	{
		const auto format = pass.m_RenderTargetFormats[i];
		if (format == MTL::PixelFormatInvalid)
			continue;
		auto* pTarget = desc->colorAttachments()->object(i);
		pTarget->setPixelFormat(format);
		const auto& targetBlend = blend.RenderTarget[blend.IndependentBlendEnable ? i : 0];
		pTarget->setWriteMask(WriteMask(targetBlend.RenderTargetWriteMask));
		pTarget->setBlendingEnabled(targetBlend.BlendEnable != 0);
		if (targetBlend.BlendEnable)
		{
			pTarget->setRgbBlendOperation(BlendOperation(targetBlend.BlendOp));
			pTarget->setAlphaBlendOperation(BlendOperation(targetBlend.BlendOpAlpha));
			pTarget->setSourceRGBBlendFactor(Blend(targetBlend.SrcBlend));
			pTarget->setDestinationRGBBlendFactor(Blend(targetBlend.DestBlend));
			pTarget->setSourceAlphaBlendFactor(Blend(targetBlend.SrcBlendAlpha));
			pTarget->setDestinationAlphaBlendFactor(Blend(targetBlend.DestBlendAlpha));
		}
	}

	auto* pDevice = CDevice::GetInstance().GetMetalDevice();
	if (pass.m_DepthStencilFormat != MTL::PixelFormatInvalid)
	{
		const auto format = pass.m_DepthStencilFormat;
		desc->setDepthAttachmentPixelFormat(format);
		const bool bStencil = format == MTL::PixelFormatDepth32Float_Stencil8;
		if (bStencil)
			desc->setStencilAttachmentPixelFormat(format);
		auto state = NS::TransferPtr(MTL::DepthStencilDescriptor::alloc()->init());
		state->setDepthCompareFunction(depth.DepthEnable ? Compare(depth.DepthFunc) : MTL::CompareFunctionAlways);
		state->setDepthWriteEnabled(depth.DepthEnable && depth.DepthWriteMask != D3D11_DEPTH_WRITE_MASK_ZERO);
		if (bStencil && depth.StencilEnable)
		{
			auto front = NS::TransferPtr(MTL::StencilDescriptor::alloc()->init());
			auto back = NS::TransferPtr(MTL::StencilDescriptor::alloc()->init());
			SetStencil(*front.get(), depth.FrontFace, depth.StencilReadMask, depth.StencilWriteMask);
			SetStencil(*back.get(), depth.BackFace, depth.StencilReadMask, depth.StencilWriteMask);
			state->setFrontFaceStencil(front.get());
			state->setBackFaceStencil(back.get());
		}
		depthStencil = NS::TransferPtr(pDevice->newDepthStencilState(state.get()));
	}

	// Engine PSOs can point to different passes that use the same Metal attachment formats.
	const TGraphicsPipelineKey key{
		reinterpret_cast<uintptr_t>(desc->vertexFunction()), reinterpret_cast<uintptr_t>(desc->fragmentFunction()),
		reinterpret_cast<uintptr_t>(pInputLayout), pso.m_RenderState, blend.AlphaToCoverageEnable != 0,
		pass.m_RenderTargetFormats, pass.m_DepthStencilFormat, pass.m_SampleCount
	};
	{
		CryAutoLock<CryCriticalSection> lock(g_pipelineLock);
		const auto found = g_graphicsPipelines.find(key);
		if (found != g_graphicsPipelines.end())
			pipeline = found->second;
		else
		{
			NS::Error* pError = nullptr;
			pipeline = NS::TransferPtr(pDevice->newRenderPipelineState(desc.get(), &pError));
			if (pipeline)
				g_graphicsPipelines.emplace(key, pipeline);
			else
				CryLogAlways("Metal graphics pipeline %s/%s failed (depth format %u): %s",
					pVertex->entry.c_str(), pPixel ? pPixel->entry.c_str() : "",
					unsigned(desc->depthAttachmentPixelFormat()), pError ? pError->localizedDescription()->utf8String() : "unknown error");
		}
	}
#if defined(ENABLE_PROFILING_CODE)
	m_PrimitiveTypeForProfiling = pso.m_PrimitiveType;
#endif
	m_isValid = static_cast<bool>(pipeline);
	return m_isValid ? EInitResult::Success : EInitResult::Failure;
}

void ReleaseGraphicsPipelines()
{
	CryAutoLock<CryCriticalSection> lock(g_pipelineLock);
	g_graphicsPipelines.clear();
}

bool CComputePSO::Init(const CDeviceComputePSODesc& pso)
{
	pipeline.reset();
	m_isValid = false;
	++m_updateCount;
	SDeviceObjectHelpers::THwShaderInfo shaders = {};
	const auto stages = SDeviceObjectHelpers::GetShaderInstanceInfo(shaders, pso.m_pShader, pso.m_technique,
		pso.m_ShaderFlags_RT, pso.m_ShaderFlags_MD, MDV_NONE, nullptr, false);
	if (stages != EShaderStage_Compute || !shaders[eHWSC_Compute].pDeviceShader)
		return false;

	auto* pShader = static_cast<CShader*>(shaders[eHWSC_Compute].pDeviceShader);
	pCompute = &pShader->variant;
	m_pHwShaderInstance = shaders[eHWSC_Compute].pHwShaderInstance;
	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	NS::Error* pError = nullptr;
	pipeline = NS::TransferPtr(CDevice::GetInstance().GetMetalDevice()->newComputePipelineState(pCompute->function.get(), &pError));
	if (!pipeline)
		CryLogAlways("Metal compute pipeline %s failed: %s", pCompute->entry.c_str(), pError ? pError->localizedDescription()->utf8String() : "unknown error");
	m_isValid = static_cast<bool>(pipeline);
	return m_isValid;
}
}
