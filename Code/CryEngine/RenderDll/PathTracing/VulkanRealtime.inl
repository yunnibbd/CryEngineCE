// Included inside VulkanBackend.cpp to share device loading, capability
// checks, allocations, lifetime and synchronization with still rendering.
struct LiveConstants
{
    GpuData::Constants view;
    U frame, flags, dynamicBase, dynamicCount;
    float sun, radius, local, indirect;
};
static_assert(sizeof(LiveConstants) == 128 && sizeof(LiveVertex) == 40 && sizeof(Float4) == 16);

class LiveSession final : public IRealtimePathTracer
{
    static constexpr auto CS = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    static constexpr auto AS = VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
    static constexpr auto Transfer = VK_PIPELINE_STAGE_TRANSFER_BIT;

    Gpu gpu;
    LiveStats stats;
    Settings settings;
    Scene environment;
    LiveEnvironment lighting{};
    bool hasSun = false, environmentChanged = false;
    LiveConstants k{};
    struct Part
    {
        LiveGeometry::Part count{};
        U firstTriangle{}, firstVertex{}, firstVector{};
        U begin{}, end{};
    };
    enum class Visibility : U { Solid, Cutout, Transmission };
    struct Segment
    {
        U first, count;
        Visibility visibility;
        VkAccelerationStructureGeometryKHR mesh{};
        VkDeviceAddress scratch{};
    };
    std::vector<Part> parts;
    std::vector<Segment> segments;
    Gpu::Batch batch;
    VkAccelerationStructureGeometryKHR instances{};
    VkDeviceAddress topScratch{};
    U instanceCount = 0;
    std::vector<Float4> pose;
    GpuData::Constants previous{};
    Buffer *palette = nullptr, *oldView = nullptr, *film = nullptr, *readback = nullptr;
    bool active = false, filtered = false, attempted = false, pending = false;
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

    Buffer* Map(Size bytes, VkBufferUsageFlags usage, VkMemoryPropertyFlags prefer = 0)
    {
        auto& b = gpu.Allocate(bytes,usage,Host,prefer);
        void* data = nullptr;
        Check(gpu.vkMapMemory(gpu.device,b.memory,0,b.size,0,&data));
        b.mapped = data;
        return &b;
    }

