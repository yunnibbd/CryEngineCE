// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include "StdAfx.h"
#include "DeviceTexture_Metal.h"

namespace
{
enum class EComponent : uint8 { Float, Signed, Unsigned };

EComponent GetComponentType(MTL::PixelFormat format)
{
	switch (format)
	{
	case MTL::PixelFormatR8Sint: case MTL::PixelFormatRG8Sint: case MTL::PixelFormatRGBA8Sint:
	case MTL::PixelFormatR16Sint: case MTL::PixelFormatRG16Sint: case MTL::PixelFormatRGBA16Sint:
	case MTL::PixelFormatR32Sint: case MTL::PixelFormatRG32Sint: case MTL::PixelFormatRGBA32Sint:
		return EComponent::Signed;
	case MTL::PixelFormatR8Uint: case MTL::PixelFormatRG8Uint: case MTL::PixelFormatRGBA8Uint:
	case MTL::PixelFormatR16Uint: case MTL::PixelFormatRG16Uint: case MTL::PixelFormatRGBA16Uint:
	case MTL::PixelFormatR32Uint: case MTL::PixelFormatRG32Uint: case MTL::PixelFormatRGBA32Uint:
	case MTL::PixelFormatRGB10A2Uint:
		return EComponent::Unsigned;
	default:
		return EComponent::Float;
	}
}

const char* GetScalarType(EComponent component)
{
	switch (component)
	{
	case EComponent::Signed: return "int";
	case EComponent::Unsigned: return "uint";
	default: return "float";
	}
}

NS::SharedPtr<MTL::Library> CompileClearShader(const std::string& source)
{
	auto* pDevice = NCryMetal::CDevice::GetInstance().GetMetalDevice();
	NS::Error* pError = nullptr;
	auto library = NS::TransferPtr(pDevice->newLibrary(NS::String::string(source.c_str(), NS::UTF8StringEncoding), nullptr, &pError));
	if (!library && pError)
		CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_ERROR, "Metal clear shader: %s", pError->localizedDescription()->utf8String());
	return library;
}

MTL::RenderPipelineState* GetClearPipeline(MTL::PixelFormat format, uint32 samples, bool color)
{
	using Key = std::tuple<MTL::PixelFormat, uint32, bool>;
	static std::map<Key, NS::SharedPtr<MTL::RenderPipelineState>> pipelines;
	static CryCriticalSection lock;
	CryAutoLock<CryCriticalSection> guard(lock);
	const Key key{ format, samples, color };
	auto it = pipelines.find(key);
	if (it != pipelines.end())
		return it->second.get();

	const std::string type = GetScalarType(GetComponentType(format));
	auto library = CompileClearShader(
		"#include <metal_stdlib>\nusing namespace metal;\n"
		"vertex float4 ClearVertex(uint id [[vertex_id]], constant float& depth [[buffer(0)]]) {\n"
		"  return float4(id == 1 ? 3.f : -1.f, id == 2 ? 3.f : -1.f, depth, 1.f);\n"
		"}\nfragment " + type + "4 ClearColor(constant float4& color [[buffer(0)]]) { return " + type + "4(color); }");
	if (!library)
		return nullptr;

	auto vertex = NS::TransferPtr(library->newFunction(NS::String::string("ClearVertex", NS::UTF8StringEncoding)));
	auto fragment = NS::TransferPtr(library->newFunction(NS::String::string("ClearColor", NS::UTF8StringEncoding)));
	auto desc = NS::TransferPtr(MTL::RenderPipelineDescriptor::alloc()->init());
	desc->setVertexFunction(vertex.get());
	desc->setRasterSampleCount(samples);
	if (color)
	{
		desc->setFragmentFunction(fragment.get());
		desc->colorAttachments()->object(0)->setPixelFormat(format);
	}
	else
	{
		desc->setDepthAttachmentPixelFormat(format);
		if (format == MTL::PixelFormatDepth32Float_Stencil8)
			desc->setStencilAttachmentPixelFormat(format);
	}
	NS::Error* pError = nullptr;
	auto pipeline = NS::TransferPtr(NCryMetal::CDevice::GetInstance().GetMetalDevice()->newRenderPipelineState(desc.get(), &pError));
	if (!pipeline && pError)
		CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_ERROR, "Metal clear pipeline: %s", pError->localizedDescription()->utf8String());
	return pipelines.emplace(key, std::move(pipeline)).first->second.get();
}

