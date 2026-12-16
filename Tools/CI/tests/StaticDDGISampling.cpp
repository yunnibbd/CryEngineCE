// Standalone DX11 WARP regression test. Run from a Visual Studio tools prompt at the repo root.
// cl /nologo /EHsc /std:c++17 Tools\CI\tests\StaticDDGISampling.cpp && StaticDDGISampling.exe
#define NOMINMAX
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "d3dcompiler.lib")

using Microsoft::WRL::ComPtr;

#define CHECK_HR(expr)                                                                                                      \
	do                                                                                                                      \
	{                                                                                                                       \
		const HRESULT hrCheck = (expr);                                                                                     \
		if (FAILED(hrCheck))                                                                                                \
		{                                                                                                                   \
			std::fprintf(stderr, "Line %d, HRESULT 0x%08X\n", __LINE__, unsigned(hrCheck));                                 \
			return 1;                                                                                                       \
		}                                                                                                                   \
	} while (false)

namespace
{
struct Float4
{
	float x, y, z, w;
};
// Layout of the global float4s in StaticDDGI.cfi.
struct Constants
{
	Float4 origin, size, invAtlas, sampling, origins[8], sizes[8], params, rotations[8];
};

constexpr UINT kWidth = 32 * 28;
constexpr UINT kHeight = 2 * 18;
constexpr UINT kSteps = 256;
constexpr UINT kMovedCases = 18 + 12;
constexpr UINT kSamples = kSteps + 4;

const char* kTestShader = R"(
RWStructuredBuffer<float4> results : register(u0);
[numthreads(1,1,1)]
void main(uint3 tid : SV_DispatchThreadID)
{
    if (tid.x == 258)
    {
        // Only -X is open on the probe in the next row. Check both the stride
        // and the angular coordinates of the distance map.
        float3 x = float3(1,0,0);
        float3 y = float3(0,1,0);
        float4 openRay = SampleStaticDDGIVolume(-0.5 * x, 2.0.xxx, 32, x, 0.0.xxx, EncodeStaticDDGIDirection(x));
        float4 blockedRay = SampleStaticDDGIVolume(-0.5 * y, 2.0.xxx, 32, y, 0.0.xxx, EncodeStaticDDGIDirection(y));
        results[tid.x] = float4(openRay.x, blockedRay.x, openRay.w, blockedRay.w);
        return;
    }
    if (tid.x > 256)
    {
        // One probe, shifted in world space inside a 90-degree rotated grid.
        // A wrong axis, direction or validity flag changes at least one of these two samples.
        uint test = (uint)StaticDDGIVolumeParams.w;
        float3 axis = test % 3 == 0 ? float3(1,0,0) : (test % 3 == 1 ? float3(0,1,0) : float3(0,0,1));
        float3 n = test % 6 < 3 ? axis : -axis;
        if (test >= 18)
        {
            uint code = (uint)StaticDDGIInvAtlasSize.w;
            n = normalize(float3(code % 3, (code / 3) % 3, code / 9) - 1.0);
        }
        if (tid.x == 259)
        {
            // Cancel normal bias at the first corner of a grid with packed movement bounds.
            float4 front = SampleStaticDDGILayer(3, -n*.08, n, 0.0.xxx, EncodeStaticDDGIDirection(n), true);
            float4 back = SampleStaticDDGILayer(3, n*.08, -n, 0.0.xxx, EncodeStaticDDGIDirection(-n), true);
            results[tid.x] = float4(front.x, back.x, front.a, back.a);
            return;
        }
        float4 rotation = float4(0,0,0.70710678,0.70710678);
        float4 front = SampleStaticDDGIVolume(0.0.xxx, 2.0.xxx, 24, n, 0.0.xxx,
                          EncodeStaticDDGIDirection(n), rotation, true, true);
        float4 back = SampleStaticDDGIVolume(0.0.xxx, 2.0.xxx, 24, -n, 0.0.xxx,
                         EncodeStaticDDGIDirection(-n), rotation, true, true);
        results[tid.x] = float4(front.x, back.x, front.a, back.a);
        return;
    }
    float3 p = float3(0.5 * tid.x / 256.0 - 1.25, 0, 0);
    float3 normal = float3(1,0,0);
    // The third volume has uniform radiance 0.25. Give the two-layer fast path
    // that same value as its fallback to detect composition order errors.
    float3 pair = .25, generic = 0, custom = 0;
    ApplyStaticDDGIPair(p, normal, pair);
    ApplyStaticDDGIVolumes(p, normal, generic, false);
    ApplyStaticDDGIVolumes(p, normal, custom, true);
    float4 wall = SampleStaticDDGIVolume(float3(.45,.5,.5), 2.0.xxx, 16, normal,
                      float3(.1,0,0), EncodeStaticDDGIDirection(normal));
    results[tid.x] = float4(pair.x, generic.x, custom.x, wall.x);
}
)";

enum class Grid
{
	Open,
	Blocked,
	Missing
};

