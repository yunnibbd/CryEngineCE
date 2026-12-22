// Native DXR 1.1 live producer. The display renderer can run independently
// while a private D3D12 compute queue updates geometry and traces this view.
class DxrLive final : public IRealtimePathTracer
{
    static constexpr auto Read=D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    static constexpr auto Write=D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    static constexpr U Fixed=UINT32_MAX;
    struct Segment
    {
        U first, count, owner, visibility;
        U firstVertex=UINT32_MAX, lastVertex=0, refitAge=0;
        Resource blas, scratch;
    };
    struct SkinRange
    {
        U firstVertex, vertices, firstVector, vectors;
        U visibilityMask=0;
    };
    struct Part
    {
        U firstTriangle, firstVertex, firstVector;
        U begin=0, end=0, firstRange=0, endRange=0;
        U geometry=0, source=0, dirty=0;
        bool rigid=false;
    };
    Gpu gpu;
    LiveFrameState state;
    std::vector<Part> parts;
    std::vector<SkinRange> ranges;
    std::vector<Segment> segments;
    std::vector<D3D12_RAYTRACING_INSTANCE_DESC> instancesAtBuild, instanceTable;
    std::vector<Float4> blasPose;
    std::vector<Resource> staging;
    ComPtr<ID3D12PipelineState> skin, trace, spatial, resolve, detail, refit;
    ComPtr<ID3D12QueryHeap> timestamps;
    std::array<Resource,11> inputs;
    std::array<Resource,8> outputs;
    Resource indices, instances, topScratch, download, times;
    Resource constants, primitives, zero, counters;
    std::vector<U> refitEnds;
    U constantIndex=0, constantCount=0;
    Size timestampFrequency=0;
    U dynamicTriangles=0;
    const uint8_t* mapped=nullptr;
    const bool software;
    bool attempted=false, valid=false, pending=false;

