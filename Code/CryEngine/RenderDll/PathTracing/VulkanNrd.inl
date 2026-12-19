// Per-session NRD 4.18 integration. This file is included by VulkanRealtime.inl
// only for a Win64 build with the optional static SPIR-V SDK installed.
static_assert(NRD_VERSION_MAJOR == 4 && NRD_VERSION_MINOR == 18 && NRD_VERSION_BUILD == 0);

class VulkanNrd final
{
    using Resource = nrd::ResourceType;
    static constexpr nrd::Identifier Id = 1;
    static constexpr auto CS = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    static constexpr auto Sample = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
    static constexpr auto Store = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    static constexpr auto Dynamic = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
    static constexpr auto Compute = VK_SHADER_STAGE_COMPUTE_BIT;
    struct Texture
    {
        VkImage image{};
        VkImageView view{};
        VkDeviceMemory memory{};
    };

    Gpu& g;
    VkDevice device;
    U width{}, height{};
    nrd::Instance* instance = nullptr;
    nrd::SPIRVBindingOffsets offsets{};
    std::vector<Texture> images;
    std::vector<VkPipeline> pipelines;
    std::vector<VkDescriptorSet> passes;
    VkDescriptorPool pool{};
    VkDescriptorSetLayout resourceLayout{}, commonLayout{}, ioLayout{};
    VkPipelineLayout sdkLayout{}, bridgeLayout{};
    VkDescriptorSet common{}, io{};
    VkPipeline trace{}, composite{}, spatial{};
    VkSampler samplers[2]{};
    Buffer constants{};
    U stride{}, permanent{}, transient{};
    bool initialized = false;
    std::vector<VkDescriptorImageInfo> imageInfo;
    std::vector<VkWriteDescriptorSet> writes;

#define NRD_DEVICE_FUNCTIONS(X) \
    X(vkCreateImage) X(vkGetImageMemoryRequirements) X(vkBindImageMemory) X(vkDestroyImage) \
    X(vkCreateImageView) X(vkDestroyImageView) X(vkCreateSampler) X(vkDestroySampler)
#define NRD_DECLARE_PROC(name) PFN_##name name{};
    NRD_DEVICE_FUNCTIONS(NRD_DECLARE_PROC)
#undef NRD_DECLARE_PROC

    static void Require(bool ok)
    {
        if (!ok) throw VK_ERROR_INITIALIZATION_FAILED;
    }
    static void Verify(nrd::Result rc) { Require(rc == nrd::Result::SUCCESS); }

    static VkFormat Format(nrd::Format f)
    {
        using F = nrd::Format;
        switch (f)
        {
        case F::R8_UNORM: return VK_FORMAT_R8_UNORM;
        case F::R8_UINT: return VK_FORMAT_R8_UINT;
        case F::RG8_UNORM: return VK_FORMAT_R8G8_UNORM;
        case F::RGBA8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;
        case F::R16_UINT: return VK_FORMAT_R16_UINT;
        case F::R16_SFLOAT: return VK_FORMAT_R16_SFLOAT;
        case F::RG16_SFLOAT: return VK_FORMAT_R16G16_SFLOAT;
        case F::RGBA16_SFLOAT: return VK_FORMAT_R16G16B16A16_SFLOAT;
        case F::R32_SFLOAT: return VK_FORMAT_R32_SFLOAT;
        case F::R32_UINT: return VK_FORMAT_R32_UINT;
        case F::RGBA32_SFLOAT: return VK_FORMAT_R32G32B32A32_SFLOAT;
        case F::R10_G10_B10_A2_UNORM: return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
        default: throw VK_ERROR_FORMAT_NOT_SUPPORTED;
        }
    }

    void Allocate(const VkMemoryRequirements& req, VkMemoryPropertyFlags flags, VkDeviceMemory& out)
    {
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize = req.size;
        for (U i=0; i<g.memory.memoryTypeCount; ++i)
        {
            if (!(req.memoryTypeBits & (1u<<i)) || (g.memory.memoryTypes[i].propertyFlags & flags)!=flags) continue;
            alloc.memoryTypeIndex = i;
            Check(g.vkAllocateMemory(device,&alloc,nullptr,&out));
            return;
        }
        throw VK_ERROR_FEATURE_NOT_PRESENT;
    }