std::vector<Float4> MakeAtlas(Grid grid, unsigned test, unsigned tileWidth, unsigned code)
{
	// Each test volume has a 2x2x2 grid. The left tile stores irradiance and
	// validity/relocation. The right tile stores distance and its second moment.
	std::vector<Float4> pixels(kWidth * kHeight);
	constexpr float offsets[] = {0.125f, 0.25f, 0.4375f};
	const float tag = test >= 18 ? 4.25f + float(code) : 1.f + float(test % 3) + (test % 6 < 3 ? 1.f : -1.f) * offsets[test / 6];
	const unsigned height = tileWidth - 10;
	for (unsigned probe = 0; probe < 32; ++probe)
	{
		const bool exterior = probe >= 16 && probe < 24 && probe % 2 == 0;
		const float light = probe < 8 ? .1f : probe < 16 ? .9f : probe >= 24 ? .25f : exterior ? 1.f : .04f;
		const float depth = grid == Grid::Blocked && probe < 8 ? .001f : exterior ? .16f : 1.f;
		const float variance = exterior ? .02f : 0.f;
		const float alpha = grid == Grid::Missing && probe < 8 ? 0.f : probe >= 24 ? tag : 1.f;
		for (unsigned y = 0; y < height; ++y)
			for (unsigned x = 0; x < tileWidth; ++x)
				pixels[y * kWidth + probe * tileWidth + x] =
				    x < 10 ? Float4{light, light, light, alpha} : Float4{depth, depth * depth + variance, 0, 0};
	}
	for (unsigned y = 0; y < height; ++y)
		for (unsigned x = 0; x < tileWidth; ++x)
		{
			const float d = x < 12 && (y == height / 2 || y + 1 == height / 2) ? 1.f : 0.f;
			pixels[(y + height) * kWidth + x] = x < 10 ? Float4{.5f, .5f, .5f, 1.f} : Float4{d, d*d, 0, 0};
		}
	return pixels;
}

bool Valid(const Float4* values, Grid grid, unsigned test)
{
	const auto closeEnough = [](float a, float b) { return std::abs(a - b) < 1.e-5f; };
	for (unsigned i = 0; i <= kSteps; ++i)
	{
		const Float4 v = values[i];
		const float t = float(i) / kSteps;
		// A blocked fine grid stays dark. A missing grid reveals the coarse grid.
		const float u = test < kMovedCases / 2 ? 1.f : .5f * t;
		const float coarse = .25f + (.9f - .25f) * u * u * (3.f - 2.f * u);
		const float fine = grid == Grid::Open ? .1f : grid == Grid::Blocked ? 0.f : coarse;
		const float expected = coarse + (fine - coarse) * t * t * (3.f - 2.f * t);
		if (!closeEnough(v.x, expected) || !closeEnough(v.y, expected) || !closeEnough(v.z, expected) ||
		    !closeEnough(v.w, .04f))
		{
			std::fprintf(stderr, "Grid %d sample %u, expected %.7f / wall 0.04, got %.7f %.7f %.7f / %.7f\n", int(grid), i,
			             expected, v.x, v.y, v.z, v.w);
			return false;
		}
	}
	const Float4& layer = values[kSteps + 3];
	if (!closeEnough(layer.x, .25f) || !closeEnough(layer.y, 0) || layer.z < .8f || layer.w < .8f)
	{
		std::fprintf(stderr, "Packed movement bounds failed in case %u, got %.7f %.7f\n", test, layer.x, layer.y);
		return false;
	}
	const Float4 moved = values[kSteps + 1];
	const Float4& direction = values[kSteps + 2];
	if (!closeEnough(direction.x, .5f) || !closeEnough(direction.y, 0.f)
	    || !closeEnough(direction.z, 1.f) || !closeEnough(direction.w, 1.f))
	{
		std::fprintf(stderr, "Second atlas row failed, got %.7f %.7f\n", direction.x, direction.y);
		return false;
	}
	if (!closeEnough(moved.x, .25f) || !closeEnough(moved.y, 0) || !closeEnough(moved.z, 1) || !closeEnough(moved.w, 1))
	{
		std::fprintf(stderr, "Relocation case %u failed, got %.7f %.7f %.7f %.7f\n", test, moved.x, moved.y, moved.z,
		             moved.w);
		return false;
	}
	return true;
}
} // namespace