    Resource Allocate(Size bytes, D3D12_RESOURCE_STATES access, D3D12_HEAP_TYPE heap=D3D12_HEAP_TYPE_DEFAULT)
    {
        auto buffer=gpu.Buffer(bytes,access,heap);
        state.stats.workingBytes+=buffer->GetDesc().Width;
        return buffer;
    }
    template<class T> Resource Stage(const std::vector<T>& data, D3D12_RESOURCE_STATES access=Read)
    {
        const Size bytes=data.size()*sizeof(T);
        auto buffer=Allocate(bytes,D3D12_RESOURCE_STATE_COPY_DEST);
        if (bytes)
        {
            auto src=gpu.Upload(data);
            gpu.list->CopyBufferRegion(buffer.Get(),0,src.Get(),0,bytes);
            staging.push_back(std::move(src));
        }
        gpu.Transition(buffer.Get(),D3D12_RESOURCE_STATE_COPY_DEST,access);
        return buffer;
    }
    void Upload(Resource& buffer, const void* src, Size bytes, Size offset=0)
    {
        if (!bytes) return;
        D3D12_RANGE empty{};
        void* dst=nullptr;
        Check(buffer->Map(0,&empty,&dst));
        std::memcpy(static_cast<uint8_t*>(dst)+offset,src,size_t(bytes));
        D3D12_RANGE written{size_t(offset),size_t(offset+bytes)};
        buffer->Unmap(0,&written);
    }
    void Kernels()
    {
        // 32 root constants and 15 root buffer descriptors occupy 62 DWORDs.
        // The constants are copied per dispatch by the command list.
        D3D12_ROOT_PARAMETER params[20]{};
        params[0].ParameterType=software ? D3D12_ROOT_PARAMETER_TYPE_CBV : D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
        if (!software) params[0].Constants.Num32BitValues=32;
        const U srvs=software ? 11 : 8, uavs=software ? 8 : 7;
        for (U i=0;i<srvs+uavs;++i)
        {
            params[i+1].ParameterType=i<srvs ? D3D12_ROOT_PARAMETER_TYPE_SRV : D3D12_ROOT_PARAMETER_TYPE_UAV;
            params[i+1].Descriptor.ShaderRegister=i<srvs ? i : i-srvs;
        }
        D3D12_ROOT_SIGNATURE_DESC root{1+srvs+uavs,params};
        ComPtr<ID3DBlob> blob;
        auto serialize=reinterpret_cast<PFN_D3D12_SERIALIZE_ROOT_SIGNATURE>(
            GetProcAddress(gpu.library.module,"D3D12SerializeRootSignature"));
        if (!serialize) throw E_NOINTERFACE;
        Check(serialize(&root,D3D_ROOT_SIGNATURE_VERSION_1,&blob,nullptr));
        Check(gpu.device->CreateRootSignature(0,blob->GetBufferPointer(),blob->GetBufferSize(),IID_PPV_ARGS(&gpu.signature)));
        auto kernel=[&](const void* code,size_t bytes,ComPtr<ID3D12PipelineState>& output)
        {
            D3D12_COMPUTE_PIPELINE_STATE_DESC d{};
            d.pRootSignature=gpu.signature.Get();
            d.CS={code,bytes};
            Check(gpu.device->CreateComputePipelineState(&d,IID_PPV_ARGS(&output)));
        };
#ifdef CRY_PATH_TRACING_D3D12_COMPUTE
        if (software)
        {
            kernel(g_D3D12ComputeSkin,sizeof(g_D3D12ComputeSkin),skin);
            kernel(g_D3D12ComputeRefit,sizeof(g_D3D12ComputeRefit),refit);
            kernel(g_D3D12ComputeLiveTrace,sizeof(g_D3D12ComputeLiveTrace),trace);
            if (state.stats.restirGI) kernel(g_D3D12ComputeLiveSpatial,sizeof(g_D3D12ComputeLiveSpatial),spatial);
            kernel(g_D3D12ComputeResolve,sizeof(g_D3D12ComputeResolve),resolve);
            kernel(g_D3D12ComputeDetail,sizeof(g_D3D12ComputeDetail),detail);
            return;
        }
#endif
        kernel(g_DxrSkin,sizeof(g_DxrSkin),skin);
        kernel(g_DxrLiveTrace,sizeof(g_DxrLiveTrace),trace);
        if (state.stats.restirGI) kernel(g_DxrLiveSpatial,sizeof(g_DxrLiveSpatial),spatial);
        kernel(g_DxrResolve,sizeof(g_DxrResolve),resolve);
        kernel(g_DxrDetail,sizeof(g_DxrDetail),detail);
    }
    void Dispatch(ID3D12PipelineState* kernel, U x, U y, bool geometry=false)
    {
        auto& k=state.k;
        gpu.list->SetPipelineState(kernel);
        gpu.list->SetComputeRootSignature(gpu.signature.Get());
        if (software)
        {
            if (constantIndex>=constantCount) throw E_OUTOFMEMORY;
            const Size offset=Size(constantIndex++)*256;
            Upload(constants,&k,sizeof(k),offset);
            gpu.list->SetComputeRootConstantBufferView(0,constants->GetGPUVirtualAddress()+offset);
            for (U i=0;i<inputs.size();++i)
            {
                const auto& buffer=(geometry && i>=9) ? inputs[1] : inputs[i];
                gpu.list->SetComputeRootShaderResourceView(i+1,buffer->GetGPUVirtualAddress());
            }
            for (U i=0;i<outputs.size();++i)
            {
                const auto& buffer=(geometry && i==6) ? primitives : (!geometry && i==0) ? outputs[2] : outputs[i];
                gpu.list->SetComputeRootUnorderedAccessView(i+12,buffer->GetGPUVirtualAddress());
            }
            gpu.list->Dispatch(x,y,1);
            return;
        }
        k.flags=(k.flags & ~(255u<<8)) | (k.traceOptions<<8);
        gpu.list->SetComputeRoot32BitConstants(0,32,&k,0);
        for (U i=0;i<8;++i)
        {
            // Skinning does not use the TLAS during initial construction.
            const auto& buffer=inputs[i] ? inputs[i] : inputs[1];
            gpu.list->SetComputeRootShaderResourceView(i+1,buffer->GetGPUVirtualAddress());
        }
        for (U i=0;i<7;++i)
            gpu.list->SetComputeRootUnorderedAccessView(i+9,outputs[i]->GetGPUVirtualAddress());
        gpu.list->Dispatch(x,y,1);
    }
    static U Visibility(const Material& m)
    {
        if (m.surface==Surface::Cornea) return 2;
        if (m.opacity<1.f || m.cutoff>1.f) return 1;
        if (m.cutoff>0 || m.surface==Surface::Hair)
            for (size_t i=3;i<m.rgba.size();i+=4) if (m.rgba[i]!=255) return 1;
        return 0;
    }
    void Partition(const LiveGeometry& live)
    {
        U triangle=live.staticTriangles, vertex=0, vector=0;
        for (const auto& count : state.parts)
        {
            Part part{triangle,vertex,vector};
            part.firstRange=U(ranges.size());
            // Renderer draws usually have contiguous, independent palettes.
            // Shared or reordered palettes must be updated as a whole part.
            bool ordered=live.bind[vertex].palette==vector;
            for (U first=vertex; ordered && first<vertex+count.vertices;)
            {
                U last=first;
                const U base=live.bind[first].palette;
                U needed=base+4;
                do { needed=std::max(needed,base+live.bind[last++].Vectors()); }
                while (last<vertex+count.vertices && live.bind[last].palette==base);
                const U limit=last<vertex+count.vertices ? live.bind[last].palette : vector+count.vectors;
                ordered=needed<=limit;
                if (ordered) ranges.push_back({first,last-first,base,limit-base});
                first=last;
            }
            if (!ordered)
            {
                ranges.resize(part.firstRange);
                ranges.push_back({vertex,count.vertices,vector,count.vectors});
            }
            part.endRange=U(ranges.size());
            parts.push_back(part);
            triangle+=count.triangles;
            vertex+=count.vertices;
            vector+=count.vectors;
        }
        dynamicTriangles=triangle-live.staticTriangles;
    }
    std::vector<Triangle> Group(const Scene& scene,const LiveGeometry& live,std::vector<U>& ib)
    {
        Partition(live);
        std::vector<U> classes;
        for (const auto& material : scene.materials) classes.push_back(Visibility(material));
        std::vector<Triangle> faces(scene.triangles.size());
        std::vector<U> ownerByVertex(live.bind.size());
        for (U i=0;i<ranges.size();++i)
            std::fill_n(ownerByVertex.begin()+ranges[i].firstVertex,ranges[i].vertices,i);
        auto separate=[&](U first,U count,U owner)
        {
            U counts[3]{}, cursors[3]{}, segmentIds[3]{};
            for (U i=first;i<first+count;++i) ++counts[classes[scene.triangles[i].material]];
            U next=first;
            for (U kind=0;kind<3;++kind)
            {
                cursors[kind]=next;
                segmentIds[kind]=U(segments.size());
                if (counts[kind]) segments.push_back({next,counts[kind],owner,kind});
                next+=counts[kind];
            }
            for (U i=first;i<first+count;++i)
            {
                const auto& face=scene.triangles[i];
                const U kind=classes[face.material];
                const U dst=cursors[kind]++;
                faces[dst]=face;
                auto& segment=segments[segmentIds[kind]];
                for (U index : face.i)
                {
                    segment.firstVertex=std::min(segment.firstVertex,index);
                    segment.lastVertex=std::max(segment.lastVertex,index);
                    if (owner!=Fixed) ranges[ownerByVertex[index-state.k.dynamicBase]].visibilityMask|=1u<<kind;
                }
                std::copy_n(face.i,3,ib.begin()+3*dst);
            }
            // Keep the shading faces in global vertex space; only the private
            // acceleration-structure index buffer is rebased to each BLAS.
            for (U kind=0;kind<3;++kind)
            {
                if (!counts[kind]) continue;
                const auto& segment=segments[segmentIds[kind]];
                for (U i=3*segment.first;i<3*(segment.first+segment.count);++i)
                    ib[i]-=segment.firstVertex;
            }
            state.stats.candidateTriangles+=counts[1];
            state.stats.transmissiveTriangles+=counts[2];
        };
        separate(0,live.staticTriangles,Fixed);
        for (U i=0;i<parts.size();++i)
        {
            auto& part=parts[i];
            part.begin=U(segments.size());
            separate(part.firstTriangle,state.parts[i].triangles,i);
            part.end=U(segments.size());
        }
        return faces;
    }

