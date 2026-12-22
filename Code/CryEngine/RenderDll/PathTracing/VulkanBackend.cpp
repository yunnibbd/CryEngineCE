// A snapshot owns its compute resources and has exclusive use of a queue.
// Win64 live sessions can borrow an RT-capable renderer device. Standalone
// and still captures allocate their own device.
#include "VulkanBackend.h"
#include "LiveResolution.h"
#include <CryRenderer/IRealtimePathTracer.h>
#include "PathTracingSkin.h"
#include "PathTracingLiveTrace.h"
#include "PathTracingLiveSpatial.h"
#include "PathTracingResolve.h"
#include "PathTracingDetail.h"
#include <future>
#include <thread>
#ifdef CRY_PATH_TRACING_NRD
#include <NRD.h>
#include "PathTracingNrdTrace.h"
#include "PathTracingNrdSpatial.h"
#include "PathTracingNrdCompose.h"
#endif
#include "GpuScene.h"
#include "PathTracingSpv.h"
#ifdef CRY_PATH_TRACING_VULKAN_COMPUTE
#include "ComputeBackend.h"
#include "LiveFrameState.h"
#include "VulkanComputeSkin.h"
#include "VulkanComputeRefit.h"
#include "VulkanComputeLiveTrace.h"
#include "VulkanComputeLiveSpatial.h"
#include "VulkanComputeResolve.h"
#include "VulkanComputeDetail.h"
#endif
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan_core.h>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <vulkan/vulkan_win32.h>
#else
#include <dlfcn.h>
#endif
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <deque>
#include <mutex>
#include <map>
#include <utility>

namespace CryPathTracing
{
// Owned by a live pipeline and its in-flight sessions. Scene resources,
// devices, adapter selection and queue state always stay session-local.
struct VulkanInstance
{
#ifdef _WIN32
    HMODULE loader = LoadLibraryExW(L"vulkan-1.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
#else
    void* loader = dlopen("libvulkan.so.1", RTLD_LOCAL | RTLD_NOW);
#endif
    VkInstance instance{};
    PFN_vkGetInstanceProcAddr get{};
    PFN_vkDestroyInstance vkDestroyInstance{};
    std::mutex mutex;
    std::map<std::array<uint8_t, VK_UUID_SIZE>, std::vector<uint8_t>> compiledPipelines;

    ~VulkanInstance()
    {
        if (instance && vkDestroyInstance) vkDestroyInstance(instance, nullptr);
#ifdef _WIN32
        if (loader) FreeLibrary(loader);
#else
        if (loader) dlclose(loader);
#endif
    }

    bool Open()
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (instance) return vkDestroyInstance!=nullptr;
        if (!loader) return false;
#ifdef _WIN32
        get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(loader, "vkGetInstanceProcAddr"));
#else
        get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(loader, "vkGetInstanceProcAddr"));
#endif
        if (!get) return false;
        auto version = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(get(nullptr, "vkEnumerateInstanceVersion"));
        auto create = reinterpret_cast<PFN_vkCreateInstance>(get(nullptr, "vkCreateInstance"));
        uint32_t api = 0;
        if (!version || !create || version(&api) != VK_SUCCESS || api < VK_API_VERSION_1_2) return false;
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.pApplicationName = "CryRenderPathTracing";
        app.apiVersion = VK_API_VERSION_1_2;
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        info.pApplicationInfo = &app;
        VkInstance handle{};
        const auto rc = create(&info,nullptr,&handle);
        if (rc!=VK_SUCCESS) throw rc;
        instance = handle;
        vkDestroyInstance = reinterpret_cast<PFN_vkDestroyInstance>(get(instance,"vkDestroyInstance"));
        return vkDestroyInstance!=nullptr;
    }
};

#if defined(_WIN64) || (defined(__linux__) && !defined(__ANDROID__))
// Keep the 1.2-only structures out of the renderer's older Vulkan SDK.
// An incompatible driver or an occupied queue must leave ordinary device
// creation and the independent live-device fallback available.
void* LivePathFactory::TryCreateDevice(void* instance, void* adapter, const void* info,
                                       const void* allocator, uint32_t& reservedFamily)
{
#ifdef _WIN64
    auto loader = GetModuleHandleW(L"vulkan-1.dll");
    if (!loader) return nullptr;
    auto get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(loader,"vkGetInstanceProcAddr"));
#else
    VulkanInstance runtime;
    if (!runtime.loader) return nullptr;
    auto get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(runtime.loader,"vkGetInstanceProcAddr"));
#endif
    if (!get) return nullptr;

    auto vk = static_cast<VkInstance>(instance);
    auto physical = static_cast<VkPhysicalDevice>(adapter);
    auto create = *static_cast<const VkDeviceCreateInfo*>(info);
    if (create.pNext || !create.pEnabledFeatures) return nullptr;
    const auto query = [vk,get](const char* name) { return get(vk,name); };
    auto properties = reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties>(query("vkGetPhysicalDeviceQueueFamilyProperties"));
    auto extensions = reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(query("vkEnumerateDeviceExtensionProperties"));
    auto features = reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2>(query("vkGetPhysicalDeviceFeatures2"));
    auto make = reinterpret_cast<PFN_vkCreateDevice>(query("vkCreateDevice"));
    if (!properties || !extensions || !features || !make) return nullptr;
    uint32_t n = 0;
    if (extensions(physical,nullptr,&n,nullptr)!=VK_SUCCESS || !n) return nullptr;
    std::vector<VkExtensionProperties> available(n);
    if (extensions(physical,nullptr,&n,available.data())!=VK_SUCCESS) return nullptr;
    std::vector<const char*> names;
    for (uint32_t i=0; i<create.enabledExtensionCount; ++i)
        names.push_back(create.ppEnabledExtensionNames[i]);
    for (auto name : {VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
                      VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,VK_KHR_RAY_QUERY_EXTENSION_NAME})
    {
        if (std::none_of(available.begin(),available.end(),[&](const auto& e) {return !std::strcmp(e.extensionName,name);}))
            return nullptr;
        if (std::none_of(names.begin(),names.end(),[&](const char* s) {return !std::strcmp(s,name);}))
            names.push_back(name);
    }
    VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
    VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,&rq};
    VkPhysicalDeviceVulkan12Features vk12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&as};
    VkPhysicalDeviceFeatures2 enabled{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,&vk12};
    features(physical,&enabled);
    if (!rq.rayQuery || !as.accelerationStructure || !vk12.bufferDeviceAddress || !vk12.scalarBlockLayout)
        return nullptr;
    properties(physical,&n,nullptr);
    std::vector<VkQueueFamilyProperties> families(n);
    properties(physical,&n,families.data());
    for (uint32_t i=0; i<create.queueCreateInfoCount; ++i)
    {
        const auto& q = create.pQueueCreateInfos[i];
        if (q.queueCount<2 || q.queueFamilyIndex>=n || q.flags) continue;
        const auto& family = families[q.queueFamilyIndex];
        if (!family.timestampValidBits ||
            (family.queueFlags & (VK_QUEUE_GRAPHICS_BIT|VK_QUEUE_COMPUTE_BIT))!=VK_QUEUE_COMPUTE_BIT) continue;
        vk12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES,&as};
        vk12.bufferDeviceAddress = vk12.scalarBlockLayout = VK_TRUE;
        as = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,&rq};
        as.accelerationStructure = VK_TRUE;
        create.pNext = &vk12;
        create.enabledExtensionCount = uint32_t(names.size());
        create.ppEnabledExtensionNames = names.data();
        VkDevice device{};
        if (make(physical,&create,static_cast<const VkAllocationCallbacks*>(allocator),&device)!=VK_SUCCESS)
            return nullptr;
        reservedFamily = q.queueFamilyIndex;
        return device;
    }
    return nullptr;
}
#endif

