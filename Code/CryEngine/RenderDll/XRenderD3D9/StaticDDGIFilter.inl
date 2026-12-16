// Copyright 2021 Crytek GmbH / Crytek Group. All rights reserved.

bool CStaticDDGIFilter::Init(const std::vector<Vec4>& rays, const std::vector<Vec4>& directions)
{
	// One thread group per octahedral texel. Use the same directions, solid angles,
	// depth normalization and cosine kernels as the CPU reference filter.
	static const char source[] = R"DDGI(
Texture2DArray<float4> colors : register(t12);
Texture2DArray<float> depths : register(t13);
StructuredBuffer<float4> rays : register(t14);
StructuredBuffer<float4> directions : register(t15);
RWStructuredBuffer<float4> result : register(u0);
cbuffer Params : register(b0) { float depthScale; };
groupshared float4 partial[64];
[numthreads(64,1,1)]
void Filter(uint3 group : SV_GroupID, uint lane : SV_GroupIndex)
{
	float4 kernel = directions[group.x];
	float4 sum = 0;
	for (uint i = lane; i < 6144; i += 64)
	{
		float4 ray = rays[i];
		float cosine = saturate(dot(kernel.xyz, ray.xyz));
		float solid = rcp(ray.w * ray.w * ray.w);
		int4 uv = int4(i % 32, 31 - (i / 32) % 32, i / 1024, 0);
		if (group.x < 64)
			sum += float4(colors.Load(uv).rgb, 1) * (solid * cosine);
		else
		{
			float d = saturate(depths.Load(uv) * depthScale * ray.w);
			float c2 = cosine * cosine, c4 = c2 * c2, c8 = c4 * c4, c16 = c8 * c8;
			float c48 = c16 * c16 * c16;
			float weight = solid * (kernel.w > 0 ? c48 * c48 : c48);
			sum += float4(d, d*d, 0, 1) * weight;
		}
	}
	partial[lane] = sum;
	[unroll] for (uint stride=32; stride!=0; stride>>=1)
	{
		GroupMemoryBarrierWithGroupSync();
		if (lane < stride)
			partial[lane] += partial[lane + stride];
	}
	if (lane == 0)
		result[group.x] = partial[0] / max(partial[0].w, 1e-8);
}
)DDGI";
	if (rays.size() != 6 * 32 * 32 || (directions.size() != 128 && directions.size() != 320))
		return false;
	auto* device = gcpRendD3D->GetDevice();
	ID3DBlob* code = nullptr;
	ID3DBlob* errors = nullptr;
	HRESULT hr = D3DCompile(source, sizeof(source) - 1, "StaticDDGIFilter", nullptr, nullptr, "Filter", "cs_5_0",
	                        D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
	if (errors)
	{
		iLog->Log("Static DDGI filter: %s", static_cast<const char*>(errors->GetBufferPointer()));
		errors->Release();
	}
	if (FAILED(hr))
		return false;
	ID3D11ComputeShader* shader = nullptr;
	hr = device->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &shader);
	code->Release();
	if (FAILED(hr))
		return false;
	m_shader.Assign_NoAddRef(shader);
	m_count = UINT(directions.size());

	for (int i = 0; i < 2; ++i)
	{
		D3D11_TEXTURE2D_DESC desc = {};
		desc.Width = desc.Height = 32;
		desc.ArraySize = 6;
		desc.MipLevels = desc.SampleDesc.Count = 1;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		desc.Format = i ? DXGI_FORMAT_R32_FLOAT : DXGI_FORMAT_R16G16B16A16_FLOAT;
		ID3D11Texture2D* texture = nullptr;
		if (FAILED(device->CreateTexture2D(&desc, nullptr, &texture)))
			return false;
		m_faces[i].Assign_NoAddRef(texture);
		ID3D11ShaderResourceView* srv = nullptr;
		if (FAILED(device->CreateShaderResourceView(texture, nullptr, &srv)))
			return false;
		m_inputs[i].Assign_NoAddRef(srv);

		const auto& data = i ? directions : rays;
		D3D11_BUFFER_DESC buffer = {};
		buffer.ByteWidth = UINT(sizeof(Vec4) * data.size());
		buffer.StructureByteStride = sizeof(Vec4);
		buffer.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
		buffer.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		buffer.Usage = D3D11_USAGE_IMMUTABLE;
		D3D11_SUBRESOURCE_DATA init = { data.data() };
		ID3D11Buffer* input = nullptr;
		if (FAILED(device->CreateBuffer(&buffer, &init, &input)))
			return false;
		hr = device->CreateShaderResourceView(input, nullptr, &srv);
		input->Release();
		if (FAILED(hr))
			return false;
		m_inputs[2 + i].Assign_NoAddRef(srv);
	}

	D3D11_BUFFER_DESC desc = {};
	desc.ByteWidth = sizeof(Vec4);
	desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	ID3D11Buffer* buffer = nullptr;
	if (FAILED(device->CreateBuffer(&desc, nullptr, &buffer)))
		return false;
	m_constants.Assign_NoAddRef(buffer);
	desc.ByteWidth = UINT(m_count * sizeof(Vec4));
	desc.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
	desc.StructureByteStride = sizeof(Vec4);
	desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	if (FAILED(device->CreateBuffer(&desc, nullptr, &buffer)))
		return false;
	m_output.Assign_NoAddRef(buffer);
	ID3D11UnorderedAccessView* view = nullptr;
	if (FAILED(device->CreateUnorderedAccessView(buffer, nullptr, &view)))
		return false;
	m_view.Assign_NoAddRef(view);
	desc.BindFlags = desc.StructureByteStride = desc.MiscFlags = 0;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	desc.Usage = D3D11_USAGE_STAGING;
	for (auto& slot : m_readback)
	{
		if (FAILED(device->CreateBuffer(&desc, nullptr, &buffer)))
			return false;
		slot.data.Assign_NoAddRef(buffer);
	}
	return true;
}

