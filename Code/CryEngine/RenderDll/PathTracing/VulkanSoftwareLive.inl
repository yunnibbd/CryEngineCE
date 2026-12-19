// Vulkan compute uses the same software BVH, pose kernels and temporal
// integrator as D3D11. No acceleration-structure feature is enabled.
class VulkanSoftwareLive final : public IRealtimePathTracer
{
    static constexpr auto CS = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    static constexpr auto Transfer = VK_PIPELINE_STAGE_TRANSFER_BIT;
    static constexpr auto RW = VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;
    Gpu gpu;
    LiveFrameState state;
    std::vector<U> ends;
    std::vector<Buffer*> staging;
    std::array<VkDescriptorSet,2> sets{};
    Buffer *palette=nullptr, *oldView=nullptr, *lights=nullptr, *uniforms=nullptr;
    Buffer *history=nullptr, *display=nullptr, *readback=nullptr, *zero=nullptr, *counters=nullptr;
    U stride=0, uniformIndex=0, uniformCount=0;
    bool attempted=false, valid=false, pending=false;

    Buffer& Map(Size bytes, VkBufferUsageFlags usage)
    {
        auto& b=gpu.Allocate(bytes,usage,Host);
        Check(gpu.vkMapMemory(gpu.device,b.memory,0,b.size,0,&b.mapped));
        return b;
    }
    Buffer& Scratch(Size bytes, VkBufferUsageFlags usage=Storage)
    {
        return gpu.Allocate(bytes,usage,Local);
    }
    template<class T> Buffer& Stage(const std::vector<T>& data)
    {
        auto& b=Scratch(data.size()*sizeof(T),Storage|VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        if (!data.empty())
        {
            const auto& src=gpu.Upload(data,VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
            const VkBufferCopy copy{0,0,data.size()*sizeof(T)};
            gpu.vkCmdCopyBuffer(gpu.cmd,src.handle,b.handle,1,&copy);
            staging.push_back(const_cast<Buffer*>(&src));
        }
        return b;
    }
    void Layout(const std::array<const Buffer*,19>& geometry, const Buffer& film)
    {
        VkDescriptorSetLayoutBinding bindings[20]{};
        for (U i=0;i<19;++i)
        {
            bindings[i].binding=i<11 ? i : i+5;
            bindings[i].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            bindings[i].descriptorCount=1;
            bindings[i].stageFlags=VK_SHADER_STAGE_COMPUTE_BIT;
        }
        bindings[19]={32,VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr};
        VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layout.bindingCount=20;
        layout.pBindings=bindings;
        Check(gpu.vkCreateDescriptorSetLayout(gpu.device,&layout,nullptr,&gpu.setLayout));
        VkPipelineLayoutCreateInfo pipeline{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pipeline.setLayoutCount=1;
        pipeline.pSetLayouts=&gpu.setLayout;
        Check(gpu.vkCreatePipelineLayout(gpu.device,&pipeline,nullptr,&gpu.layout));
        const VkDescriptorPoolSize sizes[]={{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,38},{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,2}};
        VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pool.maxSets=2;
        pool.poolSizeCount=2;
        pool.pPoolSizes=sizes;
        Check(gpu.vkCreateDescriptorPool(gpu.device,&pool,nullptr,&gpu.descriptors));
        const VkDescriptorSetLayout layouts[]={gpu.setLayout,gpu.setLayout};
        VkDescriptorSetAllocateInfo ai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        ai.descriptorPool=gpu.descriptors;
        ai.descriptorSetCount=2;
        ai.pSetLayouts=layouts;
        Check(gpu.vkAllocateDescriptorSets(gpu.device,&ai,sets.data()));
        for (U set=0;set<sets.size();++set)
        {
            VkDescriptorBufferInfo infos[20]{};
            VkWriteDescriptorSet writes[20]{};
            for (U i=0;i<20;++i)
            {
                const auto* buffer=i==19 ? uniforms : (set && i==17 ? &film : geometry[i]);
                infos[i]={buffer->handle,0,i==19 ? sizeof(state.k) : buffer->size};
                writes[i]={VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
                writes[i].dstSet=sets[set];
                writes[i].dstBinding=bindings[i].binding;
                writes[i].descriptorCount=1;
                writes[i].descriptorType=bindings[i].descriptorType;
                writes[i].pBufferInfo=&infos[i];
            }
            gpu.vkUpdateDescriptorSets(gpu.device,20,writes,0,nullptr);
        }
    }
    void Dispatch(VkPipeline shader, U set, U x, U y)
    {
        if (uniformIndex>=uniformCount || x>gpu.core.maxComputeWorkGroupCount[0] ||
            y>gpu.core.maxComputeWorkGroupCount[1]) throw VK_ERROR_FEATURE_NOT_PRESENT;
        const U offset=stride*uniformIndex++;
        std::memcpy(static_cast<uint8_t*>(uniforms->mapped)+offset,&state.k,sizeof(state.k));
        gpu.vkCmdBindPipeline(gpu.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,shader);
        gpu.vkCmdBindDescriptorSets(gpu.cmd,VK_PIPELINE_BIND_POINT_COMPUTE,gpu.layout,0,1,&sets[set],1,&offset);
        gpu.vkCmdDispatch(gpu.cmd,x,y,1);
    }
    void Linear(VkPipeline shader, U count)
    {
        Dispatch(shader,0,(std::min(count,65536u)+127)/128,(count+65535)/65536);
    }
    void Rays(VkPipeline shader)
    {
        auto& k=state.k;
        const auto& stats=state.stats;
        constexpr U strip=64;
        for (U row=0;row<stats.height;row+=strip)
        {
            k.firstLine=row;
            Dispatch(shader,1,(stats.width+7)/8,(std::min(strip,stats.height-row)+3)/4);
        }
        k.firstLine=0;
    }
    void Prepare(const Scene& scene, const LiveGeometry& live, LiveTree& tree)
    {
        auto& stats=state.stats;
        auto& k=state.k;
        GpuData::Packed packed;
        if (!packed.Pack(scene)) throw VK_ERROR_INITIALIZATION_FAILED;
        stats.computeOnly=gpu.computeOnly;
        const Size n=Size(state.capacity.width)*state.capacity.height;
        Size historyBytes=(Size(k.dynamicCount)+1)*16;
        if (stats.lightReservoirs && historyBytes+n*32>gpu.core.maxStorageBufferRange)
        {
            stats.lightReservoirs=false;
            k.traceOptions &= ~16u;
        }
        if (stats.lightReservoirs) historyBytes+=n*32;
        if (stats.restirGI && historyBytes+n*128>gpu.core.maxStorageBufferRange)
        {
            stats.restirGI=false;
            k.traceOptions &= ~32u;
        }
        if (stats.restirGI) historyBytes+=n*128;
        VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        Check(gpu.vkCreateFence(gpu.device,&fence,nullptr,&gpu.frameFence));
        gpu.Begin();
        const auto& order=Stage(tree.order);
        const auto& faces=Stage(scene.triangles);
        const auto& materials=Stage(packed.materials);
        const auto& pixels=Stage(packed.pixels);
        const auto& bind=Stage(live.bind);
        const auto& jobs=Stage(tree.schedule);
        const auto& vertices=Stage(scene.vertices);
        const auto& nodes=Stage(tree.nodes);
        const auto& primitives=Scratch(tree.order.size()*sizeof(SoftwareFace));
        lights=&Map(std::max<size_t>(state.dynamicLights ? LiveFrameState::MaxLights : scene.lights.size(),1)*sizeof(AreaLight),Storage);
        if (!scene.lights.empty()) std::memcpy(lights->mapped,scene.lights.data(),scene.lights.size()*sizeof(AreaLight));
        oldView=&Map(sizeof(state.previous),Storage);
        palette=&Map(state.pose.size()*sizeof(Float4),Storage);
        if (!state.pose.empty()) std::memcpy(palette->mapped,state.pose.data(),state.pose.size()*sizeof(Float4));
        history=&Scratch(historyBytes,Storage|VK_BUFFER_USAGE_TRANSFER_SRC_BIT|VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        const auto& noisy=Scratch(n*16);
        const auto& guide=Scratch(n*16);
        const auto& motion=Scratch(n*16);
        const auto& temporal=Scratch(n*2*40);
        display=&Scratch(n*(stats.linearFilm?8:4),Storage|VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        readback=&Map(display->size,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        zero=&Map(16,VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        std::memset(zero->mapped,0,16);
        counters=&Map(16,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        const Size align=std::max<Size>(1,gpu.core.minUniformBufferOffsetAlignment);
        stride=U((sizeof(k)+align-1)/align*align);
        uniformCount=U(state.parts.size()+tree.levelEnds.size()+2*(state.capacity.height+63)/64+8);
        uniforms=&Map(Size(stride)*uniformCount,VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        Layout({&order,&faces,&materials,&pixels,lights,oldView,&bind,palette,&jobs,&primitives,&vertices,
                &vertices,history,&noisy,&guide,&motion,&temporal,&primitives,&nodes},*display);
        gpu.Submit();
        for (auto* b : staging)
        {
            gpu.vkDestroyBuffer(gpu.device,b->handle,nullptr);
            gpu.vkFreeMemory(gpu.device,b->memory,nullptr);
            *b={};
        }
        staging.clear();
        for (const auto& b : gpu.buffers) stats.workingBytes+=b.size;
        gpu.CreateCompute(g_VulkanComputeSkin,"Skin",gpu.skinPipeline);
        gpu.CreateCompute(g_VulkanComputeRefit,"Refit",gpu.refitPipeline);
        gpu.CreateCompute(g_VulkanComputeLiveTrace,"LiveTrace",gpu.pipeline);
        if (stats.restirGI) gpu.CreateCompute(g_VulkanComputeLiveSpatial,"LiveSpatial",gpu.spatialPipeline);
        gpu.CreateCompute(g_VulkanComputeResolve,"Resolve",gpu.filterPipeline);
        gpu.CreateCompute(g_VulkanComputeDetail,"Detail",gpu.detailPipeline);
        gpu.RememberPipelineCache();
        ends=std::move(tree.levelEnds);
        stats.builds=1;
    }

public:
    explicit VulkanSoftwareLive(std::shared_ptr<VulkanInstance> runtime) { gpu.runtime=std::move(runtime); }
    bool Open(const Scene& scene,const LiveGeometry& live,const Settings& settings,const uint8_t* uuid,ISharedFilm* shared) override
    {
        if (attempted || shared) return false;
        attempted=true;
        try
        {
            if (!state.Prepare(scene,live,settings) || !gpu.Select(uuid,state.stats.device,false,true,nullptr,nullptr,true)) return false;
            LiveTree tree;
            if (!BuildLiveTree(scene,live,tree)) return false;
            Prepare(scene,live,tree);
            valid=true;
        }
        catch (VkResult result) { state.stats.device.result=result; }
        catch (...) { state.stats.device.result=VK_ERROR_UNKNOWN; }
        return valid;
    }
    void Configure(const LiveOptions& options) override { if (!pending) state.Configure(options); }
    void SetEnvironment(const LiveEnvironment& env) override { if (!pending) state.SetEnvironment(env); }
    bool SetLights(const std::vector<AreaLight>& list,bool sun) override
    {
        if (!valid || pending || !state.SetLights(list,sun)) return false;
        if (!list.empty()) std::memcpy(lights->mapped,list.data(),list.size()*sizeof(AreaLight));
        return true;
    }
    bool SubmitFrame(const Camera& camera,const std::vector<Float4>& next,bool denoise) override
    {
        if (!valid || pending || !state.Begin(camera,next,denoise)) return false;
        try
        {
            auto& k=state.k;
            auto& stats=state.stats;
            uniformIndex=0;
            gpu.Begin(5);
            // The initial transfer and every previous frame are completed on
            // this queue. Publish their writes to the next compute dispatch.
            gpu.Barrier(CS|Transfer,VK_ACCESS_SHADER_WRITE_BIT|VK_ACCESS_TRANSFER_WRITE_BIT,CS,RW);
            state.UpdatePose(next,[&](U,U offset,const LiveGeometry::Part& part)
            {
                std::memcpy(static_cast<Float4*>(palette->mapped)+offset,state.pose.data()+offset,part.vectors*sizeof(Float4));
                Linear(gpu.skinPipeline,part.vertices);
            });
            if (stats.dirtyParts || !stats.frame)
            {
                gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,RW);
                k.firstNode=0;
                for (U end : ends)
                {
                    k.nodeCount=end-k.firstNode;
                    Linear(gpu.refitPipeline,k.nodeCount);
                    gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,RW);
                    k.firstNode=end;
                }
            }
            gpu.Mark(1);
            std::memcpy(oldView->mapped,&state.previous,sizeof(state.previous));
            const bool measure=state.resolution.options.measureReuse && stats.restirGI;
            k.traceOptions=(k.traceOptions&~64u)|(measure?64u:0u);
            const Size counter=(Size(k.dynamicCount)+Size(stats.width)*stats.height*(stats.lightReservoirs?10:8))*16;
            if (measure)
            {
                gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,Transfer,VK_ACCESS_TRANSFER_WRITE_BIT);
                VkBufferCopy reset{0,counter,16};
                gpu.vkCmdCopyBuffer(gpu.cmd,zero->handle,history->handle,1,&reset);
                gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,CS,RW);
            }
            Rays(gpu.pipeline);
            gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,RW);
            if (state.Spatial())
            {
                gpu.Mark(5);
                Rays(gpu.spatialPipeline);
                gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,RW);
            }
            gpu.Mark(2);
            Dispatch(gpu.filterPipeline,1,(stats.width+7)/8,(stats.height+7)/8);
            if (state.Detail())
            {
                gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,RW);
                Dispatch(gpu.detailPipeline,1,(stats.width+7)/8,(stats.height+7)/8);
            }
            gpu.Mark(3);
            gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,Transfer,VK_ACCESS_TRANSFER_READ_BIT);
            VkBufferCopy copy{0,0,Size(stats.width)*stats.height*(stats.linearFilm?8:4)};
            gpu.vkCmdCopyBuffer(gpu.cmd,display->handle,readback->handle,1,&copy);
            if (measure)
            {
                const VkBufferCopy count{counter,0,16};
                gpu.vkCmdCopyBuffer(gpu.cmd,history->handle,counters->handle,1,&count);
            }
            gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
            gpu.Enqueue(true);
            state.End();
            pending=true;
            return true;
        }
        catch (VkResult result) { state.stats.device.result=result; }
        catch (...) { state.stats.device.result=VK_ERROR_UNKNOWN; }
        valid=false;
        return false;
    }
    bool FinishFrame(const uint8_t*& pixels) override
    {
        pixels=nullptr;
        if (!valid || !pending) return false;
        pending=false;
        try
        {
            gpu.Finish(&state.stats,state.Spatial());
            auto& stats=state.stats;
            stats.giReceivers=stats.temporalMerges=stats.spatialMerges=stats.visibilityChecks=0;
            if (state.k.traceOptions&64u)
            {
                const auto* values=static_cast<const U*>(counters->mapped);
                stats.giReceivers=values[0]; stats.temporalMerges=values[1];
                stats.spatialMerges=values[2]; stats.visibilityChecks=values[3];
            }
            ++stats.frame;
            pixels=static_cast<const uint8_t*>(readback->mapped);
            return true;
        }
        catch (VkResult result) { state.stats.device.result=result; }
        catch (...) { state.stats.device.result=VK_ERROR_UNKNOWN; }
        valid=false;
        return false;
    }
    bool Render(const Camera& camera,const std::vector<Float4>& pose,bool denoise,Image& image) override
    {
        if (state.stats.linearFilm) return false;
        const auto* pixels=RenderMapped(camera,pose,denoise);
        if (!pixels) return false;
        image.samples=state.capacity.samples;
        image.rgba.assign(pixels,pixels+Size(state.stats.width)*state.stats.height*4);
        return true;
    }
    const LiveStats& Stats() const override { return state.stats; }
};