    void AddImage(VkFormat format, U divisor)
    {
        VkFormatProperties props{};
        g.vkGetPhysicalDeviceFormatProperties(g.nrdAdapter,format,&props);
        constexpr auto usage = VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;
        Require(divisor && (props.optimalTilingFeatures & usage)==usage);
        Texture& t = images.emplace_back();
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = format;
        ci.extent = {(width+divisor-1)/divisor,(height+divisor-1)/divisor,1};
        ci.mipLevels = ci.arrayLayers = 1;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.tiling = VK_IMAGE_TILING_OPTIMAL;
        ci.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        Check(vkCreateImage(device,&ci,nullptr,&t.image));
        VkMemoryRequirements req{};
        vkGetImageMemoryRequirements(device,t.image,&req);
        Allocate(req,Local,t.memory);
        Check(vkBindImageMemory(device,t.image,t.memory,0));
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = t.image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        Check(vkCreateImageView(device,&vi,nullptr,&t.view));
    }

    const Texture& Resolve(const nrd::ResourceDesc& r) const
    {
        switch (r.type)
        {
        case Resource::IN_MV: return images[0];
        case Resource::IN_NORMAL_ROUGHNESS: return images[1];
        case Resource::IN_VIEWZ: return images[2];
        case Resource::IN_DIFF_RADIANCE_HITDIST: return images[3];
        case Resource::IN_SPEC_RADIANCE_HITDIST: return images[4];
        case Resource::OUT_DIFF_RADIANCE_HITDIST: return images[5];
        case Resource::OUT_SPEC_RADIANCE_HITDIST: return images[6];
        case Resource::PERMANENT_POOL: return images.at(permanent+r.indexInPool);
        case Resource::TRANSIENT_POOL: return images.at(transient+r.indexInPool);
        default: throw VK_ERROR_INITIALIZATION_FAILED;
        }
    }

    void Layout(const std::vector<VkDescriptorSetLayoutBinding>& bindings, VkDescriptorSetLayout& result)
    {
        VkDescriptorSetLayoutCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        ci.bindingCount = U(bindings.size());
        ci.pBindings = bindings.data();
        Check(g.vkCreateDescriptorSetLayout(device,&ci,nullptr,&result));
    }