MTL::DepthStencilState* GetClearDepthStencil(int flags)
{
	static std::array<NS::SharedPtr<MTL::DepthStencilState>, 4> states;
	static CryCriticalSection lock;
	CryAutoLock<CryCriticalSection> guard(lock);
	auto& state = states[flags & 3];
	if (!state)
	{
		auto desc = NS::TransferPtr(MTL::DepthStencilDescriptor::alloc()->init());
		desc->setDepthCompareFunction(MTL::CompareFunctionAlways);
		desc->setDepthWriteEnabled((flags & D3D11_CLEAR_DEPTH) != 0);
		if (flags & D3D11_CLEAR_STENCIL)
		{
			auto stencil = NS::TransferPtr(MTL::StencilDescriptor::alloc()->init());
			stencil->setStencilCompareFunction(MTL::CompareFunctionAlways);
			stencil->setDepthStencilPassOperation(MTL::StencilOperationReplace);
			stencil->setWriteMask(0xff);
			desc->setFrontFaceStencil(stencil.get());
			desc->setBackFaceStencil(stencil.get());
		}
		state = NS::TransferPtr(NCryMetal::CDevice::GetInstance().GetMetalDevice()->newDepthStencilState(desc.get()));
	}
	return state.get();
}

MTL::ScissorRect ClipRect(const D3D11_RECT& rect, int width, int height)
{
	const int x = clamp_tpl<int>(rect.left, 0, width);
	const int y = clamp_tpl<int>(rect.top, 0, height);
	const int right = clamp_tpl<int>(rect.right, x, width);
	const int bottom = clamp_tpl<int>(rect.bottom, y, height);
	return { NS::UInteger(x), NS::UInteger(y), NS::UInteger(right - x), NS::UInteger(bottom - y) };
}
}

void CDeviceCommandListImpl::ClearAttachment(NCryMetal::CResourceView* pView, const float* pColor, int flags, float depth,
                                             uint8 stencil, uint32 count, const D3D11_RECT* pRects)
{
	if (!pView || !pView->texture || (!pColor && !flags))
		return;

	EndPass();
	auto* pCommand = GetCommandBuffer();
	if (!pCommand)
		return;
	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	auto* pTexture = pView->texture.get();
	const auto format = pTexture->pixelFormat();
	const bool volume = pTexture->textureType() == MTL::TextureType3D;
	const uint32 layers = volume ? pTexture->depth() : NCryMetal::GetTextureSlices(*pTexture);
	for (uint32 layer = 0; layer < layers; ++layer)
	{
		auto* pDesc = MTL::RenderPassDescriptor::renderPassDescriptor();
		if (pColor)
		{
			auto* pAttachment = pDesc->colorAttachments()->object(0);
			pAttachment->setTexture(pTexture);
			if (volume)
				pAttachment->setDepthPlane(layer);
			else
				pAttachment->setSlice(layer);
			pAttachment->setLoadAction(count ? MTL::LoadActionLoad : MTL::LoadActionClear);
			pAttachment->setStoreAction(MTL::StoreActionStore);
			pAttachment->setClearColor(MTL::ClearColor(pColor[0], pColor[1], pColor[2], pColor[3]));
		}
		else
		{
			auto* pDepth = pDesc->depthAttachment();
			pDepth->setTexture(pTexture);
			pDepth->setSlice(layer);
			pDepth->setLoadAction(!count && (flags & D3D11_CLEAR_DEPTH) ? MTL::LoadActionClear : MTL::LoadActionLoad);
			pDepth->setStoreAction(MTL::StoreActionStore);
			pDepth->setClearDepth(depth);
			if (format == MTL::PixelFormatDepth32Float_Stencil8)
			{
				auto* pStencil = pDesc->stencilAttachment();
				pStencil->setTexture(pTexture);
				pStencil->setSlice(layer);
				pStencil->setLoadAction(!count && (flags & D3D11_CLEAR_STENCIL) ? MTL::LoadActionClear : MTL::LoadActionLoad);
				pStencil->setStoreAction(MTL::StoreActionStore);
				pStencil->setClearStencil(stencil);
			}
		}

		auto* pEncoder = pCommand->renderCommandEncoder(pDesc);
		if (!pEncoder)
			continue;
		if (count)
		{
			if (auto* pPipeline = GetClearPipeline(format, pTexture->sampleCount(), pColor != nullptr))
			{
				pEncoder->setRenderPipelineState(pPipeline);
				if (pColor)
					pEncoder->setFragmentBytes(pColor, sizeof(float) * 4, 0);
				else
				{
					pEncoder->setDepthStencilState(GetClearDepthStencil(flags));
					pEncoder->setStencilReferenceValue(stencil);
				}
				pEncoder->setVertexBytes(&depth, sizeof(depth), 0);
				for (uint32 i = 0; i < count; ++i)
				{
					const auto rect = ClipRect(pRects[i], pTexture->width(), pTexture->height());
					if (rect.width && rect.height)
					{
						pEncoder->setScissorRect(rect);
						pEncoder->drawPrimitives(MTL::PrimitiveTypeTriangle, NS::UInteger(0), NS::UInteger(3));
					}
				}
			}
		}
		pEncoder->endEncoding();
	}
}