namespace
{
using U = uint32_t;
using Size = VkDeviceSize;
constexpr auto Address = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
constexpr auto Storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
constexpr auto BuildInput = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
constexpr auto Local = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
constexpr auto Host = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

void Check(VkResult rc, const char* operation = nullptr)
{
    if (rc == VK_SUCCESS) return;
    if (rc == VK_ERROR_DEVICE_LOST && operation)
    {
        std::fprintf(stderr,"[PathTracingVulkan] %s returned VK_ERROR_DEVICE_LOST (%d)\n",operation,int(rc));
        std::fflush(stderr);
    }
    throw rc;
}

#define INSTANCE_PROCS(X) \
    X(vkEnumeratePhysicalDevices) X(vkGetPhysicalDeviceFeatures2) \
    X(vkGetPhysicalDeviceProperties2) X(vkGetPhysicalDeviceQueueFamilyProperties) \
    X(vkEnumerateDeviceExtensionProperties) X(vkGetPhysicalDeviceMemoryProperties) \
    X(vkGetPhysicalDeviceFormatProperties) X(vkCreateDevice) X(vkGetDeviceProcAddr)
#define DEVICE_PROCS(X) \
    X(vkDestroyDevice) X(vkGetDeviceQueue) X(vkDeviceWaitIdle) X(vkQueueSubmit) X(vkQueueWaitIdle) \
    X(vkCreateFence) X(vkResetFences) X(vkWaitForFences) X(vkDestroyFence) \
    X(vkCreateSemaphore) X(vkDestroySemaphore) \
    X(vkCreateCommandPool) X(vkDestroyCommandPool) X(vkAllocateCommandBuffers) \
    X(vkBeginCommandBuffer) X(vkEndCommandBuffer) X(vkResetCommandPool) \
    X(vkCreateBuffer) X(vkDestroyBuffer) X(vkGetBufferMemoryRequirements) X(vkGetBufferDeviceAddress) \
    X(vkAllocateMemory) X(vkFreeMemory) X(vkBindBufferMemory) X(vkMapMemory) X(vkUnmapMemory) \
    X(vkCreateDescriptorSetLayout) X(vkDestroyDescriptorSetLayout) X(vkCreateDescriptorPool) \
    X(vkDestroyDescriptorPool) X(vkAllocateDescriptorSets) X(vkUpdateDescriptorSets) \
    X(vkCreateShaderModule) X(vkDestroyShaderModule) X(vkCreatePipelineLayout) X(vkDestroyPipelineLayout) \
    X(vkCreateComputePipelines) X(vkDestroyPipeline) X(vkCmdPipelineBarrier) X(vkCmdBindPipeline) \
    X(vkCreatePipelineCache) X(vkGetPipelineCacheData) X(vkDestroyPipelineCache) \
    X(vkCmdBindDescriptorSets) X(vkCmdPushConstants) X(vkCmdDispatch) X(vkCmdCopyBuffer) \
    X(vkCreateQueryPool) X(vkDestroyQueryPool) X(vkCmdResetQueryPool) X(vkCmdWriteTimestamp) X(vkGetQueryPoolResults)
#define RAY_PROCS(X) \
    X(vkGetAccelerationStructureBuildSizesKHR) X(vkGetAccelerationStructureDeviceAddressKHR) \
    X(vkCreateAccelerationStructureKHR) X(vkDestroyAccelerationStructureKHR) X(vkCmdBuildAccelerationStructuresKHR)

struct Buffer
{
    VkBuffer handle{};
    VkDeviceMemory memory{};
    VkDeviceAddress addr{};
    Size size{};
    void* mapped{};
};

struct Gpu
{
#define DECLARE(name) PFN_##name name{};
    INSTANCE_PROCS(DECLARE)
    DEVICE_PROCS(DECLARE)
    RAY_PROCS(DECLARE)
#undef DECLARE

    std::shared_ptr<VulkanInstance> runtime;
    VkInstance instance{};
    VkDevice device{};
    VkQueue queue{};
    VkCommandPool commandPool{};
    VkCommandBuffer cmd{}, stages[2]{};
    bool computeOnly = false;
    bool borrowed = false;
    U graphicsFamily = VK_QUEUE_FAMILY_IGNORED;
    VkDescriptorPool descriptors{};
    VkDescriptorSetLayout setLayout{};
    VkDescriptorSet set{};
    VkPipelineLayout layout{};
    VkPipeline pipeline{};
    VkPipelineCache pipelineCache{};
    bool ownsPipelineCache = false;
    std::array<uint8_t, VK_UUID_SIZE> pipelineUuid{};
    VkQueryPool queries{};
    VkAccelerationStructureKHR blas{}, tlas{};
    std::vector<VkAccelerationStructureKHR> liveBlas;
    VkFence frameFence{};
    VkPipeline skinPipeline{}, filterPipeline{};
    VkPipeline detailPipeline{}, spatialPipeline{};
    VkPipeline refitPipeline{};
    VkPhysicalDeviceMemoryProperties memory{};
    VkPhysicalDeviceAccelerationStructurePropertiesKHR limits{};
    VkPhysicalDeviceLimits core{};
    bool integrated = false;
    bool canExport = false;
#ifdef CRY_PATH_TRACING_NRD
    VkPhysicalDevice nrdAdapter{};
#endif
    U queueFamily = 0;
    uint8_t driver[VK_UUID_SIZE]{};
    VkSemaphore ready[ISharedFilm::Slots]{};
    U timestampBits{};
    std::deque<Buffer> buffers;

