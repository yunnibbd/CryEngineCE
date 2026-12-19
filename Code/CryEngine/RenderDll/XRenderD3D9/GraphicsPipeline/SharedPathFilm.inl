// Desktop Vulkan compositor. Prefer a reserved queue on the same device.
// Windows also supports an optional Win32 external-handle import.
#include "Vulkan/API/VKInstance.hpp"
#include "Vulkan/API/VKDevice.hpp"
#include "Vulkan/API/VKCommandList.hpp"
#include "Vulkan/API/VKImageResource.hpp"

class CSharedPathFilm final : public CryPathTracing::ISharedFilm
{
    // Only the render thread may look up the current command list. Import
    // uses the captured device and private Vulkan handles on the build worker.
    const _smart_ptr<NCryVulkan::CDevice> owner = GetDeviceObjectFactory().GetCoreCommandList().GetVKCommandList()->GetDevice();
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    VkSemaphore ready[Slots]{};
    uint64 consumed[Slots]{};
    VkDeviceSize stride = 0;
    NativeQueue native{};
public:
    explicit CSharedPathFilm(bool reuseDevice)
    {
        uint32 queueIndex=0;
        if (!reuseDevice || !owner || !owner->AcquireLiveQueue(queueIndex)) return;
        const auto* info = owner->GetPhysicalDeviceInfo();
        const uint32 family = owner->GetLiveFamily();
        auto* list = GetDeviceObjectFactory().GetCoreCommandList().GetVKCommandList();
        native = {info->liveInstance, info->device, owner->GetVkDevice(), family,
                  queueIndex, list->GetCommandListPool().GetVkQueueFamily()};
        native.pipelineCache = owner->GetVkPipelineCache();
    }

    const NativeQueue* GetNativeQueue() const override { return native.device ? &native : nullptr; }

    bool BindNativeFilm(void* source, void* const* signals, uint64_t bytes) override
    {
        // The producer owns these handles. No duplicate external allocation.
        buffer = static_cast<VkBuffer>(source);
        for (uint32 i=0; i<Slots; ++i) ready[i] = static_cast<VkSemaphore>(signals[i]);
        stride = bytes;
        return true;
    }

    void Drain()
    {
        for (uint32 i=0; i<Slots; ++i) Recycle(i);
    }

    // Called by the render thread after the last film was submitted. Once
    // every graphics fence is complete the producer can be destroyed elsewhere.
    bool TryDrain()
    {
        auto& scheduler=owner->GetScheduler();
        for (uint64& fence : consumed)
        {
            if (fence && scheduler.TestForFence(fence)!=S_OK) return false;
            fence=0;
        }
        return true;
    }

    ~CSharedPathFilm() override
    {
        if (!owner) return;
        if (native.device)
        {
            owner->ReleaseLiveQueue(native.index);
            return;
        }
        for (uint32 i=0;i<Slots;++i)
        {
            Recycle(i);
            if (ready[i]) vkDestroySemaphore(owner->GetVkDevice(),ready[i],nullptr);
        }
        if (buffer) vkDestroyBuffer(owner->GetVkDevice(),buffer,nullptr);
        if (memory) vkFreeMemory(owner->GetVkDevice(),memory,nullptr);
    }