void CDeviceGraphicsCommandInterfaceImpl::ClearSurfaceImpl(D3DSurface* pView, const FLOAT color[4], UINT count, const D3D11_RECT* pRects)
{
	ClearAttachment(pView, color, 0, 0.f, 0, count, pRects);
}

void CDeviceGraphicsCommandInterfaceImpl::ClearSurfaceImpl(D3DDepthSurface* pView, int flags, float depth, uint8 stencil, uint32 count, const D3D11_RECT* pRects)
{
	ClearAttachment(pView, nullptr, flags, depth, stencil, count, pRects);
}

namespace
{
MTL::ComputePipelineState* GetStorageClearPipeline(MTL::TextureType type, EComponent component)
{
	static std::map<std::pair<MTL::TextureType, EComponent>, NS::SharedPtr<MTL::ComputePipelineState>> pipelines;
	static CryCriticalSection lock;
	CryAutoLock<CryCriticalSection> guard(lock);
	const auto key = std::make_pair(type, component);
	auto it = pipelines.find(key);
	if (it != pipelines.end())
		return it->second.get();

	const char* pTextureType = nullptr;
	const char* pCoord = nullptr;
	switch (type)
	{
	case MTL::TextureType2D: pTextureType = "texture2d"; pCoord = "p.xy + origin"; break;
	case MTL::TextureType2DArray: pTextureType = "texture2d_array"; pCoord = "p.xy + origin, p.z"; break;
	case MTL::TextureType3D: pTextureType = "texture3d"; pCoord = "uint3(p.xy + origin, p.z)"; break;
	default: return nullptr;
	}
	const std::string scalar = GetScalarType(component);
	auto library = CompileClearShader(
		"#include <metal_stdlib>\nusing namespace metal;\n"
		"kernel void ClearStorage(" + std::string(pTextureType) + "<" + scalar + ", access::write> target [[texture(0)]], "
		"constant " + scalar + "4& value [[buffer(0)]], constant uint2& origin [[buffer(1)]], "
		"uint3 p [[thread_position_in_grid]]) { target.write(value, " + pCoord + "); }");
	if (!library)
		return nullptr;
	auto function = NS::TransferPtr(library->newFunction(NS::String::string("ClearStorage", NS::UTF8StringEncoding)));
	NS::Error* pError = nullptr;
	auto pipeline = NS::TransferPtr(NCryMetal::CDevice::GetInstance().GetMetalDevice()->newComputePipelineState(function.get(), &pError));
	if (!pipeline && pError)
		CryWarning(VALIDATOR_MODULE_RENDERER, VALIDATOR_ERROR, "Metal storage clear pipeline: %s", pError->localizedDescription()->utf8String());
	return pipelines.emplace(key, std::move(pipeline)).first->second.get();
}
}

