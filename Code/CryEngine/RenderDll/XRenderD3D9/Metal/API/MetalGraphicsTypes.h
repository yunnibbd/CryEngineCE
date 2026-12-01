// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#pragma once

#include "MetalDevice.hpp"
#include "MetalShaderLibrary.h"
#include "MetalSwapChain.hpp"
#include <CryCore/smartptr.h>
#include <atomic>

namespace NCryMetal
{
class CObject
{
public:
	CObject() = default;
	virtual ~CObject() = default;
	CObject(const CObject&) = delete;
	CObject& operator=(const CObject&) = delete;

	ULONG AddRef() const { return m_refs.fetch_add(1, std::memory_order_relaxed) + 1; }
	ULONG Release() const
	{
		const ULONG refs = m_refs.fetch_sub(1, std::memory_order_acq_rel) - 1;
		if (refs == 0)
			delete this;
		return refs;
	}

	virtual void SetLabel(const char* name) { m_name = name; }
	const std::string& GetLabel() const { return m_name; }

private:
	mutable std::atomic<ULONG> m_refs{ 1 };
	std::string m_name;
};

class CGraphicsDevice : public CObject
{
public:
	MTL::Device* GetNative() const { return CDevice::GetInstance().GetMetalDevice(); }
};

class CDisplay : public CObject {};

class CResource : public CObject
{
public:
	virtual D3D11_RESOURCE_DIMENSION GetDimension() const = 0;
	void GetType(D3D11_RESOURCE_DIMENSION* pType) const { *pType = GetDimension(); }
	uint32 flags = 0;
};

class CBuffer : public CResource
{
public:
	D3D11_RESOURCE_DIMENSION GetDimension() const override { return D3D11_RESOURCE_DIMENSION_BUFFER; }
	void GetDesc(D3D11_BUFFER_DESC* pDesc) const { *pDesc = desc; }
	void SetLabel(const char* name) override;
	bool DiscardStorage();
	NS::SharedPtr<MTL::Buffer> buffer;
	D3D11_BUFFER_DESC desc = {};
	bool isNullBuffer = false;
};

class CTexture : public CResource
{
public:
	D3D11_RESOURCE_DIMENSION GetDimension() const override;
	void SetLabel(const char* name) override;
	NS::SharedPtr<MTL::Texture> texture;
	DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
};

class CResourceView : public CObject
{
public:
	_smart_ptr<CResource> resource;
	NS::SharedPtr<MTL::Texture> texture;
	uint64 offset = 0;
	uint64 size = 0;
	uint32 mip = 0;
	uint32 slice = 0;
	uint32 mipCount = 1;
	uint32 sliceCount = 1;
};

struct SResourceBinding
{
	uint32 stages = 0;
	uint32 shaderRegister = 0;
	NS::SharedPtr<MTL::Buffer> buffer;
	NS::SharedPtr<MTL::Texture> texture;
	NS::SharedPtr<MTL::SamplerState> sampler;
	NS::UInteger offset = 0;
};

class CRenderTargetView : public CResourceView {};
class CDepthStencilView : public CResourceView {};

class CSampler : public CObject
{
public:
	NS::SharedPtr<MTL::SamplerState> sampler;
};

class CInputLayout : public CObject
{
public:
	std::vector<int> locations;
};

class CShader : public CObject
{
public:
	explicit CShader(const CShaderLibrary::SVariant& source) : variant(source) {}
	const CShaderLibrary::SVariant& variant;
};

class COcclusionQuery : public CObject
{
public:
	NS::SharedPtr<MTL::Buffer> visibility;
	std::atomic<bool> available { false };
};

class CBlob : public CObject
{
public:
	explicit CBlob(size_t size) : m_bytes(size) {}
	void* GetBufferPointer() { return m_bytes.data(); }
	size_t GetBufferSize() const { return m_bytes.size(); }

private:
	std::vector<uint8> m_bytes;
};

class CDisplaySwapChain : public CObject
{
public:
	bool Init(SDL_Window* pWindow, uint32 width, uint32 height, bool vsync);
	bool Resize(uint32 width, uint32 height);
	CTexture* GetBuffer() const { return m_pBuffer.get(); }
	void GetDesc(DXGI_SWAP_CHAIN_DESC* pDesc) const;
	HRESULT Present(unsigned int interval, unsigned int flags);

private:
	CSwapChain m_swapChain;
	_smart_ptr<CTexture> m_pBuffer;
};
}

inline void SetDebugName(NCryMetal::CObject* pObject, const char* name)
{
	if (pObject)
		pObject->SetLabel(name);
}

inline std::string GetDebugName(const NCryMetal::CObject* pObject)
{
	return pObject ? pObject->GetLabel() : std::string();
}

// Compatibility names used by the renderer's shared DeviceManager.
#define IDXGIAdapter1 NCryMetal::CDisplay
#define IDXGIAdapter NCryMetal::CDisplay
#define IDXGIOutput NCryMetal::CDisplay
#define IDXGIFactory1 NCryMetal::CDisplay
#define IDXGISwapChain NCryMetal::CDisplaySwapChain
#define ID3D11Device NCryMetal::CGraphicsDevice
#define ID3D11DeviceContext NCryMetal::CGraphicsDevice
#define ID3D11Resource NCryMetal::CResource
#define ID3D11DeviceChild NCryMetal::CObject
#define ID3D11View NCryMetal::CResourceView
#define ID3D11BaseTexture NCryMetal::CTexture
#define ID3D11Texture1D NCryMetal::CTexture
#define ID3D11Texture2D NCryMetal::CTexture
#define ID3D11Texture3D NCryMetal::CTexture
#define ID3D11CommandList NCryMetal::CObject
#define ID3D11GeometryShader NCryMetal::CShader
#define ID3D11PixelShader NCryMetal::CShader
#define ID3D11VertexShader NCryMetal::CShader
#define ID3D11HullShader NCryMetal::CShader
#define ID3D11DomainShader NCryMetal::CShader
#define ID3D11ComputeShader NCryMetal::CShader
#define ID3D11UnorderedAccessView NCryMetal::CResourceView
#define ID3D11DepthStencilView NCryMetal::CDepthStencilView
#define ID3D11RenderTargetView NCryMetal::CRenderTargetView
#define ID3D11ShaderResourceView NCryMetal::CResourceView
#define ID3D11InputLayout NCryMetal::CInputLayout
#define ID3D11BlendState NCryMetal::CObject
#define ID3D11DepthStencilState NCryMetal::CObject
#define ID3D11RasterizerState NCryMetal::CObject
#define ID3D11SamplerState NCryMetal::CSampler
#define ID3D11Buffer NCryMetal::CBuffer
#define ID3D11Query NCryMetal::COcclusionQuery
#define ID3D11Asynchronous NCryMetal::CObject
#define ID3DBlob NCryMetal::CBlob
