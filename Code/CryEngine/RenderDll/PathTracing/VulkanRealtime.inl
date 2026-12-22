// Included inside VulkanBackend.cpp to share device loading, capability
// checks, allocations, lifetime and synchronization with still rendering.
struct LiveConstants
{
    GpuData::Constants view;
    U frame, flags, dynamicBase, dynamicCount;
    float sun, radius, local, indirect;
};
static_assert(sizeof(LiveConstants) == 128 && sizeof(LiveVertex) == 60 && sizeof(Float4) == 16);

#ifdef CRY_PATH_TRACING_NRD
#include "VulkanNrd.inl"
#endif

class LiveSession final : public IRealtimePathTracer
{
    static constexpr auto CS = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT;
    static constexpr auto AS = VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
    static constexpr auto Transfer = VK_PIPELINE_STAGE_TRANSFER_BIT;

    Gpu gpu;
#ifdef CRY_PATH_TRACING_NRD
    struct FilterCache
    {
        std::unique_ptr<VulkanNrd> pass;
        std::atomic<bool> cancel{false};
        std::future<void> build;

        ~FilterCache()
        {
            // A session can be retired during shader compilation. The private
            // device and filter must outlive the last driver call.
            cancel.store(true,std::memory_order_relaxed);
            if (build.valid()) build.wait();
        }
    };
    FilterCache filters[2];
    VulkanNrd* nrdPass = nullptr;

    void DeactivateFilter()
    {
        if (!nrdPass) return;
        nrdPass->ReleaseImages();
        nrdPass = nullptr;
        environmentChanged = true;
    }

    U nrdSpecialization = 0;

    // Keep layout creation on the owning thread. The optional worker only
    // builds private pipelines. Activate() allocates full-size images on use.
    void PrepareFilter(FilterCache& slot, LiveDenoiser mode, bool background)
    {
        if (slot.pass) return;
        slot.pass = std::make_unique<VulkanNrd>(gpu,mode);
        slot.pass->Open(settings);
        auto compile = [&slot, options=nrdSpecialization, background]()
        {
            slot.pass->BuildPipelines(options,slot.cancel,background);
        };
        if (background)
            slot.build = std::async(std::launch::async,compile);
        else
            compile();
    }
#endif
    LiveStats stats;
    Settings settings;
    LiveResolution resolution;
    Scene environment;
    LiveEnvironment lighting{};
    bool hasSun = false, environmentChanged = false, lightsChanged = false;
    LiveConstants k{};
    struct SkinRange
    {
        U firstVertex, vertices, firstVector, vectors;
        U visibilityMask = 0;
    };
    std::vector<SkinRange> ranges;
    struct Part
    {
        LiveGeometry::Part count{};
        U firstTriangle{}, firstVertex{}, firstVector{};
        U begin{}, end{}, firstRange{}, endRange{};
        U geometry{}, source{}, dirty{};
        bool rigid = false;
    };
    enum class Visibility : U { Solid, Cutout, Transmission };
    struct Segment
    {
        U first, count;
        Visibility visibility;
        U vertexOrigin, vertexCount;
        VkAccelerationStructureGeometryKHR mesh{};
        VkDeviceAddress scratch{};
        U refitAge=0;
    };
    std::vector<Part> parts;
    std::vector<VkAccelerationStructureInstanceKHR> instancesAtBuild;
    VkAccelerationStructureInstanceKHR* instanceTable = nullptr;
    std::vector<Segment> segments;
    Gpu::Batch batch;
    VkAccelerationStructureGeometryKHR instances{};
    VkDeviceAddress topScratch{};
    U instanceCount = 0, bindCount = 0, dynamicTriangles = 0;
    std::vector<Float4> pose;
    std::vector<Float4> blasPose;
    GpuData::Constants previous{};
    static constexpr U MaxLiveLights = 16;
    Buffer *palette = nullptr, *oldView = nullptr, *film = nullptr, *readback = nullptr, *lightTable = nullptr;
    ISharedFilm* shared = nullptr;
    Size filmStride = 0;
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

#ifdef _WIN32
    bool ExportFilm(Size bytes)
    {
        if (!gpu.canExport || !shared) return false;
        auto getMemory = reinterpret_cast<PFN_vkGetMemoryWin32HandleKHR>(
            gpu.vkGetDeviceProcAddr(gpu.device,"vkGetMemoryWin32HandleKHR"));
        auto getSignal = reinterpret_cast<PFN_vkGetSemaphoreWin32HandleKHR>(
            gpu.vkGetDeviceProcAddr(gpu.device,"vkGetSemaphoreWin32HandleKHR"));
        if (!getMemory || !getSignal) return false;
        struct Handles : ISharedFilm::Export
        {
            Handles() : Export{} {}
            ~Handles()
            {
                for (auto h : ready) if (h) CloseHandle(h);
                if (memory) CloseHandle(memory);
            }
        } handles;
        std::memcpy(handles.device,stats.device.uuid,VK_UUID_SIZE);
        std::memcpy(handles.driver,gpu.driver,VK_UUID_SIZE);
        // A separate, aligned byte range per slot. Both devices use matching
        // ownership barriers on precisely that range, even at odd resolutions.
        handles.stride = filmStride = (bytes+255) & ~Size(255);
        auto& buffer = gpu.Allocate(filmStride*ISharedFilm::Slots,Storage|VK_BUFFER_USAGE_TRANSFER_SRC_BIT,Local,0,&handles);
        VkMemoryGetWin32HandleInfoKHR mi{VK_STRUCTURE_TYPE_MEMORY_GET_WIN32_HANDLE_INFO_KHR};
        mi.memory = buffer.memory;
        mi.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
        Check(getMemory(gpu.device,&mi,&handles.memory));
        VkExportSemaphoreCreateInfo external{VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO};
        external.handleTypes = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT;
        VkSemaphoreCreateInfo ci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,&external};
        for (U i=0;i<ISharedFilm::Slots;++i)
        {
            Check(gpu.vkCreateSemaphore(gpu.device,&ci,nullptr,&gpu.ready[i]));
            VkSemaphoreGetWin32HandleInfoKHR si{VK_STRUCTURE_TYPE_SEMAPHORE_GET_WIN32_HANDLE_INFO_KHR};
            si.semaphore = gpu.ready[i];
            si.handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT;
            Check(getSignal(gpu.device,&si,&handles.ready[i]));
        }
        if (!shared->Import(handles)) return false;
        film = &buffer;
        stats.sharedOutput = stats.directOutput = true;
        return true;
    }
