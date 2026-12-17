// Isolate CPU selection and the exact pre-skinning math from ComputeSkinning.cfx.
// The launcher test additionally exercises per-instance uploads, rigging and rendering.
#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include "../../../Code/CryEngine/CryAnimation/Vertex/ActiveMorphs.h"
#include "../../../Code/CryEngine/CryCommon/CryRenderer/ComputeSkinningLimits.h"

using Microsoft::WRL::ComPtr;
using std::vector;
using std::string;
using compute_skinning::MaxActiveMorphs;

struct Frame { unsigned frameIndex; float weight; bool culled = false; };
struct Active { unsigned index; float weight; };
struct XYZ { float x, y, z, pad; };
struct Mask { unsigned bits, zoom; };
struct Delta { unsigned vertex, target; float x, y, z; };
static_assert(sizeof(Delta) == 20 && sizeof(XYZ) == 16 && sizeof(Active) == 8);

void Require(bool ok, const char* why)
{
	if (!ok)
		throw std::runtime_error(why);
}

bool Select(const vector<Frame>& frames, vector<Active>& out)
{
	return VertexAnimation::SelectMorphs(frames.data(), frames.size(), [](const Frame& f)
	{
		return VertexAnimation::IsActive(f.weight, f.culled, false);
	}, 1.f, MaxActiveMorphs, out);
}

void TestSelection()
{
	vector<Active> a, b;
	vector<Frame> frames = { { 5, -.6f }, { 3, .8f, true }, { 4, std::numeric_limits<float>::quiet_NaN() }, { 2, 0 } };
	Require(Select(frames, a) && a.size() == 1 && a[0].index == 5 && a[0].weight == -.6f, "filter");
	Require(Select({{ 0, 1 }}, b) && a[0].weight == -.6f && b[0].weight == 1, "isolation");
	Require(VertexAnimation::IsActive(0.f, true, true), "debug culling");
	frames.clear();
	for (unsigned i = 0; i < MaxActiveMorphs + 1; ++i)
	{
		frames.push_back({i, .25f});
		if (i + 2 >= MaxActiveMorphs)
		{
			const bool valid = Select(frames, a);
			Require(valid == (i < MaxActiveMorphs), "capacity");
			Require(a.size() == std::min(i + 1, MaxActiveMorphs), "size");
			for (unsigned j = 0; j < a.size(); ++j)
				Require(a[j].index == j && a[j].weight == .25f, "preserved values");
			printf("active=%u accepted=%d retained=%zu\n", i + 1, valid, a.size());
			if (i + 1 == MaxActiveMorphs)
				frames.front().weight = -.75f;
		}
	}
	frames[0].weight = 0;
	Require(Select(frames, a) && a[0].index == 1, "recovery");

	puts("catalogue,active,median_selection_microseconds");
	volatile unsigned sink = 0;
	for (unsigned count : {100u, 500u, 1000u})
		for (unsigned n : {0u, 1u, 16u, 64u})
		{
			frames.clear();
			for (unsigned j = 0; j < count; ++j)
				frames.push_back({j, (j * 97) % count < n ? -.5f : 0.f});
			Require(Select(frames, a) && a.size() == n, "sparse selection");
			vector<double> timings;
			for (int trial = 0; trial < 7; ++trial)
			{
				auto start = std::chrono::steady_clock::now();
				for (int rep = 0; rep < 5000; ++rep)
				{
					Select(frames, a);
					sink += unsigned(a.size());
				}
				timings.push_back(std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count() / 5000);
			}
			std::sort(timings.begin(), timings.end());
			printf("%u,%u,%.4f\n", count, n, timings[3]);
		}
}

void Check(HRESULT hr)
{
	if (FAILED(hr))
	{
		fprintf(stderr, "DX11 error %08x\n", unsigned(hr));
		throw std::runtime_error("DX11 call failed");
	}
}

