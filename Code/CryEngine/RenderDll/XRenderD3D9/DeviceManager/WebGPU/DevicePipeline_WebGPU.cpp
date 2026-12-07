// Copyright 2016-2021 Crytek GmbH / Crytek Group. All rights reserved.
#include "StdAfx.h"
#include "DevicePipeline_WebGPU.h"

#include <deque>
#include <string>
#include <string_view>

namespace
{
wgpu::VertexFormat VertexFormat(DXGI_FORMAT fmt)
{
	using T = wgpu::VertexFormat;
	switch (fmt)
	{
	case DXGI_FORMAT_R32_FLOAT: return T::Float32;
	case DXGI_FORMAT_R32G32_FLOAT: return T::Float32x2;
	case DXGI_FORMAT_R32G32B32_FLOAT: return T::Float32x3;
	case DXGI_FORMAT_R32G32B32A32_FLOAT: return T::Float32x4;
	case DXGI_FORMAT_R16G16_FLOAT: return T::Float16x2;
	case DXGI_FORMAT_R16G16B16A16_FLOAT: return T::Float16x4;
	case DXGI_FORMAT_R8G8B8A8_UNORM: return T::Unorm8x4;
	case DXGI_FORMAT_R8G8B8A8_SNORM: return T::Snorm8x4;
	case DXGI_FORMAT_R8G8B8A8_UINT: return T::Uint8x4;
	case DXGI_FORMAT_R8G8B8A8_SINT: return T::Sint8x4;
	case DXGI_FORMAT_R16G16_UNORM: return T::Unorm16x2;
	case DXGI_FORMAT_R16G16_SNORM: return T::Snorm16x2;
	case DXGI_FORMAT_R16G16B16A16_SNORM: return T::Snorm16x4;
	case DXGI_FORMAT_R16G16B16A16_UNORM: return T::Unorm16x4;
	case DXGI_FORMAT_R16G16B16A16_SINT: return T::Sint16x4;
	case DXGI_FORMAT_R16G16B16A16_UINT: return T::Uint16x4;
	case DXGI_FORMAT_R32_UINT: return T::Uint32;
	case DXGI_FORMAT_R32G32_UINT: return T::Uint32x2;
	case DXGI_FORMAT_R32G32B32A32_UINT: return T::Uint32x4;
	default: return static_cast<T>(0);
	}
}

wgpu::PrimitiveTopology Topology(ERenderPrimitiveType primitive)
{
	switch (primitive)
	{
	case eptPointList: return wgpu::PrimitiveTopology::PointList;
	case eptLineList: return wgpu::PrimitiveTopology::LineList;
	case eptLineStrip: return wgpu::PrimitiveTopology::LineStrip;
	case eptTriangleList: return wgpu::PrimitiveTopology::TriangleList;
	case eptTriangleStrip: return wgpu::PrimitiveTopology::TriangleStrip;
	default: return wgpu::PrimitiveTopology::Undefined;
	}
}

wgpu::CompareFunction Compare(D3D11_COMPARISON_FUNC value)
{
	using T = wgpu::CompareFunction;
	static constexpr T functions[] = { T::Undefined, T::Never, T::Less, T::Equal, T::LessEqual, T::Greater, T::NotEqual, T::GreaterEqual, T::Always };
	return functions[value];
}

wgpu::StencilFaceState Stencil(const D3D11_DEPTH_STENCILOP_DESC& desc)
{
	using T = wgpu::StencilOperation;
	static constexpr T ops[] = {T::Undefined, T::Keep, T::Zero, T::Replace, T::IncrementClamp, T::DecrementClamp, T::Invert, T::IncrementWrap, T::DecrementWrap};
	wgpu::StencilFaceState out{};
	out.compare = Compare(desc.StencilFunc);
	out.failOp = ops[desc.StencilFailOp];
	out.depthFailOp = ops[desc.StencilDepthFailOp];
	out.passOp = ops[desc.StencilPassOp];
	return out;
}

wgpu::BlendFactor Blend(D3D11_BLEND value)
{
	using T = wgpu::BlendFactor;
	switch (value)
	{
	case D3D11_BLEND_ZERO: return T::Zero;
	case D3D11_BLEND_ONE: return T::One;
	case D3D11_BLEND_SRC_COLOR: return T::Src;
	case D3D11_BLEND_INV_SRC_COLOR: return T::OneMinusSrc;
	case D3D11_BLEND_SRC_ALPHA: return T::SrcAlpha;
	case D3D11_BLEND_INV_SRC_ALPHA: return T::OneMinusSrcAlpha;
	case D3D11_BLEND_DEST_COLOR: return T::Dst;
	case D3D11_BLEND_INV_DEST_COLOR: return T::OneMinusDst;
	case D3D11_BLEND_DEST_ALPHA: return T::DstAlpha;
	case D3D11_BLEND_INV_DEST_ALPHA: return T::OneMinusDstAlpha;
	case D3D11_BLEND_SRC_ALPHA_SAT: return T::SrcAlphaSaturated;
	case D3D11_BLEND_BLEND_FACTOR: return T::Constant;
	case D3D11_BLEND_INV_BLEND_FACTOR: return T::OneMinusConstant;
	default: return T::Undefined;
	}
}

wgpu::BlendComponent BlendComponent(D3D11_BLEND_OP op, D3D11_BLEND src, D3D11_BLEND dst)
{
	using T = wgpu::BlendOperation;
	static constexpr T ops[] = {T::Undefined, T::Add, T::Subtract, T::ReverseSubtract, T::Min, T::Max};
	wgpu::BlendComponent c;
	c.operation = ops[op];
	const bool minMax = c.operation == T::Min || c.operation == T::Max;
	c.srcFactor = minMax ? wgpu::BlendFactor::One : Blend(src);
	c.dstFactor = minMax ? wgpu::BlendFactor::One : Blend(dst);
	return c;
}
}

