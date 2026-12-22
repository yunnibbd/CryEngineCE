// Win64 GPU software traversal for progressive stills. A private FL11 device
// keeps the render thread, raster context, DXR and Vulkan queues independent.
#include "ComputeBackend.h"
#include "LiveResolution.h"
#include "GpuScene.h"
#include <algorithm>
#include <array>
#include <thread>
#include <chrono>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d11.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include "NativeDxgi.h"
#include "SoftwareTrace.h"
#include "SoftwareResolve.h"
#include "ComputeSkin.h"
#include "ComputeRefit.h"
#include "ComputeLiveTrace.h"
#include "ComputeLiveSpatial.h"
#include "ComputeResolve.h"
#include "ComputeDetail.h"
#include "ComputeFilm.h"
#include "ComputeFilmHDR.h"
#ifdef CRY_PATH_TRACING_TEST_RAYS
#include "ComputeVerify.h"
#endif

namespace CryPathTracing
{
namespace
{
using Microsoft::WRL::ComPtr;
using U = uint32_t;
struct alignas(16) Params
{
    GpuData::Constants view;
    U filter, stratify;
    CameraOffset offset;
    float strength, indirect;
    U opticalShadows;
};
static_assert(sizeof(Params) == 128);

void Check(HRESULT hr)
{
    if (FAILED(hr)) throw hr;
}

struct Runtime
{
    NativeDxgi dxgi;
    HMODULE dll = LoadLibraryExW(L"d3d11.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    ~Runtime() { if (dll) FreeLibrary(dll); }
};

struct Compute
{
    Runtime runtime;
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGIAdapter1> adapter;
    ComPtr<ID3D11ComputeShader> trace, resolve;
    ComPtr<ID3D11Buffer> params, output, readback;
    ComPtr<ID3D11Query> event, disjoint, begin, end;
    std::array<ComPtr<ID3D11ShaderResourceView>,9> inputs;
    std::array<ComPtr<ID3D11UnorderedAccessView>,4> targets;