#endif

    void Output(Size bytes)
    {
#if defined(_WIN64) || (defined(__linux__) && !defined(__ANDROID__))
        if (gpu.borrowed)
        {
            filmStride = (bytes+255) & ~Size(255);
            auto& buffer = gpu.Allocate(filmStride*ISharedFilm::Slots,Storage|VK_BUFFER_USAGE_TRANSFER_SRC_BIT,Local,0,nullptr,true);
            VkSemaphoreCreateInfo ci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
            void* signals[ISharedFilm::Slots]{};
            for (U i=0; i<ISharedFilm::Slots; ++i)
            {
                Check(gpu.vkCreateSemaphore(gpu.device,&ci,nullptr,&gpu.ready[i]));
                signals[i] = gpu.ready[i];
            }
            if (!shared->BindNativeFilm(buffer.handle, signals, filmStride)) throw VK_ERROR_INITIALIZATION_FAILED;
            film = &buffer;
            stats.sharedOutput = stats.directOutput = true;
            return;
        }
#endif
#ifdef _WIN32
        if (shared)
        {
            const auto prior = gpu.buffers.size();
            try { if (ExportFilm(bytes)) return; }
            catch (VkResult e) { if (e == VK_ERROR_DEVICE_LOST) throw; }
            // Optional interop can fail on a different adapter, driver or
            // Wine configuration. Roll back the tentative ring before mapping.
            if (gpu.buffers.size()>prior)
            {
                const auto& buf = gpu.buffers.back();
                if (buf.handle) gpu.vkDestroyBuffer(gpu.device,buf.handle,nullptr);
                if (buf.memory) gpu.vkFreeMemory(gpu.device,buf.memory,nullptr);
                gpu.buffers.pop_back();
            }
            for (auto& sem : gpu.ready)
                if (sem) {gpu.vkDestroySemaphore(gpu.device,sem,nullptr); sem = VK_NULL_HANDLE;}
        }
#endif
        shared = nullptr;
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
                if (b.palette < p || (b.deformed && (b.deformed < 4 || b.deformed > part.vectors-2)) ||
                    Size(b.palette)+b.Vectors() > p+part.vectors) throw VK_ERROR_UNKNOWN;
            }
            // The renderer emits contiguous draws with independent palettes.
            // Public callers may share a palette, reorder vertices or share
            // joints across runs. Fall back to the original whole-part range
            // if any vertex could depend on a different run's vectors.
            auto& out = parts.back();
            out.firstRange = U(ranges.size());
            bool ordered = live.bind[v].palette==p;
            for (U first=v; ordered && first<v+part.vertices;)
            {
                U last = first;
                const U base = live.bind[first].palette;
                U needed = base+4;
                do
                {
                    const auto& b = live.bind[last++];
                    needed = std::max(needed,base+b.Vectors());
                } while (last<v+part.vertices && live.bind[last].palette==base);
                const U limit = last<v+part.vertices ? live.bind[last].palette : p+part.vectors;
                ordered = needed<=limit;
                if (ordered) ranges.push_back({first,last-first,base,limit-base});
                first = last;
            }
            if (!ordered)
            {
                ranges.resize(out.firstRange);
                ranges.push_back({v,part.vertices,p,part.vectors});
            }
            out.endRange = U(ranges.size());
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
        dynamicTriangles=count-fixed;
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

    // A cutout texture often includes large opaque islands. If every
    // bilinear footprint of a triangle is opaque, the HW can accept that
    // triangle without suspending traversal. UVs are immutable during skinning.
    struct AlphaCoverage
    {
        static constexpr int Block = 8;
        int width = 0, height = 0, pitch = 0;
        std::vector<uint8_t> holes;

        void Build(const Material& m)
        {
            if (m.opacity<1.f || m.cutoff>1.f || !m.width) return;
            width = int(m.width);
            height = int(m.height);
            pitch = (width+Block-1)/Block;
            holes.resize(pitch*((height+Block-1)/Block));
            for (int y=0;y<height;++y)
                for (int x=0;x<width;++x)
                    if (m.rgba[(y*width+x)*4+3]!=255)
                        holes[(y/Block)*pitch+x/Block] = 1;
        }

        bool Opaque(const Scene& scene, const Triangle& face) const
        {
            if (holes.empty()) return false;
            float u0=32,v0=32,u1=-32,v1=-32;
            for (U index : face.i)
            {
                const auto& v = scene.vertices[index];
                // Keep one extra texel for FP32 interpolation error. For
                // large or nonfinite coordinates retain exact shader testing.
                if (!(std::abs(v.u)<=32 && std::abs(v.v)<=32)) return false;
                u0=std::min(u0,v.u); u1=std::max(u1,v.u);
                v0=std::min(v0,v.v); v1=std::max(v1,v.v);
            }
            int left=int(std::floor(u0*width-.5f))-1, right=int(std::floor(u1*width-.5f))+2;
            int top=int(std::floor(v0*height-.5f))-1, bottom=int(std::floor(v1*height-.5f))+2;
            if (right-left>=width || bottom-top>=height || right-left>64 || bottom-top>64) return false;
            // Advance to the next tile or wrap, including partial NPOT tiles.
            for (int y=top; y<=bottom;)
            {
                const int ty = (y%height+height)%height;
                for (int x=left; x<=right;)
                {
                    const int tx = (x%width+width)%width;
                    if (holes[(ty/Block)*pitch+tx/Block]) return false;
                    x += std::min(width-tx,Block-tx%Block);
                }
                y += std::min(height-ty,Block-ty%Block);
            }
            return true;
        }
    };

    // Reorder only the private ray-tracing index/face arrays. Mixing even
    // one cutout into a solid BLAS used to force *all* its triangle hits
    // through the shader's candidate loop.
    std::vector<Triangle> GroupFaces(const Scene& scene, const LiveGeometry& live, std::vector<U>& indices)
    {
        const U fixed=live.staticTriangles;
        std::vector<Visibility> visibility;
        std::vector<AlphaCoverage> alpha(scene.materials.size());
        for (const auto& m : scene.materials)
        {
            Visibility kind = Classify(m);
            if (kind==Visibility::Cutout) alpha[visibility.size()].Build(m);
            visibility.push_back(kind);
        }
        std::vector<uint8_t> classes(scene.triangles.size());
        std::vector<Triangle> faces(scene.triangles.size());
        auto separate = [&](U first, U n)
        {
            U counts[3]{}, cursor[3]{};
            U firstVertex[3]{UINT32_MAX,UINT32_MAX,UINT32_MAX}, lastVertex[3]{};
            for (U i=first;i<first+n;++i)
            {
                const auto& face = scene.triangles[i];
                auto kind = visibility[face.material];
                // UVs in a streamed deformation may change after capture.
                const bool stableUV=std::none_of(std::begin(face.i),std::end(face.i),[&](U index)
                    {return index>=k.dynamicBase && live.bind[index-k.dynamicBase].deformed!=0;});
                if (kind==Visibility::Cutout && stableUV && alpha[face.material].Opaque(scene,face))
                {
                    kind = Visibility::Solid;
                    ++stats.opaquePromotions;
                }
                classes[i] = uint8_t(kind);
                ++counts[U(kind)];
                firstVertex[U(kind)]=std::min(firstVertex[U(kind)],std::min({face.i[0],face.i[1],face.i[2]}));
                lastVertex[U(kind)]=std::max(lastVertex[U(kind)],std::max({face.i[0],face.i[1],face.i[2]}));
            }
            U next = first;
            for (U kind=0;kind<3;++kind)
            {
                cursor[kind] = next;
                if (counts[kind]) segments.push_back({next,counts[kind],Visibility(kind),firstVertex[kind],lastVertex[kind]-firstVertex[kind]+1});
                next += counts[kind];
            }
            for (U i=first;i<first+n;++i)
            {
                const auto& face = scene.triangles[i];
                const U dst = cursor[classes[i]]++;
                faces[dst] = face;
                // BLAS indices are local to this segment's vertex window.
                // The hit shader still addresses the original global vertices.
                for (U corner=0;corner<3;++corner)
                    indices[3*dst+corner]=face.i[corner]-firstVertex[classes[i]];
            }
            stats.candidateTriangles += counts[U(Visibility::Cutout)];
            stats.transmissiveTriangles += counts[U(Visibility::Transmission)];
        };
        separate(0,fixed);
        std::vector<U> owners(bindCount);
        for (U i=0; i<ranges.size(); ++i)
            std::fill_n(owners.begin()+ranges[i].firstVertex,ranges[i].vertices,i);
        for (auto& part : parts)
        {
            part.begin = U(segments.size());
            separate(part.firstTriangle,part.count.triangles);
            part.end = U(segments.size());
            for (U i=part.firstTriangle;i<part.firstTriangle+part.count.triangles;++i)
                for (U index : scene.triangles[i].i)
                    ranges[owners[index-k.dynamicBase]].visibilityMask |= 1u<<classes[i];
        }
        instanceCount = U(segments.size());
        if (instanceCount>gpu.limits.maxInstanceCount) throw VK_ERROR_OUT_OF_DEVICE_MEMORY;
        return faces;
    }

    // Geometry and part order are immutable. Establish identity once using
    // exact topology, UVs, material IDs, bind data and relative palette offsets.
    // A shared root or an equal draw count is never sufficient.
    bool SameGeometry(const Part& a,const Part& b,const Scene& scene,const LiveGeometry& live) const
    {
        if (a.count.vertices!=b.count.vertices || a.count.triangles!=b.count.triangles ||
            a.count.vectors!=b.count.vectors || a.end-a.begin!=b.end-b.begin) return false;
        for (U i=0; i<a.count.vertices; ++i)
        {
            const auto& x=live.bind[a.firstVertex+i];
            const auto& y=live.bind[b.firstVertex+i];
            if (x.palette-a.firstVector!=y.palette-b.firstVector ||
                std::memcmp(&x,&y,offsetof(LiveVertex,palette)) ||
                x.deformed!=y.deformed || x.linear!=y.linear || x.extraWeights!=y.extraWeights ||
                x.extraJoints01!=y.extraJoints01 || x.extraJoints23!=y.extraJoints23) return false;
            const auto& u=scene.vertices[k.dynamicBase+a.firstVertex+i];
            const auto& v=scene.vertices[k.dynamicBase+b.firstVertex+i];
            if (u.u!=v.u || u.v!=v.v) return false;
        }
        for (U i=0; i<a.count.triangles; ++i)
        {
            const auto& x=scene.triangles[a.firstTriangle+i];
            const auto& y=scene.triangles[b.firstTriangle+i];
            if (x.material!=y.material) return false;
            for (U j=0;j<3;++j)
                if (x.i[j]-a.firstVertex!=y.i[j]-b.firstVertex) return false;
        }
        return true;
    }

    void IndexInstances(const Scene& scene,const LiveGeometry& live)
    {
        for (U i=0; i<parts.size(); ++i)
        {
            auto& part = parts[i];
            part.source = part.geometry = i;
            for (U j=0; j<i; ++j)
                if (parts[j].geometry==j && SameGeometry(part,parts[j],scene,live))
                {
                    part.geometry=j;
                    break;
                }
        }
        if (live.rigidInstances)
        {
            blasPose = live.palette;
            for (U i=0;i<parts.size();++i)
            {
                auto& part = parts[i];
                // A shared BLAS could be referenced by other instances in
                // this frame or after a pose merge. Keep it in world space.
                if (part.geometry!=i) { parts[part.geometry].rigid=false; continue; }
                part.rigid = true;
                for (U j=part.firstRange;j<part.endRange;++j)
                    if (ranges[j].vectors!=4) { part.rigid=false; break; }
            }
        }
    }

    bool MoveRigid(Part& part)
    {
        // Compare to the pose represented by the BLAS, not the last frame.
        // Skin already updated world-space shading vertices and motion.
        if (!part.rigid) return false;
        float delta[3]{};
        bool translation = true;
        for (U j=part.firstRange;j<part.endRange && translation;++j)
        {
            const U start = ranges[j].firstVector;
            if (blasPose[start+3].w!=pose[start+3].w) {translation=false;break;}
            for (U r=0;r<3;++r)
            {
                const auto& a = blasPose[start+r];
                const auto& b = pose[start+r];
                const float offset = b.w-a.w;
                if (j==part.firstRange) delta[r]=offset;
                if (a.x!=b.x || a.y!=b.y || a.z!=b.z || offset!=delta[r] || !std::isfinite(offset))
                {
                    translation=false;
                    break;
                }
            }
        }
        for (U i=part.begin;i<part.end;++i)
        {
            auto& matrix = instanceTable[i].transform.matrix;
            for (U r=0;r<3;++r) matrix[r][3]=translation ? delta[r] : 0.f;
        }
        if (translation) stats.movedInstances += part.end-part.begin;
        else
        {
            // Rotation, scaling or independent movement ends the translation
            // interval. Rebase all visibility segments before clearing it.
            part.dirty=~0u;
            std::copy_n(pose.data()+part.firstVector,part.count.vectors,blasPose.data()+part.firstVector);
        }
        return translation;
    }

    // Share a BLAS only while every referenced transform is bit identical.
    // Preserve the per-instance primitive base and vertex history. Keep
    // separate cutout hits for stochastic opacity, and never put a null
    // reference in an updateable TLAS. A split must refit even if the
    // newly independent instance itself has not moved on this frame.
    void SelectInstances()
    {
        stats.sharedParts=0;
        for (U i=0; i<parts.size(); ++i)
        {
            auto& part=parts[i];
            U source=i;
            for (U j=part.geometry; j<i; ++j)
            {
                const auto& other=parts[j];
                if (other.geometry==part.geometry && other.source==j &&
                    !std::memcmp(pose.data()+part.firstVector,pose.data()+other.firstVector,
                                 sizeof(Float4)*part.count.vectors))
                {
                    source=j;
                    break;
                }
            }
            if (source!=i) ++stats.sharedParts;
            if (source==part.source) continue;
            part.source=source;
            if (source==i) part.dirty=~0u;
            for (U id=part.begin; id<part.end; ++id)
            {
                auto item=instancesAtBuild[id];
                item.accelerationStructureReference=instancesAtBuild[parts[source].begin+(id-part.begin)].accelerationStructureReference;
                if (source!=i && segments[id].visibility==Visibility::Solid) item.mask=0;
                instanceTable[id]=item;
            }
        }
    }

    void Build(const Buffer& vb, const Buffer& ib, U fixed)
    {
        auto& items = instancesAtBuild;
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
            m.vertexData.deviceAddress = vb.addr+Size(segment.vertexOrigin)*sizeof(Vertex);
            m.indexType = VK_INDEX_TYPE_UINT32;
            m.indexData.deviceAddress = ib.addr + Size(segment.first)*3*sizeof(U);
            m.maxVertex = segment.vertexCount-1;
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
        // The single outstanding submission has completed before the host
        // touches this coherent mapping again.
        const Size bytes=items.size()*sizeof(items[0]);
        auto* table=Map(bytes,Address|BuildInput);
        instanceTable=static_cast<VkAccelerationStructureInstanceKHR*>(table->mapped);
        std::memcpy(instanceTable,items.data(),size_t(bytes));
        SelectInstances();
        instances.geometry.instances.data.deviceAddress = table->addr;
        gpu.BuildAS(instances,instanceCount,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,gpu.tlas,
                    parts.empty() ? nullptr : &topScratch);
    }

    void Update(const std::vector<Float4>& next)
    {
        stats.dirtyParts = stats.updatedTriangles = stats.paletteBytes = 0;
        stats.skinnedVertices = stats.updatedBlas = stats.movedInstances = 0;
        stats.rebuiltBlas = stats.rebuiltTriangles = 0;
        U begin = 0, length = 0;
        for (auto& part : parts)
        {
            part.dirty=0;
            const size_t partBytes = size_t(part.count.vectors)*sizeof(Float4);
            if (!std::memcmp(next.data()+part.firstVector,pose.data()+part.firstVector,partBytes)) continue;
            U mask = 0;
            for (U i=part.firstRange;i<part.endRange;++i)
            {
                const auto& range = ranges[i];
                if (!range.visibilityMask || !PoseChanged(next,range)) continue;
                const U base = range.firstVector;
                const size_t bytes = size_t(range.vectors)*sizeof(Float4);
                std::memcpy(pose.data()+base,next.data()+base,bytes);
                std::memcpy(static_cast<Float4*>(palette->mapped)+base,next.data()+base,bytes);
                stats.paletteBytes += U(bytes);
                stats.skinnedVertices += range.vertices;
                mask |= range.visibilityMask;
                // Coalesce adjacent changed draws even across BLAS boundaries.
                if (length && begin+length!=range.firstVertex)
                {
                    Skin(begin,length);
                    length = 0;
                }
                if (!length) begin = range.firstVertex;
                length += range.vertices;
            }
            if (!mask) continue;
            ++stats.dirtyParts;
            part.dirty=mask;
        }
        if (!length) return;
        Skin(begin,length);
        EndSkin();
        SelectInstances();
        // Refit preserves a hierarchy fitted to its original pose. After
        // significant animation the overlap of its bounds can make a ray
        // query orders of magnitude more expensive. Spread fresh builds over
        // frames and accelerate recovery when completed traversal exceeds budget.
        const bool slowTraversal=stats.traceMs>std::max(40.,2500./std::max(1u,resolution.options.fps));
        const U refitLimit=slowTraversal ? 8u : 60u;
        U rebuildBudget=std::min(600000u,std::max(1u,dynamicTriangles/(slowTraversal ? 6u : 30u)));
        for (U i=0;i<parts.size();++i)
        {
            auto& part=parts[i];
            if (!part.dirty || part.source!=i || MoveRigid(part)) continue;
            for (U j=part.begin;j<part.end;++j)
            {
                auto& s = segments[j];
                if (!(part.dirty & (1u<<U(s.visibility)))) continue;
                const bool rebuild=s.refitAge>=refitLimit && (s.count<=rebuildBudget || (!stats.rebuiltBlas && rebuildBudget));
                gpu.BuildAS(s.mesh,s.count,VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
                            gpu.liveBlas[j],&s.scratch,!rebuild,&batch);
                if (rebuild)
                {
                    s.refitAge=0;
                    rebuildBudget=s.count>=rebuildBudget ? 0u : rebuildBudget-s.count;
                    ++stats.rebuiltBlas;
                    stats.rebuiltTriangles+=s.count;
                }
                else if (s.refitAge<UINT32_MAX) ++s.refitAge;
                stats.updatedTriangles += s.count;
                ++stats.updatedBlas;
            }
        }
        if (!batch.jobs.empty()) gpu.FlushBatch(batch);
        // The top level contains only instance bounds; refreshing it costs
        // little and avoids retaining its original ordering after characters move.
        gpu.BuildAS(instances,instanceCount,VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR,gpu.tlas,&topScratch,false);
        ++stats.refits;
    }

    void Prepare(const Scene& scene,const LiveGeometry& live,const char*& phase)
    {
        phase="validate and partition captured geometry";
        if (gpu.core.maxPerStageDescriptorStorageBuffers < 14 || gpu.core.maxDescriptorSetStorageBuffers < 14 ||
            gpu.core.maxPushConstantsSize < sizeof(k) || scene.triangles.size() > gpu.limits.maxPrimitiveCount)
            throw VK_ERROR_FEATURE_NOT_PRESENT;

        GpuData::Packed data;
        if (!data.Pack(scene)) throw VK_ERROR_UNKNOWN;
        k.dynamicCount = bindCount = U(live.bind.size());
        k.dynamicBase = U(scene.vertices.size()) - k.dynamicCount;
        Partition(scene,live);
        VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        Check(gpu.vkCreateFence(gpu.device,&fence,nullptr,&gpu.frameFence));
        const auto grouped = GroupFaces(scene,live,data.indices);
        IndexInstances(scene,live);
        phase="allocate, stage and bind scene buffers";
        gpu.Begin();
        const auto& vb = Stage(scene.vertices,Storage|Address|BuildInput);
        const auto& ib = Stage(data.indices,Address|BuildInput);
        const auto& faces = Stage(grouped);
        const auto& materials = Stage(data.materials);
        const auto& pixels = Stage(data.pixels);
        const Buffer* lights=nullptr;
        if (live.dynamicLights)
        {
            if (scene.lights.size()>MaxLiveLights) throw VK_ERROR_UNKNOWN;
            lightTable=Map(MaxLiveLights*sizeof(AreaLight),Storage);
            if (!scene.lights.empty())
                std::memcpy(lightTable->mapped,scene.lights.data(),scene.lights.size()*sizeof(AreaLight));
            lights=lightTable;
        }
        else lights=&Stage(scene.lights);
        const auto& bind = Stage(live.bind);
        gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,AS|CS,
                    VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR|VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
        const Size n = Size(settings.width)*settings.height;
        const auto scratch = [&](Size bytes) -> const Buffer& {return gpu.Allocate(bytes,Storage,Local);};
        pose = live.palette;
        palette = Map(pose.size()*sizeof(Float4),Storage);
        if (!pose.empty()) std::memcpy(palette->mapped,pose.data(),pose.size()*sizeof(Float4));
        oldView = Map(80,Storage);
        // Two 16-byte reservoirs per pixel only for multi-light indirect
        // shading. Leave the previous-position range and descriptor ABI intact.
        const bool resample = (live.dynamicLights || scene.lights.size()>1) && scene.lights.size()<=MaxLiveLights && settings.bounces>1 &&
                              (Size(bindCount)+2*n)*16<=gpu.core.maxStorageBufferRange;
        stats.lightReservoirs = resample;
        const Size historyBytes = (Size(bindCount)+(resample ? 2*n : 0))*16;
        // Two 64-byte GI reservoirs per pixel. A single shared storage
        // binding retains the existing descriptor limits on smaller devices.
        const Size giBytes = n*128;
        stats.computeOnly = gpu.computeOnly;
        stats.restirGI = live.restirGI && settings.bounces>1 &&
                         historyBytes+giBytes<=gpu.core.maxStorageBufferRange;
        const Buffer* liveHistory = nullptr;
        if (stats.restirGI)
        {
            try { liveHistory = &scratch(historyBytes+giBytes); }
            catch (VkResult result)
            {
                if (result!=VK_ERROR_OUT_OF_DEVICE_MEMORY) throw;
                auto& failed = gpu.buffers.back();
                if (failed.handle) gpu.vkDestroyBuffer(gpu.device,failed.handle,nullptr);
                if (failed.memory) gpu.vkFreeMemory(gpu.device,failed.memory,nullptr);
                gpu.buffers.pop_back();
                stats.restirGI = false;
            }
        }
        if (!liveHistory) liveHistory = &scratch(historyBytes);
        stats.linearFilm=live.linearFilm;
        Output(n*(stats.linearFilm ? 8 : 4));
        gpu.BindLayout<14>({&vb,&faces,&materials,&pixels,lights,&bind,palette,oldView,
                            liveHistory,&scratch(n*16),&scratch(n*16),&scratch(n*16),
                            &scratch(n*2*32),film},sizeof(k));
        const bool simpleMaps = std::all_of(scene.materials.begin(),scene.materials.end(),[](const Material& m)
        {
            return !m.width || (m.linearColour && !(m.width & (m.width-1)) && !(m.height & (m.height-1)));
        });
        // A captured light list can specialize the one-light loop. A live
        // renderer may add/remove emitters without rebuilding its pipeline.
        const U traceOptions = (simpleMaps ? 1u : 0u) | (!stats.candidateTriangles ? 2u : 0u) |
                               (settings.samples == 1 ? 4u : 0u) | (!live.dynamicLights && scene.lights.size() == 1 ? 8u : 0u) |
                               (resample ? 16u : 0u) | (stats.restirGI ? 32u : 0u) |
                               (GpuData::HasOpticalShadows(scene) ? 128u : 0u);
#ifdef CRY_PATH_TRACING_NRD
        nrdSpecialization = traceOptions;
        if (live.prewarm!=LiveDenoiser::BuiltIn && gpu.nrdAdapter && std::thread::hardware_concurrency()>4)
        {
            auto& slot = filters[live.prewarm==LiveDenoiser::Reblur ? 0 : 1];
            // This is speculative. If setup fails the explicit request can
            // still retry, and the session retains its built-in path.
            try { PrepareFilter(slot,live.prewarm,true); }
            catch (...) { slot.pass.reset(); }
        }
#endif
        // Different kernels have independent output handles and use no
        // shared pipeline cache. Only the owner records/submits commands.
        // Scoped futures also join on failure before the device is retired.
        phase="create compute pipelines";
        const auto schedule = [](auto build)
        {
            if (std::thread::hardware_concurrency()>4)
            {
                try { return std::async(std::launch::async,build); }
                catch (const std::system_error&) {}
            }
            build();
            return std::future<void>{};
        };
        auto trace = schedule([this,traceOptions]()
        {
            gpu.CreateCompute(g_PathTracingLiveTrace,"LiveTrace",gpu.pipeline,&traceOptions);
        });
        std::future<void> spatial;
        if (stats.restirGI)
            spatial = schedule([this,traceOptions]()
            {
                gpu.CreateCompute(g_PathTracingLiveSpatial,"LiveSpatial",gpu.spatialPipeline,&traceOptions);
            });
        gpu.CreateCompute(g_PathTracingSkin,"Skin",gpu.skinPipeline);
        gpu.CreateCompute(g_PathTracingResolve,"Resolve",gpu.filterPipeline);
        gpu.CreateCompute(g_PathTracingDetail,"Detail",gpu.detailPipeline);
        // Build the first BVH from posed vertices. At bind pose all actors
        // overlap at the origin, so refitting that partition would make a
        // single ray visit virtually every instance.
        phase="record initial skinning and acceleration structures";
        if (k.dynamicCount)
        {
            Skin(0,k.dynamicCount);
            EndSkin();
        }
        Build(vb,ib,live.staticTriangles);
        phase="submit and wait for initial skinning and BLAS/TLAS builds";
        stats.structureMs = gpu.Submit();
        phase="complete compute pipeline preparation";
        if (trace.valid()) trace.get();
        if (spatial.valid()) spatial.get();
        gpu.RememberPipelineCache();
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

    bool PoseChanged(const std::vector<Float4>& next, const SkinRange& part) const
    {
        const U base = part.firstVector;
        if (!std::memcmp(next.data()+base,pose.data()+base,size_t(part.vectors)*sizeof(Float4))) return false;
        // Compare with the last submitted pose, so sub-threshold motion accumulates.
        for (U i=base; i<base+part.vectors; ++i)
        {
            const auto& a=pose[i]; const auto& b=next[i];
            if (std::abs(a.x-b.x)>1.e-5f || std::abs(a.y-b.y)>1.e-5f ||
                std::abs(a.z-b.z)>1.e-5f || std::abs(a.w-b.w)>1.e-5f) return true;
        }
        return false;
    }

    void TransferFilm(U slot, bool acquire)
    {
        // Concurrent sharing uses the per-slot semaphore for visibility and
        // the graphics fence for reuse. No external queue ownership transfer.
        if (gpu.borrowed) return;
        VkBufferMemoryBarrier barrier{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
        barrier.buffer = film->handle;
        barrier.offset = slot*filmStride;
        barrier.size = filmStride;
        barrier.srcQueueFamilyIndex = acquire ? VK_QUEUE_FAMILY_EXTERNAL : gpu.queueFamily;
        barrier.dstQueueFamilyIndex = acquire ? gpu.queueFamily : VK_QUEUE_FAMILY_EXTERNAL;
        barrier.srcAccessMask = acquire ? 0 : VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask = acquire ? VK_ACCESS_SHADER_WRITE_BIT : 0;
        gpu.vkCmdPipelineBarrier(gpu.cmd,acquire ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT : CS,
            acquire ? CS : VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,0,0,nullptr,1,&barrier,0,nullptr);
    }

    void Frame(const Camera& camera,const std::vector<Float4>& next,bool denoise)
    {
        if (next.size()!=pose.size()) throw VK_ERROR_UNKNOWN;
        if (lightTable && lightsChanged && !environment.lights.empty())
            std::memcpy(lightTable->mapped,environment.lights.data(),environment.lights.size()*sizeof(AreaLight));
        environment.camera = camera;
        const bool resized = resolution.Update(settings,stats);
        Settings activeSize = settings;
        activeSize.width = stats.width;
        activeSize.height = stats.height;
        k.view = GpuData::MakeConstants(environment,activeSize);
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
        const U slot = k.frame % ISharedFilm::Slots;
        if (shared && k.frame>=ISharedFilm::Slots && !shared->Recycle(slot)) throw VK_ERROR_UNKNOWN;
        if (stats.frame) stats.structureMs = 0;
        gpu.Begin(5);
        Update(next);
        k.dynamicCount = bindCount; // Skin uses this field as its dispatch length.
        gpu.Mark(1);
        stats.earlyGeometry = stats.updatedBlas>1 && shared && gpu.computeOnly;
        if (stats.earlyGeometry) gpu.KickGeometry();
        const Float3 a = previous.forward, b = camera.forward;
        const Float3 d{previous.eye.x-camera.eye.x,previous.eye.y-camera.eye.y,previous.eye.z-camera.eye.z};
        const bool reset = resized || !stats.frame || environmentChanged || denoise != filtered || a.x*b.x+a.y*b.y+a.z*b.z < .92f ||
                           d.x*d.x+d.y*d.y+d.z*d.z > 2.25f ||
                           std::fabs(previous.scale-k.view.scale) > .05f*k.view.scale;
        if (reset) ++stats.resets;
        // All camera axes, projection, resolution and sample count precede
        // sky. Geometry motion is handled per pixel, including on a fixed view.
        const bool fixedView = resolution.options.refineStill && !lightsChanged &&
            (reset || std::memcmp(&previous,&k.view,offsetof(GpuData::Constants,sky)) == 0);
        stats.history = denoise && fixedView && !reset ? std::min(stats.history+1,U(lighting.history)) : 0;
        k.flags = (reset ? 1u:0u) | (stats.dirtyParts ? 2u:0u) | (denoise ? 4u:0u) | (fixedView ? 8u:0u) |
                  (stats.linearFilm ? 32u:0u) | (lightsChanged ? 64u:0u);
        // Encode hundredths of one percent without growing the 128-byte
        // push constant block. Zero preserves the default threshold.
        if (lighting.historyDepth!=3.5f)
            k.flags |= U(lighting.historyDepth*100.f+.5f)<<16;
        if (reset) previous=k.view;
        std::memcpy(oldView->mapped,&previous,64);
        const Float4 filter{resolution.options.refineStill ? lighting.history : lighting.motionHistory,
                            lighting.motionHistory,lighting.denoise,lighting.detail};
        std::memcpy(static_cast<uint8_t*>(oldView->mapped)+64,&filter,sizeof(filter));
        const U groupsX = (stats.width+7)/8;
#ifdef CRY_PATH_TRACING_NRD
        if (denoise && nrdPass)
        {
            if (nrdPass->mode==LiveDenoiser::Relax) k.flags |= 16u;
            nrdPass->Trace(k,resolution.options.spatialGI);
        }
        else
#endif
        {
            Dispatch(gpu.pipeline,groupsX,(stats.height+3)/4); // LiveTrace 8x4
            if (gpu.spatialPipeline && resolution.options.spatialGI)
            {
                gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT);
                gpu.Mark(5);
                Dispatch(gpu.spatialPipeline,groupsX,(stats.height+3)/4);
            }
        }
        gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT);
        gpu.Mark(2);
        if (shared)
        {
            if (k.frame>=ISharedFilm::Slots) TransferFilm(slot,true);
            k.view.firstRow = U(slot*filmStride/4);
        }
        const U groupsY = (stats.height+7)/8;
#ifdef CRY_PATH_TRACING_NRD
        if (denoise && nrdPass)
            nrdPass->Filter(k,previous);
        else
#endif
        {
            Dispatch(gpu.filterPipeline,groupsX,groupsY);
            if (!fixedView && denoise && lighting.denoise > 0.f && lighting.detail > 0.f)
            {
                gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT);
                Dispatch(gpu.detailPipeline,groupsX,groupsY);
            }
        }
        if (shared)
        {
            TransferFilm(slot,false);
            gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS,VK_ACCESS_SHADER_READ_BIT);
        }
        else
            gpu.Barrier(CS,VK_ACCESS_SHADER_WRITE_BIT,CS|VK_PIPELINE_STAGE_HOST_BIT|Transfer,
                        VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_HOST_READ_BIT|VK_ACCESS_TRANSFER_READ_BIT);
        gpu.Mark(3);
        if (!shared && film != readback)
        {
            VkBufferCopy copy{0,0,Size(stats.width)*stats.height*(stats.linearFilm ? 8u : 4u)};
            gpu.vkCmdCopyBuffer(gpu.cmd,film->handle,readback->handle,1,&copy);
            gpu.Barrier(Transfer,VK_ACCESS_TRANSFER_WRITE_BIT,VK_PIPELINE_STAGE_HOST_BIT,VK_ACCESS_HOST_READ_BIT);
        }
        gpu.Enqueue(true,shared ? gpu.ready[slot] : VK_NULL_HANDLE);
        previous = k.view;
        environmentChanged = false;
        lightsChanged = false;
        filtered = denoise;
        pending = true;
    }

    DenoiserStatus SelectDenoiser(LiveDenoiser mode, bool background)
    {
        if (!active || pending) return DenoiserStatus::Unavailable;
#ifdef CRY_PATH_TRACING_NRD
        if (nrdPass && mode==nrdPass->mode) return DenoiserStatus::Ready;
        if (mode==LiveDenoiser::Reblur || mode==LiveDenoiser::Relax)
        {
            auto& slot = filters[mode==LiveDenoiser::Reblur ? 0 : 1];
            try
            {
                PrepareFilter(slot,mode,background);
                if (slot.build.valid())
                {
                    if (background && slot.build.wait_for(std::chrono::seconds(0))!=std::future_status::ready)
                        return DenoiserStatus::Preparing;
                    slot.build.get();
                }
                // FinishFrame has retired the last compute submission. Share
                // the texture budget, never an old history, between modes.
                DeactivateFilter();
                slot.pass->Activate();
                nrdPass = slot.pass.get();
                environmentChanged = true;
                return DenoiserStatus::Ready;
            }
            catch (VkResult e) { stats.device.result = e; }
            catch (...) { stats.device.result = VK_ERROR_UNKNOWN; }
            slot.pass.reset();
        }
        DeactivateFilter();
#endif
        return mode==LiveDenoiser::BuiltIn ? DenoiserStatus::Ready : DenoiserStatus::Unavailable;
    }

