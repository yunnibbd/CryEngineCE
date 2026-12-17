// Selectively use the post-skin stream for the slots that need arbitrary vertex motion.
    static StudioMesh::Dispatch DetailEntry()
    {
        static auto entry=reinterpret_cast<StudioMesh::Dispatch>(GetProcAddress(GetModuleHandleW(L"CryAnimation.dll"),"StudioSurfaceV7"));
        return entry;
    }
    void ClearDetails()
    {
        if(auto entry=DetailEntry())
            for(unsigned i=0;i<4*m_actors.size();++i)entry(StudioMesh::Version,i,nullptr,nullptr,nullptr,0,nullptr,nullptr);
    }
    void MeshStep(Actor& a,ICharacterInstance& ch,int who,float dt,bool reset)
    {
        auto entry=DetailEntry();
        auto& data=m_link.data;
        auto& c=data.extra[who];
        const int flags=int(data.quality[who]);
        const int kit=int(data.outfit[who])%32;
        if(!entry){if(flags&7)m_link.page->errors|=64;return;}
        if(reset)++a.epoch;
        // A fixed output sample can span several renderer ticks. Keep its
        // interval until the next sequence even when the first draw is skipped.
        if(reset || dt>0){++a.seq;a.sampleDt=dt;}
        auto& pose=a.sim.pose;
        StudioMesh::Frame f;
        f.seq=a.seq;f.epoch=a.epoch;f.dt=a.sampleDt;f.material=(unsigned(flags)>>3)&3;
        f.preview=(flags&32) && data.outputStep<=0.f;
        f.gpu=(flags&64)!=0;f.layered=(flags&128)!=0;
        f.root=pose.root;f.head=pose.head;
        for(int i=0;i<6;++i)f.arms[i]=pose.arm[i/3][i%3];
        f.separation=c.clearance;f.friction=c.friction;f.preserve=c.volume;
        f.collision=(c.collisions>.5f?1:0)|(c.separation>.5f?2:0);
        const char* names[]={"body","top","jeans","hair"};
        const int bits[]={1,2,2,4};
        for(int j=0;j<4;++j)
        {
            int slot=4*who+j;
            auto& status=m_link.result(who).mesh[j];
            auto& state=a.parts[j];
            bool active=(flags&bits[j])!=0 && !(kit&&j==2) && !(j==3 && !a.precise);
            if(!active && !state.va)continue;
            auto* obj=ch.GetIAttachmentManager()->GetInterfaceByName(names[j]);
            auto* at=obj?obj->GetIAttachmentSkin():nullptr;
            if(!at || !at->GetISkin()){m_link.page->errors|=64;continue;}
            auto* va=at->GetIVertexAnimation();
            if(!active)
            {
                entry(StudioMesh::Version,slot,nullptr,nullptr,nullptr,0,nullptr,nullptr);
                obj->SetFlags((obj->GetFlags()&~state.mask)|(state.original&state.mask));
                m_link.result(who).compute[j]={};
                state=DetailPart();status=StudioMesh::Stats();continue;
            }
            std::vector<unsigned char> bytes;
            const char* path=at->GetISkin()->GetModelFilePath();
            if(state.va!=va||state.source!=path)
            {
                string file=path;
                file.replace(file.size()-5,5,".vsm");
                auto* pak=gEnv->pCryPak;
                FILE* fp=pak->FOpen(file.c_str(),"rb");
                if(!fp){CryLogAlways("[StudioMesh] missing %s",file.c_str());m_link.page->errors|=64;continue;}
                size_t n=pak->FGetSize(fp);
                if(n>0 && n<16*1024*1024)
                {
                    bytes.resize(n);
                    if(pak->FReadRawAll(bytes.data(),n,fp)!=n)bytes.clear();
                }
                pak->FClose(fp);
                if(bytes.empty()){m_link.page->errors|=64;continue;}
                if(!state.va)state.original=obj->GetFlags();
                state.source=path;state.va=va;
                obj->SetFlags((obj->GetFlags()&~state.mask)|FLAGS_ATTACH_SW_SKINNING);
            }
            f.wind=Vec3(c.windX*6,c.windY*6,j==3?-9.81f*c.gravity:0);
            f.bounce=j==0?c.recovery:j==3?c.hairStiffness:c.clothStiffness;
            f.damping=j==3?c.hairDrag:c.damping;
            f.strength=clamp_tpl(data.reserved[0],0.f,2.f)*(j==0?c.tissue:j==3?c.hairGain:c.cloth);
            if(!entry(StudioMesh::Version,slot,va,&f,bytes.empty()?nullptr:bytes.data(),unsigned(bytes.size()),&status,&m_link.result(who).compute[j])
                  ||status.finite<=0)
            {
                m_link.page->errors|=64;
                if(!state.failure)CryLogAlways("[StudioMesh] stream mismatch: %s, stats %.0f",path,status.finite);
                state.failure=true;
            }
        }
    }