    bool SameGeometry(U a,U b,const Scene& scene,const LiveGeometry& live) const
    {
        const auto& x=parts[a];
        const auto& y=parts[b];
        const auto& count=state.parts[a];
        const auto& other=state.parts[b];
        if (count.vertices!=other.vertices || count.triangles!=other.triangles || count.vectors!=other.vectors ||
            x.end-x.begin!=y.end-y.begin) return false;
        for (U i=0;i<count.vertices;++i)
        {
            const auto& left=live.bind[x.firstVertex+i];
            const auto& right=live.bind[y.firstVertex+i];
            if (left.palette-x.firstVector!=right.palette-y.firstVector ||
                std::memcmp(&left,&right,offsetof(LiveVertex,palette)) ||
                left.deformed!=right.deformed || left.linear!=right.linear || left.extraWeights!=right.extraWeights ||
                left.extraJoints01!=right.extraJoints01 || left.extraJoints23!=right.extraJoints23) return false;
            const auto& u=scene.vertices[state.k.dynamicBase+x.firstVertex+i];
            const auto& v=scene.vertices[state.k.dynamicBase+y.firstVertex+i];
            if (u.u!=v.u || u.v!=v.v) return false;
        }
        for (U i=0;i<count.triangles;++i)
        {
            const auto& left=scene.triangles[x.firstTriangle+i];
            const auto& right=scene.triangles[y.firstTriangle+i];
            if (left.material!=right.material) return false;
            for (U j=0;j<3;++j)
                if (left.i[j]-x.firstVertex!=right.i[j]-y.firstVertex) return false;
        }
        return true;
    }
    void IndexInstances(const Scene& scene,const LiveGeometry& live)
    {
        for (U i=0;i<parts.size();++i)
        {
            auto& part=parts[i];
            part.geometry=part.source=i;
            for (U j=0;j<i;++j)
                if (parts[j].geometry==j && SameGeometry(i,j,scene,live))
                {
                    part.geometry=j;
                    break;
                }
        }
        if (!live.rigidInstances) return;
        blasPose=live.palette;
        for (U i=0;i<parts.size();++i)
        {
            auto& part=parts[i];
            if (part.geometry!=i) { parts[part.geometry].rigid=false; continue; }
            part.rigid=std::all_of(ranges.begin()+part.firstRange,ranges.begin()+part.endRange,
                [](const SkinRange& range) { return range.vectors==4; });
        }
    }
    // Reuse geometry only for exactly equal poses and preserve the individual
    // triangle base used by the shading, opacity and motion history code.
    bool SelectInstances()
    {
        bool changed=false;
        state.stats.sharedParts=0;
        for (U i=0;i<parts.size();++i)
        {
            auto& part=parts[i];
            U source=i;
            for (U j=part.geometry;j<i;++j)
            {
                const auto& other=parts[j];
                if (other.geometry==part.geometry && other.source==j &&
                    !std::memcmp(state.pose.data()+part.firstVector,state.pose.data()+other.firstVector,
                                 Size(state.parts[i].vectors)*sizeof(Float4)))
                {
                    source=j;
                    break;
                }
            }
            if (source!=i) ++state.stats.sharedParts;
            if (source==part.source) continue;
            changed=true;
            part.source=source;
            // The dormant BLAS may represent an older pose. A split requires
            // an update even when the newly independent instance stayed still.
            if (source==i) part.dirty=~0u;
            for (U id=part.begin;id<part.end;++id)
            {
                auto item=instancesAtBuild[id];
                item.AccelerationStructure=instancesAtBuild[parts[source].begin+id-part.begin].AccelerationStructure;
                if (source!=i && segments[id].visibility==0) item.InstanceMask=0;
                instanceTable[id]=item;
            }
        }
        return changed;
    }
    bool MoveRigid(U i)
    {
        auto& part=parts[i];
        if (!part.rigid) return false;
        float delta[3]{};
        bool translation=true;
        for (U j=part.firstRange;j<part.endRange && translation;++j)
        {
            const U start=ranges[j].firstVector;
            if (blasPose[start+3].w!=state.pose[start+3].w) { translation=false; break; }
            for (U r=0;r<3;++r)
            {
                const auto& a=blasPose[start+r];
                const auto& b=state.pose[start+r];
                const float offset=b.w-a.w;
                if (j==part.firstRange) delta[r]=offset;
                if (a.x!=b.x || a.y!=b.y || a.z!=b.z || offset!=delta[r] || !std::isfinite(offset))
                {
                    translation=false;
                    break;
                }
            }
        }
        for (U id=part.begin;id<part.end;++id)
            for (U r=0;r<3;++r) instanceTable[id].Transform[r][3]=translation ? delta[r] : 0.f;
        if (translation) state.stats.movedInstances+=part.end-part.begin;
        else
        {
            // Rebase all segments after rotation, scaling or visibility edits.
            part.dirty=~0u;
            std::copy_n(state.pose.data()+part.firstVector,state.parts[i].vectors,blasPose.data()+part.firstVector);
        }
        return translation;
    }
    void Skin(const std::vector<Float4>& pose)
    {
        state.UpdatePose(pose,[&](U,U offset,const LiveGeometry::Part& part)
        {
            Upload(inputs[7],state.pose.data()+offset,part.vectors*sizeof(Float4),offset*sizeof(Float4));
            Dispatch(skin.Get(),(std::min(part.vertices,65536u)+127)/128,(part.vertices+65535)/65536,true);
        });
        if (state.stats.dirtyParts) gpu.Barrier();
    }
    void SkinHardware(const std::vector<Float4>& next)
    {
        auto& k=state.k;
        auto& stats=state.stats;
        const U total=k.dynamicCount;
        U begin=0,length=0;
        Float4* mappedPose=nullptr;
        U writtenFirst=UINT32_MAX,writtenEnd=0;
        const auto dispatchRange=[&]()
        {
            if (!length) return;
            k.view.firstRow=begin;
            k.dynamicCount=length;
            Dispatch(skin.Get(),(std::min(length,65536u)+127)/128,(length+65535)/65536,true);
        };
        for (U i=0;i<parts.size();++i)
        {
            auto& part=parts[i];
            part.dirty=0;
            if (state.poseUploaded && !std::memcmp(state.pose.data()+part.firstVector,next.data()+part.firstVector,
                                                  Size(state.parts[i].vectors)*sizeof(Float4))) continue;
            for (U j=part.firstRange;j<part.endRange;++j)
            {
                const auto& range=ranges[j];
                if (!range.visibilityMask || !state.PoseChanged(next,range.firstVector,range.vectors)) continue;
                if (!mappedPose)
                {
                    D3D12_RANGE empty{};
                    void* address=nullptr;
                    Check(inputs[7]->Map(0,&empty,&address));
                    mappedPose=static_cast<Float4*>(address);
                }
                const Size bytes=Size(range.vectors)*sizeof(Float4);
                std::memcpy(state.pose.data()+range.firstVector,next.data()+range.firstVector,bytes);
                std::memcpy(mappedPose+range.firstVector,next.data()+range.firstVector,bytes);
                writtenFirst=std::min(writtenFirst,range.firstVector);
                writtenEnd=std::max(writtenEnd,range.firstVector+range.vectors);
                stats.paletteBytes+=U(bytes);
                stats.skinnedVertices+=range.vertices;
                part.dirty|=range.visibilityMask;
                if (length && begin+length!=range.firstVertex) { dispatchRange(); length=0; }
                if (!length) begin=range.firstVertex;
                length+=range.vertices;
            }
            if (part.dirty)
            {
                ++stats.dirtyParts;
                k.dirty[i>>5]|=1u<<(i&31);
            }
        }
        dispatchRange();
        k.dynamicCount=total;
        k.view.firstRow=0;
        if (mappedPose)
        {
            const D3D12_RANGE written{Size(writtenFirst)*sizeof(Float4),Size(writtenEnd)*sizeof(Float4)};
            inputs[7]->Unmap(0,&written);
        }
        if (stats.dirtyParts)
        {
            ++stats.refits;
            k.flags|=2;
            gpu.Barrier();
        }
        state.poseUploaded=true;
    }
    void RefitSoftware(const std::vector<Float4>& pose)
    {
        auto& k=state.k;
        if (state.stats.frame)
        {
            gpu.Transition(outputs[0].Get(),Read,Write);
            gpu.Transition(primitives.Get(),Read,Write);
        }
        Skin(pose);
        if (state.stats.dirtyParts || !state.stats.frame)
        {
            k.firstNode=0;
            for (U end : refitEnds)
            {
                k.nodeCount=end-k.firstNode;
                Dispatch(refit.Get(),(std::min(k.nodeCount,65536u)+127)/128,(k.nodeCount+65535)/65536,true);
                gpu.Barrier();
                k.firstNode=end;
            }
        }
        gpu.Transition(outputs[0].Get(),Write,Read);
        gpu.Transition(primitives.Get(),Write,Read);
    }
    void Rays(ID3D12PipelineState* shader)
    {
        const auto& stats=state.stats;
        if (software)
        {
            constexpr U strip=64;
            for (U row=0;row<stats.height;row+=strip)
            {
                state.k.firstLine=row;
                Dispatch(shader,(stats.width+7)/8,(std::min(strip,stats.height-row)+3)/4);
            }
            state.k.firstLine=0;
        }
        else Dispatch(shader,(stats.width+7)/8,(stats.height+3)/4);
    }
    void BuildGeometry(bool initial,double previousTraceMs=0)
    {
        auto& stats=state.stats;
        bool tableChanged=initial;
        if (!initial)
        {
            tableChanged=SelectInstances();
            // Independent rigid parts can move through the TLAS alone. All
            // shading vertices have already been updated in world space.
            for (U i=0;i<parts.size();++i)
            {
                auto& part=parts[i];
                if (!part.dirty || part.source!=i || !part.rigid) continue;
                if (MoveRigid(i)) part.dirty=0;
                tableChanged=true;
            }
        }
        const bool slowTraversal=previousTraceMs>std::max(40.,2500./std::max(1u,state.resolution.options.fps));
        const U refitLimit=slowTraversal ? 8u : 60u;
        U rebuildBudget=std::min(600000u,std::max(1u,dynamicTriangles/(slowTraversal ? 6u : 30u)));
        gpu.Transition(outputs[0].Get(),Write,Read);
        for (auto& s : segments)
        {
            if (!initial && (s.owner==Fixed || parts[s.owner].source!=s.owner ||
                !(parts[s.owner].dirty & (1u<<s.visibility)))) continue;
            D3D12_RAYTRACING_GEOMETRY_DESC geom{};
            geom.Type=D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
            if (s.visibility!=1) geom.Flags=D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE;
            geom.Triangles.VertexBuffer={outputs[0]->GetGPUVirtualAddress()+Size(s.firstVertex)*sizeof(Vertex),sizeof(Vertex)};
            geom.Triangles.VertexCount=s.lastVertex-s.firstVertex+1;
            geom.Triangles.VertexFormat=DXGI_FORMAT_R32G32B32_FLOAT;
            geom.Triangles.IndexBuffer=indices->GetGPUVirtualAddress()+Size(s.first)*3*sizeof(U);
            geom.Triangles.IndexCount=s.count*3;
            geom.Triangles.IndexFormat=DXGI_FORMAT_R32_UINT;
            D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS in{};
            in.Type=D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
            in.Flags=D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE;
            if (s.owner!=Fixed) in.Flags|=D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_UPDATE;
            in.DescsLayout=D3D12_ELEMENTS_LAYOUT_ARRAY;
            in.NumDescs=1;
            in.pGeometryDescs=&geom;
            if (initial)
            {
                s.blas=gpu.Build(in,s.scratch,false);
                stats.workingBytes+=s.blas->GetDesc().Width+s.scratch->GetDesc().Width;
            }
            else
            {
                const bool rebuild=s.refitAge>=refitLimit &&
                    (s.count<=rebuildBudget || (!stats.rebuiltBlas && rebuildBudget));
                if (!rebuild) in.Flags|=D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PERFORM_UPDATE;
                D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC update{};
                update.Inputs=in;
                update.DestAccelerationStructureData=s.blas->GetGPUVirtualAddress();
                if (!rebuild) update.SourceAccelerationStructureData=update.DestAccelerationStructureData;
                update.ScratchAccelerationStructureData=s.scratch->GetGPUVirtualAddress();
                gpu.list->BuildRaytracingAccelerationStructure(&update,0,nullptr);
                if (rebuild)
                {
                    s.refitAge=0;
                    rebuildBudget=s.count>=rebuildBudget ? 0u : rebuildBudget-s.count;
                    ++stats.rebuiltBlas;
                    stats.rebuiltTriangles+=s.count;
                }
                else if (s.refitAge<UINT32_MAX) ++s.refitAge;
                ++stats.updatedBlas;
                stats.updatedTriangles+=s.count;
            }
        }
        // Each BLAS owns its destination and scratch. Only the TLAS requires
        // all independent builds to be visible at once.
        if (initial || stats.updatedBlas) gpu.Barrier();
        if (initial)
        {
            for (const auto& s : segments)
            {
                D3D12_RAYTRACING_INSTANCE_DESC d{};
                d.Transform[0][0]=d.Transform[1][1]=d.Transform[2][2]=1;
                d.InstanceID=s.first;
                d.InstanceMask=s.visibility==2 ? 2 : 1;
                d.AccelerationStructure=s.blas->GetGPUVirtualAddress();
                instancesAtBuild.push_back(d);
            }
            instanceTable=instancesAtBuild;
            SelectInstances();
            instances=Allocate(Size(instanceTable.size())*sizeof(instanceTable[0]),
                D3D12_RESOURCE_STATE_GENERIC_READ,D3D12_HEAP_TYPE_UPLOAD);
        }
        if (tableChanged) Upload(instances,instanceTable.data(),Size(instanceTable.size())*sizeof(instanceTable[0]));
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS in{};
        in.Type=D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
        in.Flags=D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD;
        in.NumDescs=U(segments.size());
        in.DescsLayout=D3D12_ELEMENTS_LAYOUT_ARRAY;
        in.InstanceDescs=instances->GetGPUVirtualAddress();
        if (initial)
        {
            inputs[0]=gpu.Build(in,topScratch);
            state.stats.workingBytes+=inputs[0]->GetDesc().Width+topScratch->GetDesc().Width;
        }
        else
        {
            D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC build{};
            build.Inputs=in;
            build.DestAccelerationStructureData=inputs[0]->GetGPUVirtualAddress();
            build.ScratchAccelerationStructureData=topScratch->GetGPUVirtualAddress();
            gpu.list->BuildRaytracingAccelerationStructure(&build,0,nullptr);
            gpu.Barrier(inputs[0].Get());
        }
        gpu.Transition(outputs[0].Get(),Read,Write);
    }
    void Prepare(const Scene& scene,const LiveGeometry& live)
    {
        GpuData::Packed packed;
        if (!packed.Pack(scene)) throw E_INVALIDARG;
        auto faces=software ? scene.triangles : Group(scene,live,packed.indices);
        if (!software) IndexInstances(scene,live);
        auto& stats=state.stats;
        if (!software) state.k.traceOptions |= stats.candidateTriangles ? 0u : 2u;
        if (!software && std::all_of(scene.materials.begin(),scene.materials.end(),[](const Material& m)
            { return !m.width || (m.linearColour && !(m.width&(m.width-1)) && !(m.height&(m.height-1))); }))
            state.k.traceOptions|=1;
        gpu.InitCommands(D3D12_COMMAND_LIST_TYPE_COMPUTE);
        stats.computeOnly=true;
        Kernels();
        inputs[1]=Stage(faces);
        inputs[2]=Stage(packed.materials);
        inputs[3]=Stage(packed.pixels);
        inputs[4]=Allocate(std::max<size_t>(state.dynamicLights ? LiveFrameState::MaxLights : scene.lights.size(),1)*sizeof(AreaLight),
            D3D12_RESOURCE_STATE_GENERIC_READ,D3D12_HEAP_TYPE_UPLOAD);
        Upload(inputs[4],scene.lights.data(),scene.lights.size()*sizeof(AreaLight));
        inputs[5]=Allocate(sizeof(state.previous),D3D12_RESOURCE_STATE_GENERIC_READ,D3D12_HEAP_TYPE_UPLOAD);
        inputs[6]=Stage(live.bind);
        inputs[7]=Allocate(state.pose.size()*sizeof(Float4),D3D12_RESOURCE_STATE_GENERIC_READ,D3D12_HEAP_TYPE_UPLOAD);
        if (!software) indices=Stage(packed.indices);
        outputs[0]=Stage(scene.vertices,Write);
        const Size n=Size(state.capacity.width)*state.capacity.height;
        outputs[1]=Allocate((state.k.dynamicCount+n*((stats.lightReservoirs?2:0)+(stats.restirGI?8:0))+(software?1:0))*16,Write);
        for (U i=2;i<=4;++i) outputs[i]=Allocate(n*16,Write);
        outputs[5]=Allocate(n*2*(software?40:32),Write);
        outputs[6]=Allocate(n*(stats.linearFilm?8:4),Write);
        download=Allocate(outputs[6]->GetDesc().Width,D3D12_RESOURCE_STATE_COPY_DEST,D3D12_HEAP_TYPE_READBACK);
        D3D12_QUERY_HEAP_DESC q{};
        q.Type=D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
        q.Count=6;
        if (SUCCEEDED(gpu.queue->GetTimestampFrequency(&timestampFrequency)) && timestampFrequency &&
            SUCCEEDED(gpu.device->CreateQueryHeap(&q,IID_PPV_ARGS(&timestamps))))
            times=Allocate(6*sizeof(uint64_t),D3D12_RESOURCE_STATE_COPY_DEST,D3D12_HEAP_TYPE_READBACK);
#ifdef CRY_PATH_TRACING_D3D12_COMPUTE
        if (software)
        {
            LiveTree tree;
            if (!BuildLiveTree(scene,live,tree)) throw E_INVALIDARG;
            inputs[0]=Stage(tree.order);
            inputs[8]=Stage(tree.schedule);
            primitives=Allocate(tree.order.size()*sizeof(SoftwareFace),Write);
            inputs[9]=primitives;
            inputs[10]=outputs[0];
            outputs[7]=Stage(tree.nodes,Write);
            refitEnds=std::move(tree.levelEnds);
            constantCount=U(state.parts.size()+refitEnds.size()+2*(state.capacity.height+63)/64+8);
            constants=Allocate(Size(constantCount)*256,D3D12_RESOURCE_STATE_GENERIC_READ,D3D12_HEAP_TYPE_UPLOAD);
            const U words[4]{};
            zero=gpu.Upload(words,sizeof(words));
            counters=Allocate(16,D3D12_RESOURCE_STATE_COPY_DEST,D3D12_HEAP_TYPE_READBACK);
        }
        else
#endif
        {
            SkinHardware(live.palette);
            BuildGeometry(true);
        }
        gpu.Submit();
        staging.clear();
        ++stats.builds;
        stats.refits=0;
    }
    void Mark(U i)
    {
        if (timestamps) gpu.list->EndQuery(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,i);
    }
    void Unmap()
    {
        if (!mapped) return;
        const D3D12_RANGE empty{};
        download->Unmap(0,&empty);
        mapped=nullptr;
    }

public:
    explicit DxrLive(bool useSoftware=false) : software(useSoftware) {}
    ~DxrLive() override
    {
        if (pending)
        {
            try { gpu.Wait(); } catch (...) {}
        }
        Unmap();
    }
    bool Open(const Scene& scene,const LiveGeometry& live,const Settings& settings,const uint8_t* uuid,ISharedFilm* shared) override
    {
        if (attempted || uuid || shared) return false;
        attempted=true;
        try
        {
            if (!state.Prepare(scene,live,settings) || !gpu.Select(&state.stats.device,software)) return false;
            Prepare(scene,live);
            valid=true;
        }
        catch (HRESULT result) { state.stats.device.result=result; }
        catch (...) { state.stats.device.result=E_FAIL; }
        return valid;
    }
    void Configure(const LiveOptions& options) override { if (!pending) state.Configure(options); }
    void SetEnvironment(const LiveEnvironment& env) override { if (!pending) state.SetEnvironment(env); }
    bool SetLights(const std::vector<AreaLight>& list,bool sun) override
    {
        if (!valid || pending || !state.SetLights(list,sun)) return false;
        try { Upload(inputs[4],list.data(),list.size()*sizeof(AreaLight)); }
        catch (...) { valid=false; return false; }
        return true;
    }
    bool SubmitFrame(const Camera& camera,const std::vector<Float4>& pose,bool denoise) override
    {
        const double previousTraceMs=state.stats.traceMs;
        if (!valid || pending || !state.Begin(camera,pose,denoise)) return false;
        try
        {
            Unmap();
            const auto& stats=state.stats;
            constantIndex=0;
            Mark(0);
            if (stats.frame) gpu.Barrier();
            if (software) RefitSoftware(pose);
            else
            {
                state.stats.movedInstances=state.stats.rebuiltBlas=state.stats.rebuiltTriangles=0;
                SkinHardware(pose);
                if (stats.dirtyParts) BuildGeometry(false,previousTraceMs);
            }
            Mark(1);
            Upload(inputs[5],&state.previous,sizeof(state.previous));
            const bool measure=software && state.resolution.options.measureReuse && stats.restirGI;
            state.k.traceOptions=(state.k.traceOptions&~64u)|(measure?64u:0u);
            const Size counter=(Size(state.k.dynamicCount)+Size(stats.width)*stats.height*(stats.lightReservoirs?10:8))*16;
            if (measure)
            {
                gpu.Transition(outputs[1].Get(),Write,D3D12_RESOURCE_STATE_COPY_DEST);
                gpu.list->CopyBufferRegion(outputs[1].Get(),counter,zero.Get(),0,16);
                gpu.Transition(outputs[1].Get(),D3D12_RESOURCE_STATE_COPY_DEST,Write);
            }
            Rays(trace.Get());
            gpu.Barrier();
            Mark(2);
            if (state.Spatial())
            {
                Rays(spatial.Get());
                gpu.Barrier();
            }
            Mark(3);
            if (measure)
            {
                gpu.Transition(outputs[1].Get(),Write,D3D12_RESOURCE_STATE_COPY_SOURCE);
                gpu.list->CopyBufferRegion(counters.Get(),0,outputs[1].Get(),counter,16);
                gpu.Transition(outputs[1].Get(),D3D12_RESOURCE_STATE_COPY_SOURCE,Write);
            }
            Dispatch(resolve.Get(),(stats.width+7)/8,(stats.height+7)/8);
            if (state.Detail())
            {
                gpu.Barrier();
                Dispatch(detail.Get(),(stats.width+7)/8,(stats.height+7)/8);
            }
            Mark(4);
            gpu.Transition(outputs[6].Get(),Write,D3D12_RESOURCE_STATE_COPY_SOURCE);
            gpu.list->CopyBufferRegion(download.Get(),0,outputs[6].Get(),0,Size(stats.width)*stats.height*(stats.linearFilm?8:4));
            gpu.Transition(outputs[6].Get(),D3D12_RESOURCE_STATE_COPY_SOURCE,Write);
            Mark(5);
            if (timestamps) gpu.list->ResolveQueryData(timestamps.Get(),D3D12_QUERY_TYPE_TIMESTAMP,0,6,times.Get(),0);
            gpu.Enqueue();
            state.End();
            pending=true;
            return true;
        }
        catch (HRESULT result) { state.stats.device.result=result; }
        catch (...) { state.stats.device.result=E_FAIL; }
        valid=false;
        return false;
    }
    bool FinishFrame(const uint8_t*& pixels) override
    {
        pixels=nullptr;
        if (!valid || !pending) return false;
        try
        {
            const auto start=std::chrono::steady_clock::now();
            gpu.Wait();
            pending=false;
            auto& stats=state.stats;
            stats.waitMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
            const D3D12_RANGE range{0,size_t(stats.width)*stats.height*(stats.linearFilm?8:4)};
            void* dst=nullptr;
            Check(download->Map(0,&range,&dst));
            mapped=static_cast<const uint8_t*>(dst);
            if (timestamps)
            {
                const D3D12_RANGE timeRange{0,6*sizeof(uint64_t)}, empty{};
                void* data=nullptr;
                Check(times->Map(0,&timeRange,&data));
                const auto* t=static_cast<const uint64_t*>(data);
                const auto ms=[&](U a,U b) { return 1000.*double(t[b]-t[a])/timestampFrequency; };
                stats.structureMs=ms(0,1); stats.traceMs=ms(1,3);
                stats.spatialMs=state.Spatial()?ms(2,3):0;
                stats.filterMs=ms(3,4); stats.copyMs=ms(4,5);
                times->Unmap(0,&empty);
            }
            stats.giReceivers=stats.temporalMerges=stats.spatialMerges=stats.visibilityChecks=0;
            if (software && (state.k.traceOptions&64u))
            {
                const D3D12_RANGE r{0,16}, empty{};
                void* data=nullptr;
                Check(counters->Map(0,&r,&data));
                const auto* words=static_cast<const U*>(data);
                stats.giReceivers=words[0]; stats.temporalMerges=words[1];
                stats.spatialMerges=words[2]; stats.visibilityChecks=words[3];
                counters->Unmap(0,&empty);
            }
            ++stats.frame;
            pixels=mapped;
            return true;
        }
        catch (HRESULT result) { state.stats.device.result=result; }
        catch (...) { state.stats.device.result=E_FAIL; }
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
