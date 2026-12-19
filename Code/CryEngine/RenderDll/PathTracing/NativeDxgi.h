#pragma once
#include <windows.h>
#include <dxgi1_4.h>

namespace CryPathTracing
{
// The Vulkan renderer supplies a D3D-compatible factory of its own. Resolve
// the real DXGI entry point explicitly when opening a private Direct3D device.
class NativeDxgi
{
    HMODULE module = LoadLibraryExW(L"dxgi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
public:
    NativeDxgi() = default;
    NativeDxgi(const NativeDxgi&) = delete;
    NativeDxgi& operator=(const NativeDxgi&) = delete;
    ~NativeDxgi() { if (module) FreeLibrary(module); }

    HRESULT Create(REFIID iid, void** factory) const
    {
        using CreateFactory = HRESULT (WINAPI*)(REFIID, void**);
        const auto create = module ? reinterpret_cast<CreateFactory>(GetProcAddress(module, "CreateDXGIFactory1")) : nullptr;
        return create ? create(iid, factory) : E_NOINTERFACE;
    }
};
}