    Gpu() = default;
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;
    void OpenPipelineCache(const VkPhysicalDeviceProperties& properties, const ISharedFilm::NativeQueue* native)
    {
        if (native && native->pipelineCache)
        {
            pipelineCache = static_cast<VkPipelineCache>(native->pipelineCache);
            return;
        }
        std::copy_n(properties.pipelineCacheUUID,pipelineUuid.size(),pipelineUuid.begin());
        VkPipelineCacheCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
        std::lock_guard<std::mutex> lock(runtime->mutex);
        const auto found = runtime->compiledPipelines.find(pipelineUuid);
        if (found!=runtime->compiledPipelines.end())
        {
            info.initialDataSize = found->second.size();
            info.pInitialData = found->second.data();
        }
        auto result = vkCreatePipelineCache(device,&info,nullptr,&pipelineCache);
        if (result!=VK_SUCCESS && info.initialDataSize)
        {
            info.initialDataSize = 0;
            info.pInitialData = nullptr;
            result = vkCreatePipelineCache(device,&info,nullptr,&pipelineCache);
        }
        ownsPipelineCache = result==VK_SUCCESS;
        if (!ownsPipelineCache) pipelineCache = VK_NULL_HANDLE;
    }
    void RememberPipelineCache()
    {
        if (!ownsPipelineCache || !pipelineCache) return;
        // Driver-owned data is portable only across devices with the same
        // pipeline-cache UUID. Publish after compilation so a background
        // replacement can use the data before this session is retired.
        size_t bytes = 0;
        if (vkGetPipelineCacheData(device,pipelineCache,&bytes,nullptr)==VK_SUCCESS &&
            bytes && bytes<=64u*1024u*1024u)
        {
            try
            {
                std::vector<uint8_t> data(bytes);
                size_t size = data.size();
                if (vkGetPipelineCacheData(device,pipelineCache,&size,data.data())==VK_SUCCESS)
                {
                    data.resize(size);
                    std::lock_guard<std::mutex> lock(runtime->mutex);
                    auto& cached=runtime->compiledPipelines[pipelineUuid];
                    if (data.size()>=cached.size()) cached=std::move(data);
                }
            }
            catch (...) {} // A cache allocation must never break shutdown.
        }
    }
    void ClosePipelineCache()
    {
        if (!ownsPipelineCache || !pipelineCache) return;
        RememberPipelineCache();
        vkDestroyPipelineCache(device,pipelineCache,nullptr);
        pipelineCache = VK_NULL_HANDLE;
    }
    ~Gpu()
    {
        if (device && vkDestroyDevice)
        {
            if (queue)
            {
                if (borrowed) vkQueueWaitIdle(queue);
                else vkDeviceWaitIdle(device);
            }
            ClosePipelineCache();
            if (commandPool) vkDestroyCommandPool(device, commandPool, nullptr);
            if (queries) vkDestroyQueryPool(device, queries, nullptr);
            if (skinPipeline) vkDestroyPipeline(device, skinPipeline, nullptr);
            if (filterPipeline) vkDestroyPipeline(device, filterPipeline, nullptr);
            if (spatialPipeline) vkDestroyPipeline(device, spatialPipeline, nullptr);
            if (detailPipeline) vkDestroyPipeline(device, detailPipeline, nullptr);
            if (refitPipeline) vkDestroyPipeline(device, refitPipeline, nullptr);
            if (frameFence) vkDestroyFence(device, frameFence, nullptr);
            for (auto sem : ready)
                if (sem) vkDestroySemaphore(device, sem, nullptr);
            if (pipeline) vkDestroyPipeline(device, pipeline, nullptr);
            if (layout) vkDestroyPipelineLayout(device, layout, nullptr);
            if (descriptors) vkDestroyDescriptorPool(device, descriptors, nullptr);
            if (setLayout) vkDestroyDescriptorSetLayout(device, setLayout, nullptr);
            if (tlas) vkDestroyAccelerationStructureKHR(device, tlas, nullptr);
            for (auto handle : liveBlas)
                if (handle) vkDestroyAccelerationStructureKHR(device, handle, nullptr);
            if (blas) vkDestroyAccelerationStructureKHR(device, blas, nullptr);
            for (Buffer& b : buffers)
            {
                if (b.mapped) vkUnmapMemory(device, b.memory);
                if (b.handle) vkDestroyBuffer(device, b.handle, nullptr);
                if (b.memory) vkFreeMemory(device, b.memory, nullptr);
            }
            if (!borrowed) vkDestroyDevice(device, nullptr);
        }
    }

#ifdef _WIN32
    bool CanShareFilm(VkPhysicalDevice adapter, PFN_vkGetInstanceProcAddr get,
                      const std::vector<VkExtensionProperties>& extensions) const
    {
        const auto supported = [&](const char* name) {
            return std::any_of(extensions.begin(),extensions.end(),[&](const auto& e) {
                return !std::strcmp(name,e.extensionName);
            });
        };
        if (!supported(VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME) ||
            !supported(VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME)) return false;
        auto query = reinterpret_cast<PFN_vkGetPhysicalDeviceExternalBufferProperties>(
            get(instance,"vkGetPhysicalDeviceExternalBufferProperties"));
        auto semQuery = reinterpret_cast<PFN_vkGetPhysicalDeviceExternalSemaphoreProperties>(
            get(instance,"vkGetPhysicalDeviceExternalSemaphoreProperties"));
        if (!query || !semQuery) return false;

        VkPhysicalDeviceExternalBufferInfo bi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO};
        bi.usage = Storage | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        bi.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
        VkExternalBufferProperties bp{VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES};
        query(adapter,&bi,&bp);
        const auto flags = bp.externalMemoryProperties.externalMemoryFeatures;
        if (!(flags & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) ||
            !(flags & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) ||
            (flags & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT)) return false;

        VkPhysicalDeviceExternalSemaphoreInfo si{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO};
        si.handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT;
        VkExternalSemaphoreProperties sp{VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES};
        semQuery(adapter,&si,&sp);
        return (sp.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) &&
               (sp.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT);
    }
#endif