CDeviceGraphicsPSOPtr CDeviceObjectFactory::CreateGraphicsPSOImpl(const CDeviceGraphicsPSODesc& desc) const
{
	auto p = std::make_shared<WebGPU::CGraphicsPSO>();
	p->Init(desc);
	return p;
}

CDeviceComputePSOPtr CDeviceObjectFactory::CreateComputePSOImpl(const CDeviceComputePSODesc& desc) const
{
	auto p = std::make_shared<WebGPU::CComputePSO>();
	p->Init(desc);
	return p;
}

CDeviceResourceSetPtr CDeviceObjectFactory::CreateResourceSet(CDeviceResourceSet::EFlags flags) const
{
	return std::make_shared<WebGPU::CResourceSet>(flags);
}

CDeviceResourceLayoutPtr CDeviceObjectFactory::CreateResourceLayoutImpl(const SDeviceResourceLayoutDesc& desc) const
{
	return std::make_shared<CDeviceResourceLayout>(desc.GetRequiredResourceBindings());
}

CDeviceInputLayout* CDeviceObjectFactory::CreateInputLayout(const SInputLayout& layout, const SShaderBlob* shader)
{
	Spirv::CShaderReflection reflection;
	if (!reflection.Read(shader->m_pShaderData, shader->m_nDataSize)) return nullptr;
	D3D11_SHADER_DESC signature;
	reflection.GetDesc(&signature);
	auto* result = new CDeviceInputLayout();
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
		result->locations.push_back(location);
	}
	return result;
}