int main(int argc, char** argv)
{
	const char* shader = argc > 1 ? argv[1] : "Engine/Shaders/HWScripts/CryFX/StaticDDGI.cfi";
	std::ifstream input(shader);
	if (!input)
	{
		std::fprintf(stderr, "Cannot open %s\n", shader);
		return 1;
	}
	std::string source =
	    "Texture2D<float4> GiDiffuseRT : register(t0);\nSamplerState SampStateTrilinearClamp : register(s0);\n";
	source.append(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
	source += kTestShader;
	const D3D_SHADER_MACRO macros[] = {{"PCDX11", "1"}, {nullptr, nullptr}};
	ComPtr<ID3DBlob> code, errors;
	HRESULT hr = D3DCompile(source.data(), source.size(), shader, macros, nullptr, "main", "cs_5_0",
	                        D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
	if (errors)
		std::fputs(static_cast<const char*>(errors->GetBufferPointer()), stderr);
	CHECK_HR(hr);

	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> context;
	CHECK_HR(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr,
	                           &context));
	ComPtr<ID3D11ComputeShader> cs;
	CHECK_HR(device->CreateComputeShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &cs));
	context->CSSetShader(cs.Get(), nullptr, 0);

	Constants constants = {};
	constants.invAtlas = {1.f / kWidth, 1.f / kHeight, 0, 0};
	constants.sampling = {1, .08f, 2, 0};
	constants.origins[0] = {.75f, .5f, .5f, 1};
	constants.origins[1] = {1.75f, 1, 1, .5f};
	constants.sizes[0] = {2, 2, 2, 0};
	constants.sizes[1] = {2, 2, 2, 8};
	constants.params.x = 2;
	constants.params.z = 8;
	constants.origins[3] = {0, 0, 0, 1};
	constants.sizes[3] = {65538, 65538, 65538, 24}; // 2 probes, moved range [0, 1].
	D3D11_BUFFER_DESC buffer = {};
	buffer.ByteWidth = sizeof(constants);
	buffer.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	D3D11_SUBRESOURCE_DATA init = {&constants};
	ComPtr<ID3D11Buffer> cb;
	CHECK_HR(device->CreateBuffer(&buffer, &init, &cb));
	context->CSSetConstantBuffers(0, 1, cb.GetAddressOf());

	D3D11_SAMPLER_DESC samplerDesc = {};
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = samplerDesc.AddressV = samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.MaxLOD = 1;
	ComPtr<ID3D11SamplerState> sampler;
	CHECK_HR(device->CreateSamplerState(&samplerDesc, &sampler));
	context->CSSetSamplers(0, 1, sampler.GetAddressOf());

	buffer.ByteWidth = kSamples * sizeof(Float4);
	buffer.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
	buffer.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	buffer.StructureByteStride = sizeof(Float4);
	ComPtr<ID3D11Buffer> results, readback;
	CHECK_HR(device->CreateBuffer(&buffer, nullptr, &results));
	ComPtr<ID3D11UnorderedAccessView> uav;
	CHECK_HR(device->CreateUnorderedAccessView(results.Get(), nullptr, &uav));
	context->CSSetUnorderedAccessViews(0, 1, uav.GetAddressOf(), nullptr);
	buffer.BindFlags = buffer.MiscFlags = buffer.StructureByteStride = 0;
	buffer.Usage = D3D11_USAGE_STAGING;
	buffer.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	CHECK_HR(device->CreateBuffer(&buffer, nullptr, &readback));

	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = kWidth;
	desc.Height = kHeight;
	desc.MipLevels = desc.ArraySize = desc.SampleDesc.Count = 1;
	desc.Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	constexpr unsigned diagonals[] = {1, 3, 5, 7, 9, 11, 15, 17, 19, 21, 23, 25};
	for (unsigned iteration = 0; iteration < 2 * kMovedCases; ++iteration)
	{
		const unsigned test = iteration % kMovedCases;
		const bool fine = iteration >= kMovedCases;
		const unsigned code = test >= 18 ? diagonals[test - 18] : 0;
		constants.invAtlas.z = float(fine);
		constants.invAtlas.w = float(code);
		if (test == 0)
		{
			constants.origins[1].x = 1.75f;
			constants.params.x = 2;
		}
		const Grid grid = Grid(test % 3);
		if (test == kMovedCases / 2)
		{
			// Put the second grid on its boundary and expose a third, coarser grid.
			constants.origins[1].x = .25f;
			constants.origins[2] = {2.f, 2.f, 2.f, .25f};
			constants.sizes[2] = {2.f, 2.f, 2.f, 24.f};
			constants.params.x = 3;
		}
		constants.params.w = float(test);
		context->UpdateSubresource(cb.Get(), 0, nullptr, &constants, 0, 0);
		const auto pixels = MakeAtlas(grid, test, fine ? 28 : 20, code);
		D3D11_SUBRESOURCE_DATA data = {pixels.data(), kWidth * sizeof(Float4)};
		ComPtr<ID3D11Texture2D> atlas;
		ComPtr<ID3D11ShaderResourceView> srv;
		CHECK_HR(device->CreateTexture2D(&desc, &data, &atlas));
		CHECK_HR(device->CreateShaderResourceView(atlas.Get(), nullptr, &srv));
		context->CSSetShaderResources(0, 1, srv.GetAddressOf());
		context->Dispatch(kSamples, 1, 1);
		context->CopyResource(readback.Get(), results.Get());
		D3D11_MAPPED_SUBRESOURCE map;
		CHECK_HR(context->Map(readback.Get(), 0, D3D11_MAP_READ, 0, &map));
		bool ok = Valid(static_cast<const Float4*>(map.pData), grid, test);
		context->Unmap(readback.Get(), 0);
		if (!ok)
			return 2;
	}
	std::puts("Static DDGI passed on D3D11 WARP: wall, 257 two/three-grid blends, blocked/missing grids, 18 axial and 12 diagonal offsets at both visibility resolutions.");
	return 0;
}