    bool Select(const uint8_t* uuid, VulkanStats& stats, bool share = false, [[maybe_unused]] bool live = false,
                const ISharedFilm::NativeQueue* native = nullptr, bool* probe = nullptr, bool software = false)
    {
        if (!runtime) runtime = std::make_shared<VulkanInstance>();
        PFN_vkGetInstanceProcAddr get = nullptr;
#if defined(_WIN64) || (defined(__linux__) && !defined(__ANDROID__))
        if (native)
        {
            if (!runtime->loader) return false;
#ifdef _WIN64
            get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(GetProcAddress(runtime->loader,"vkGetInstanceProcAddr"));
#else
            get = reinterpret_cast<PFN_vkGetInstanceProcAddr>(dlsym(runtime->loader,"vkGetInstanceProcAddr"));
#endif
            if (!get) return false;
            instance = static_cast<VkInstance>(native->instance);
        }
        else
#endif
        {
            if (!runtime->Open()) return false;
            get = runtime->get;
            instance = runtime->instance;
        }
#define LOAD(name) name = reinterpret_cast<PFN_##name>(get(instance, #name)); if (!name) return false;
        INSTANCE_PROCS(LOAD)
#undef LOAD
        U count = 0;
        Check(vkEnumeratePhysicalDevices(instance, &count, nullptr));
        std::vector<VkPhysicalDevice> adapters(count);
        Check(vkEnumeratePhysicalDevices(instance, &count, adapters.data()));
        for (VkPhysicalDevice gpu : adapters)
        {
            if (native && gpu!=native->adapter) continue;
            VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
            VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
            vkGetPhysicalDeviceProperties2(gpu, &props);
            const auto& p = props.properties;
            if (p.apiVersion < VK_API_VERSION_1_2 || p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ||
                (uuid && std::memcmp(id.deviceUUID, uuid, VK_UUID_SIZE))) continue;
            const char* required[] = {VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
                VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME};
            U n = 0;
            Check(vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, nullptr));
            std::vector<VkExtensionProperties> exts(n);
            Check(vkEnumerateDeviceExtensionProperties(gpu, nullptr, &n, exts.data()));
            if (!software && !std::all_of(std::begin(required), std::end(required), [&](const char* name) {
                return std::any_of(exts.begin(), exts.end(), [&](const auto& e) {
                    return !std::strcmp(name, e.extensionName);
                });
            })) continue;

            VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
            VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq};
            VkPhysicalDeviceVulkan12Features vk12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, software ? nullptr : &as};
            VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &vk12};
            vkGetPhysicalDeviceFeatures2(gpu, &features);
            VkFormatProperties format{};
            vkGetPhysicalDeviceFormatProperties(gpu, VK_FORMAT_R32G32B32_SFLOAT, &format);
            const U storageCount = software ? 19u : 7u;
            if (!vk12.scalarBlockLayout || (!software &&
                (!rq.rayQuery || !as.accelerationStructure || !vk12.bufferDeviceAddress ||
                 !(format.bufferFeatures & VK_FORMAT_FEATURE_ACCELERATION_STRUCTURE_VERTEX_BUFFER_BIT_KHR))) ||
                p.limits.maxPerStageDescriptorStorageBuffers < storageCount ||
                p.limits.maxDescriptorSetStorageBuffers < storageCount)
                continue;
            vkGetPhysicalDeviceQueueFamilyProperties(gpu, &n, nullptr);
            std::vector<VkQueueFamilyProperties> families(n);
            vkGetPhysicalDeviceQueueFamilyProperties(gpu, &n, families.data());
            U q = 0;
            while (q < n && !(families[q].queueFlags & VK_QUEUE_COMPUTE_BIT)) ++q;
            if (q == n) continue;
            if (probe)
            {
                // A capability query must not create queues or reserve the live device.
#ifdef CRY_PATH_TRACING_NRD
                *probe = !software && features.features.shaderStorageImageReadWithoutFormat &&
                         features.features.shaderStorageImageWriteWithoutFormat &&
                         features.features.shaderStorageImageExtendedFormats;
#endif
                return true;
            }
            // Live rendering overlaps the external graphics queue. Keep the
            // general family for stills and when no timed compute queue exists.
            if (live)
                for (U i=0; i<n; ++i)
                    if (families[i].timestampValidBits && families[i].queueCount &&
                        (families[i].queueFlags & (VK_QUEUE_GRAPHICS_BIT|VK_QUEUE_COMPUTE_BIT)) == VK_QUEUE_COMPUTE_BIT)
                    {
                        q=i;
                        break;
                    }
            if (native)
            {
                q = native->family;
                if (q>=n || native->index>=families[q].queueCount || !(families[q].queueFlags & VK_QUEUE_COMPUTE_BIT))
                    return false;
            }
            computeOnly = !(families[q].queueFlags & VK_QUEUE_GRAPHICS_BIT);
            timestampBits = families[q].timestampValidBits;
            limits = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
            id.pNext = software ? nullptr : &limits;
            vkGetPhysicalDeviceProperties2(gpu, &props);
            core = p.limits;
            integrated = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU;
            vkGetPhysicalDeviceMemoryProperties(gpu, &memory);
            std::memcpy(stats.uuid, id.deviceUUID, VK_UUID_SIZE);
            std::memcpy(stats.adapter, p.deviceName, sizeof(stats.adapter));
            stats.apiVersion = p.apiVersion;
            stats.vendor = p.vendorID;
            stats.device = p.deviceID;
            const float priority = .25f;
            VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
            queueInfo.queueFamilyIndex = q;
            queueInfo.queueCount = 1;
            queueInfo.pQueuePriorities = &priority;
            // Request only the four features used by the compute integrator.
            vk12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, software ? nullptr : &as};
            vk12.scalarBlockLayout = VK_TRUE;
            vk12.bufferDeviceAddress = software ? VK_FALSE : VK_TRUE;
            as = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq};
            as.accelerationStructure = VK_TRUE;
            VkDeviceCreateInfo createInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &vk12};
#ifdef CRY_PATH_TRACING_NRD
            // Only the private live compute device can opt into NRD. Failing
            // any of these checks leaves the built-in pipeline available.
            VkPhysicalDeviceFeatures extra{};
            if (!software && live && features.features.shaderStorageImageReadWithoutFormat &&
                features.features.shaderStorageImageWriteWithoutFormat &&
                features.features.shaderStorageImageExtendedFormats)
            {
                nrdAdapter = gpu;
                extra.shaderStorageImageReadWithoutFormat = VK_TRUE;
                extra.shaderStorageImageWriteWithoutFormat = VK_TRUE;
                extra.shaderStorageImageExtendedFormats = VK_TRUE;
                createInfo.pEnabledFeatures = &extra;
            }
#endif
            createInfo.queueCreateInfoCount = 1;
            createInfo.pQueueCreateInfos = &queueInfo;
            createInfo.enabledExtensionCount = software ? 0 : U(std::size(required));
            createInfo.ppEnabledExtensionNames = software ? nullptr : required;
            queueFamily = q;
            std::memcpy(driver,id.driverUUID,VK_UUID_SIZE);
#ifdef _WIN32
            if (!software && !native && share && !integrated && CanShareFilm(gpu,get,exts))
            {
                std::array<const char*,std::size(required)+2> names{};
                std::copy(std::begin(required),std::end(required),names.begin());
                names[std::size(required)] = VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME;
                names[std::size(required)+1] = VK_KHR_EXTERNAL_SEMAPHORE_WIN32_EXTENSION_NAME;
                auto ci = createInfo;
                ci.enabledExtensionCount = U(names.size());
                ci.ppEnabledExtensionNames = names.data();
                canExport = vkCreateDevice(gpu,&ci,nullptr,&device)==VK_SUCCESS;
            }
#endif
            if (native)
            {
                borrowed = true;
                graphicsFamily = native->graphicsFamily;
                device = static_cast<VkDevice>(native->device);
            }
            else if (!canExport) Check(vkCreateDevice(gpu, &createInfo, nullptr, &device));
