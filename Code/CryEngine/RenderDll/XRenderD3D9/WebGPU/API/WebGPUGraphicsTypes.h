#pragma once

#include "WebGPUDevice.h"
#include "WebGPUShaderLibrary.h"
#include <CryCore/smartptr.h>
#include <vector>
#include <string>

namespace WebGPU
{
class CObject
{
public:
	virtual ~CObject() = default;
	CObject() = default;
	CObject(const CObject&) = delete;
	CObject& operator=(const CObject&) = delete;
	int AddRef() { return CryInterlockedIncrement(&m_refs); }
	int Release()
	{
		const int remaining = CryInterlockedDecrement(&m_refs);
		if (!remaining)
			delete this;
		return remaining;
	}
	virtual void SetLabel(const char* label) { m_name = label; }
	const std::string& GetLabel() const { return m_name; }
private:
	volatile int m_refs = 1;
	std::string m_name;
};

class CGraphicsDevice : public CObject
{
public:
	const wgpu::Device& GetNative() const { return CDevice::GetInstance().GetDevice(); }
};

class CDisplay : public CObject {};
class CGraphicsPSO;
class CSwapChain;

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
	wgpu::Buffer buffer;
	std::vector<uint8> hostData;
	bool isNullBuffer = false;
	D3D11_BUFFER_DESC desc = {};
	void GetDesc(D3D11_BUFFER_DESC* out) const { *out = desc; }
	void SetLabel(const char* label) override { CObject::SetLabel(label); if (buffer) buffer.SetLabel(label); }
};

class CTexture : public CResource
{
public:
	D3D11_RESOURCE_DIMENSION GetDimension() const override;
	wgpu::Texture texture;
	DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
	bool cube = false;
	void SetLabel(const char* label) override { CObject::SetLabel(label); if (texture) texture.SetLabel(label); }
};

class CResourceView : public CObject
{
public:
	_smart_ptr<CResource> resource;
	wgpu::TextureView textureView;
	wgpu::TextureFormat format = wgpu::TextureFormat::Undefined;
	uint64 offset = 0;
	uint64 size = 0;
	uint32 mip = 0, slice = 0, mipCount = 1, sliceCount = 1;
};

class CRenderTargetView : public CResourceView {};
class CDepthStencilView : public CResourceView {};

class CSampler : public CObject
{
public:
	wgpu::Sampler sampler;
};

class CInputLayout : public CObject
{
public:
	std::vector<int> locations;
};

class CShader : public CObject
{
public:
	explicit CShader(const CShaderLibrary::SVariant& program) : variant(program) {}
	const CShaderLibrary::SVariant& variant;
};

class COcclusionQuery : public CObject
{
public:
	wgpu::QuerySet queries;
	uint64 samples = 0;
	uint32 generation = 0;
	bool ready = false;
};

class CBlob : public CObject
{
public:
	explicit CBlob(size_t size) : bytes(size) {}
	void* GetBufferPointer() { return bytes.data(); }
	size_t GetBufferSize() const { return bytes.size(); }
private:
	std::vector<uint8> bytes;
};

class CSwapChain : public CObject
{
public:
	bool Resize(uint32 width, uint32 height);
	CTexture* GetBuffer() const { return m_buffer.get(); }
	void GetDesc(DXGI_SWAP_CHAIN_DESC* desc) const;
	HRESULT Present(unsigned int interval, unsigned int flags);
private:
	_smart_ptr<CTexture> m_buffer;
	wgpu::RenderPipeline m_blit;
	wgpu::BindGroup m_bindGroup;
	uint32 m_generation = 0;
};

class CShaderReflection;
class CShaderReflectionConstantBuffer;
class CShaderReflectionType;
class CShaderReflectionVariable;
}

inline void SetDebugName(WebGPU::CObject* object, const char* name)
{
	if (object)
		object->SetLabel(name);
}

inline std::string GetDebugName(const WebGPU::CObject* object)
{
	return object ? object->GetLabel() : std::string();
}

// The shared renderer spells its device handles with the original interface names.
// Their storage and lifetime here are WebGPU-native.
#define IDXGIAdapter1 WebGPU::CDisplay
#define IDXGIAdapter WebGPU::CDisplay
#define IDXGIOutput WebGPU::CDisplay
#define IDXGIFactory1 WebGPU::CDisplay
#define IDXGISwapChain WebGPU::CSwapChain
#define ID3D11Device WebGPU::CGraphicsDevice
#define ID3D11DeviceContext WebGPU::CGraphicsDevice
#define ID3D11Resource WebGPU::CResource
#define ID3D11DeviceChild WebGPU::CObject
#define ID3D11View WebGPU::CResourceView
#define ID3D11BaseTexture WebGPU::CTexture
#define ID3D11Texture1D WebGPU::CTexture
#define ID3D11Texture2D WebGPU::CTexture
#define ID3D11Texture3D WebGPU::CTexture
#define ID3D11CommandList WebGPU::CObject
#define ID3D11GeometryShader WebGPU::CShader
#define ID3D11PixelShader WebGPU::CShader
#define ID3D11VertexShader WebGPU::CShader
#define ID3D11HullShader WebGPU::CShader
#define ID3D11DomainShader WebGPU::CShader
#define ID3D11ComputeShader WebGPU::CShader
#define ID3D11UnorderedAccessView WebGPU::CResourceView
#define ID3D11DepthStencilView WebGPU::CDepthStencilView
#define ID3D11RenderTargetView WebGPU::CRenderTargetView
#define ID3D11ShaderResourceView WebGPU::CResourceView
#define ID3D11InputLayout WebGPU::CInputLayout
#define ID3D11BlendState WebGPU::CObject
#define ID3D11DepthStencilState WebGPU::CObject
#define ID3D11RasterizerState WebGPU::CObject
#define ID3D11SamplerState WebGPU::CSampler
#define ID3D11Buffer WebGPU::CBuffer
#define ID3D11Query WebGPU::CObject
#define ID3D11Asynchronous WebGPU::CObject
#define ID3DBlob WebGPU::CBlob
#define ID3D11ShaderReflection WebGPU::CShaderReflection
#define ID3D11ShaderReflectionConstantBuffer WebGPU::CShaderReflectionConstantBuffer
#define ID3D11ShaderReflectionType WebGPU::CShaderReflectionType
#define ID3D11ShaderReflectionVariable WebGPU::CShaderReflectionVariable

#include "WebGPUShaderReflection.h"