    bool Import(const Export& info) override
    {
#if CRY_PLATFORM_WINDOWS
        if (!owner) return false;
        const VkDevice device = owner->GetVkDevice();
        auto importSemaphore = reinterpret_cast<PFN_vkImportSemaphoreWin32HandleKHR>(
            vkGetDeviceProcAddr(device,"vkImportSemaphoreWin32HandleKHR"));
        if (!importSemaphore || !vkGetDeviceProcAddr(device,"vkGetMemoryWin32HandleKHR")) return false;
        VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
        VkPhysicalDeviceProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,&id};
        vkGetPhysicalDeviceProperties2(owner->GetPhysicalDeviceInfo()->device,&props);
        if (memcmp(info.device,id.deviceUUID,VK_UUID_SIZE) || memcmp(info.driver,id.driverUUID,VK_UUID_SIZE)) return false;
        stride = info.stride;
        VkExternalMemoryBufferCreateInfo ext{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
        ext.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
        VkBufferCreateInfo desc{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,&ext};
        desc.size = stride*Slots;
        desc.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        if (vkCreateBuffer(device,&desc,nullptr,&buffer)!=VK_SUCCESS) return false;
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(device,buffer,&req);
        if (req.size!=info.allocationSize || !(req.memoryTypeBits & (1u<<info.memoryType))) return false;
        VkImportMemoryWin32HandleInfoKHR handle{VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR};
        handle.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
        handle.handle = info.memory;
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,&handle};
        alloc.allocationSize = info.allocationSize;
        alloc.memoryTypeIndex = info.memoryType;
        if (vkAllocateMemory(device,&alloc,nullptr,&memory)!=VK_SUCCESS ||
            vkBindBufferMemory(device,buffer,memory,0)!=VK_SUCCESS) return false;
        for (uint32 i=0;i<Slots;++i)
        {
            VkSemaphoreCreateInfo ci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
            if (vkCreateSemaphore(device,&ci,nullptr,&ready[i])!=VK_SUCCESS) return false;
            VkImportSemaphoreWin32HandleInfoKHR si{VK_STRUCTURE_TYPE_IMPORT_SEMAPHORE_WIN32_HANDLE_INFO_KHR};
            si.semaphore = ready[i];
            si.handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT;
            si.handle = info.ready[i];
            if (importSemaphore(device,&si)!=VK_SUCCESS) return false;
        }
        return true;
#else
        return false;
#endif
    }

    bool Recycle(uint32 slot) override
    {
        // Wait before reusing a slot, not on every copy. No graphics writes
        // need to become visible to the producer, which overwrites all pixels.
        if (!consumed[slot]) return true;
        auto& scheduler = owner->GetScheduler();
        if (scheduler.TestForFence(consumed[slot])!=S_OK)
        {
            scheduler.FlushToFence(consumed[slot]);
            if (scheduler.WaitForFence(consumed[slot])!=S_OK) return false;
        }
        consumed[slot] = 0;
        return true;
    }

    void Copy(uint32 slot, CTexture& texture, uint32 width, uint32 height, bool isolateWait = false)
    {
        // This queue waits at ALL_COMMANDS. Submit independent depth work
        // first so only the film transfer and its consumers wait for tracing.
        if (isolateWait) owner->GetScheduler().SubmitCommands(CMDQUEUE_GRAPHICS,false);
        auto& core = GetDeviceObjectFactory().GetCoreCommandList();
        auto* list = core.GetVKCommandList();
        auto* image = texture.GetDevTexture()->Get2DTexture();
        list->WaitForFinishOnGPU(ready[slot]);
        core.RequestTransition(image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_ACCESS_TRANSFER_WRITE_BIT);
        list->PendingResourceBarriers();
        const auto cmd = list->GetVkCommandList();
        const auto family = list->GetCommandListPool().GetVkQueueFamily();
        VkBufferMemoryBarrier barrier{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        barrier.buffer = buffer;
        barrier.offset = stride*slot;
        barrier.size = stride;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
        barrier.dstQueueFamilyIndex = family;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        if (!native.device) vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,
                             0,0,nullptr,1,&barrier,0,nullptr);
        VkBufferImageCopy copy{};
        copy.bufferOffset = barrier.offset;
        copy.imageExtent = {width,height,1};
        copy.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        copy.imageSubresource.layerCount = 1;
        vkCmdCopyBufferToImage(cmd,buffer,image->GetHandle(),image->GetLayout(),1,&copy);
        barrier.srcQueueFamilyIndex = family;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        barrier.dstAccessMask = 0;
        if (!native.device) vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
                             0,0,nullptr,1,&barrier,0,nullptr);
        list->m_nCommands += CLCOUNT_COPY;
        consumed[slot] = list->GetCurrentFenceValue();
    }
};