    bool Open(ComputeStats& stats, bool live = false)
    {
        if (!runtime.dll) return false;
        auto create = reinterpret_cast<PFN_D3D11_CREATE_DEVICE>(GetProcAddress(runtime.dll,"D3D11CreateDevice"));
        if (!create) return false;
        ComPtr<IDXGIFactory1> factory;
        Check(runtime.dxgi.Create(IID_PPV_ARGS(&factory)));
        const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
        for (U i = 0; ; ++i)
        {
            HRESULT hr = factory->EnumAdapters1(i, adapter.ReleaseAndGetAddressOf());
            if (hr == DXGI_ERROR_NOT_FOUND) return false;
            Check(hr);
            DXGI_ADAPTER_DESC1 info{};
            if (FAILED(adapter->GetDesc1(&info)) || (info.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) continue;
            if (FAILED(create(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr, live ? 0 : D3D11_CREATE_DEVICE_SINGLETHREADED,
                              &level, 1, D3D11_SDK_VERSION, dev.ReleaseAndGetAddressOf(), nullptr,
                              ctx.ReleaseAndGetAddressOf()))) continue;
            WideCharToMultiByte(CP_UTF8, 0, info.Description, -1, stats.adapter, sizeof(stats.adapter), nullptr, nullptr);
            // Only lower the private device's scheduling priority. Do not
            // change the graphics context or the machine's power policy.
            ComPtr<IDXGIDevice> dxgi;
            if (SUCCEEDED(dev.As(&dxgi))) dxgi->SetGPUThreadPriority(-1);
            stats.vendor = info.VendorId;
            stats.device = info.DeviceId;
            return true;
        }
    }

    ComPtr<ID3D11Buffer> Buffer(size_t bytes, U stride, U bind, const void* data = nullptr)
    {
        if (!bytes || bytes > 0x7fffffffu || (stride && bytes/stride > (1u << 27)))
            throw E_OUTOFMEMORY;
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = U(bytes);
        desc.BindFlags = bind;
        desc.Usage = !bind ? D3D11_USAGE_STAGING : data && !(bind & D3D11_BIND_UNORDERED_ACCESS) ?
                     D3D11_USAGE_IMMUTABLE : D3D11_USAGE_DEFAULT;
        if (!bind) desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        if (stride) desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        desc.StructureByteStride = stride;
        D3D11_SUBRESOURCE_DATA src{data,0,0};
        ComPtr<ID3D11Buffer> result;
        Check(dev->CreateBuffer(&desc, data ? &src : nullptr, &result));
        return result;
    }

    template<class T>
    void Input(U slot, const std::vector<T>& data)
    {
        // Texture-free and sky-only scenes still need valid SRVs.
        const T dummy{};
        auto buf = Buffer(std::max<size_t>(1,data.size())*sizeof(T), sizeof(T),
                          D3D11_BIND_SHADER_RESOURCE, data.empty() ? &dummy : data.data());
        Check(dev->CreateShaderResourceView(buf.Get(), nullptr, &inputs[slot]));
        ctx->CSSetShaderResources(slot,1,inputs[slot].GetAddressOf());
    }

    bool Query(D3D11_QUERY type, ComPtr<ID3D11Query>& result)
    {
        const D3D11_QUERY_DESC desc{type,0};
        return SUCCEEDED(dev->CreateQuery(&desc,&result));
    }

    void Prepare(const Scene& scene, const std::vector<ComputeNode>& nodes,
                 const std::vector<SoftwareFace>& primitives, U pixels)
    {
        struct Extra { float scattering; U offset, width, height; };
        static_assert(sizeof(Extra)==16);
        std::vector<GpuData::GpuMaterial> materials;
        materials.reserve(scene.materials.size());
        std::vector<Extra> extra;
        extra.reserve(scene.materials.size());
        size_t texels = 0;
        for (const auto& m : scene.materials)
        {
            GpuData::GpuMaterial packed{};
            if (!GpuData::Packed::Describe(m,texels,packed,[](U,const auto&){})) throw E_INVALIDARG;
            materials.push_back(packed);
            const auto& map = m.softwareEmittance;
            extra.push_back({m.scattering,U(texels),map.width,map.height});
            texels += map.rgba.size()/4;
            if (texels>128u*1024*1024) throw E_OUTOFMEMORY;
        }
        // Bound outstanding allocations on a low-memory GPU. Fallback can
        // reuse the already validated CPU tree without another scene capture.
        const size_t bytes = nodes.size()*sizeof(ComputeNode) + primitives.size()*sizeof(SoftwareFace) +
            scene.vertices.size()*sizeof(Vertex) + scene.triangles.size()*sizeof(Triangle) +
            materials.size()*(sizeof(GpuData::GpuMaterial)+sizeof(Extra)) + texels*4 +
            scene.lights.size()*sizeof(AreaLight) + size_t(pixels)*56;
        ComPtr<IDXGIAdapter3> monitor;
        DXGI_QUERY_VIDEO_MEMORY_INFO memory{};
        if (SUCCEEDED(adapter.As(&monitor)) &&
            SUCCEEDED(monitor->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&memory)) &&
            memory.Budget && (memory.CurrentUsage >= memory.Budget || bytes > memory.Budget-memory.CurrentUsage))
            throw E_OUTOFMEMORY;

        Check(dev->CreateComputeShader(g_SoftwareTrace,sizeof(g_SoftwareTrace),nullptr,&trace));
        Check(dev->CreateComputeShader(g_SoftwareResolve,sizeof(g_SoftwareResolve),nullptr,&resolve));
        Input(0,nodes);
        Input(1,primitives);
        Input(2,scene.vertices);
        Input(3,scene.triangles);
        Input(4,materials);
        // Upload each range straight from the scene. A second contiguous
        // CPU atlas can be hundreds of MiB for a multi-character shot.
        auto atlas = Buffer(std::max<size_t>(1,texels)*4,4,D3D11_BIND_SHADER_RESOURCE);
        auto upload = [&](U offset, const std::vector<uint8_t>& data)
        {
            if (data.empty()) return;
            const D3D11_BOX region{offset*4,0,0,offset*4+U(data.size()),1,1};
            ctx->UpdateSubresource(atlas.Get(),0,&region,data.data(),0,0);
        };
        for (size_t i=0; i<materials.size(); ++i)
        {
            upload(materials[i].offset,scene.materials[i].rgba);
            for (size_t j=0;j<scene.materials[i].characterMaps.size();++j)
                upload(materials[i].characterMaps[j].offset,scene.materials[i].characterMaps[j].rgba);
            upload(extra[i].offset,scene.materials[i].softwareEmittance.rgba);
        }
        Check(dev->CreateShaderResourceView(atlas.Get(),nullptr,&inputs[5]));
        ctx->CSSetShaderResources(5,1,inputs[5].GetAddressOf());
        Input(6,scene.lights);
        Input(7,extra);
        params = Buffer(sizeof(Params),0,D3D11_BIND_CONSTANT_BUFFER);
        ctx->CSSetConstantBuffers(0,1,params.GetAddressOf());
        for (U i=0; i<targets.size(); ++i)
        {
            const U stride = i==3 ? 4 : 16;
            auto buf = Buffer(pixels*stride,stride,D3D11_BIND_UNORDERED_ACCESS);
            Check(dev->CreateUnorderedAccessView(buf.Get(),nullptr,&targets[i]));
            ctx->CSSetUnorderedAccessViews(i,1,targets[i].GetAddressOf(),nullptr);
            if (i==3) output = buf;
        }
        readback = Buffer(pixels*4,0,0);
        if (!Query(D3D11_QUERY_EVENT,event)) throw E_FAIL;
    }

    template<class T>
    bool Wait(ID3D11Query* query, T& result, const std::atomic<bool>& stop)
    {
        while (!stop)
        {
            const HRESULT hr = ctx->GetData(query,&result,sizeof(result),D3D11_ASYNC_GETDATA_DONOTFLUSH);
            Check(hr);
            if (hr==S_OK) return true;
            std::this_thread::sleep_for(std::chrono::microseconds(200));
        }
        return false;
    }

