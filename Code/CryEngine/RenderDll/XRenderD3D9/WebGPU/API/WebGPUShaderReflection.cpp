#include "StdAfx.h"

namespace WebGPU
{
namespace
{
// The cooker retains the interface declarations from DXC's intermediate output.
// The declarations have no executable instructions and require no graphics SDK.
enum EOp : uint16
{
	OpName = 5, OpMemberName = 6, OpTypeBool = 20, OpTypeInt = 21, OpTypeFloat = 22,
	OpTypeVector = 23, OpTypeMatrix = 24, OpTypeArray = 28, OpTypeStruct = 30,
	OpTypePointer = 32, OpConstant = 43, OpVariable = 59, OpDecorate = 71, OpMemberDecorate = 72
};
enum EDecoration { ArrayStride = 6, MatrixStride = 7, Location = 30, Binding = 33, Offset = 35 };

struct SMember
{
	std::string name;
	uint32 offset = 0;
	uint32 matrixStride = 0;
};
struct SDeclaration
{
	std::string name;
	std::map<uint32, SMember> members;
	std::vector<uint32> operands;
	uint32 stride = 0, location = ~0u, binding = ~0u;
	uint16 op = 0;
};
using Declarations = std::map<uint32, SDeclaration>;

bool ReadName(const uint32* start, const uint32* end, std::string& name)
{
	const char* text = reinterpret_cast<const char*>(start);
	const char* zero = static_cast<const char*>(memchr(text, 0, (end - start) * sizeof(uint32)));
	if (!zero)
		return false;
	name.assign(text, zero);
	return true;
}

bool ReadDeclarations(const std::vector<uint32>& words, Declarations& declarations)
{
	if (words.size() < 5 || words[0] != 0x07230203)
		return false;
	for (size_t i = 5; i < words.size();)
	{
		const size_t n = words[i] >> 16;
		const uint16 op = uint16(words[i]);
		if (n < 2 || n > words.size() - i)
			return false;
		const uint32* w = words.data() + i;
		i += n;
		if (op == OpName)
		{
			if (n < 3 || !ReadName(w + 2, w + n, declarations[w[1]].name))
				return false;
		}
		else if (op == OpMemberName)
		{
			if (n < 4 || !ReadName(w + 3, w + n, declarations[w[1]].members[w[2]].name))
				return false;
		}
		else if (op == OpDecorate && n == 4)
		{
			auto& d = declarations[w[1]];
			if (w[2] == Location) d.location = w[3];
			if (w[2] == Binding) d.binding = w[3];
			if (w[2] == ArrayStride) d.stride = w[3];
		}
		else if (op == OpMemberDecorate && n == 5)
		{
			auto& m = declarations[w[1]].members[w[2]];
			if (w[3] == Offset) m.offset = w[4];
			if (w[3] == MatrixStride) m.matrixStride = w[4];
		}
		else if (op == OpVariable || op == OpConstant)
		{
			if (n < 4) return false;
			auto& d = declarations[w[2]];
			d.op = op;
			d.operands = { w[1], w[3] };
		}
		else if (op >= 19 && op <= 33)
		{
			auto& d = declarations[w[1]];
			d.op = op;
			d.operands.assign(w + 2, w + n);
		}
	}
	return true;
}
}

bool CShaderReflection::Read(const void* data, size_t size)
{
	if (!data || size % sizeof(uint32))
		return false;
	std::vector<uint32> words(size / sizeof(uint32));
	memcpy(words.data(), data, size);
	Declarations declarations;
	if (!ReadDeclarations(words, declarations))
		return false;

	for (const auto& item : declarations)
	{
		const auto& v = item.second;
		if (v.op != OpVariable)
			continue;
		const auto ptr = declarations.find(v.operands[0]);
		if (ptr == declarations.end() || ptr->second.op != OpTypePointer || ptr->second.operands.size() != 2)
			return false;
		const auto pointee = declarations.find(ptr->second.operands[1]);
		if (pointee == declarations.end())
			return false;
		const auto& type = pointee->second;
		if (v.operands[1] == 1 && v.location != ~0u) // Input
		{
			if (v.name.compare(0, 7, "in.var.") != 0)
				return false;
			std::string semantic = v.name.substr(7);
			const size_t end = semantic.find_last_not_of("0123456789") + 1;
			const uint32 index = uint32(strtoul(semantic.c_str() + end, nullptr, 10));
			semantic.resize(end);
			const uint32 components = type.op == OpTypeVector && type.operands.size() == 2 ? type.operands[1] : 1;
			if (components > 4 || semantic.empty()) return false;
			m_inputs.push_back({ std::move(semantic), index, v.location, (1u << components) - 1 });
		}
		if (v.binding == ~0u)
			continue;
		if (v.binding >= 384)
			m_bindings.push_back({v.name, v.binding - 384, D3D11_SIT_UAV_RWSTRUCTURED});
		else if (v.binding >= 256)
			m_bindings.push_back({v.name, v.binding - 256, D3D10_SIT_SAMPLER});
		else if (v.binding >= 128)
			m_bindings.push_back({v.name, v.binding - 128, D3D10_SIT_TEXTURE});
		else if (type.op == OpTypeStruct)
		{
			CShaderReflectionConstantBuffer buffer;
			buffer.name = v.name;
			for (const auto& pair : type.members)
			{
				if (pair.first >= type.operands.size())
					return false;
				const auto field = declarations.find(type.operands[pair.first]);
				if (field == declarations.end()) return false;
				const SDeclaration* shape = &field->second;
				uint32 count = 1, stride = 0;
				if (shape->op == OpTypeArray && shape->operands.size() == 2)
				{
					const auto length = declarations.find(shape->operands[1]);
					const auto element = declarations.find(shape->operands[0]);
					if (length == declarations.end() || length->second.op != OpConstant || element == declarations.end()) return false;
					count = length->second.operands[1];
					stride = shape->stride;
					shape = &element->second;
				}
				CShaderReflectionVariable var;
				var.name = pair.second.name;
				var.desc.StartOffset = pair.second.offset;
				var.desc.uFlags = D3D10_SVF_USED;
				auto& d = var.type.desc;
				d.Elements = count > 1 ? count : 0;
				d.Rows = d.Columns = 1;
				if (shape->op == OpTypeMatrix && shape->operands.size() == 2)
				{
					const auto column = declarations.find(shape->operands[0]);
					if (column == declarations.end() || column->second.operands.size() != 2) return false;
					d.Rows = column->second.operands[1];
					d.Columns = shape->operands[1];
					d.Class = D3D10_SVC_MATRIX_COLUMNS;
				}
				else if (shape->op == OpTypeVector && shape->operands.size() == 2)
				{
					d.Class = D3D10_SVC_VECTOR;
					d.Columns = shape->operands[1];
				}
				else if (shape->op == OpTypeBool || shape->op == OpTypeInt || shape->op == OpTypeFloat)
					d.Class = D3D10_SVC_SCALAR;
				else
					continue;
				var.desc.Size = stride ? stride * count : (pair.second.matrixStride ? pair.second.matrixStride * d.Columns : 4 * d.Rows * d.Columns);
				buffer.size = std::max(buffer.size, var.desc.StartOffset + var.desc.Size);
				buffer.variables.push_back(std::move(var));
			}
			m_buffers.push_back(std::move(buffer));
		}
	}
	return true;
}

void CShaderReflection::GetDesc(D3D11_SHADER_DESC* out) const
{
	*out = {};
	out->InputParameters = uint32(m_inputs.size());
	out->BoundResources = uint32(m_bindings.size());
	out->ConstantBuffers = uint32(m_buffers.size());
}

void CShaderReflection::GetInputParameterDesc(UINT index, D3D11_SIGNATURE_PARAMETER_DESC* out) const
{
	*out = {};
	const auto& input = m_inputs.at(index);
	out->SemanticName = input.semantic.c_str();
	out->SemanticIndex = input.index;
	out->AttributeLocation = out->Register = input.location;
	out->ReadWriteMask = out->Mask = uint8(input.mask);
}

void CShaderReflection::GetResourceBindingDesc(UINT index, D3D11_SHADER_INPUT_BIND_DESC* out) const
{
	*out = {};
	const auto& binding = m_bindings.at(index);
	out->Name = binding.name.c_str();
	out->Type = binding.type;
	out->BindPoint = binding.slot;
	out->BindCount = 1;
}

void CShaderReflectionConstantBuffer::GetDesc(D3D11_SHADER_BUFFER_DESC* out) const
{
	*out = {};
	out->Name = name.c_str();
	out->Variables = uint32(variables.size());
	out->Size = size;
}
}

HRESULT D3DReflect(const void* data, size_t size, UINT, void** out)
{
	*out = nullptr;
	auto reflection = std::make_unique<WebGPU::CShaderReflection>();
	if (!reflection->Read(data, size))
		return E_FAIL;
	*out = reflection.release();
	return S_OK;
}

HRESULT D3DCreateBlob(size_t size, WebGPU::CBlob** out)
{
	*out = new WebGPU::CBlob(size);
	return S_OK;
}

HRESULT D3DDisassemble(const void*, size_t, UINT, const char*, WebGPU::CBlob** out)
{
	*out = nullptr;
	return E_NOTIMPL; // Native shader dumps are the WGSL files in the package.
}
