// Included in LiveRig. The native and authoring/contact representations share
// the same imported bind data, material instances and sparse morphs.
        struct NativeSkeleton
        {
            std::vector<string> names,morphs;
            std::vector<CryAnimation::SRuntimeJoint> joints;
            bool Read(const Parameters::Live& actor)
            {
                auto* fs=gEnv->pCryPak;
                stack_string path;
                path.Format("objects/studio/imports/%s.vsn",actor.key.c_str());
                auto* file=fs->FOpen(path.c_str(),"rb");
                if(!file)return false;
                struct Close {ICryPak* fs;FILE* file;~Close(){fs->FClose(file);}} close{fs,file};
                size_t left=fs->FGetSize(file);
                if(left>4*1024*1024)return false;
                auto read=[&](void* output,size_t size){
                    if(size>left)return false;
                    left-=size;
                    return fs->FReadRaw(output,1,size,file)==size;
                };
                uint32 header[3];
                if(!read(header,sizeof(header))||header[0]!=0x314e5356||
                    header[1]!=actor.bones.size()||header[2]!=actor.morph.size())return false;
                auto name=[&](string& value){
                    uint16 size=0;char bytes[513];
                    if(!read(&size,sizeof(size))||!size||size>512||!read(bytes,size)||memchr(bytes,0,size))return false;
                    bytes[size]=0;value=bytes;return true;
                };
                names.resize(header[1]);joints.resize(header[1]);morphs.resize(header[2]);
                for(unsigned i=0;i<joints.size();++i)
                {
                    auto& j=joints[i];
                    if(!name(names[i])||!read(&j.parent,4)||!read(&j.bindAbsolute.t,12)||!j.bindAbsolute.t.IsValid())return false;
                    j.name=names[i].c_str();j.bindAbsolute.q.SetIdentity();
                }
                for(auto& m:morphs)if(!name(m))return false;
                return !left;
            }
            std::vector<QuatT> Pose(const std::vector<Parameters::BoneFrame>& input) const
            {
                std::vector<QuatT> result(input.size());
                for(size_t i=0;i<input.size();++i)
                {
                    const auto& b=input[i];Matrix33 matrix;
                    for(int row=0;row<3;++row)for(int col=0;col<3;++col)matrix(row,col)=b.rows[row][col];
                    result[i]=QuatT(Quat(matrix).GetNormalized(),Vec3(b.point[0],b.point[1],b.point[2]));
                }
                return result;
            }
            void WritePose(const std::vector<QuatT>& pose,std::vector<Parameters::BoneFrame>& output) const
            {
                for(size_t i=0;i<pose.size();++i)
                {
                    auto& b=output[i];const auto& q=pose[i];const Matrix33 matrix(q.q);
                    const Vec3 t=q.t-q.q*joints[i].bindAbsolute.t;
                    for(int row=0;row<3;++row)
                    {
                        for(int col=0;col<3;++col)b.rows[row][col]=matrix(row,col);
                        b.rows[row][3]=t[row];b.point[row]=q.t[row];
                    }
                    const int parent=joints[i].parent;
                    const Quat relative=parent<0?q.q:pose[parent].q.GetInverted()*q.q;
                    b.rotation[0]=relative.w;b.rotation[1]=relative.v.x;b.rotation[2]=relative.v.y;b.rotation[3]=relative.v.z;
                }
            }
        };
        NativeSkeleton nativeSkeleton,driverSkeleton;
        string driverKey;
        std::vector<uint32> nativeRemap;
        std::vector<QuatT> nativeExpected;
        int nativeSlot=-1;
        bool nativeAttempted=false,nativeVisible=false,nativeReported=false;
        struct NativeSnapshots
        {
            std::mutex lock;
            std::deque<std::pair<uint32,std::shared_ptr<const std::vector<Vec3>>>> frames;
        };
        struct NativePartModifier final : IVertexPostSkinningModifier
        {
            std::shared_ptr<NativeSnapshots> snapshots;
            std::vector<unsigned> vertices;
            VertexPostSkinningBindingPtr binding;
            std::atomic<uint32> completed{0};
            ~NativePartModifier() override {if(binding)binding->Disconnect();}
            bool Modify(SVertexPostSkinningMesh mesh,const void* frame,uint32 size) noexcept override
            {
                if(size!=sizeof(uint32)||mesh.vertexCount!=vertices.size())return false;
                uint32 sequence;memcpy(&sequence,frame,sizeof(sequence));
                std::shared_ptr<const std::vector<Vec3>> positions;
                {
                    std::lock_guard<std::mutex> guard(snapshots->lock);
                    for(const auto& entry:snapshots->frames)if(entry.first==sequence){positions=entry.second;break;}
                }
                if(!positions)return false;
                for(unsigned i=0;i<vertices.size();++i)mesh.positions[i]=(*positions)[vertices[i]];
                completed.store(sequence,std::memory_order_release);
                return true;
            }
        };
        std::shared_ptr<NativeSnapshots> nativeSnapshots;
        std::vector<std::unique_ptr<NativePartModifier>> nativeModifiers;

        static CryAnimation::IRuntimeCharacter* NativeApi()
        {
            const auto module=GetModuleHandleW(L"CryAnimation.dll");
            const auto query=module?reinterpret_cast<CryAnimation::RuntimeCharacterQuery>(GetProcAddress(module,"CryGetRuntimeCharacterInterface")):nullptr;
            return query?query(CryAnimation::IRuntimeCharacter::InterfaceVersion):nullptr;
        }

        bool MountNative(IEntity& entity,const Parameters::Live& actor,CryAnimation::IRuntimeCharacter& api)
        {
            using namespace CryAnimation;
            if(!nativeSkeleton.Read(actor))return false;
            struct InfluenceSet {uint16 ids[8]={};float amounts[8]={};};
            std::vector<InfluenceSet> influences(rest.size());
            for(const auto& w:weights)
            {
                auto& skin=influences[unsigned(w.vertex)];
                unsigned slot=0;
                for(;slot<8;++slot)if(skin.amounts[slot]==0||skin.ids[slot]==unsigned(w.joint))break;
                if(slot==8)
                {
                    slot=unsigned(std::min_element(skin.amounts,skin.amounts+8)-skin.amounts);
                    if(skin.amounts[slot]>=w.value)continue;
                    skin.amounts[slot]=0;
                }
                skin.ids[slot]=uint16(w.joint);skin.amounts[slot]+=w.value;
            }
            std::vector<string> morphNames=nativeSkeleton.morphs;
            for(unsigned i=0;i<Parameters::Profile::CorrectiveCount&&!correctives.empty();++i)
            {
                string name;name.Format("__studio_corrective_%u",i);morphNames.push_back(name);
            }
            std::vector<std::vector<std::pair<unsigned,Vec3>>> sparse(rest.size());
            for(const auto& d:deltas)sparse[unsigned(d.vertex)].emplace_back(unsigned(d.shape),d.d);
            for(const auto& d:correctives)sparse[unsigned(d.vertex)].emplace_back(unsigned(d.shape)+nativeSkeleton.morphs.size(),d.d);

            struct SkinStorage
            {
                string name;
                std::vector<SRuntimeSkinVertex> vertices;
                std::vector<std::vector<SRuntimeMorphDelta>> deltas;
                std::vector<SRuntimeMorph> morphs;
            };
            std::vector<SkinStorage> storage(pages.size());
            std::vector<SRuntimeSkin> skins(pages.size());
            for(unsigned i=0;i<pages.size();++i)
            {
                const auto& page=pages[i];auto& data=storage[i];
                data.name.Format("part_%u",i);
                data.vertices.resize(page.corners.size());data.deltas.resize(morphNames.size());
                for(unsigned j=0;j<page.corners.size();++j)
                {
                    const auto& c=page.corners[j];const auto& original=rest[c.index];auto& vertex=data.vertices[j];
                    vertex.position=original.p;vertex.normal=original.n;vertex.uv=Vec2(c.u,c.v);
                    memcpy(vertex.joints,influences[c.index].ids,sizeof(vertex.joints));
                    memcpy(vertex.weights,influences[c.index].amounts,sizeof(vertex.weights));
                    for(const auto& delta:sparse[c.index])
                    {
                        auto& list=data.deltas[delta.first];
                        if(!list.empty()&&list.back().vertex==j)list.back().displacement+=delta.second;
                        else list.push_back({j,delta.second});
                    }
                }
                for(unsigned s=0;s<data.deltas.size();++s)
                    if(!data.deltas[s].empty())data.morphs.push_back({morphNames[s],data.deltas[s].data(),uint32(data.deltas[s].size())});
                skins[i]={data.name,materials[page.slot],data.vertices.data(),uint32(data.vertices.size()),
                    page.topology.data(),uint32(page.topology.size()),data.morphs.data(),uint32(data.morphs.size())};
            }
            SRuntimeCharacterDesc desc{actor.key,nativeSkeleton.joints.data(),uint32(nativeSkeleton.joints.size()),
                skins.data(),uint32(skins.size()),true};
            nativeRemap.resize(actor.bones.size());
            auto* character=api.Create(desc,nativeRemap.data());
            if(!character)return false;
            nativeSlot=entity.SetCharacter(character,-1,false);
            character->Release();
            CryLogAlways("[Studio] native import %s, %u joints, %u attachments, %u morph channels",actor.key.c_str(),
                unsigned(nativeRemap.size()+1),unsigned(pages.size()),unsigned(morphNames.size()));
            return nativeSlot>=0;
        }

        bool ConfigureNativeContacts(ICharacterInstance& character,bool contacts)
        {
            if(!contacts)
            {
                nativeModifiers.clear();nativeSnapshots.reset();
                return true;
            }
            if(nativeModifiers.size()==pages.size())return true;
            nativeModifiers.clear();nativeSnapshots=std::make_shared<NativeSnapshots>();
            auto* manager=character.GetIAttachmentManager();
            for(unsigned i=0;i<pages.size();++i)
            {
                auto modifier=std::make_unique<NativePartModifier>();
                modifier->snapshots=nativeSnapshots;
                modifier->vertices.reserve(pages[i].corners.size());
                for(const auto& corner:pages[i].corners)modifier->vertices.push_back(corner.index);
                stack_string name;name.Format("part_%u",i);
                auto* attachment=manager->GetInterfaceByName(name);
                auto* skin=attachment?attachment->GetIAttachmentSkin():nullptr;
                if(skin)modifier->binding=skin->BindPostSkinningModifier(*modifier);
                if(!modifier->binding)
                {
                    nativeModifiers.clear();nativeSnapshots.reset();return false;
                }
                nativeModifiers.push_back(std::move(modifier));
            }
            return true;
        }

        bool NativePose(IEntity& entity,const Parameters::Live& actor,const Parameters::Person& person,
                        const Parameters::Rig& rig,unsigned quality,const Parameters::Live* driver,
                        const Globals& scene,std::vector<Parameters::BoneFrame>& bones,bool eligible,bool contacts)
        {
            using namespace CryAnimation;
            auto* api=eligible&&(quality&1024)?NativeApi():nullptr;
            if(api&&!nativeAttempted)
            {
                nativeAttempted=true;
                if(!MountNative(entity,actor,*api))CryLogAlways("[Studio] native importer unavailable for %s",actor.key.c_str());
            }
            auto* character=nativeSlot>=0?entity.GetCharacter(nativeSlot):nullptr;
            nativeVisible=api&&character;
            if(character && !ConfigureNativeContacts(*character,nativeVisible&&contacts))nativeVisible=false;
            if(character)
            {
                const auto flags=entity.GetSlotFlags(nativeSlot);
                entity.SetSlotFlags(nativeSlot,nativeVisible?flags|ENTITY_SLOT_RENDER:flags&~ENTITY_SLOT_RENDER);
            }
            if(!nativeVisible)return true;
            auto pose=nativeSkeleton.Pose(bones);
            bool modified=false;
            if(driver)
            {
                if(driverKey!=driver->key)
                {
                    driverSkeleton=NativeSkeleton();driverKey.clear();
                    if(driverSkeleton.Read(*driver))driverKey=driver->key;
                }
                if(driverKey==driver->key)
                {
                    auto from=driverSkeleton.Pose(driver->bones);
                    std::vector<SRuntimeRetargetJoint> mapping;
                    std::set<uint32> used;
                    for(unsigned i=0;i<32;++i)
                    {
                        const auto s=driver->controls[i],t=actor.controls[i];
                        if(i&&(s==driver->controls[0]||t==actor.controls[0]))continue;
                        if(used.insert(t).second)mapping.push_back({s,t,i==0});
                    }
                    const float h0=(driverSkeleton.joints[driver->controls[2]].bindAbsolute.t-driverSkeleton.joints[driver->controls[14]].bindAbsolute.t).GetLength();
                    const float h1=(nativeSkeleton.joints[actor.controls[2]].bindAbsolute.t-nativeSkeleton.joints[actor.controls[14]].bindAbsolute.t).GetLength();
                    if(!api->Retarget(driverSkeleton.joints.data(),uint32(from.size()),from.data(),nativeSkeleton.joints.data(),uint32(pose.size()),pose.data(),
                        mapping.data(),uint32(mapping.size()),h1/max(h0,.001f),1.f))return false;
                    modified=true;
                }
            }
            if(quality&2048)
            {
                const float pin[4]={person.follow,person.leftPin,person.footPin,person.leftFootPin};
                Vec3 target[4]={Vec3(person.handX,person.handY,person.handZ),Vec3(person.leftX,person.leftY,person.leftZ),
                    Vec3(person.footX,person.footY,person.footZ),Vec3(person.leftFootX,person.leftFootY,person.leftFootZ)};
                std::vector<SRuntimeIKEffector> effectors;
                const Quat worldToLocal=Quat::CreateRotationZ(DEG2RAD(-person.angle));
                for(unsigned i=0;i<4;++i)
                {
                    if(pin[i]<.5f||rig.mix[i]<=0.f)continue;
                    if(i==0&&pin[i]>1.5f&&pin[i]<2.5f)
                        target[i]=Vec3(scene.chairX,scene.chairY,scene.chairZ)+Quat::CreateRotationZ(DEG2RAD(scene.chairYaw))*Vec3(0,.196f,1.11f);
                    if(pin[i]>1.5f)target[i]=worldToLocal*(target[i]-Vec3(person.x,person.y,rig.z))/max(.5f,person.size);
                    const unsigned tip=actor.controls[5+3*i];
                    unsigned root=actor.controls[3+3*i];
                    for(int parent=int(tip);parent>=0;parent=nativeSkeleton.joints[parent].parent)
                        if(parent==int(actor.controls[0])){root=actor.controls[0];break;}
                    effectors.push_back({tip,root,target[i],pose[tip].q,clamp_tpl(rig.mix[i],0.f,1.f),i>=2?1.f:0.f});
                }
                if(!effectors.empty())
                {
                    float error=0;
                    auto joints=nativeSkeleton.joints;
                    const unsigned locks=unsigned(rig.lockBits[0])|(unsigned(rig.lockBits[1])<<11);
                    static const int canonical[]={0,3,5,7,8,9,11,12,13,14,15,16,18,19,20,1,2,4,6,10,17,21};
                    for(unsigned j=0;j<22;++j)if(locks&(1u<<canonical[j]))joints[actor.controls[j]].ikWeight=0.f;
                    if(!api->SolveIK(joints.data(),uint32(pose.size()),pose.data(),effectors.data(),uint32(effectors.size()),24,&error))return false;
                    modified=true;
                    if(!nativeReported)CryLogAlways("[Studio] native IK max residual %.4f metres (%u targets)",error,unsigned(effectors.size()));
                }
            }
            if(modified)nativeSkeleton.WritePose(pose,bones);
            auto* manager=character->GetIAttachmentManager();
            for(unsigned i=0;i<pages.size();++i)
            {
                stack_string name;name.Format("part_%u",i);
                if(auto* attachment=manager->GetInterfaceByName(name))attachment->HideAttachment(actor.materials[pages[i].slot].show<.5f);
            }
            if(!nativeReported)
            {
                CryLogAlways("[Studio] native pose and morph active for %s (%u skins, contact bridge %d)",actor.key.c_str(),unsigned(pages.size()),int(contacts));
                nativeReported=true;
            }
            return true;
        }

        bool PublishNative(IEntity& entity,const Parameters::Live& actor,const std::vector<Parameters::BoneFrame>& bones)
        {
            if(!nativeVisible)return true;
            auto* api=NativeApi();auto* character=entity.GetCharacter(nativeSlot);
            if(!api||!character)return false;
            const auto pose=nativeSkeleton.Pose(bones);
            std::vector<QuatT> ordered(character->GetIDefaultSkeleton().GetJointCount(),QuatT(IDENTITY));
            for(unsigned i=0;i<pose.size();++i)ordered[nativeRemap[i]]=pose[i];
            if(!api->SetPose(*character,ordered.data(),uint32(ordered.size())))return false;
            nativeExpected=std::move(ordered);
            for(unsigned i=0;i<actor.morph.size();++i)api->SetMorph(*character,nativeSkeleton.morphs[i],actor.morph[i]);
            for(unsigned i=0;i<Parameters::Profile::CorrectiveCount&&!correctives.empty();++i)
            {
                stack_string name;name.Format("__studio_corrective_%u",i);api->SetMorph(*character,name,actor.profile.CorrectiveWeight(i));
            }
            if(!nativeModifiers.empty())
            {
                auto positions=std::make_shared<std::vector<Vec3>>();
                positions->reserve(deformed.size());
                for(const auto& vertex:deformed)positions->push_back(vertex.p);
                const uint32 sequence=sample+1;
                {
                    std::lock_guard<std::mutex> guard(nativeSnapshots->lock);
                    nativeSnapshots->frames.emplace_back(sequence,positions);
                    while(nativeSnapshots->frames.size()>8)nativeSnapshots->frames.pop_front();
                }
                for(auto& part:nativeModifiers)
                    if(!part->binding->SetFrameData(&sequence,sizeof(sequence)))return false;
            }
            return true;
        }

        void ReportNative(IEntity& entity,StudioMesh::NativePoseTelemetry& telemetry)
        {
            if(!nativeVisible||nativeExpected.empty()){telemetry={};return;}
            auto* character=entity.GetCharacter(nativeSlot);
            if(!character)return;
            character->FinishAnimationComputations();
            auto* pose=character->GetISkeletonPose();
            telemetry={};telemetry.version=2;telemetry.requested=sample;telemetry.completed=sample;
            for(unsigned i=0;i<nativeExpected.size();++i)
            {
                const auto& actual=pose->GetAbsJointByID(i);const auto& expected=nativeExpected[i];
                telemetry.jointDeltaMM=max(telemetry.jointDeltaMM,(actual.t-expected.t).GetLength()*1000.f);
                const Quat diff=actual.q*expected.q.GetInverted();
                telemetry.jointDeltaDeg=max(telemetry.jointDeltaDeg,RAD2DEG(2.f*atan2f(diff.v.GetLength(),fabsf(diff.w))));
            }
            if(!nativeModifiers.empty())
            {
                telemetry.meshRequest=sample;telemetry.surfaceSeq=sample;
                for(unsigned i=0;i<nativeModifiers.size();++i)
                    if(dyes[pages[i].slot].show>.5f)
                        telemetry.surfaceSeq=min(telemetry.surfaceSeq,nativeModifiers[i]->completed.load(std::memory_order_acquire));
            }
        }
