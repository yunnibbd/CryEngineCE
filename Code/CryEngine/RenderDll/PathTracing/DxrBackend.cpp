// D3D12 is loaded only when a Windows client requests GPU tracing. The
// renderer can keep its original D3D11/D3D12 display device and swap chain.
#include "DxrBackend.h"
#include "GpuScene.h"
#include "LiveFrameState.h"
#define NOMINMAX
#include <windows.h>
#include <dxgi1_4.h>
#include <d3d12.h>
#include <wrl/client.h>
#include "NativeDxgi.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <chrono>
#include <array>
#include "PathTracingCS.h"
#include "DxrSkin.h"
#include "DxrLiveTrace.h"
#include "DxrLiveSpatial.h"
#include "DxrResolve.h"
#include "DxrDetail.h"
#ifdef CRY_PATH_TRACING_D3D12_COMPUTE
#include "ComputeBackend.h"
#include "D3D12ComputeSkin.h"
#include "D3D12ComputeRefit.h"
#include "D3D12ComputeLiveTrace.h"
#include "D3D12ComputeLiveSpatial.h"
#include "D3D12ComputeResolve.h"
#include "D3D12ComputeDetail.h"
#endif

namespace CryPathTracing
{
namespace
{
using Microsoft::WRL::ComPtr;
using Resource = ComPtr<ID3D12Resource>;
using U = uint32_t;
using Size = uint64_t;
using GpuData::Constants;

void Check(HRESULT hr)
{
    if (FAILED(hr)) throw hr;
}

struct D3DLibrary
{
    NativeDxgi dxgi;
    HMODULE module = LoadLibraryExW(L"d3d12.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    ~D3DLibrary() { if (module) FreeLibrary(module); }
};

struct Gpu
{
    D3DLibrary library;
    ComPtr<ID3D12Device5> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12CommandAllocator> allocator;
    ComPtr<ID3D12GraphicsCommandList4> list;
    ComPtr<ID3D12Fence> fence;
    ComPtr<ID3D12RootSignature> signature;
    ComPtr<ID3D12PipelineState> pipeline;
    Size submitted = 0;

    bool Select(VulkanStats* stats = nullptr, bool software = false)
    {
        if (!library.module) return false;
        auto create = reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(library.module, "D3D12CreateDevice"));
        ComPtr<IDXGIFactory1> factory;
        if (!create || FAILED(library.dxgi.Create(IID_PPV_ARGS(&factory)))) return false;
        for (U i = 0; ; ++i)
        {
            ComPtr<IDXGIAdapter1> adapter;
            if (FAILED(factory->EnumAdapters1(i, &adapter))) return false;
            DXGI_ADAPTER_DESC1 desc{};
            if (FAILED(adapter->GetDesc1(&desc)) || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
            ComPtr<ID3D12Device5> candidate;
            if (FAILED(create(adapter.Get(), software ? D3D_FEATURE_LEVEL_11_0 : D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&candidate)))) continue;
            D3D12_FEATURE_DATA_D3D12_OPTIONS5 options{};
            const auto requiredModel=software ? D3D_SHADER_MODEL_6_0 : D3D_SHADER_MODEL_6_5;
            D3D12_FEATURE_DATA_SHADER_MODEL model{requiredModel};
            if ((software || (SUCCEEDED(candidate->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options, sizeof(options))) &&
                options.RaytracingTier >= D3D12_RAYTRACING_TIER_1_1)) &&
                SUCCEEDED(candidate->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &model, sizeof(model))) &&
                model.HighestShaderModel >= requiredModel)
            {
                device = candidate;
                if (stats)
                {
                    WideCharToMultiByte(CP_UTF8,0,desc.Description,-1,stats->adapter,sizeof(stats->adapter),nullptr,nullptr);
                    stats->vendor=desc.VendorId;
                    stats->device=desc.DeviceId;
                }
                return true;
            }
        }
    }

