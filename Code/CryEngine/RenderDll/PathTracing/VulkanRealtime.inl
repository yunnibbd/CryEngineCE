// Included inside VulkanBackend.cpp to share device loading, capability
// checks, allocations, lifetime and synchronization with still rendering.
struct LiveConstants
{
    GpuData::Constants view;
    U frame, flags, dynamicBase, dynamicCount;
};
static_assert(sizeof(LiveConstants) == 112 && sizeof(LiveVertex) == 40 && sizeof(Float4) == 16);

class LiveSession final : public IRealtimePathTracer
{
    static constexpr auto CS = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    static constexpr auto AS = VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
    static constexpr auto Transfer = VK_PIPELINE_STAGE_TRANSFER_BIT;

    Gpu gpu;
    LiveStats stats;
    Settings settings;
    Scene environment;
    LiveConstants k{};
    VkAccelerationStructureGeometryKHR dynamicMesh{}, instances{};
    VkDeviceAddress bottomScratch{}, topScratch{};
    U dynamicTriangles = 0, instanceCount = 0;
    std::vector<Float4> pose;
    GpuData::Constants previous{};
    const Buffer *palette = nullptr, *oldView = nullptr, *film = nullptr, *readback = nullptr;
    bool active = false, filtered = false, attempted = false;
    std::vector<Buffer*> staging;

