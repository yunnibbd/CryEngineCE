#pragma once

#include <CryCore/smartptr.h>

namespace Spirv
{
struct CShaderReflectionType
{
	D3D11_SHADER_TYPE_DESC desc = {};
	void GetDesc(D3D11_SHADER_TYPE_DESC* out) const { *out = desc; }
};

struct CShaderReflectionVariable
{
	std::string name;
	D3D11_SHADER_VARIABLE_DESC desc = {};
	CShaderReflectionType type;
	CShaderReflectionType* GetType() { return &type; }
	void GetDesc(D3D11_SHADER_VARIABLE_DESC* out) const { *out = desc; out->Name = name.c_str(); }
};

struct CShaderReflectionConstantBuffer
{
	std::string name;
	std::vector<CShaderReflectionVariable> variables;
	uint32 size = 0;
	void GetDesc(D3D11_SHADER_BUFFER_DESC* out) const;
	CShaderReflectionVariable* GetVariableByIndex(UINT index) { return &variables.at(index); }
};

class CShaderReflection : public CMultiThreadRefCount
{
public:
	CShaderReflection() { AddRef(); }
	bool Read(const void* bytes, size_t size);
	void GetDesc(D3D11_SHADER_DESC* out) const;
	void GetInputParameterDesc(UINT index, D3D11_SIGNATURE_PARAMETER_DESC* out) const;
	void GetResourceBindingDesc(UINT index, D3D11_SHADER_INPUT_BIND_DESC* out) const;
	CShaderReflectionConstantBuffer* GetConstantBufferByIndex(UINT index) { return &m_buffers.at(index); }
private:
	struct SInput { std::string semantic; uint32 index, location, mask; };
	struct SBinding { std::string name; uint32 slot; D3D_SHADER_INPUT_TYPE type; };
	std::vector<SInput> m_inputs;
	std::vector<SBinding> m_bindings;
	std::vector<CShaderReflectionConstantBuffer> m_buffers;
};
}

HRESULT D3DReflect(const void* data, size_t size, UINT, void** out);
HRESULT D3DCreateBlob(size_t size, ID3DBlob** out);
HRESULT D3DDisassemble(const void* data, size_t size, UINT, const char*, ID3DBlob** out);