    void InitCommands(D3D12_COMMAND_LIST_TYPE type)
    {
        D3D12_COMMAND_QUEUE_DESC q{};
        q.Type = type;
        Check(device->CreateCommandQueue(&q, IID_PPV_ARGS(&queue)));
        Check(device->CreateCommandAllocator(q.Type, IID_PPV_ARGS(&allocator)));
        Check(device->CreateCommandList(0, q.Type, allocator.Get(), nullptr, IID_PPV_ARGS(&list)));
        Check(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
    }

    void Init()
    {
        InitCommands(D3D12_COMMAND_LIST_TYPE_DIRECT);
        D3D12_ROOT_PARAMETER params[9]{};
        params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        params[0].Constants.Num32BitValues = sizeof(GpuData::StillConstants) / 4;
        for (U i = 0; i < 8; ++i)
        {
            params[i+1].ParameterType = i < 6 ? D3D12_ROOT_PARAMETER_TYPE_SRV : D3D12_ROOT_PARAMETER_TYPE_UAV;
            params[i+1].Descriptor.ShaderRegister = i < 6 ? i : i - 6;
        }
        D3D12_ROOT_SIGNATURE_DESC root{9, params};
        ComPtr<ID3DBlob> blob;
        auto serialize = reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(
            GetProcAddress(library.module, "D3D12SerializeRootSignature"));
        if (!serialize) throw E_NOINTERFACE;
        Check(serialize(&root, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr));
        Check(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&signature)));
        D3D12_COMPUTE_PIPELINE_STATE_DESC desc{};
        desc.pRootSignature = signature.Get();
        desc.CS = {g_PathTracingCS, sizeof(g_PathTracingCS)};
        Check(device->CreateComputePipelineState(&desc, IID_PPV_ARGS(&pipeline)));
    }

    Resource Buffer(Size size, D3D12_RESOURCE_STATES state, D3D12_HEAP_TYPE heap = D3D12_HEAP_TYPE_DEFAULT)
    {
        D3D12_HEAP_PROPERTIES properties{heap};
        properties.CreationNodeMask = properties.VisibleNodeMask = 1;
        D3D12_RESOURCE_DESC desc{};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = std::max<Size>(size, 16);
        desc.Height = desc.MipLevels = desc.DepthOrArraySize = desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        if (heap == D3D12_HEAP_TYPE_DEFAULT) desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        Resource buffer;
        Check(device->CreateCommittedResource(&properties, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&buffer)));
        return buffer;
    }

    Resource Upload(const void* src, size_t bytes)
    {
        auto r = Buffer(bytes, D3D12_RESOURCE_STATE_GENERIC_READ, D3D12_HEAP_TYPE_UPLOAD);
        D3D12_RANGE empty{};
        void* ptr = nullptr;
        Check(r->Map(0, &empty, &ptr));
        if (bytes) std::memcpy(ptr, src, bytes);
        r->Unmap(0, nullptr);
        return r;
    }
    template<class T> Resource Upload(const std::vector<T>& v) { return Upload(v.data(), v.size()*sizeof(T)); }

    void Barrier(ID3D12Resource* resource = nullptr)
    {
        D3D12_RESOURCE_BARRIER b{};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
        b.UAV.pResource = resource;
        list->ResourceBarrier(1, &b);
    }
    void Transition(ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after)
    {
        D3D12_RESOURCE_BARRIER b{};
        b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        b.Transition = {resource, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after};
        list->ResourceBarrier(1, &b);
    }
    void Enqueue()
    {
        Check(list->Close());
        ID3D12CommandList* cmd = list.Get();
        queue->ExecuteCommandLists(1, &cmd);
        Check(queue->Signal(fence.Get(), ++submitted));
    }
    void Wait()
    {
        // Only the private worker waits. Retire all referenced buffers before
        // publishing an image, resetting the allocator or honoring cancellation.
        Check(fence->SetEventOnCompletion(submitted, nullptr));
        if (fence->GetCompletedValue() == UINT64_MAX) throw DXGI_ERROR_DEVICE_REMOVED;
        Check(allocator->Reset());
        Check(list->Reset(allocator.Get(), nullptr));
    }
    void Submit()
    {
        Enqueue();
        Wait();
    }
    Resource Build(const D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS& inputs, Resource& scratch, bool barrierAfter=true)
    {
        D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO info{};
        device->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &info);
        if (!info.ResultDataMaxSizeInBytes) throw E_FAIL;
        Resource result = Buffer(info.ResultDataMaxSizeInBytes, D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE);
        scratch = Buffer(std::max(info.ScratchDataSizeInBytes, info.UpdateScratchDataSizeInBytes),
                         D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC desc{};
        desc.Inputs = inputs;
        desc.DestAccelerationStructureData = result->GetGPUVirtualAddress();
        desc.ScratchAccelerationStructureData = scratch->GetGPUVirtualAddress();
        list->BuildRaytracingAccelerationStructure(&desc, 0, nullptr);
        if (barrierAfter) Barrier(result.Get());
        return result;
    }

    void Trace(const Scene& scene, const Settings& s, const std::atomic<bool>& stop,
               const std::function<void(Image&&)>& publish)
    {
        GpuData::Packed data;
        if (!data.Pack(scene)) throw E_INVALIDARG;
        const auto& [indices, pixels, materials] = data;
        if (stop) return;
        Resource vb = Upload(scene.vertices), ib = Upload(indices), faces = Upload(scene.triangles);
        Resource mtls = Upload(materials), textures = Upload(pixels), lights = Upload(scene.lights);
        D3D12_RAYTRACING_GEOMETRY_DESC geom{};
        geom.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
        geom.Triangles.VertexBuffer = {vb->GetGPUVirtualAddress(), sizeof(Vertex)};
        geom.Triangles.VertexCount = U(scene.vertices.size());
        geom.Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
        geom.Triangles.IndexBuffer = ib->GetGPUVirtualAddress();
        geom.Triangles.IndexCount = U(indices.size());
        geom.Triangles.IndexFormat = DXGI_FORMAT_R32_UINT;
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs{};
        inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
        inputs.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
        inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
        inputs.NumDescs = 1;
        inputs.pGeometryDescs = &geom;
        Resource scratchBL, scratchTL;
        Resource blas = Build(inputs, scratchBL);
        // The snapshot is already in camera-relative world space.
        D3D12_RAYTRACING_INSTANCE_DESC instance{};
        instance.Transform[0][0] = instance.Transform[1][1] = instance.Transform[2][2] = 1;
        instance.InstanceMask = 255;
        instance.AccelerationStructure = blas->GetGPUVirtualAddress();
        Resource instances = Upload(&instance, sizeof(instance));
        inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
        inputs.InstanceDescs = instances->GetGPUVirtualAddress();
        Resource tlas = Build(inputs, scratchTL);
        Submit();
        scratchBL.Reset(); scratchTL.Reset(); ib.Reset(); instances.Reset();

        const size_t bytes = size_t(s.width)*s.height*4;
        auto sum = Buffer(bytes*4, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        auto film = Buffer(bytes, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        auto download = Buffer(bytes, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_HEAP_TYPE_READBACK);
        GpuData::StillConstants constants{GpuData::MakeConstants(scene,s),U(GpuData::HasOpticalShadows(scene)),{}};
        auto& k=constants.view;
        const Resource* srv[] = {&tlas, &vb, &faces, &mtls, &textures, &lights};
        // Bound submissions even at 4K. Cancellation waits for at most one
        // outstanding band, not the requested sample count.
        constexpr U rows = 128;
        for (; k.pass <= s.samples && !stop; ++k.pass)
        {
            bool show = k.pass == s.samples || !(k.pass & (k.pass-1));
            for (k.firstRow = 0; k.firstRow < s.height; k.firstRow += rows)
            {
                if (stop) return;
                list->SetPipelineState(pipeline.Get());
                list->SetComputeRootSignature(signature.Get());
                list->SetComputeRoot32BitConstants(0, sizeof(constants)/4, &constants, 0);
                for (U i = 0; i < 6; ++i) list->SetComputeRootShaderResourceView(i+1, (*srv[i])->GetGPUVirtualAddress());
                list->SetComputeRootUnorderedAccessView(7, sum->GetGPUVirtualAddress());
                list->SetComputeRootUnorderedAccessView(8, film->GetGPUVirtualAddress());
                const U count = std::min(rows, s.height-k.firstRow);
                list->Dispatch((s.width+7)/8, (count+7)/8, 1);
                Barrier();
                if (show && k.firstRow+count == s.height)
                {
                    Transition(film.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
                    list->CopyBufferRegion(download.Get(), 0, film.Get(), 0, bytes);
                    Transition(film.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
                }
                Submit();
            }
            if (!show && !stop) publish({k.pass, {}});
            if (show && !stop)
            {
                Image result;
                result.samples = k.pass;
                result.rgba.resize(bytes);
                D3D12_RANGE range{0, bytes}, empty{};
                void* mapped = nullptr;
                Check(download->Map(0, &range, &mapped));
                std::memcpy(result.rgba.data(), mapped, bytes);
                download->Unmap(0, &empty);
                publish(std::move(result));
            }
        }
    }
};
#include "DxrLive.inl"
} // namespace

std::unique_ptr<IRealtimePathTracer> CreateDxrRealtimePathTracer()
{
    return std::make_unique<DxrLive>();
}
#ifdef CRY_PATH_TRACING_D3D12_COMPUTE
std::unique_ptr<IRealtimePathTracer> CreateD3D12ComputeRealtimePathTracer()
{
    return std::make_unique<DxrLive>(true);
}

bool SupportsD3D12Compute()
{
    Gpu gpu;
    return gpu.Select(nullptr,true);
}
#endif

bool SupportsDXR()
{
    Gpu gpu;
    return gpu.Select();
}

bool RenderDXR(const Scene& scene, const Settings& s, const std::atomic<bool>& stop,
               std::atomic<Device>& device, const std::function<void(Image&&)>& publish)
{
    try
    {
        Gpu gpu;
        if (!gpu.Select())
        {
            device = Device::NoDXR;
            return false;
        }
        if (stop) return true;
        gpu.Init();
        device = Device::DXR;
        gpu.Trace(scene, s, stop, publish);
        return true;
    }
    catch (...)
    {
        device = Device::DXRError;
        return false;
    }
}
} // namespace CryPathTracing