string Shader(const char* path)
{
	std::ifstream in(path);
	string text((std::istreambuf_iterator<char>(in)), {});
	auto section = [&](const char* start, const char* end) {
		auto a = text.find(start), b = text.find(end, a);
		Require(a != string::npos && b != string::npos, "Shader layout changed");
		return text.substr(a, b - a);
	};
	auto kernel = section("// y - number of active morphs per frame", "DualQuat dualQuat;");
	string macro = "%COMPUTE_SKINNING_WITH_MORPHS";
	kernel.replace(kernel.find(macro), macro.size(), "1");
	Require(text.find("#define MAX_BONES " + std::to_string(MaxActiveMorphs) + "\n") != string::npos, "shader capacity mismatch");
	return section("#define MAX_BONES", "cbuffer CB_SkinQuat_Cur")
		+ section("#define THREADS_X", "float4 g_DeformDispatchParams;")
		+ "cbuffer Params : register(b0) { float4 g_DeformDispatchParams; };\n"
		  "StructuredBuffer<uint> offsets : register(t0);\n"
		  "RWStructuredBuffer<float4> result : register(u0);\n"
		+ section("struct GDActiveMorphs", "// tangents structures")
		+ section("// morphs input", "// tangents input")
		+ section("groupshared uint  sh_maskBitIndices", "float3 applySkinning")
		+ section("float3 applyMorphs", "// this is needed") + kernel
		+ "result[vidx] = float4(applyActiveMorphs(vidx, float3(0,0,0), offsets[vidx]),1); }\n";
}

struct Probe
{
	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> context;
	ComPtr<ID3D11ComputeShader> shader;

	explicit Probe(const string& code)
	{
		Check(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
			D3D11_SDK_VERSION, &device, nullptr, &context));
		ComPtr<ID3DBlob> blob, log;
		HRESULT hr = D3DCompile(code.data(), code.size(), nullptr, nullptr, nullptr, "DeformCS", "cs_5_0", 0, 0, &blob, &log);
		if (log)
			fprintf(stderr, "%s", (const char*)log->GetBufferPointer());
		Check(hr);
		Check(device->CreateComputeShader(blob->GetBufferPointer(), blob->GetBufferSize(), nullptr, &shader));
	}

	ComPtr<ID3D11Buffer> Buffer(unsigned size, unsigned stride, unsigned bind, const void* data = nullptr)
	{
		D3D11_BUFFER_DESC d = {};
		d.ByteWidth = size;
		d.Usage = bind ? D3D11_USAGE_DEFAULT : D3D11_USAGE_STAGING;
		d.BindFlags = bind;
		d.CPUAccessFlags = bind ? 0 : D3D11_CPU_ACCESS_READ;
		d.MiscFlags = stride ? D3D11_RESOURCE_MISC_BUFFER_STRUCTURED : 0;
		d.StructureByteStride = stride;
		D3D11_SUBRESOURCE_DATA input = {data};
		ComPtr<ID3D11Buffer> buf;
		Check(device->CreateBuffer(&d, data ? &input : nullptr, &buf));
		return buf;
	}

	template<typename T> void Bind(unsigned slot, const vector<T>& values)
	{
		auto buf = Buffer(unsigned(values.size() * sizeof(T)), sizeof(T), D3D11_BIND_SHADER_RESOURCE, values.data());
		ComPtr<ID3D11ShaderResourceView> srv;
		Check(device->CreateShaderResourceView(buf.Get(), nullptr, &srv));
		context->CSSetShaderResources(slot, 1, srv.GetAddressOf());
	}

	void Run(const char* label, const vector<float>& weights, vector<Delta> rows)
	{
		std::sort(rows.begin(), rows.end(), [](const Delta& a, const Delta& b) {
			return a.vertex != b.vertex ? a.vertex < b.vertex : a.target < b.target;
		});
		const unsigned nv = rows.back().vertex + 1, nt = unsigned(weights.size()), stride = (nt + 31) / 32;
		vector<Frame> frames;
		for (unsigned k = 0; k < nt; ++k)
			frames.push_back({ k, weights[k] });
		vector<Active> active;
		Require(Select(frames, active), "active list");
		vector<XYZ> deltas, cpu(nv);
		vector<Mask> masks(nv * stride);
		vector<unsigned> offsets(nv);
		unsigned prev = ~0u;
		for (const auto& row : rows)
		{
			const unsigned v = row.vertex, k = row.target;
			Require(v < nv && k < nt, "delta out of range");
			if (v != prev)
				offsets[v] = unsigned(deltas.size());
			prev = v;
			auto& mask = masks[v + nv * (k / 32)];
			if (!mask.bits)
				mask.zoom = unsigned(deltas.size()) - offsets[v];
			mask.bits |= 1u << (k % 32);
			deltas.push_back({row.x, row.y, row.z});
			cpu[v].x += weights[k] * row.x;
			cpu[v].y += weights[k] * row.y;
			cpu[v].z += weights[k] * row.z;
		}
		float params[] = {float(nv), float(active.size()), float(nt), float(stride)};
		if (active.empty()) active.push_back({0,0});
		Bind(0, offsets);
		Bind(3, deltas);
		Bind(4, masks);
		Bind(5, active);
		auto constants = Buffer(sizeof(params), 0, D3D11_BIND_CONSTANT_BUFFER, params);
		auto out = Buffer(nv * sizeof(XYZ), sizeof(XYZ), D3D11_BIND_UNORDERED_ACCESS);
		auto read = Buffer(nv * sizeof(XYZ), 0, 0);
		ComPtr<ID3D11UnorderedAccessView> view;
		Check(device->CreateUnorderedAccessView(out.Get(), nullptr, &view));
		context->CSSetConstantBuffers(0, 1, constants.GetAddressOf());
		context->CSSetUnorderedAccessViews(0, 1, view.GetAddressOf(), nullptr);
		context->CSSetShader(shader.Get(), nullptr, 0);
		context->Dispatch((nv + 63) / 64, 1, 1);
		context->ClearState();
		context->CopyResource(read.Get(), out.Get());
		D3D11_MAPPED_SUBRESOURCE mapped = {};
		Check(context->Map(read.Get(), 0, D3D11_MAP_READ, 0, &mapped));
		auto gpu = static_cast<const XYZ*>(mapped.pData);
		float maximum = 0;
		for (unsigned i = 0; i < nv; ++i)
		{
			float x = cpu[i].x - gpu[i].x, y = cpu[i].y - gpu[i].y, z = cpu[i].z - gpu[i].z;
			const float mm = 1000.f * std::sqrt(x*x + y*y + z*z);
			Require(std::isfinite(mm) && gpu[i].pad == 1, "unwritten or invalid vertex");
			maximum = std::max(mm, maximum);
		}
		printf("%s active=%u rows=%zu slots=%u max_mm=%.9f", label, unsigned(params[1]), rows.size(), nv, maximum);
		if (nt == 1)
		{
			const float ref = 10 * weights[0];
			printf(" expected_mm=%.2f cpu_mm=%.6f gpu_mm=%.6f", ref, 1000*cpu[0].x, 1000*gpu[0].x);
			Require(std::abs(ref - 1000 * cpu[0].x) <= .1f && std::abs(ref - 1000 * gpu[0].x) <= .1f, "reference tolerance");
		}
		puts("");
		context->Unmap(read.Get(), 0);
		Require(maximum <= .1f, "CPU/GPU error exceeds 0.1 mm");
	}
};