    // Preserve device-local scene data. Host-visible staging is freed once,
    // after the one-time upload completes, never mapped by a tracing shader.
    template<typename T>
    const Buffer& Stage(const std::vector<T>& data, VkBufferUsageFlags usage = Storage)
    {
        const Size bytes = data.size()*sizeof(T);
        const Buffer& dest = gpu.Allocate(bytes, usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT, Local);
        if (bytes)
        {
            const auto& src = gpu.Upload(data, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
            staging.push_back(&gpu.buffers.back());
            VkBufferCopy copy{0,0,bytes};
            gpu.vkCmdCopyBuffer(gpu.cmd, src.handle, dest.handle, 1, &copy);
        }
        return dest;
    }

    void Copy(const Buffer& buffer, void* host, size_t bytes, bool read = false)
    {
        if (!bytes) return;
        if (bytes > buffer.size) throw VK_ERROR_UNKNOWN;
        void* mapped = nullptr;
        Check(gpu.vkMapMemory(gpu.device, buffer.memory, 0, bytes, 0, &mapped));
        if (read) std::memcpy(host, mapped, bytes);
        else std::memcpy(mapped, host, bytes);
        gpu.vkUnmapMemory(gpu.device, buffer.memory);
    }

    void Dispatch(VkPipeline pipeline, U x, U y)
    {
        gpu.vkCmdBindPipeline(gpu.cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        gpu.vkCmdBindDescriptorSets(gpu.cmd, VK_PIPELINE_BIND_POINT_COMPUTE, gpu.layout, 0, 1, &gpu.set, 0, nullptr);
        gpu.vkCmdPushConstants(gpu.cmd, gpu.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(k), &k);
        gpu.vkCmdDispatch(gpu.cmd, x, y, 1);
    }

    VkAccelerationStructureInstanceKHR Instance(VkAccelerationStructureKHR handle, U offset)
    {
        VkAccelerationStructureDeviceAddressInfoKHR ref{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ref.accelerationStructure = handle;
        VkAccelerationStructureInstanceKHR i{};
        i.mask = 255;
        i.instanceCustomIndex = offset;
        i.transform.matrix[0][0] = i.transform.matrix[1][1] = i.transform.matrix[2][2] = 1;
        i.accelerationStructureReference = gpu.vkGetAccelerationStructureDeviceAddressKHR(gpu.device, &ref);
        if (!i.accelerationStructureReference) throw VK_ERROR_INITIALIZATION_FAILED;
        return i;
    }

    void Skin()
    {
        Dispatch(gpu.skinPipeline, (std::min(65536u,k.dynamicCount)+127)/128, (k.dynamicCount+65535)/65536);
        gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,AS|CS,VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_SHADER_READ_BIT);
    }

    void Build(const Buffer& vb, const Buffer& ib, U count, U fixed)
    {
        std::vector<VkAccelerationStructureInstanceKHR> items;
        dynamicMesh.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        dynamicMesh.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        auto& mesh = dynamicMesh.geometry.triangles;
        mesh.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
        mesh.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        mesh.vertexStride = sizeof(Vertex);
        mesh.vertexData.deviceAddress = vb.addr;
        mesh.indexType = VK_INDEX_TYPE_UINT32;
        mesh.indexData.deviceAddress = ib.addr;
        mesh.maxVertex = U(vb.size / sizeof(Vertex))-1;
        dynamicTriangles = count-fixed;
        if (fixed)
        {
            gpu.BuildAS(dynamicMesh,fixed,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,gpu.blas);
            items.push_back(Instance(gpu.blas,0));
        }
        if (dynamicTriangles)
        {
            mesh.indexData.deviceAddress += Size(fixed)*3*sizeof(U);
            gpu.BuildAS(dynamicMesh,dynamicTriangles,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,gpu.dynamicBlas,&bottomScratch);
            items.push_back(Instance(gpu.dynamicBlas,fixed));
        }
        instanceCount = U(items.size());
        if (instanceCount > gpu.limits.maxInstanceCount) throw VK_ERROR_OUT_OF_DEVICE_MEMORY;
        instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        instances.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        instances.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        instances.geometry.instances.data.deviceAddress = gpu.Upload(items,Address | BuildInput).addr;
        gpu.BuildAS(instances,instanceCount,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,gpu.tlas,
                    dynamicTriangles ? &topScratch : nullptr);
    }

    void Refit()
    {
        gpu.Begin();
        Skin();
        gpu.BuildAS(dynamicMesh,dynamicTriangles,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,gpu.dynamicBlas,&bottomScratch,true);
        gpu.BuildAS(instances,instanceCount,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,gpu.tlas,&topScratch,true);
        stats.structureMs += gpu.Submit();
        ++stats.refits;
    }

    void Prepare(const Scene& scene,const LiveGeometry& live)
    {
        if (gpu.core.maxPerStageDescriptorStorageBuffers < 14 || gpu.core.maxDescriptorSetStorageBuffers < 14 ||
            gpu.core.maxPushConstantsSize < sizeof(k) || scene.triangles.size() > gpu.limits.maxPrimitiveCount)
            throw VK_ERROR_FEATURE_NOT_PRESENT;

        GpuData::Packed data;
        if (!data.Pack(scene)) throw VK_ERROR_UNKNOWN;
        k.dynamicCount = U(live.bind.size());
        k.dynamicBase = U(scene.vertices.size()) - k.dynamicCount;
        for (size_t i = 0; i < scene.triangles.size(); ++i)
            for (U v : scene.triangles[i].i)
                if ((v < k.dynamicBase) != (i < live.staticTriangles)) throw VK_ERROR_UNKNOWN;
        for (const auto& v : live.bind)
        {
            if (Size(v.palette)+4 > live.palette.size()) throw VK_ERROR_UNKNOWN;
            for (U j=0; j<4; ++j)
            {
                const U index = ((j < 2 ? v.joints01 : v.joints23) >> (16*(j&1))) & 65535;
                if (((v.weights >> (8*j)) & 255) && Size(v.palette)+6+index*2 > live.palette.size()) throw VK_ERROR_UNKNOWN;
            }
        }
        gpu.Begin();
        const auto& vb = Stage(scene.vertices,Storage|Address|BuildInput);
        const auto& ib = Stage(data.indices,Address|BuildInput);
        const auto& faces = Stage(scene.triangles);
        const auto& materials = Stage(data.materials);
        const auto& pixels = Stage(data.pixels);
        const auto& lights = Stage(scene.lights);
        const auto& bind = Stage(live.bind);
        gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,AS|CS,
                    VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR|VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
        const Size n = Size(settings.width)*settings.height;
        const auto scratch = [&](Size bytes) -> const Buffer& {return gpu.Allocate(bytes,Storage,Local);};
        pose = live.palette;
        palette = &gpu.Upload(pose);
        oldView = &gpu.Allocate(64,Storage,Host);
        film = &gpu.Allocate(n*4,Storage|VK_BUFFER_USAGE_TRANSFER_SRC_BIT,Local);
        readback = &gpu.Allocate(n*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT,Host,VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
        gpu.BindLayout<14>({&vb,&faces,&materials,&pixels,&lights,&bind,palette,oldView,
                            &scratch(Size(k.dynamicCount)*16),&scratch(n*16),&scratch(n*16),&scratch(n*16),
                            &scratch(n*2*36),film},sizeof(k));
        gpu.CreateCompute(g_PathTracingSkin,"Skin",gpu.skinPipeline);
        gpu.CreateCompute(g_PathTracingLiveTrace,"LiveTrace",gpu.pipeline);
        gpu.CreateCompute(g_PathTracingResolve,"Resolve",gpu.filterPipeline);
        // Build the first BVH from posed vertices. At bind pose all actors
        // overlap at the origin, so refitting that partition would make a
        // single ray visit virtually every instance.
        if (k.dynamicCount) Skin();
        Build(vb,ib,U(scene.triangles.size()),live.staticTriangles);
        stats.structureMs = gpu.Submit();
        ++stats.builds;
        for (auto* buffer : staging)
        {
            gpu.vkDestroyBuffer(gpu.device,buffer->handle,nullptr);
            gpu.vkFreeMemory(gpu.device,buffer->memory,nullptr);
            *buffer = {};
        }
        staging.clear();
        VkWriteDescriptorSetAccelerationStructureKHR accel{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
        accel.accelerationStructureCount = 1;
        accel.pAccelerationStructures = &gpu.tlas;
        VkWriteDescriptorSet update{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &accel};
        update.dstSet = gpu.set;
        update.descriptorCount = 1;
        update.descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
        gpu.vkUpdateDescriptorSets(gpu.device,1,&update,0,nullptr);
    }

    bool PoseChanged(const std::vector<Float4>& next) const
    {
        if (!dynamicTriangles || !std::memcmp(next.data(),pose.data(),pose.size()*sizeof(Float4))) return false;
        // Compare to the last *submitted* pose, so smaller sub-threshold
        // steps still accumulate.
        for (size_t i=0; i<pose.size(); ++i)
        {
            const auto& a=pose[i]; const auto& b=next[i];
            if (std::abs(a.x-b.x)>1.e-5f || std::abs(a.y-b.y)>1.e-5f ||
                std::abs(a.z-b.z)>1.e-5f || std::abs(a.w-b.w)>1.e-5f) return true;
        }
        return false;
    }

    void Frame(const Camera& camera,const std::vector<Float4>& next,bool denoise,Image& out)
    {
        if (next.size()!=pose.size()) throw VK_ERROR_UNKNOWN;
        environment.camera = camera;
        k.view = GpuData::MakeConstants(environment,settings);
        k.view.pass = settings.samples;
        k.frame = stats.frame;
        if (stats.frame) stats.structureMs = 0;
        const bool changed = PoseChanged(next);
        const Float3 a = previous.forward, b = camera.forward;
        const Float3 d{previous.eye.x-camera.eye.x,previous.eye.y-camera.eye.y,previous.eye.z-camera.eye.z};
        const bool reset = !stats.frame || denoise != filtered || a.x*b.x+a.y*b.y+a.z*b.z < .92f ||
                           d.x*d.x+d.y*d.y+d.z*d.z > 2.25f ||
                           std::fabs(previous.scale-k.view.scale) > .05f*k.view.scale;
        if (reset) ++stats.resets;
        k.flags = (reset ? 1u:0u) | (changed ? 2u:0u) | (denoise ? 4u:0u);
        if (changed)
        {
            pose = next;
            Copy(*palette,pose.data(),pose.size()*sizeof(Float4));
            Refit();
        }
        if (reset) previous=k.view;
        Copy(*oldView,&previous,64);
        const U x = (settings.width+7)/8, y = (settings.height+7)/8;
        gpu.Begin();
        Dispatch(gpu.pipeline,x,y);
        gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT);
        stats.traceMs = gpu.Submit();
        gpu.Begin();
        Dispatch(gpu.filterPipeline,x,y);
        gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,Transfer|CS,VK_ACCESS_TRANSFER_READ_BIT|VK_ACCESS_SHADER_READ_BIT);
        VkBufferCopy copy{0,0,Size(settings.width)*settings.height*4};
        gpu.vkCmdCopyBuffer(gpu.cmd,film->handle,readback->handle,1,&copy);
        gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
        stats.filterMs = gpu.Submit();
        out.rgba.resize(size_t(copy.size));
        Copy(*readback,out.rgba.data(),out.rgba.size(),true);
        out.samples = settings.samples;
        previous = k.view;
        filtered = denoise;
        ++stats.frame;
    }

public:
    const LiveStats& Stats() const override { return stats; }

    bool Open(const Scene& scene, const LiveGeometry& live, const Settings& cfg, const uint8_t* uuid) override
    {
        if (attempted || !cfg.width || !cfg.height || cfg.width>4096 || cfg.height>4096 ||
            !cfg.samples || cfg.samples>4 || !cfg.bounces || cfg.bounces>8 ||
            scene.vertices.empty() || scene.materials.empty() || scene.triangles.empty() ||
            scene.triangles.size()>12000000 || scene.vertices.size()>12000000 ||
            live.staticTriangles>scene.triangles.size() || live.bind.size()>scene.vertices.size()) return false;
        for (const Material& m : scene.materials)
            if (m.width > 16384 || m.height > 16384 || (!m.height != !m.width) ||
                m.rgba.size() != size_t(m.width)*m.height*4) return false;
        attempted = true;
        try
        {
            if (!gpu.Select(uuid,stats.device)) return false;
            settings = cfg;
            environment.sky = scene.sky;
            environment.lights = scene.lights;
            Prepare(scene,live);
            active = true;
            return true;
        }
        catch (VkResult e) { stats.device.result = e; }
        catch (...) { stats.device.result = VK_ERROR_UNKNOWN; }
        return false;
    }

    bool Render(const Camera& camera,const std::vector<Float4>& next,bool denoise,Image& out) override
    {
        if (!active) return false;
        try { Frame(camera,next,denoise,out); return true; }
        catch (VkResult e) { stats.device.result = e; }
        catch (...) { stats.device.result = VK_ERROR_UNKNOWN; }
        active = false;
        return false;
    }
};