    void Plan(VkDescriptorSetLayout a, VkDescriptorSetLayout b, VkPipelineLayout& result, bool push)
    {
        const VkDescriptorSetLayout layouts[] = {a,b};
        VkPushConstantRange range{Compute,0,sizeof(LiveConstants)};
        VkPipelineLayoutCreateInfo ci{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        ci.setLayoutCount = 2;
        ci.pSetLayouts = layouts;
        ci.pushConstantRangeCount = push ? 1u : 0u;
        ci.pPushConstantRanges = push ? &range : nullptr;
        Check(g.vkCreatePipelineLayout(device,&ci,nullptr,&result));
    }

    void BindImage(U index, VkDescriptorSet set, U slot, VkDescriptorType type, const Texture& t)
    {
        imageInfo[index] = {VK_NULL_HANDLE,t.view,VK_IMAGE_LAYOUT_GENERAL};
        auto& write = writes[index];
        write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = set;
        write.dstBinding = slot;
        write.descriptorCount = 1;
        write.descriptorType = type;
        write.pImageInfo = &imageInfo[index];
    }

    void SetupDescriptors(const nrd::InstanceDesc& desc)
    {
        Require(desc.resourcesSpaceIndex==0 && desc.constantBufferAndSamplersSpaceIndex==1 &&
                desc.samplersNum==2 && desc.resourcesBaseRegisterIndex==0);
        const auto& p = desc.descriptorPoolDesc;
        const U reads = p.perSetTexturesMaxNum, stores = p.perSetStorageTexturesMaxNum;
        Require(stores<=g.core.maxPerStageDescriptorStorageImages && reads<=g.core.maxPerStageDescriptorSampledImages);
        std::vector<VkDescriptorSetLayoutBinding> bindings;
        const U cb = offsets.constantBufferOffset+desc.constantBufferRegisterIndex;
        bindings.push_back({cb,Dynamic,1,Compute,nullptr});
        for (U i=0; i<2; ++i)
        {
            VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
            ci.minFilter = ci.magFilter = desc.samplers[i]==nrd::Sampler::LINEAR_CLAMP ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
            ci.addressModeU = ci.addressModeV = ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            Check(vkCreateSampler(device,&ci,nullptr,&samplers[i]));
            bindings.push_back({offsets.samplerOffset+desc.samplersBaseRegisterIndex+i,VK_DESCRIPTOR_TYPE_SAMPLER,1,Compute,&samplers[i]});
        }
        Layout(bindings,commonLayout);
        bindings.clear();
        for (U i=0; i<reads; ++i) bindings.push_back({offsets.textureOffset+i,Sample,1,Compute,nullptr});
        for (U i=0; i<stores; ++i) bindings.push_back({offsets.storageTextureAndBufferOffset+i,Store,1,Compute,nullptr});
        Layout(bindings,resourceLayout);
        Plan(resourceLayout,commonLayout,sdkLayout,false);
        bindings.clear();
        for (U i=0; i<7; ++i) bindings.push_back({i,i<5 ? Store : Sample,1,Compute,nullptr});
        Layout(bindings,ioLayout);
        Plan(g.setLayout,ioLayout,bridgeLayout,true);

        const U count = p.setsMaxNum;
        VkDescriptorPoolSize sizes[] = {{Sample,count*reads+2},{Store,count*stores+5},
                                        {Dynamic,1},{VK_DESCRIPTOR_TYPE_SAMPLER,2}};
        VkDescriptorPoolCreateInfo ci{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        ci.maxSets = count+2;
        ci.poolSizeCount = U(std::size(sizes));
        ci.pPoolSizes = sizes;
        Check(g.vkCreateDescriptorPool(device,&ci,nullptr,&pool));
        std::vector<VkDescriptorSetLayout> sets(count,resourceLayout);
        sets.push_back(commonLayout);
        sets.push_back(ioLayout);
        passes.resize(count+2);
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool = pool;
        ai.descriptorSetCount = U(sets.size());
        ai.pSetLayouts = sets.data();
        Check(g.vkAllocateDescriptorSets(device,&ai,passes.data()));
        common = passes[count];
        io = passes[count+1];
        passes.resize(count);

        const U align = U(g.core.minUniformBufferOffsetAlignment);
        stride = (desc.constantBufferMaxDataSize+align-1)&~(align-1);
        VkBufferCreateInfo buffer{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        buffer.size = Size(count)*stride;
        buffer.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
        Check(g.vkCreateBuffer(device,&buffer,nullptr,&constants.handle));
        VkMemoryRequirements req{};
        g.vkGetBufferMemoryRequirements(device,constants.handle,&req);
        Allocate(req,Host,constants.memory);
        Check(g.vkBindBufferMemory(device,constants.handle,constants.memory,0));
        Check(g.vkMapMemory(device,constants.memory,0,buffer.size,0,&constants.mapped));
        VkDescriptorBufferInfo bi{constants.handle,0,stride};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = common;
        write.dstBinding = cb;
        write.descriptorCount = 1;
        write.descriptorType = Dynamic;
        write.pBufferInfo = &bi;
        g.vkUpdateDescriptorSets(device,1,&write,0,nullptr);
        writes.resize(std::max(7u,reads+stores));
        imageInfo.resize(writes.size());
    }

    static void CameraMatrices(const GpuData::Constants& c, float* view, float* projection)
    {
        // Column-major, positive view Z, non-jittered perspective. Cry uses
        // +Y forward in world space. The basis defines the axis conversion.
        const Float3 axes[] = {c.right,c.up,c.forward};
        for (U i=0; i<3; ++i)
        {
            const Float3 a = axes[i];
            view[i] = a.x;
            view[i+4] = a.y;
            view[i+8] = a.z;
            view[i+12] = -a.x*c.eye.x-a.y*c.eye.y-a.z*c.eye.z;
        }
        view[15] = 1;
        projection[0] = 2.f/(c.scale*c.width);
        projection[5] = 2.f/(c.scale*c.height);
        projection[10] = projection[11] = 1;
        projection[14] = -.05f;
    }

    static void Jitter(U frame, float* out)
    {
        const U t = (frame*7)&15;
        const U rev = ((t&1)<<3)|((t&2)<<1)|((t&4)>>1)|((t&8)>>3);
        out[0] = (float(t)-7.5f)/16;
        out[1] = (float(rev)-7.5f)/16;
    }

    void Bridge(VkPipeline pipeline, const LiveConstants& k, U rows)
    {
        VkDescriptorSet sets[] = {g.set,io};
        g.vkCmdBindPipeline(g.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
        g.vkCmdBindDescriptorSets(g.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,bridgeLayout,0,2,sets,0,nullptr);
        g.vkCmdPushConstants(g.cmd,bridgeLayout,Compute,0,sizeof(k),&k);
        g.vkCmdDispatch(g.cmd,(k.view.width+7)/8,(k.view.height+rows-1)/rows,1);
    }

public:
    const LiveDenoiser mode;
    VulkanNrd(Gpu& gpu, LiveDenoiser value) : g(gpu), device(gpu.device), mode(value) {}
    VulkanNrd(const VulkanNrd&) = delete;
    VulkanNrd& operator=(const VulkanNrd&) = delete;
    ~VulkanNrd()
    {
        // Only the private compute queue can reference these resources.
        if (initialized) g.vkQueueWaitIdle(g.queue);
        for (auto pipeline : pipelines) if (pipeline) g.vkDestroyPipeline(device,pipeline,nullptr);
        for (auto pipeline : {trace,composite,spatial}) if (pipeline) g.vkDestroyPipeline(device,pipeline,nullptr);
        if (pool) g.vkDestroyDescriptorPool(device,pool,nullptr);
        for (auto l : {sdkLayout,bridgeLayout}) if (l) g.vkDestroyPipelineLayout(device,l,nullptr);
        for (auto l : {resourceLayout,commonLayout,ioLayout}) if (l) g.vkDestroyDescriptorSetLayout(device,l,nullptr);
        for (auto sampler : samplers) if (sampler) vkDestroySampler(device,sampler,nullptr);
        if (constants.mapped) g.vkUnmapMemory(device,constants.memory);
        if (constants.handle) g.vkDestroyBuffer(device,constants.handle,nullptr);
        if (constants.memory) g.vkFreeMemory(device,constants.memory,nullptr);
        ReleaseImages();
        if (instance) nrd::DestroyInstance(*instance);
    }

    void Open(const Settings& cfg)
    {
        Require(g.nrdAdapter && g.core.maxPerStageDescriptorStorageImages>=5);
#define NRD_LOAD(name) name = reinterpret_cast<PFN_##name>(g.vkGetDeviceProcAddr(device,#name)); Require(name!=nullptr);
        NRD_DEVICE_FUNCTIONS(NRD_LOAD)
#undef NRD_LOAD
#undef NRD_DEVICE_FUNCTIONS
        width = cfg.width;
        height = cfg.height;
        const auto& lib = *nrd::GetLibraryDesc();
        Require(lib.normalEncoding==nrd::NormalEncoding::R10_G10_B10_A2_UNORM &&
                lib.roughnessEncoding==nrd::RoughnessEncoding::LINEAR);
        offsets = lib.spirvBindingOffsets;
        const auto type = mode==LiveDenoiser::Relax ? nrd::Denoiser::RELAX_DIFFUSE_SPECULAR :
                                                    nrd::Denoiser::REBLUR_DIFFUSE_SPECULAR;
        const nrd::DenoiserDesc filter{Id,type};
        Verify(nrd::CreateInstance({{},&filter,1},instance));
        if (mode==LiveDenoiser::Relax)
        {
            nrd::RelaxSettings settings{};
            settings.hitDistanceReconstructionMode = nrd::HitDistanceReconstructionMode::AREA_5X5;
            settings.enableAntiFirefly = true;
            Verify(nrd::SetDenoiserSettings(*instance,Id,&settings));
        }
        else
        {
            nrd::ReblurSettings settings{};
            settings.hitDistanceReconstructionMode = nrd::HitDistanceReconstructionMode::AREA_5X5;
            settings.enableAntiFirefly = true;
            Verify(nrd::SetDenoiserSettings(*instance,Id,&settings));
        }
        const auto& desc = *nrd::GetInstanceDesc(*instance);
        SetupDescriptors(desc);
        pipelines.resize(desc.pipelinesNum);
    }

    // Pipeline creation uses device functions only. No use of the live command
    // pool, queue, per-frame descriptor sets or mapped memory on this worker.
    void BuildPipelines(U specialization, const std::atomic<bool>& cancel, bool background)
    {
        const auto& desc = *nrd::GetInstanceDesc(*instance);
        std::atomic<U> next{0};
        auto compile = [&]()
        {
            while (!cancel.load(std::memory_order_relaxed))
            {
                // Start both ray-query kernels first. Otherwise the expensive
                // spatial build can leave just one worker busy at the end.
                const U task = next.fetch_add(1,std::memory_order_relaxed);
                const bool gi = (specialization & 32u)!=0;
                if (gi && task==1)
                {
                    g.CreateKernel(g_PathTracingNrdSpatial,sizeof(g_PathTracingNrdSpatial),"NrdSpatial",bridgeLayout,spatial,&specialization);
                    continue;
                }
                const U i = gi && task>1 ? task-1 : task;
                if (i>=desc.pipelinesNum+2) break;
                if (i==0)
                    g.CreateKernel(g_PathTracingNrdTrace,sizeof(g_PathTracingNrdTrace),"NrdTrace",bridgeLayout,trace,&specialization);
                else if (i==1)
                    g.CreateKernel(g_PathTracingNrdCompose,sizeof(g_PathTracingNrdCompose),"NrdCompose",bridgeLayout,composite);
                else
                {
                    const auto& cs = desc.pipelines[i-2].computeShaderSPIRV;
                    g.CreateKernel(cs.bytecode,cs.size,desc.shaderEntryPoint,sdkLayout,pipelines[i-2]);
                }
            }
        };
        // Limit driver compilation to two workers on larger CPUs. Writes target
        // distinct slots in a pre-sized array. No pipeline cache is shared.
        std::future<void> helper;
        if (background && std::thread::hardware_concurrency()>4)
        {
            try { helper = std::async(std::launch::async,compile); }
            catch (const std::system_error&) {} // The caller can drain the work alone.
        }
        compile();
        if (helper.valid()) helper.get();
    }

    // Keep compiled pipelines for this device. Only the active mode needs
    // full-size textures. Switching away discards every history surface.
    void ReleaseImages()
    {
        for (auto& image : images)
        {
            if (image.view) vkDestroyImageView(device,image.view,nullptr);
            if (image.image) vkDestroyImage(device,image.image,nullptr);
            if (image.memory) g.vkFreeMemory(device,image.memory,nullptr);
        }
        images.clear();
        initialized = false;
    }

    void Activate()
    {
        const auto& desc = *nrd::GetInstanceDesc(*instance);
        for (U i=0; i<7; ++i) AddImage(i==2 ? VK_FORMAT_R32_SFLOAT : VK_FORMAT_R16G16B16A16_SFLOAT,1);
        const auto addPool = [&](const nrd::TextureDesc* list, U count)
        {
            const U base = U(images.size());
            for (U i=0; i<count; ++i) AddImage(Format(list[i].format),list[i].downsampleFactor);
            return base;
        };
        permanent = addPool(desc.permanentPool,desc.permanentPoolSize);
        transient = addPool(desc.transientPool,desc.transientPoolSize);
        for (U i=0; i<7; ++i) BindImage(i,io,i,i<5 ? Store : Sample,images[i]);
        g.vkUpdateDescriptorSets(device,7,writes.data(),0,nullptr);
    }

    void Trace(const LiveConstants& k, bool reuseSpatial)
    {
        if (!initialized)
        {
            std::vector<VkImageMemoryBarrier> barriers(images.size());
            for (U i=0; i<images.size(); ++i)
            {
                auto& b = barriers[i];
                b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
                b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;
                b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
                b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
                b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                b.image = images[i].image;
                b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
            }
            g.vkCmdPipelineBarrier(g.cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,CS,0,0,nullptr,0,nullptr,
                                   U(barriers.size()),barriers.data());
        }
        Bridge(trace,k,4);
        if (spatial && reuseSpatial)
        {
            g.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
            g.Mark(5);
            Bridge(spatial,k,4);
        }
    }

    void Filter(const LiveConstants& k, const GpuData::Constants& prev)
    {
        nrd::CommonSettings c{};
        CameraMatrices(k.view,c.worldToViewMatrix,c.viewToClipMatrix);
        CameraMatrices(prev,c.worldToViewMatrixPrev,c.viewToClipMatrixPrev);
        Jitter(k.frame,c.cameraJitter);
        Jitter((k.flags&1) ? k.frame : k.frame-1,c.cameraJitterPrev);
        c.resourceSize[0] = c.resourceSizePrev[0] = uint16_t(width);
        c.resourceSize[1] = c.resourceSizePrev[1] = uint16_t(height);
        c.rectSize[0] = c.rectSizePrev[0] = uint16_t(k.view.width);
        c.rectSize[1] = c.rectSizePrev[1] = uint16_t(k.view.height);
        c.motionVectorScale[0] = 1.f/k.view.width;
        c.motionVectorScale[1] = 1.f/k.view.height;
        c.motionVectorScale[2] = 1.f;
        c.frameIndex = k.frame;
        c.denoisingRange = 50000.f;
        if (!initialized || (k.flags&1)) c.accumulationMode = nrd::AccumulationMode::CLEAR_AND_RESTART;
        Verify(nrd::SetCommonSettings(*instance,c));
        const nrd::DispatchDesc* dispatch = nullptr;
        U count = 0;
        Verify(nrd::GetComputeDispatches(*instance,&Id,1,dispatch,count));
        Require(count && count<=passes.size());
        // One outstanding submission. Each pass gets a distinct descriptor set
        // and aligned constants. Both are reusable after the frame fence.
        for (U i=0; i<count; ++i)
        {
            const auto& pass = dispatch[i];
            Require(pass.constantBufferDataSize<=stride && pass.resourcesNum<=writes.size());
            U offset = i*stride;
            if (pass.constantBufferDataSize)
                std::memcpy(static_cast<uint8_t*>(constants.mapped)+offset,pass.constantBufferData,pass.constantBufferDataSize);
            U read = offsets.textureOffset, write = offsets.storageTextureAndBufferOffset;
            for (U j=0; j<pass.resourcesNum; ++j)
            {
                const auto& res = pass.resources[j];
                const bool srv = res.descriptorType==nrd::DescriptorType::TEXTURE;
                BindImage(j,passes[i],srv ? read++ : write++,srv ? Sample : Store,Resolve(res));
            }
            g.vkUpdateDescriptorSets(device,pass.resourcesNum,writes.data(),0,nullptr);
            VkDescriptorSet sets[] = {passes[i],common};
            g.vkCmdBindPipeline(g.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipelines.at(pass.pipelineIndex));
            g.vkCmdBindDescriptorSets(g.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,sdkLayout,0,2,sets,1,&offset);
            g.vkCmdDispatch(g.cmd,pass.gridWidth,pass.gridHeight,1);
            g.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
        }
        Bridge(composite,k,8);
        initialized = true;
    }
};