int main(int argc, char** argv)
try
{
	Require(argc == 3, "Usage: MorphProbe shader.cfx sparse.bin");
	TestSelection();
	Probe probe(Shader(argv[1]));
	for (float weight : { 0.f, .5f, 1.f, -1.f })
		probe.Run("marker", {weight}, {{0, 0, .01f, 0, 0}});
	for (unsigned n : {MaxActiveMorphs-1, MaxActiveMorphs})
	{
		vector<Delta> rows;
		for (unsigned i = 0; i < n; ++i)
			rows.push_back({i % 5, i, .00001f, 0, .00002f});
		probe.Run("capacity", vector<float>(n, .75f), rows);
	}
	std::ifstream in(argv[2], std::ios::binary);
	for (auto name : {"body", "shirt", "jeans", "jumper"})
	{
		unsigned nt = 0, nd = 0;
		in.read((char*)&nt, 4);
		in.read((char*)&nd, 4);
		Require(nt && nt <= MaxActiveMorphs && nd && nd < 500000, "unexpected input");
		vector<float> weights(nt);
		vector<Delta> rows(nd);
		in.read((char*)weights.data(), nt * sizeof(float));
		in.read((char*)rows.data(), nd * sizeof(Delta));
		Require(in.good(), "incomplete sample");
		for (const auto& row : rows)
			Require(row.vertex < 500000, "unexpected vertex id");
		probe.Run(name, weights, rows);
	}
	return 0;
}
catch (const std::exception& error)
{
	fprintf(stderr, "%s\n", error.what());
	return 1;
}