public:
    explicit LiveSession(const std::shared_ptr<VulkanInstance>& instance) { gpu.runtime = instance; }
    const LiveStats& Stats() const override { return stats; }

    void Configure(const LiveOptions& options) override
    {
        if (resolution.options.spatialGI!=options.spatialGI || resolution.options.refineStill!=options.refineStill)
            environmentChanged = true;
        resolution.options = options;
    }

    bool SetDenoiser(LiveDenoiser mode) override
    {
        return SelectDenoiser(mode,false)==DenoiserStatus::Ready;
    }

    DenoiserStatus RequestDenoiser(LiveDenoiser mode) override
    {
        return SelectDenoiser(mode,true);
    }

    void SetEnvironment(const LiveEnvironment& values) override
    {
        // An edit invalidates radiance, not geometry. It is applied at the
        // next submission, without changing an in-flight camera or palette.
        auto adjusted = values;
        adjusted.Visit([](float& value, float lo, float hi, const char*, const char*)
        {
            value = std::isfinite(value) ? std::clamp(value,lo,hi) : lo;
        });
        static_assert(sizeof(LiveEnvironment) == 11*sizeof(float));
        if (std::memcmp(&adjusted,&lighting,sizeof(lighting))!=0)
        {
            lighting = adjusted;
            environmentChanged = true;
        }
    }

    bool SetLights(const std::vector<AreaLight>& lights,bool sun) override
    {
        if (!lightTable || pending || lights.size()>MaxLiveLights || (sun && lights.empty())) return false;
        // Do not reuse radiance suffixes or light indices from a different
        // list. Keep the denoiser's reprojected, luminance-clamped signal.
        const bool changed=lights.size()!=environment.lights.size() ||
            (!lights.empty() && std::memcmp(lights.data(),environment.lights.data(),lights.size()*sizeof(AreaLight))!=0);
        if (hasSun!=sun || (sun && hasSun && (environment.lights.empty() ||
            std::memcmp(lights.data(),environment.lights.data(),sizeof(AreaLight))!=0)))
            environmentChanged=true;
        if (changed || hasSun!=sun)
        {
            environment.lights=lights;
            hasSun=sun;
            lightsChanged=true;
        }
        return true;
    }

    bool Open(const Scene& scene, const LiveGeometry& live, const Settings& cfg, const uint8_t* uuid,
              ISharedFilm* target) override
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
        const char* phase="select Vulkan device and queue";
        try
        {
            const auto* native = target ? target->GetNativeQueue() : nullptr;
            if (!gpu.Select(uuid,stats.device,target!=nullptr,true,native)) return false;
            shared = target;
            settings = cfg;
            environment.sky = scene.sky;
            environment.lights = scene.lights;
            hasSun = live.hasSun;
            Prepare(scene,live,phase);
            active = true;
            return true;
        }
        catch (VkResult e)
        {
            stats.device.result = e;
            std::fprintf(stderr,"[PathTracingVulkan] Live open failed (%d): %s; borrowed %u, queue family %u, vertices %zu, triangles %zu, dynamic vertices %zu, AS instances %u\n",
                int(e),phase,unsigned(gpu.borrowed),gpu.queueFamily,scene.vertices.size(),scene.triangles.size(),live.bind.size(),instanceCount);
            std::fflush(stderr);
        }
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

    bool FinishFrame(const uint8_t*& pixels) override
    {
        pixels = nullptr;
        if (!active || !pending) return false;
        try
        {
            gpu.Finish(&stats,resolution.options.spatialGI);
            pending = false;
            ++stats.frame;
            if (!shared) pixels = static_cast<const uint8_t*>(readback->mapped);
            return true;
        }
        catch (VkResult e) { stats.device.result = e; }
        catch (...) { stats.device.result = VK_ERROR_UNKNOWN; }
        active = false;
        return false;
    }

    bool Render(const Camera& camera,const std::vector<Float4>& next,bool denoise,Image& out) override
    {
        if (shared || stats.linearFilm) return false;
        const auto* pixels = RenderMapped(camera,next,denoise);
        if (!pixels) return false;
        out.rgba.assign(pixels,pixels+size_t(stats.width)*stats.height*4);
        out.samples = settings.samples;
        return true;
    }
};