    void Output(Size bytes)
    {
        // Direct stores to host pages are costly across PCIe. On discrete
        // cards write locally, then transfer the entire film in one copy.
        if (gpu.integrated)
        {
            try
            {
                film = readback = Map(bytes,Storage,VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
                stats.directOutput = true;
                return;
            }
            catch (VkResult e) { if (e != VK_ERROR_FEATURE_NOT_PRESENT) throw; }
        }
        film = &gpu.Allocate(bytes,Storage|VK_BUFFER_USAGE_TRANSFER_SRC_BIT,Local);
        readback = Map(bytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT,VK_MEMORY_PROPERTY_HOST_CACHED_BIT);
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

    void Skin(U first, U count)
    {
        k.view.firstRow = first;
        k.dynamicCount = count;
        Dispatch(gpu.skinPipeline,(std::min(65536u,count)+127)/128,(count+65535)/65536);
    }

    void EndSkin()
    {
        k.view.firstRow = 0;
        gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,AS|CS,VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR | VK_ACCESS_SHADER_READ_BIT);
    }

    void Partition(const Scene& scene, const LiveGeometry& live)
    {
        const U count = U(scene.triangles.size());
        const U fixed = live.staticTriangles;
        const U n = U(live.bind.size());
        if (live.palette.size() > UINT32_MAX || live.parts.size()>128) throw VK_ERROR_UNKNOWN;
        const U vectors = U(live.palette.size());
        U t = fixed, v = 0, p = 0;
        const auto add = [&](LiveGeometry::Part part)
        {
            if (!part.triangles || !part.vertices || !part.vectors ||
                part.triangles > count-t || part.vertices > n-v || part.vectors > vectors-p) throw VK_ERROR_UNKNOWN;
            parts.push_back({part,t,v,p});
            for (U i=t; i<t+part.triangles; ++i)
                for (auto index : scene.triangles[i].i)
                    if (index-(k.dynamicBase+v) >= part.vertices) throw VK_ERROR_UNKNOWN;
            for (U i=v; i<v+part.vertices; ++i)
            {
                const auto& b = live.bind[i];
                if (b.palette < p || Size(b.palette)+4 > p+part.vectors) throw VK_ERROR_UNKNOWN;
                for (U j=0; j<4; ++j)
                {
                    const U index = ((j<2 ? b.joints01 : b.joints23) >> (16*(j&1))) & 65535;
                    if (((b.weights >> (8*j)) & 255) && Size(b.palette)+6+index*2 > p+part.vectors)
                        throw VK_ERROR_UNKNOWN;
                }
            }
            t += part.triangles;
            v += part.vertices;
            p += part.vectors;
        };
        for (U i=0; i<fixed; ++i)
            for (auto index : scene.triangles[i].i)
                if (index>=k.dynamicBase) throw VK_ERROR_UNKNOWN;
        if (live.parts.empty() && fixed<count) add({count-fixed,n,vectors});
        else for (auto part : live.parts) add(part);
        if (t!=count || v!=n || p!=vectors) throw VK_ERROR_UNKNOWN;
        stats.parts = U(parts.size());
    }

    // Transparent surfaces do not block shadow rays in the integrator. All
    // other faces can use hardware opacity if the alpha test always passes.
    static Visibility Classify(const Material& m)
    {
        if (m.surface == Surface::Cornea) return Visibility::Transmission;
        if (m.opacity < 1.f || m.cutoff > 1.f) return Visibility::Cutout;
        if (m.cutoff > 0 || m.surface == Surface::Hair)
            for (size_t i=3; i<m.rgba.size(); i+=4)
                if (m.rgba[i]!=255) return Visibility::Cutout;
        return Visibility::Solid;
    }

    // Reorder only the private ray-tracing index/face arrays. Mixing even
    // one cutout into a solid BLAS used to force *all* its triangle hits
    // through the shader's candidate loop.
    std::vector<Triangle> GroupFaces(const Scene& scene, U fixed, std::vector<U>& indices)
    {
        std::vector<Visibility> visibility;
        for (const auto& m : scene.materials) visibility.push_back(Classify(m));
        std::vector<Triangle> faces(scene.triangles.size());
        auto separate = [&](U first, U n)
        {
            U counts[3]{}, cursor[3]{};
            for (U i=first;i<first+n;++i)
                ++counts[U(visibility[scene.triangles[i].material])];
            U next = first;
            for (U kind=0;kind<3;++kind)
            {
                cursor[kind] = next;
                if (counts[kind]) segments.push_back({next,counts[kind],Visibility(kind)});
                next += counts[kind];
            }
            for (U i=first;i<first+n;++i)
            {
                const auto& face = scene.triangles[i];
                const U dst = cursor[U(visibility[face.material])]++;
                faces[dst] = face;
                std::memcpy(indices.data()+3*dst,face.i,sizeof(face.i));
            }
            stats.candidateTriangles += counts[U(Visibility::Cutout)];
            stats.transmissiveTriangles += counts[U(Visibility::Transmission)];
        };
        separate(0,fixed);
        for (auto& part : parts)
        {
            part.begin = U(segments.size());
            separate(part.firstTriangle,part.count.triangles);
            part.end = U(segments.size());
        }
        instanceCount = U(segments.size());
        if (instanceCount>gpu.limits.maxInstanceCount) throw VK_ERROR_OUT_OF_DEVICE_MEMORY;
        return faces;
    }

    void Build(const Buffer& vb, const Buffer& ib, U fixed)
    {
        std::vector<VkAccelerationStructureInstanceKHR> items;
        gpu.liveBlas.resize(instanceCount);
        for (U i=0; i<instanceCount; ++i)
        {
            auto& segment = segments[i];
            auto& g = segment.mesh;
            g.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
            g.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
            g.flags = segment.visibility==Visibility::Cutout ? 0 : VK_GEOMETRY_OPAQUE_BIT_KHR;
            auto& m = g.geometry.triangles;
            m.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
            m.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
            m.vertexStride = sizeof(Vertex);
            m.vertexData.deviceAddress = vb.addr;
            m.indexType = VK_INDEX_TYPE_UINT32;
            m.indexData.deviceAddress = ib.addr + Size(segment.first)*3*sizeof(U);
            m.maxVertex = U(vb.size / sizeof(Vertex))-1;
            gpu.BuildAS(g,segment.count,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,gpu.liveBlas[i],
                        segment.first<fixed ? nullptr : &segment.scratch,false,&batch);
            auto item = Instance(gpu.liveBlas[i],segment.first);
            item.mask = segment.visibility==Visibility::Transmission ? 2 : 1;
            items.push_back(item);
        }
        gpu.FlushBatch(batch);
        instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        instances.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        instances.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        instances.geometry.instances.data.deviceAddress = gpu.Upload(items,Address | BuildInput).addr;
        gpu.BuildAS(instances,instanceCount,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,gpu.tlas,
                    parts.empty() ? nullptr : &topScratch);
    }

    void Update(const std::vector<Float4>& next)
    {
        stats.dirtyParts = stats.updatedTriangles = stats.paletteBytes = 0;
        for (U i=0; i<parts.size(); ++i)
        {
            auto& part = parts[i];
            if (!PoseChanged(next,part)) continue;
            const U base = part.firstVector;
            const size_t bytes = size_t(part.count.vectors)*sizeof(Float4);
            std::memcpy(pose.data()+base,next.data()+base,bytes);
            std::memcpy(static_cast<Float4*>(palette->mapped)+base,next.data()+base,bytes);
            Skin(part.firstVertex,part.count.vertices);
            for (U j=part.begin;j<part.end;++j)
            {
                auto& s = segments[j];
                gpu.BuildAS(s.mesh,s.count,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
                            gpu.liveBlas[j],&s.scratch,true,&batch);
            }
            ++stats.dirtyParts;
            stats.updatedTriangles += part.count.triangles;
            stats.paletteBytes += U(bytes);
        }
        if (!stats.dirtyParts) return;
        EndSkin();
        gpu.FlushBatch(batch);
        gpu.BuildAS(instances,instanceCount,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,gpu.tlas,&topScratch,true);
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
        Partition(scene,live);
        VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        Check(gpu.vkCreateFence(gpu.device,&fence,nullptr,&gpu.frameFence));
        const auto grouped = GroupFaces(scene,live.staticTriangles,data.indices);
        gpu.Begin();
        const auto& vb = Stage(scene.vertices,Storage|Address|BuildInput);
        const auto& ib = Stage(data.indices,Address|BuildInput);
        const auto& faces = Stage(grouped);
        const auto& materials = Stage(data.materials);
        const auto& pixels = Stage(data.pixels);
        const auto& lights = Stage(scene.lights);
        const auto& bind = Stage(live.bind);
        gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,AS|CS,
                    VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR|VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
        const Size n = Size(settings.width)*settings.height;
        const auto scratch = [&](Size bytes) -> const Buffer& {return gpu.Allocate(bytes,Storage,Local);};
        pose = live.palette;
        palette = Map(pose.size()*sizeof(Float4),Storage);
        if (!pose.empty()) std::memcpy(palette->mapped,pose.data(),pose.size()*sizeof(Float4));
        oldView = Map(80,Storage);
        Output(n*4);
        gpu.BindLayout<14>({&vb,&faces,&materials,&pixels,&lights,&bind,palette,oldView,
                            &scratch(Size(k.dynamicCount)*16),&scratch(n*16),&scratch(n*16),&scratch(n*16),
                            &scratch(n*2*36),film},sizeof(k));
        gpu.CreateCompute(g_PathTracingSkin,"Skin",gpu.skinPipeline);
        gpu.CreateCompute(g_PathTracingLiveTrace,"LiveTrace",gpu.pipeline);
        gpu.CreateCompute(g_PathTracingResolve,"Resolve",gpu.filterPipeline);
        // Build the first BVH from posed vertices. At bind pose all actors
        // overlap at the origin, so refitting that partition would make a
        // single ray visit virtually every instance.
        if (k.dynamicCount)
        {
            Skin(0,k.dynamicCount);
            EndSkin();
        }
        Build(vb,ib,live.staticTriangles);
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

    bool PoseChanged(const std::vector<Float4>& next, const Part& part) const
    {
        const U base = part.firstVector;
        if (!std::memcmp(next.data()+base,pose.data()+base,size_t(part.count.vectors)*sizeof(Float4))) return false;
        // Compare with the last submitted pose, so sub-threshold motion accumulates.
        for (U i=base; i<base+part.count.vectors; ++i)
        {
            const auto& a=pose[i]; const auto& b=next[i];
            if (std::abs(a.x-b.x)>1.e-5f || std::abs(a.y-b.y)>1.e-5f ||
                std::abs(a.z-b.z)>1.e-5f || std::abs(a.w-b.w)>1.e-5f) return true;
        }
        return false;
    }

    void Frame(const Camera& camera,const std::vector<Float4>& next,bool denoise)
    {
        if (next.size()!=pose.size()) throw VK_ERROR_UNKNOWN;
        environment.camera = camera;
        k.view = GpuData::MakeConstants(environment,settings);
        k.view.gain *= std::exp2(lighting.exposure);
        k.view.sky.x *= lighting.sky;
        k.view.sky.y *= lighting.sky;
        k.view.sky.z *= lighting.sky;
        k.sun = hasSun ? lighting.sun : lighting.local;
        k.radius = hasSun ? lighting.sunRadius : 1.f;
        k.local = lighting.local;
        k.indirect = lighting.indirect;
        k.view.pass = settings.samples;
        k.frame = stats.frame;
        if (stats.frame) stats.structureMs = 0;
        gpu.Begin(5);
        Update(next);
        gpu.Mark(1);
        const Float3 a = previous.forward, b = camera.forward;
        const Float3 d{previous.eye.x-camera.eye.x,previous.eye.y-camera.eye.y,previous.eye.z-camera.eye.z};
        const bool reset = !stats.frame || environmentChanged || denoise != filtered || a.x*b.x+a.y*b.y+a.z*b.z < .92f ||
                           d.x*d.x+d.y*d.y+d.z*d.z > 2.25f ||
                           std::fabs(previous.scale-k.view.scale) > .05f*k.view.scale;
        if (reset) ++stats.resets;
        k.flags = (reset ? 1u:0u) | (stats.dirtyParts ? 2u:0u) | (denoise ? 4u:0u) | (stats.candidateTriangles ? 0u:8u);
        if (reset) previous=k.view;
        std::memcpy(oldView->mapped,&previous,64);
        const Float4 filter{lighting.history,lighting.motionHistory,lighting.denoise,lighting.detail};
        std::memcpy(static_cast<uint8_t*>(oldView->mapped)+64,&filter,sizeof(filter));
        const U x = (settings.width+7)/8, y = (settings.height+7)/8;
        Dispatch(gpu.pipeline,x,y);
        gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT);
        gpu.Mark(2);
        Dispatch(gpu.filterPipeline,x,y);
        gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS|VK_PIPELINE_STAGE_HOST_BIT|Transfer,
                    VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_HOST_READ_BIT|VK_ACCESS_TRANSFER_READ_BIT);
        gpu.Mark(3);
        if (film != readback)
        {
            VkBufferCopy copy{0,0,Size(settings.width)*settings.height*4};
            gpu.vkCmdCopyBuffer(gpu.cmd,film->handle,readback->handle,1,&copy);
            gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
        }
        gpu.Enqueue(true);
        previous = k.view;
        environmentChanged = false;
        filtered = denoise;
        pending = true;
    }

public:
    const LiveStats& Stats() const override { return stats; }