    void Trace(const Scene& scene, const Settings& s, const std::atomic<bool>& stop,
               const std::function<void(Image&&)>& publish, ComputeStats& stats)
    {
        Params c{GpuData::MakeConstants(scene,s),s.filterCPU ? s.filterRadius : 0u,
                 U(s.stratifySoftwareCamera),{},s.filterStrength,s.indirectGain,U(GpuData::HasOpticalShadows(scene))};
        const bool timer = Query(D3D11_QUERY_TIMESTAMP_DISJOINT,disjoint) &&
                           Query(D3D11_QUERY_TIMESTAMP,begin) && Query(D3D11_QUERY_TIMESTAMP,end);
        if (timer)
        {
            ctx->Begin(disjoint.Get());
            ctx->End(begin.Get());
        }
        // Short dispatches and bounded in-flight work let the interactive
        // renderer keep drawing and stop between tiles even on a slow device.
        const U rows = std::max(1u, 32768u/(s.width*8))*8;
        U queued = 0, reported = 0;
        for (c.view.pass=1; c.view.pass<=s.samples && !stop; ++c.view.pass)
        {
            c.offset = CameraPoint(c.view.pass-1);
            ctx->CSSetShader(trace.Get(),nullptr,0);
            for (U y=0; y<s.height && !stop; y+=rows)
            {
                c.view.firstRow = y;
                ctx->UpdateSubresource(params.Get(),0,nullptr,&c,0,0);
                ctx->Dispatch((s.width+7)/8, (std::min(s.height-y,rows)+7)/8, 1);
                ++stats.dispatches;
                if (++queued==3)
                {
                    ctx->End(event.Get());
                    ctx->Flush();
                    BOOL complete = FALSE;
                    if (!Wait(event.Get(),complete,stop)) return;
                    // Only count rows behind the completed fence. Partial
                    // images never enter the display queue.
                    const U finished = c.view.pass - U(y+rows<s.height);
                    if (finished>reported && finished<s.samples)
                    {
                        publish({finished, {}});
                        reported = finished;
                    }
                    queued = 0;
                }
            }
            if (stop) return;
            if (c.view.pass!=s.samples && (c.view.pass & (c.view.pass-1))) continue;
            ctx->CSSetShader(resolve.Get(),nullptr,0);
            ctx->Dispatch((s.width+7)/8,(s.height+7)/8,1);
            ++stats.dispatches;
            ctx->CopyResource(readback.Get(),output.Get());
            Image image;
            image.samples = c.view.pass;
            image.rgba.resize(size_t(s.width)*s.height*4);
            D3D11_MAPPED_SUBRESOURCE map{};
            Check(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&map));
            std::memcpy(image.rgba.data(),map.pData,image.rgba.size());
            ctx->Unmap(readback.Get(),0);
            queued = 0;
            reported = c.view.pass;
            if (!stop) publish(std::move(image));
        }
        if (timer && !stop)
        {
            ctx->End(end.Get());
            ctx->End(disjoint.Get());
            ctx->Flush();
            D3D11_QUERY_DATA_TIMESTAMP_DISJOINT clock{};
            UINT64 a = 0, b = 0;
            if (Wait(disjoint.Get(),clock,stop) && !clock.Disjoint && clock.Frequency &&
                Wait(begin.Get(),a,stop) && Wait(end.Get(),b,stop) && b>=a)
            {
                stats.gpuSpanMs = 1000.*double(b-a)/double(clock.Frequency);
                stats.timestampsValid = true;
            }
        }
    }
};
#include "ComputeLive.inl"
} // namespace

std::unique_ptr<IRealtimePathTracer> CreateComputeRealtimePathTracer()
{
    return std::make_unique<ComputeLive>();
}

#ifdef CRY_PATH_TRACING_TEST_RAYS
bool ReadComputeTestHits(IRealtimePathTracer& compute, std::vector<Float4>& result)
{
    return static_cast<ComputeLive&>(compute).ReadTestHits(result);
}
#endif

bool SupportsCompute()
{
    Compute gpu;
    ComputeStats stats;
    return gpu.Open(stats);
}

bool RenderCompute(const Scene& scene, const Settings& s, const std::vector<ComputeNode>& nodes,
                   const std::vector<SoftwareFace>& primitives, const std::atomic<bool>& stop,
                   std::atomic<Device>& device, const std::function<void(Image&&)>& publish, ComputeStats& stats)
{
    try
    {
        Compute gpu;
        if (!gpu.Open(stats))
        {
            device = Device::NoCompute;
            return false;
        }
        if (stop) return true;
        gpu.Prepare(scene,nodes,primitives,s.width*s.height);
        device = Device::Compute;
        gpu.Trace(scene,s,stop,publish,stats);
        return true;
    }
    catch (HRESULT hr) { stats.result = hr; }
    catch (...) { stats.result = E_FAIL; }
    device = Device::ComputeError;
    return false;
}
} // namespace CryPathTracing