void CStaticDDGIFilter::Read(SRead& slot)
{
	if (!slot.pending)
		return;
	auto* ctx = gcpRendD3D->GetDeviceContext();
	D3D11_MAPPED_SUBRESOURCE mapping;
	if (FAILED(ctx->Map(slot.data, 0, D3D11_MAP_READ, 0, &mapping)))
		m_failed = true;
	else
	{
		if (!m_failed && !m_consume(slot.probe, static_cast<const Vec4*>(mapping.pData)))
			m_failed = true;
		ctx->Unmap(slot.data, 0);
	}
	slot.pending = false;
}

void CStaticDDGIFilter::CopyFace(size_t index, int side, ID3D11Texture2D* color, ID3D11Texture2D* depth, float farPlane)
{
	if (!color || !depth || m_failed)
	{
		m_failed = true;
		return;
	}
	auto* ctx = gcpRendD3D->GetDeviceContext();
	ctx->CopySubresourceRegion(m_faces[0], side, 0, 0, 0, color, 0, nullptr);
	ctx->CopySubresourceRegion(m_faces[1], side, 0, 0, 0, depth, 0, nullptr);
	if (side != 5)
		return;

	SRead& slot = m_readback[index % CRY_ARRAY_COUNT(m_readback)];
	Read(slot);
	if (m_failed)
		return;

	// The capture uses the immediate context outside the pass scheduler. Restore all
	// touched bindings, including the previous shader, before the next camera draws.
	ID3D11ComputeShader* oldCS = nullptr;
	ID3D11Buffer* oldCB = nullptr;
	ID3D11UnorderedAccessView* oldView = nullptr;
	ID3D11ShaderResourceView* oldInputs[4] = {};
	ctx->CSGetShader(&oldCS, nullptr, nullptr);
	ctx->CSGetConstantBuffers(0, 1, &oldCB);
	ctx->CSGetShaderResources(12, 4, oldInputs);
	ctx->CSGetUnorderedAccessViews(0, 1, &oldView);

	const Vec4 scale(farPlane * m_invSpacing[index] * 0.25f, 0, 0, 0);
	ctx->UpdateSubresource(m_constants, 0, nullptr, &scale, 0, 0);
	ID3D11Buffer* cb = m_constants;
	ID3D11ShaderResourceView* srvs[] = { m_inputs[0], m_inputs[1], m_inputs[2], m_inputs[3] };
	ID3D11UnorderedAccessView* output = m_view;
	ctx->CSSetShader(m_shader, nullptr, 0);
	ctx->CSSetConstantBuffers(0, 1, &cb);
	ctx->CSSetShaderResources(12, 4, srvs);
	ctx->CSSetUnorderedAccessViews(0, 1, &output, nullptr);
	ctx->Dispatch(m_count, 1, 1);
	ctx->CSSetUnorderedAccessViews(0, 1, &oldView, nullptr);
	ctx->CSSetShaderResources(12, 4, oldInputs);
	ctx->CSSetConstantBuffers(0, 1, &oldCB);
	ctx->CSSetShader(oldCS, nullptr, 0);
	SAFE_RELEASE(oldCS);
	SAFE_RELEASE(oldCB);
	SAFE_RELEASE(oldView);
	for (auto& input : oldInputs)
		SAFE_RELEASE(input);
	ctx->CopyResource(slot.data, m_output);
	slot.probe = index;
	slot.pending = true;
}

bool CStaticDDGIFilter::Drain()
{
	for (auto& slot : m_readback)
		Read(slot);
	m_consume = {};
	m_invSpacing = nullptr;
	return !m_failed;
}