    void SetEnvironment(const LiveEnvironment& values) override
    {
        // An edit invalidates radiance, not geometry. It is applied at the
        // next submission, without changing an in-flight camera or palette.
        auto adjusted = values;
        adjusted.Visit([](float& value, float lo, float hi, const char*, const char*)
        {
            value = std::isfinite(value) ? std::clamp(value,lo,hi) : lo;
        });
        static_assert(sizeof(LiveEnvironment) == 10*sizeof(float));
        if (std::memcmp(&adjusted,&lighting,sizeof(lighting))!=0)
        {
            lighting = adjusted;
            environmentChanged = true;
        }
    }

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
            hasSun = live.hasSun;
            Prepare(scene,live);
            active = true;
            return true;
        }
        catch (VkResult e) { stats.device.result = e; }
        catch (...) { stats.device.result = VK_ERROR_UNKNOWN; }
        return false;
    }

    bool SubmitFrame(const Camera& camera,const std::vector<Float4>& next,bool denoise) override
    {
        if (!active || pending) return false;
        try { Frame(camera,next,denoise); return true; }
        catch (VkResult e) { stats.device.result = e; }
        catch (...) { stats.device.result = VK_ERROR_UNKNOWN; }
        active = false;
        return false;
    }

    const uint8_t* WaitForFilm() override
    {
        if (!active || !pending) return nullptr;
        try
        {
            gpu.Finish(&stats);
            pending = false;
            ++stats.frame;
            return static_cast<const uint8_t*>(readback->mapped);
        }
        catch (VkResult e) { stats.device.result = e; }
        catch (...) { stats.device.result = VK_ERROR_UNKNOWN; }
        active = false;
        return nullptr;
    }

    bool Render(const Camera& camera,const std::vector<Float4>& next,bool denoise,Image& out) override
    {
        const auto* pixels = RenderMapped(camera,next,denoise);
        if (!pixels) return false;
        out.rgba.assign(pixels,pixels+size_t(settings.width)*settings.height*4);
        out.samples = settings.samples;
        return true;
    }
};