void CDeviceCommandListImpl::ClearStorage(D3DUAV* pView, const void* pValues, uint32 count, const D3D11_RECT* pRects)
{
	if (!pView || !pView->resource)
		return;

	if (pView->resource->GetDimension() == D3D11_RESOURCE_DIMENSION_BUFFER)
	{
		auto& buffer = *static_cast<NCryMetal::CBuffer*>(pView->resource.get());
		uint32 values[4];
		memcpy(values, pValues, sizeof(values));
		if (!(values[0] | values[1] | values[2] | values[3]))
		{
			if (auto* pBlit = BeginBlit())
				pBlit->fillBuffer(buffer.buffer.get(), NS::Range(pView->offset, pView->size), 0);
		}
		else
		{
			const uint32 components = clamp_tpl<uint32>(buffer.desc.StructureByteStride / sizeof(uint32), 1, 4);
			std::vector<uint32> fill(pView->size / sizeof(uint32));
			for (size_t i = 0; i < fill.size(); ++i)
				fill[i] = values[i % components];
			Upload(buffer.buffer.get(), pView->offset, fill.data(), fill.size() * sizeof(uint32));
		}
		return;
	}

	if (!pView->texture)
		return;
	EndPass();
	auto* pCommand = GetCommandBuffer();
	if (!pCommand)
		return;
	auto pool = NS::TransferPtr(NS::AutoreleasePool::alloc()->init());
	auto* pTexture = pView->texture.get();
	auto* pPipeline = GetStorageClearPipeline(pTexture->textureType(), GetComponentType(pTexture->pixelFormat()));
	if (!pPipeline)
		return;
	auto* pEncoder = pCommand->computeCommandEncoder();
	if (!pEncoder)
		return;
	pEncoder->setComputePipelineState(pPipeline);
	pEncoder->setTexture(pTexture, 0);
	pEncoder->setBytes(pValues, 4 * sizeof(uint32), 0);
	const uint32 layers = pTexture->textureType() == MTL::TextureType3D ? pTexture->depth() : pView->sliceCount;
	for (uint32 i = 0; i < std::max(1u, count); ++i)
	{
		const auto rect = count ? ClipRect(pRects[i], pTexture->width(), pTexture->height()) :
			MTL::ScissorRect{ 0, 0, pTexture->width(), pTexture->height() };
		if (rect.width && rect.height)
		{
			const uint32 origin[] = { uint32(rect.x), uint32(rect.y) };
			pEncoder->setBytes(origin, sizeof(origin), 1);
			pEncoder->dispatchThreads(MTL::Size(rect.width, rect.height, layers), MTL::Size(8, 8, 1));
		}
	}
	pEncoder->endEncoding();
}

void CDeviceComputeCommandInterfaceImpl::ClearUAVImpl(D3DUAV* pView, const FLOAT values[4], UINT count, const D3D11_RECT* pRects)
{
	ClearStorage(pView, values, count, pRects);
}
void CDeviceComputeCommandInterfaceImpl::ClearUAVImpl(D3DUAV* pView, const UINT values[4], UINT count, const D3D11_RECT* pRects)
{
	ClearStorage(pView, values, count, pRects);
}

// The encoder stores attachment contents until the next use.
void CDeviceGraphicsCommandInterfaceImpl::DiscardContentsImpl(D3DResource*, uint32, const D3D11_RECT*) {}
void CDeviceGraphicsCommandInterfaceImpl::DiscardContentsImpl(D3DBaseView*, uint32, const D3D11_RECT*) {}
void CDeviceComputeCommandInterfaceImpl::DiscardUAVContentsImpl(D3DResource*, uint32, const D3D11_RECT*) {}
void CDeviceComputeCommandInterfaceImpl::DiscardUAVContentsImpl(D3DBaseView*, uint32, const D3D11_RECT*) {}