#define LOAD(name) name = reinterpret_cast<PFN_##name>(vkGetDeviceProcAddr(device, #name)); if (!name) throw VK_ERROR_EXTENSION_NOT_PRESENT;
            DEVICE_PROCS(LOAD)
            if (!software) { RAY_PROCS(LOAD) }
#undef LOAD
            OpenPipelineCache(p, native);
            vkGetDeviceQueue(device, q, native ? native->index : 0, &queue);
            VkCommandPoolCreateInfo pool{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
            pool.queueFamilyIndex = q;
            Check(vkCreateCommandPool(device, &pool, nullptr, &commandPool));
            VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
            alloc.commandPool = commandPool;
            alloc.commandBufferCount = live ? 2 : 1;
            Check(vkAllocateCommandBuffers(device, &alloc, stages));
            cmd = stages[0];
            if (timestampBits)
            {
                VkQueryPoolCreateInfo qp{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
                qp.queryType = VK_QUERY_TYPE_TIMESTAMP;
                qp.queryCount = 6;
                Check(vkCreateQueryPool(device, &qp, nullptr, &queries));
            }
            return true;
        }
        return false;
    }
    Buffer& Allocate(Size bytes, VkBufferUsageFlags usage, VkMemoryPropertyFlags flags, VkMemoryPropertyFlags prefer = 0,
                     ISharedFilm::Export* shared = nullptr, bool film = false)
    {
        if ((usage & Storage) && bytes > core.maxStorageBufferRange) throw VK_ERROR_OUT_OF_DEVICE_MEMORY;
        auto& b = buffers.emplace_back();
        b.size = std::max<Size>(bytes, 16);
        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        info.size = b.size;
        info.usage = usage;
        VkExternalMemoryBufferCreateInfo external{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
        external.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
        if (shared) info.pNext = &external;
        const U families[] = {queueFamily, graphicsFamily};
        if (film && borrowed && queueFamily!=graphicsFamily)
        {
            info.sharingMode = VK_SHARING_MODE_CONCURRENT;
            info.queueFamilyIndexCount = 2;
            info.pQueueFamilyIndices = families;
        }
        Check(vkCreateBuffer(device, &info, nullptr, &b.handle));
        VkMemoryRequirements needs{};
        vkGetBufferMemoryRequirements(device, b.handle, &needs);
        U index = memory.memoryTypeCount;
        for (U i=0; i<memory.memoryTypeCount; ++i)
        {
            const auto f = memory.memoryTypes[i].propertyFlags;
            if (!(needs.memoryTypeBits & (1u << i)) || (f & flags)!=flags) continue;
            if (index==memory.memoryTypeCount) index=i;
            if ((f & prefer)==prefer) { index=i; break; }
        }
        if (index == memory.memoryTypeCount) throw VK_ERROR_FEATURE_NOT_PRESENT;
        VkMemoryAllocateFlagsInfo address{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
        address.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.pNext = (usage & Address) ? &address : nullptr;
        alloc.allocationSize = needs.size;
        alloc.memoryTypeIndex = index;
        VkExportMemoryAllocateInfo exportInfo{VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO};
        if (shared)
        {
            exportInfo.handleTypes = external.handleTypes;
            exportInfo.pNext = alloc.pNext;
            alloc.pNext = &exportInfo;
            shared->memoryType = index;
            shared->allocationSize = needs.size;
        }
        Check(vkAllocateMemory(device, &alloc, nullptr, &b.memory),"vkAllocateMemory");
        Check(vkBindBufferMemory(device, b.handle, b.memory, 0),"vkBindBufferMemory");
        if (usage & Address)
        {
            VkBufferDeviceAddressInfo location{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
            location.buffer = b.handle;
            b.addr = vkGetBufferDeviceAddress(device, &location);
            if (!b.addr) throw VK_ERROR_INITIALIZATION_FAILED;
        }
        return b;
    }

    template<class T>
    const Buffer& Upload(const std::vector<T>& data, VkBufferUsageFlags usage = Storage)
    {
        const Size bytes = sizeof(T)*data.size();
        const Buffer& b = Allocate(bytes, usage, Host);
        if (bytes)
        {
            void* dst = nullptr;
            Check(vkMapMemory(device, b.memory, 0, bytes, 0, &dst));
            std::memcpy(dst, data.data(), size_t(bytes));
            vkUnmapMemory(device, b.memory);
        }
        return b;
    }

    void Begin(U timestamps = 2)
    {
        cmd = stages[0];
        Check(vkResetCommandPool(device, commandPool, 0),"vkResetCommandPool");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        Check(vkBeginCommandBuffer(cmd, &begin));
        if (queries)
        {
            vkCmdResetQueryPool(cmd, queries, 0, timestamps==5 ? 6 : timestamps);
            vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queries, 0);
        }
    }

    void Mark(U index)
    {
        if (queries) vkCmdWriteTimestamp(cmd, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queries, index);
    }

    // Let a pose/refit batch start while the CPU records the denoiser.
    // The AS->compute barrier at the end of that batch also covers later
    // submissions on this queue. A single final fence owns both buffers.
    void KickGeometry()
    {
        Check(vkEndCommandBuffer(cmd));
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        Check(vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE),"vkQueueSubmit (geometry)");
        cmd = stages[1];
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        Check(vkBeginCommandBuffer(cmd, &begin));
    }

    void Enqueue(bool live, VkSemaphore signal = VK_NULL_HANDLE)
    {
        Mark(live ? 4 : 1);
        Check(vkEndCommandBuffer(cmd));
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        if (signal)
        {
            submit.signalSemaphoreCount = 1;
            submit.pSignalSemaphores = &signal;
        }
        if (live)
        {
            Check(vkResetFences(device, 1, &frameFence),"vkResetFences");
            Check(vkQueueSubmit(queue, 1, &submit, frameFence),"vkQueueSubmit (live frame)");
        }
        else
        {
            Check(vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE),"vkQueueSubmit (initial build or still)");
        }
    }

    double Finish(LiveStats* live = nullptr, bool spatial = true)
    {
        if (live)
        {
            using Clock = std::chrono::steady_clock;
            const auto start = Clock::now();
            Check(vkWaitForFences(device, 1, &frameFence, VK_TRUE, UINT64_MAX),"vkWaitForFences (live frame)");
            live->waitMs = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        }
        else Check(vkQueueWaitIdle(queue),"vkQueueWaitIdle (initial build or still)");
        if (!queries) return 0;
        const U count = live ? (live->restirGI && spatial ? 6 : 5) : 2;
        uint64_t t[6]{};
        Check(vkGetQueryPoolResults(device, queries, 0, count, sizeof(t), t, sizeof(t[0]),
                                    VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT),"vkGetQueryPoolResults");
        const uint64_t mask = ~uint64_t(0) >> (64 - timestampBits);
        auto ms = [&](U a, U b) { return double((t[b] - t[a]) & mask) * core.timestampPeriod * 1.e-6; };
        if (live)
        {
            if (live->dirtyParts) live->structureMs += ms(0,1);
            live->traceMs = ms(live->dirtyParts ? 1 : 0,2);
            live->spatialMs = count == 6 ? ms(5,2) : 0.;
            live->filterMs = ms(2,live->directOutput ? 4 : 3);
            live->copyMs = live->directOutput ? 0. : ms(3,4);
        }
        return ms(0,count-1);
    }

    double Submit()
    {
        Enqueue(false);
        return Finish();
    }

    void Barrier(VkPipelineStageFlags from, VkAccessFlags writes, VkPipelineStageFlags to, VkAccessFlags reads)
    {
        VkMemoryBarrier dependency{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
        dependency.srcAccessMask = writes;
        dependency.dstAccessMask = reads;
        vkCmdPipelineBarrier(cmd, from, to, 0, 1, &dependency, 0, nullptr, 0, nullptr);
    }

    // Geometry and scratch ranges in a batch are disjoint. The range pointers
    // are fixed up after insertion so vector growth cannot invalidate them.
    struct Batch
    {
        std::vector<VkAccelerationStructureBuildGeometryInfoKHR> jobs;
        std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges;
        std::vector<const VkAccelerationStructureBuildRangeInfoKHR*> pointers;
    };
    void FlushBatch(Batch& batch)
    {
        for (const auto& range : batch.ranges) batch.pointers.push_back(&range);
        vkCmdBuildAccelerationStructuresKHR(cmd, U(batch.jobs.size()), batch.jobs.data(), batch.pointers.data());
        Barrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        batch.jobs.clear();
        batch.pointers.clear();
        batch.ranges.clear();
    }

    void BuildAS(const VkAccelerationStructureGeometryKHR& geometry, U primitives,
                 VkAccelerationStructureTypeKHR type, VkAccelerationStructureKHR& output,
                 VkDeviceAddress* persistentScratch = nullptr, bool refit = false, Batch* batch = nullptr)
    {
        VkAccelerationStructureBuildGeometryInfoKHR build{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        build.type = type;
        build.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
        if (persistentScratch) build.flags |= VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;
        build.mode = refit ? VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR : VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        build.geometryCount = 1;
        build.pGeometries = &geometry;
        if (refit)
        {
            build.srcAccelerationStructure = output;
            build.scratchData.deviceAddress = *persistentScratch;
        }
        else if (persistentScratch && output && *persistentScratch)
        {
            // Fixed-topology live rebuild: refresh the BVH hierarchy in its
            // existing allocation. The initial build reserved max(build,update)
            // scratch, and the previous submission has already completed.
            build.scratchData.deviceAddress = *persistentScratch;
        }
        else
        {
            VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
            vkGetAccelerationStructureBuildSizesKHR(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &build, &primitives, &sizes);
            VkAccelerationStructureCreateInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
            info.type = type;
            info.size = sizes.accelerationStructureSize;
            info.buffer = Allocate(info.size, Address | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, Local).handle;
            Check(vkCreateAccelerationStructureKHR(device, &info, nullptr, &output),"vkCreateAccelerationStructureKHR");
            const Size mask = limits.minAccelerationStructureScratchOffsetAlignment - 1;
            auto scratch = Allocate(std::max(sizes.buildScratchSize, sizes.updateScratchSize) + mask, Storage | Address, Local).addr;
            build.scratchData.deviceAddress = (scratch + mask) & ~mask;
            if (persistentScratch) *persistentScratch = build.scratchData.deviceAddress;
        }
        build.dstAccelerationStructure = output;
        VkAccelerationStructureBuildRangeInfoKHR range{};
        range.primitiveCount = primitives;
        if (batch)
        {
            batch->jobs.push_back(build);
            batch->ranges.push_back(range);
            return;
        }
        const auto* ptr = &range;
        vkCmdBuildAccelerationStructuresKHR(cmd, 1, &build, &ptr);
        Barrier(VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                type == VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR ?
                    VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR : VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR);
    }

    void BuildScene(const Buffer& vertices, const Buffer& indices, U triangles)
    {
        if (triangles > limits.maxPrimitiveCount) throw VK_ERROR_OUT_OF_DEVICE_MEMORY;
        VkAccelerationStructureGeometryKHR geometry{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
        geometry.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        auto& mesh = geometry.geometry.triangles;
        mesh.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
        mesh.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        mesh.vertexData.deviceAddress = vertices.addr;
        mesh.vertexStride = sizeof(Vertex);
        mesh.maxVertex = U(vertices.size / sizeof(Vertex)) - 1;
        mesh.indexType = VK_INDEX_TYPE_UINT32;
        mesh.indexData.deviceAddress = indices.addr;
        // Leave triangles non-opaque. The shared integrator evaluates opacity
        // for both camera hits and shadow candidates before committing a hit.
        BuildAS(geometry, triangles, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, blas);
        VkAccelerationStructureDeviceAddressInfoKHR ref{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ref.accelerationStructure = blas;
        VkAccelerationStructureInstanceKHR inst{};
        inst.transform.matrix[0][0] = inst.transform.matrix[1][1] = inst.transform.matrix[2][2] = 1;
        inst.mask = 255;
        inst.accelerationStructureReference = vkGetAccelerationStructureDeviceAddressKHR(device, &ref);
        if (!inst.accelerationStructureReference) throw VK_ERROR_INITIALIZATION_FAILED;
        VkAccelerationStructureGeometryKHR top{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
        top.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        top.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        top.geometry.instances.data.deviceAddress = Upload(std::vector<VkAccelerationStructureInstanceKHR>{inst}, Address | BuildInput).addr;
        BuildAS(top, 1, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tlas);
    }

    template<size_t N>
    void BindLayout(const std::array<const Buffer*, N>& data, U pushBytes)
    {
        VkDescriptorSetLayoutBinding bindings[N+1]{};
        for (U i = 0; i <= N; ++i)
        {
            bindings[i].binding = i;
            bindings[i].descriptorType = i ? VK_DESCRIPTOR_TYPE_STORAGE_BUFFER : VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
            bindings[i].descriptorCount = 1;
            bindings[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        }
        VkDescriptorSetLayoutCreateInfo desc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        desc.pBindings = bindings;
        desc.bindingCount = N+1;
        Check(vkCreateDescriptorSetLayout(device, &desc, nullptr, &setLayout));
        VkDescriptorPoolSize sizes[] = {{bindings[0].descriptorType, 1}, {bindings[1].descriptorType, U(N)}};
        VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pool.poolSizeCount = 2;
        pool.pPoolSizes = sizes;
        pool.maxSets = 1;
        Check(vkCreateDescriptorPool(device, &pool, nullptr, &descriptors));
        VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        alloc.descriptorPool = descriptors;
        alloc.descriptorSetCount = 1;
        alloc.pSetLayouts = &setLayout;
        Check(vkAllocateDescriptorSets(device, &alloc, &set));

        VkWriteDescriptorSetAccelerationStructureKHR accel{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
        accel.accelerationStructureCount = 1;
        accel.pAccelerationStructures = &tlas;
        VkDescriptorBufferInfo buffersInfo[N]{};
        VkWriteDescriptorSet writes[N+1]{};
        for (U i = 0; i <= N; ++i)
        {
            auto& w = writes[i];
            w.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            w.dstSet = set;
            w.dstBinding = i;
            w.descriptorType = bindings[i].descriptorType;
            w.descriptorCount = 1;
            if (!i) w.pNext = &accel;
            else
            {
                auto& b = buffersInfo[i-1];
                b.buffer = data[i-1]->handle;
                b.range = data[i-1]->size;
                w.pBufferInfo = &b;
            }
        }
        // The pose kernel does not use binding zero. A live session
        // writes it once its first, already posed, TLAS has been built.
        const U first = tlas ? 0 : 1;
        vkUpdateDescriptorSets(device, U(N)+1-first, writes+first, 0, nullptr);

        VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0, pushBytes};
        VkPipelineLayoutCreateInfo plan{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        plan.setLayoutCount = 1;
        plan.pSetLayouts = &setLayout;
        plan.pushConstantRangeCount = 1;
        plan.pPushConstantRanges = &range;
        Check(vkCreatePipelineLayout(device, &plan, nullptr, &layout));
    }

    template<size_t N>
    void CreateCompute(const unsigned char (&binary)[N], const char* entry, VkPipeline& output, const U* specialization = nullptr)
    {
        static_assert(N % 4 == 0);
        CreateKernel(binary,N,entry,layout,output,specialization);
    }

    void CreateKernel(const void* binary, size_t bytes, const char* entry, VkPipelineLayout target,
                      VkPipeline& output, const U* specialization = nullptr)
    {
        if (!binary || !bytes || bytes%4) throw VK_ERROR_INITIALIZATION_FAILED;
        std::vector<U> words(bytes/4);
        std::memcpy(words.data(), binary, bytes);
        VkShaderModuleCreateInfo module{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        module.codeSize = bytes;
        module.pCode = words.data();
        VkShaderModule kernel{};
        Check(vkCreateShaderModule(device, &module, nullptr, &kernel));
        VkComputePipelineCreateInfo pipe{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        pipe.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        pipe.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        pipe.stage.module = kernel;
        pipe.stage.pName = entry;
        const VkSpecializationMapEntry field{0,0,sizeof(U)};
        const VkSpecializationInfo options{1,&field,sizeof(U),specialization};
        if (specialization) pipe.stage.pSpecializationInfo = &options;
        pipe.layout = target;
        const auto rc = vkCreateComputePipelines(device, pipelineCache, 1, &pipe, nullptr, &output);
        vkDestroyShaderModule(device, kernel, nullptr);
        Check(rc,entry);
    }
    void Trace(const Scene& scene, const Settings& s, const std::atomic<bool>& stop,
               const std::function<void(Image&&)>& publish, VulkanStats& stats)
    {
        GpuData::Packed data;
        if (!data.Pack(scene)) throw VK_ERROR_UNKNOWN;
        if (stop) return;
        const auto& vb = Upload(scene.vertices, Storage | Address | BuildInput);
        const auto& ib = Upload(data.indices, Address | BuildInput);
        Begin();
        BuildScene(vb, ib, U(scene.triangles.size()));
        stats.buildMs = Submit();
        if (stop) return;

        const Size bytes = Size(s.width) * s.height * 4;
        const auto& sum = Allocate(bytes * 4, Storage, Local);
        const auto& film = Allocate(bytes, Storage | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, Local);
        const auto& readback = Allocate(bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, Host);
        BindLayout<7>({&vb, &Upload(scene.triangles), &Upload(data.materials), &Upload(data.pixels),
              &Upload(scene.lights), &sum, &film}, sizeof(GpuData::StillConstants));
        CreateCompute(g_PathTracingSpv, "Trace", pipeline);

        GpuData::StillConstants constants{GpuData::MakeConstants(scene,s),U(GpuData::HasOpticalShadows(scene)),{}};
        auto& k=constants.view;
        constexpr auto compute = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
        constexpr auto transfer = VK_PIPELINE_STAGE_TRANSFER_BIT;
        const U rows = std::max(8u, (262144u / s.width) & ~7u);
        for (; k.pass <= s.samples && !stop; ++k.pass)
        {
            const bool show = k.pass == s.samples || !(k.pass & (k.pass - 1));
            for (k.firstRow = 0; k.firstRow < s.height; k.firstRow += rows)
            {
                if (stop) return;
                const U count = std::min(rows, s.height - k.firstRow);
                Begin();
                vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
                vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, nullptr);
                vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(constants), &constants);
                vkCmdDispatch(cmd, (s.width + 7)/8, (count + 7)/8, 1);
                Barrier(compute, VK_ACCESS_SHADER_WRITE_BIT, compute | transfer,
                        VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT);
                if (show && k.firstRow + count == s.height)
                {
                    VkBufferCopy region{0, 0, bytes};
                    vkCmdCopyBuffer(cmd, film.handle, readback.handle, 1, &region);
                    Barrier(transfer, VK_ACCESS_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_HOST_BIT, VK_ACCESS_HOST_READ_BIT);
                }
                stats.traceMs += Submit();
                ++stats.dispatches;
            }
            if (!show && !stop) publish({k.pass, {}});
            if (show && !stop)
            {
                Image result;
                result.samples = k.pass;
                result.rgba.resize(size_t(bytes));
                void* src = nullptr;
                Check(vkMapMemory(device, readback.memory, 0, bytes, 0, &src));
                std::memcpy(result.rgba.data(), src, size_t(bytes));
                vkUnmapMemory(device, readback.memory);
                publish(std::move(result));
            }
        }
    }
};
#include "VulkanRealtime.inl"
#ifdef CRY_PATH_TRACING_VULKAN_COMPUTE
#include "VulkanSoftwareLive.inl"
#endif
#undef INSTANCE_PROCS
#undef DEVICE_PROCS
#undef RAY_PROCS
} // namespace

std::unique_ptr<IRealtimePathTracer> CreateRealtimePathTracer()
{
    return LivePathFactory{}.Create();
}

std::unique_ptr<IRealtimePathTracer> LivePathFactory::Create()
{
    if (!m_instance) m_instance=std::make_shared<VulkanInstance>();
    return std::make_unique<LiveSession>(m_instance);
}

bool SupportsRayQuery(bool& nrd)
{
    Gpu gpu;
    VulkanStats stats;
    return gpu.Select(nullptr, stats, false, false, nullptr, &nrd);
}

#ifdef CRY_PATH_TRACING_TEST_NATIVE_QUEUE
// Standalone test of the same-device semaphore/film contract. The consumer
// deliberately uses another queue, as the graphics compositor would.
int TestNativeLiveQueue(const Scene& scene,const Settings& settings)
{
    try
    {
        auto runtime=std::make_shared<VulkanInstance>();
        if (!runtime->Open()) return 77;
        auto enumerate=reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(runtime->get(runtime->instance,"vkEnumeratePhysicalDevices"));
        auto properties=reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties>(runtime->get(runtime->instance,"vkGetPhysicalDeviceQueueFamilyProperties"));
        auto destroy=reinterpret_cast<PFN_vkDestroyDevice>(runtime->get(runtime->instance,"vkDestroyDevice"));
        if (!enumerate || !properties || !destroy) return 77;
        U count=0;
        Check(enumerate(runtime->instance,&count,nullptr));
        std::vector<VkPhysicalDevice> adapters(count);
        Check(enumerate(runtime->instance,&count,adapters.data()));
        struct Owner
        {
            VkDevice device{};
            PFN_vkDestroyDevice destroy{};
            ~Owner() { if (device) destroy(device,nullptr); }
        } owner{nullptr,destroy};
        ISharedFilm::NativeQueue native{};
        for (auto adapter : adapters)
        {
            properties(adapter,&count,nullptr);
            std::vector<VkQueueFamilyProperties> families(count);
            properties(adapter,&count,families.data());
            for (U family=0;family<count;++family)
            {
                if (families[family].queueCount<2 || !families[family].timestampValidBits ||
                    (families[family].queueFlags&(VK_QUEUE_COMPUTE_BIT|VK_QUEUE_GRAPHICS_BIT))!=VK_QUEUE_COMPUTE_BIT) continue;
                const float priorities[]={1.f,.25f};
                VkDeviceQueueCreateInfo queue{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
                queue.queueFamilyIndex=family; queue.queueCount=2; queue.pQueuePriorities=priorities;
                VkPhysicalDeviceFeatures features{};
                VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
                info.queueCreateInfoCount=1; info.pQueueCreateInfos=&queue; info.pEnabledFeatures=&features;
                U reserved=UINT32_MAX;
                owner.device=static_cast<VkDevice>(LivePathFactory::TryCreateDevice(runtime->instance,adapter,&info,nullptr,reserved));
                if (owner.device)
                {
                    if (reserved!=family) return 219;
                    native={runtime->instance,adapter,owner.device,family,1,family};
                    break;
                }
            }
            if (owner.device) break;
        }
        if (!owner.device) return 77;
        struct Consumer final : ISharedFilm
        {
            NativeQueue native{};
            VkBuffer film{};
            VkSemaphore signals[Slots]{};
            Size stride=0;
            const NativeQueue* GetNativeQueue() const override { return &native; }
            bool Import(const Export&) override { return false; }
            bool BindNativeFilm(void* source,void* const* ready,uint64_t bytes) override
            {
                film=static_cast<VkBuffer>(source); stride=bytes;
                for (U i=0;i<Slots;++i) signals[i]=static_cast<VkSemaphore>(ready[i]);
                return true;
            }
            bool Recycle(U slot) override { return slot<Slots; }
        } target;
        target.native=native;
        Gpu consumer;
        consumer.runtime=runtime;
        native.index=0;
        VulkanStats device;
        if (!consumer.Select(nullptr,device,false,false,&native)) return 220;
        const Size bytes=Size(settings.width)*settings.height*4;
        auto& download=consumer.Allocate(bytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT,Host);
        Check(consumer.vkMapMemory(consumer.device,download.memory,0,bytes,0,&download.mapped));
        auto live=CreateRealtimePathTracer();
        LiveGeometry geometry; geometry.staticTriangles=U(scene.triangles.size());
        if (!live || !live->Open(scene,geometry,settings,nullptr,&target) || !live->Stats().sharedOutput) return 221;
        for (U frame=0;frame<5;++frame)
        {
            if (!live->SubmitFrame(scene.camera,{},false)) return 222;
            const U slot=frame%ISharedFilm::Slots;
            consumer.Begin();
            const VkBufferCopy copy{target.stride*slot,0,bytes};
            consumer.vkCmdCopyBuffer(consumer.cmd,target.film,download.handle,1,&copy);
            consumer.Barrier(VK_PIPELINE_STAGE_TRANSFER_BIT,VK_ACCESS_TRANSFER_WRITE_BIT,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
            Check(consumer.vkEndCommandBuffer(consumer.cmd));
            VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            const VkPipelineStageFlags stage=VK_PIPELINE_STAGE_TRANSFER_BIT;
            submit.waitSemaphoreCount=1; submit.pWaitSemaphores=&target.signals[slot]; submit.pWaitDstStageMask=&stage;
            submit.commandBufferCount=1; submit.pCommandBuffers=&consumer.cmd;
            Check(consumer.vkQueueSubmit(consumer.queue,1,&submit,VK_NULL_HANDLE));
            Check(consumer.vkQueueWaitIdle(consumer.queue));
            const uint8_t* hostPixels=nullptr;
            if (!live->FinishFrame(hostPixels) || hostPixels || live->Stats().frame!=frame+1) return 223;
            const auto* pixels=static_cast<const uint8_t*>(download.mapped);
            const size_t centre=4*(size_t(settings.height/2)*settings.width+settings.width/8);
            if (pixels[centre+3]!=255 || pixels[centre]<160) return 224;
        }
        return 0;
    }
    catch (...) { return 225; }
}
#endif

#ifdef CRY_PATH_TRACING_VULKAN_COMPUTE
std::unique_ptr<IRealtimePathTracer> LivePathFactory::CreateSoftware()
{
    if (!m_instance) m_instance=std::make_shared<VulkanInstance>();
    return std::make_unique<VulkanSoftwareLive>(m_instance);
}

std::unique_ptr<IRealtimePathTracer> CreateVulkanComputeRealtimePathTracer()
{
    return LivePathFactory{}.CreateSoftware();
}

bool SupportsVulkanCompute()
{
    Gpu gpu;
    VulkanStats stats;
    bool unused=false;
    return gpu.Select(nullptr,stats,false,false,nullptr,&unused,true);
}
#endif

bool RenderVulkan(const Scene& scene, const Settings& s, const std::atomic<bool>& stop,
                  std::atomic<Device>& device, const std::function<void(Image&&)>& publish,
                  const uint8_t* uuid, VulkanStats& stats)
{
    try
    {
        Gpu gpu;
        if (!gpu.Select(uuid, stats))
        {
            device = Device::NoVulkan;
            return false;
        }
        if (stop) return true;
        device = Device::Vulkan;
        gpu.Trace(scene, s, stop, publish, stats);
        return true;
    }
    catch (VkResult result)
    {
        stats.result = result;
    }
    catch (...)
    {
        stats.result = VK_ERROR_UNKNOWN;
    }
    device = Device::VulkanError;
    return false;
}
} // namespace CryPathTracing