namespace WebGPU
{
bool CResourceSet::UpdateImpl(const CDeviceResourceSetDesc& desc, CDeviceResourceSetDesc::EDirtyFlags)
{
	std::vector<SBoundResource> compiled;
	compiled.reserve(desc.GetResources().size());
	for (const auto& it : desc.GetResources())
	{
		const auto& point = it.first;
		const auto& resource = it.second;
		if (!resource.IsValid()) return false;
		SBoundResource binding;
		binding.stages = point.stages;
		auto& entry = binding.entry;
		entry.binding = point.slotNumber;
		using Slot = SResourceBindPoint::ESlotType;
		if (point.slotType == Slot::ConstantBuffer)
		{
			buffer_size_t offset, size;
			auto* buffer = resource.pConstantBuffer->GetD3D(&offset, &size);
			if (!buffer) return false;
			entry.buffer = buffer->buffer;
			entry.offset = offset;
			entry.size = size;
		}
		else if (point.slotType == Slot::Sampler)
		{
			auto* sampler = CDeviceObjectFactory::LookupSamplerState(resource.samplerState).second;
			if (!sampler) return false;
			entry.binding += 256;
			entry.sampler = sampler->sampler;
		}
		else
		{
			CDeviceResource* object = uint8(point.flags & SResourceBindPoint::EFlags::IsTexture)
				? static_cast<CDeviceResource*>(resource.pTexture->GetDevTexture())
				: static_cast<CDeviceResource*>(resource.pBuffer->GetDevBuffer());
			if (!object) return false;
			const bool uav = point.slotType == Slot::UnorderedAccessView;
			auto* view = uav ? object->LookupUAV(resource.view) : object->LookupSRV(resource.view);
			if (!view) return false;
			entry.binding += uav ? 384 : 128;
			if (view->textureView)
				entry.textureView = view->textureView;
			else
			{
				entry.buffer = static_cast<CBuffer*>(view->resource.get())->buffer;
				entry.offset = view->offset;
				entry.size = view->size;
			}
		}
		compiled.push_back(std::move(binding));
	}
	resources.swap(compiled);
	return true;
}

struct CGraphicsPSO::SPipelineState
{
	wgpu::RenderPipelineDescriptor desc{};
	wgpu::FragmentState fragment{};
	wgpu::DepthStencilState depth{};
	std::array<wgpu::ColorTargetState, CDeviceRenderPassDesc::MaxRendertargetCount> targets{};
	std::array<wgpu::BlendState, CDeviceRenderPassDesc::MaxRendertargetCount> blends{};
	std::vector<std::vector<wgpu::VertexAttribute>> attributes;
	std::vector<wgpu::VertexBufferLayout> buffers;
	bool dynamicDepthBias = false;
};

struct SPreparedRenderPipeline
{
	// Keep the module handles used in cache keys alive.
	wgpu::ShaderModule vertex;
	wgpu::ShaderModule fragment;
	wgpu::RenderPipeline pipeline;
	wgpu::Future future{};
	bool complete = false;

	const wgpu::RenderPipeline& Get() const
	{
		if (!complete)
			CDevice::GetInstance().WaitForCompletion(future, complete);
		return pipeline;
	}
};

namespace
{
struct SRenderPipelineKey
{
	std::string vertexEntry;
	std::string fragmentEntry;
	std::vector<uint64> state;

	bool operator<(const SRenderPipelineKey& other) const
	{
		return std::tie(vertexEntry, fragmentEntry, state) < std::tie(other.vertexEntry, other.fragmentEntry, other.state);
	}
};

// CGraphicsPSO uses an automatic layout without specialization constants or descriptor extensions.
SRenderPipelineKey MakeRenderPipelineKey(const wgpu::RenderPipelineDescriptor& desc)
{
	SRenderPipelineKey key;
	key.vertexEntry.assign(std::string_view(desc.vertex.entryPoint));
	key.state.reserve(64);
	const auto append = [&](auto... values)
	{
		(key.state.push_back(static_cast<uint64>(values)), ...);
	};
	const auto floatBits = [](float value)
	{
		uint32 bits;
		std::memcpy(&bits, &value, sizeof(bits));
		return bits;
	};

	const auto& primitive = desc.primitive;
	append(primitive.topology, primitive.stripIndexFormat, primitive.frontFace, primitive.cullMode, primitive.unclippedDepth,
		desc.multisample.count, desc.multisample.mask, desc.multisample.alphaToCoverageEnabled);
	append(reinterpret_cast<uintptr_t>(desc.vertex.module.Get()), desc.vertex.bufferCount);
	for (size_t i = 0; i < desc.vertex.bufferCount; ++i)
	{
		const auto& buffer = desc.vertex.buffers[i];
		append(buffer.arrayStride, buffer.stepMode, buffer.attributeCount);
		for (size_t a = 0; a < buffer.attributeCount; ++a)
		{
			const auto& attribute = buffer.attributes[a];
			append(attribute.format, attribute.offset, attribute.shaderLocation);
		}
	}
	append(desc.depthStencil != nullptr);
	if (const auto* depth = desc.depthStencil)
	{
		append(depth->format, depth->depthWriteEnabled, depth->depthCompare, depth->stencilReadMask, depth->stencilWriteMask,
			depth->depthBias, floatBits(depth->depthBiasSlopeScale), floatBits(depth->depthBiasClamp));
		for (const auto* face : { &depth->stencilFront, &depth->stencilBack })
			append(face->compare, face->failOp, face->depthFailOp, face->passOp);
	}
	append(desc.fragment != nullptr);
	if (const auto* fragment = desc.fragment)
	{
		key.fragmentEntry.assign(std::string_view(fragment->entryPoint));
		append(reinterpret_cast<uintptr_t>(fragment->module.Get()), fragment->targetCount);
		for (size_t i = 0; i < fragment->targetCount; ++i)
		{
			const auto& target = fragment->targets[i];
			append(target.format, target.writeMask, target.blend != nullptr);
			if (target.blend)
			{
				for (const auto* component : { &target.blend->color, &target.blend->alpha })
					append(component->operation, component->srcFactor, component->dstFactor);
			}
		}
	}
	return key;
}

std::shared_ptr<SPreparedRenderPipeline> PrepareRenderPipeline(const wgpu::RenderPipelineDescriptor& desc)
{
	using Cache = std::map<SRenderPipelineKey, std::shared_ptr<SPreparedRenderPipeline>>;
	static Cache cache;
	static std::deque<Cache::iterator> order;
	static uint32 generation = 0;
	auto& device = CDevice::GetInstance();
	if (generation != device.GetGeneration())
	{
		order.clear();
		cache.clear();
		generation = device.GetGeneration();
	}

	constexpr size_t maxPipelines = 1024;
	auto key = MakeRenderPipelineKey(desc);
	auto found = cache.find(key);
	if (found != cache.end() && (!found->second->complete || found->second->pipeline))
		return found->second;

	auto prepared = std::make_shared<SPreparedRenderPipeline>();
	prepared->vertex = desc.vertex.module;
	if (desc.fragment)
		prepared->fragment = desc.fragment->module;
	const std::string label{std::string_view(desc.label)};
	prepared->future = device.GetDevice().CreateRenderPipelineAsync(&desc, wgpu::CallbackMode::AllowSpontaneous,
		[prepared, label](wgpu::CreatePipelineAsyncStatus status, wgpu::RenderPipeline pipeline, wgpu::StringView message)
		{
			if (status == wgpu::CreatePipelineAsyncStatus::Success)
				prepared->pipeline = std::move(pipeline);
			else
			{
				const std::string_view reason(message);
				std::fprintf(stderr, "WebGPU pipeline %s: %.*s\n", label.c_str(), int(reason.size()), reason.empty() ? "" : reason.data());
			}
			prepared->complete = true;
		});

	if (found == cache.end())
	{
		if (cache.size() == maxPipelines)
		{
			cache.erase(order.front());
			order.pop_front();
		}
		order.push_back(cache.emplace(std::move(key), prepared).first);
	}
	else
	{
		found->second = prepared;
	}
	return prepared;
}
}

CGraphicsPSO::CGraphicsPSO() = default;
CGraphicsPSO::~CGraphicsPSO() = default;

bool CGraphicsPSO::IsValid() const
{
	return m_pipeline && (!m_pipeline->complete || m_pipeline->pipeline);
}

wgpu::RenderPipeline CGraphicsPSO::GetPipeline(float bias, float slope, float clamp, wgpu::IndexFormat format) const
{
	if (!m_pipeline) return {};
	if (!m_variantState) return m_pipeline->Get();
	const int32 depthBias = m_variantState->dynamicDepthBias ? int32(bias) : 0;
	if (!m_variantState->dynamicDepthBias) slope = clamp = 0;
	const bool strip = m_variantState->desc.primitive.stripIndexFormat != wgpu::IndexFormat::Undefined;
	if (!strip)
		format = wgpu::IndexFormat::Uint16;
	if (depthBias == 0 && slope == 0 && clamp == 0 && format == wgpu::IndexFormat::Uint16) return m_pipeline->Get();
	const auto key = std::make_tuple(depthBias, slope, clamp, format);
	auto it = m_variants.find(key);
	if (it != m_variants.end()) return it->second->Get();
	auto desc = m_variantState->desc;
	auto depth = m_variantState->depth;
	if (m_variantState->dynamicDepthBias && desc.depthStencil)
	{
		depth.depthBias = depthBias;
		depth.depthBiasSlopeScale = slope;
		depth.depthBiasClamp = clamp;
		desc.depthStencil = &depth;
	}
	if (strip)
		desc.primitive.stripIndexFormat = format;
	return m_variants.emplace(key, PrepareRenderPipeline(desc)).first->second->Get();
}

CDeviceGraphicsPSO::EInitResult CGraphicsPSO::Init(const CDeviceGraphicsPSODesc& pso)
{
	m_pipeline.reset();
	m_variants.clear();
	m_variantState.reset();
	SPipelineState local;
	if (pso.m_bDynamicDepthBias || pso.m_PrimitiveType == eptTriangleStrip || pso.m_PrimitiveType == eptLineStrip)
		m_variantState.reset(new SPipelineState());
	auto& state = m_variantState ? *m_variantState : local;
	state.dynamicDepthBias = pso.m_bDynamicDepthBias;
	m_isValid = false;
	++m_updateCount;
	vertexSlots.clear();
	SDeviceObjectHelpers::THwShaderInfo shaders = {};
	const auto stages = SDeviceObjectHelpers::GetShaderInstanceInfo(shaders, pso.m_pShader, pso.m_technique,
		pso.m_ShaderFlags_RT, pso.m_ShaderFlags_MD, pso.m_ShaderFlags_MDV, nullptr, false);
	m_pHwShaderInstances.fill(nullptr);
	if (!(stages & EShaderStage_Vertex) || (stages & ~(EShaderStage_Vertex | EShaderStage_Pixel)) || !pso.m_pRenderPass)
		return EInitResult::Failure;
	for (auto stage : {eHWSC_Vertex, eHWSC_Pixel})
		m_pHwShaderInstances[stage] = shaders[stage].pHwShaderInstance;
	auto* vertex = static_cast<CShader*>(shaders[eHWSC_Vertex].pDeviceShader);
	auto* pixel = static_cast<CShader*>(shaders[eHWSC_Pixel].pDeviceShader);
	if (!vertex) return EInitResult::Failure;
	vs = &vertex->variant;
	ps = pixel ? &pixel->variant : nullptr;
	auto& desc = state.desc;
	desc.label = ps ? ps->entry.c_str() : vs->entry.c_str();
	desc.vertex.module = vs->shader;
	desc.vertex.entryPoint = vs->entry.c_str();
	desc.primitive.topology = Topology(pso.m_PrimitiveType);
	if (desc.primitive.topology == wgpu::PrimitiveTopology::Undefined)
		return EInitResult::ErrorShadersAndTopologyCombination;
	if (pso.m_PrimitiveType == eptTriangleStrip || pso.m_PrimitiveType == eptLineStrip)
		desc.primitive.stripIndexFormat = wgpu::IndexFormat::Uint16;
	D3D11_RASTERIZER_DESC raster;
	D3D11_BLEND_DESC blend;
	D3D11_DEPTH_STENCIL_DESC depth;
	pso.FillDescs(raster, blend, depth);
	desc.primitive.frontFace = raster.FrontCounterClockwise ? wgpu::FrontFace::CCW : wgpu::FrontFace::CW;
	desc.primitive.cullMode = raster.CullMode == D3D11_CULL_NONE ? wgpu::CullMode::None :
		(raster.CullMode == D3D11_CULL_FRONT ? wgpu::CullMode::Front : wgpu::CullMode::Back);

	auto& attributes = state.attributes;
	auto& buffers = state.buffers;
	if (pso.m_VertexFormat != EDefaultInputLayouts::Empty && pso.m_VertexFormat != EDefaultInputLayouts::Unspecified)
	{
		auto* inst = static_cast<CHWShader_D3D::SHWSInstance*>(shaders[eHWSC_Vertex].pHwShaderInstance);
		const auto streamMask = pso.CombineVertexStreamMasks(inst->m_VStreamMask_Decl, pso.m_ObjectStreamMask);
		const auto* permutation = CDeviceObjectFactory::GetOrCreateInputLayout(&inst->m_Shader, streamMask, pso.m_VertexFormat);
		if (!permutation || !permutation->second) return EInitResult::Failure;
		const auto& layout = permutation->first;
		for (size_t s = 0; s < layout.m_Strides.size(); ++s)
		{
			std::vector<wgpu::VertexAttribute> slot;
			wgpu::VertexBufferLayout buffer{};
			for (size_t i = 0; i < layout.m_Declaration.size(); ++i)
			{
				const auto& element = layout.m_Declaration[i];
				const int location = permutation->second->locations[i];
				if (element.InputSlot != layout.m_firstSlot + s || location < 0) continue;
				wgpu::VertexAttribute attr{};
				attr.shaderLocation = location;
				attr.offset = element.AlignedByteOffset;
				attr.format = VertexFormat(element.Format);
				if (attr.format == static_cast<wgpu::VertexFormat>(0)) return EInitResult::Failure;
				slot.push_back(attr);
				buffer.stepMode = element.InputSlotClass == D3D11_INPUT_PER_INSTANCE_DATA ? wgpu::VertexStepMode::Instance : wgpu::VertexStepMode::Vertex;
			}
			if (slot.empty()) continue;
			attributes.push_back(std::move(slot));
			buffer.attributeCount = attributes.back().size();
			buffer.attributes = attributes.back().data();
			buffer.arrayStride = layout.m_Strides[s];
			buffers.push_back(buffer);
			vertexSlots.push_back(layout.m_firstSlot + s);
		}
	}
	desc.vertex.bufferCount = buffers.size();
	desc.vertex.buffers = buffers.data();
	auto& pass = *pso.m_pRenderPass;
	if (!pass.m_pDepthStencilView && (!ps || !pass.m_RenderTargetCount))
		return EInitResult::Failure;
	auto& targets = state.targets;
	auto& blends = state.blends;
	auto& fs = state.fragment;
	if (ps)
	{
		fs.module = ps->shader;
		fs.entryPoint = ps->entry.c_str();
		fs.targetCount = pass.m_RenderTargetCount;
		fs.targets = targets.data();
		desc.fragment = &fs;
		for (int i = 0; i < pass.m_RenderTargetCount; ++i)
		{
			auto* view = pass.m_RenderTargetViews[i];
			if (!view) continue;
			auto& target = targets[i];
			target.format = view->format;
			const auto& rt = blend.RenderTarget[blend.IndependentBlendEnable ? i : 0];
			target.writeMask = static_cast<wgpu::ColorWriteMask>(rt.RenderTargetWriteMask);
			if (rt.BlendEnable)
			{
				blends[i].color = BlendComponent(rt.BlendOp, rt.SrcBlend, rt.DestBlend);
				blends[i].alpha = BlendComponent(rt.BlendOpAlpha, rt.SrcBlendAlpha, rt.DestBlendAlpha);
				target.blend = &blends[i];
			}
			desc.multisample.count = static_cast<CTexture*>(view->resource.get())->texture.GetSampleCount();
		}
	}
	auto& ds = state.depth;
	if (auto* view = pass.m_pDepthStencilView)
	{
		ds.format = view->format;
		ds.depthWriteEnabled = depth.DepthEnable && depth.DepthWriteMask != D3D11_DEPTH_WRITE_MASK_ZERO;
		ds.depthCompare = depth.DepthEnable ? Compare(depth.DepthFunc) : wgpu::CompareFunction::Always;
		ds.depthBias = pso.m_bDynamicDepthBias ? 0 : raster.DepthBias;
		ds.depthBiasSlopeScale = pso.m_bDynamicDepthBias ? 0 : raster.SlopeScaledDepthBias;
		ds.depthBiasClamp = pso.m_bDynamicDepthBias ? 0 : raster.DepthBiasClamp;
		if (depth.StencilEnable)
		{
			ds.stencilFront = Stencil(depth.FrontFace);
			ds.stencilBack = Stencil(depth.BackFace);
			ds.stencilReadMask = depth.StencilReadMask;
			ds.stencilWriteMask = depth.StencilWriteMask;
		}
		desc.depthStencil = &ds;
		desc.multisample.count = static_cast<CTexture*>(view->resource.get())->texture.GetSampleCount();
	}
	// Start compiling during render object preparation. Draws wait for the exact pipeline they use.
	m_pipeline = PrepareRenderPipeline(desc);
#if defined(ENABLE_PROFILING_CODE)
	m_PrimitiveTypeForProfiling = pso.m_PrimitiveType;
#endif
	return IsValid() ? EInitResult::Success : EInitResult::Failure;
}

bool CComputePSO::Init(const CDeviceComputePSODesc& pso)
{
	pipeline = nullptr;
	m_isValid = false;
	++m_updateCount;
	SDeviceObjectHelpers::THwShaderInfo shaders = {};
	const auto stages = SDeviceObjectHelpers::GetShaderInstanceInfo(shaders, pso.m_pShader, pso.m_technique,
		pso.m_ShaderFlags_RT, pso.m_ShaderFlags_MD, MDV_NONE, nullptr, false);
	if (stages != EShaderStage_Compute || !shaders[eHWSC_Compute].pDeviceShader) return false;
	auto* shader = static_cast<CShader*>(shaders[eHWSC_Compute].pDeviceShader);
	cs = &shader->variant;
	m_pHwShaderInstance = shaders[eHWSC_Compute].pHwShaderInstance;
	wgpu::ComputePipelineDescriptor desc{};
	desc.label = cs->entry.c_str();
	desc.compute.module = cs->shader;
	desc.compute.entryPoint = cs->entry.c_str();
	pipeline = CDevice::GetInstance().CreatePipeline(desc);
	return m_isValid = bool(pipeline);
}
}
