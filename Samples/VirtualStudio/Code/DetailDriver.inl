// Selectively connect the engine's post-skin stream to the application solver.
    void ClearDetails()
    {
        for(auto& actor:m_actors)
            for(auto& part:actor.parts) part=DetailPart();
    }
    unsigned MeshStep(Actor& a,ICharacterInstance& ch,int who,float dt,bool reset)
    {
        auto& data=m_link.data;
        auto& c=data.extra[who];
        const int flags=int(data.quality[who]);
        const int kit=int(data.outfit[who])%32;
        if(reset)++a.epoch;
        // A fixed output sample can span several renderer ticks. Keep its
        // interval until the next sequence even when the first draw is skipped.
        if(reset || dt>0){++a.seq;a.sampleDt=dt;}
        auto& pose=a.sim.pose;
        StudioMesh::Frame f;
        f.seq=a.seq;f.epoch=a.epoch;f.dt=a.sampleDt;f.material=(unsigned(flags)>>3)&3;
        f.poseRequest=a.poseRequest;
        f.preview=(flags&32) && data.outputStep<=0.f;
        f.gpu=(flags&64)!=0;f.layered=(flags&128)!=0;
        f.root=pose.root;f.head=pose.head;
        for(int i=0;i<6;++i)f.arms[i]=pose.arm[i/3][i%3];
        f.separation=c.clearance;f.friction=c.friction;f.preserve=c.volume;
        f.collision=(c.collisions>.5f?1:0)|(c.separation>.5f?2:0);
        const char* names[]={"body","top","jeans","hair"};
        const int bits[]={1,2,2,4};
        const bool hairActive=(flags&4) && a.precise;
        const bool clothActive=(flags&2)!=0;
        const bool ordered=(f.collision&1) && (clothActive||hairActive) && data.reserved[0]>0.f;
        if(ordered && !a.contactSurfaces)a.contactSurfaces=std::make_shared<StudioMesh::ActorContactSurfaces>();
        auto* contactResult=m_link.contact(who);
        f.auditOnly=m_contactAuditOnly;
        unsigned commonRequest=0;
        bool received=false,matched=true;
        for(int j=0;j<4;++j)
        {
            int slot=4*who+j;
            auto& status=m_link.result(who).mesh[j];
            auto& state=a.parts[j];
            const bool active=(flags&bits[j])!=0 && !(kit&&j==2) && !(j==3 && !a.precise);
            const bool source=ordered && (j==0 || (j==1 && hairActive) || (j==2 && !kit));
            if(!active && !source)
            {
                if(contactResult)contactResult[j]={};
                if(!state.modifier) continue;
                m_link.result(who).compute[j]={};
                state=DetailPart();status=StudioMesh::Stats();continue;
            }
            auto* obj=ch.GetIAttachmentManager()->GetInterfaceByName(names[j]);
            auto* at=obj?obj->GetIAttachmentSkin():nullptr;
            if(!at || !at->GetISkin())
            {
                state=DetailPart();
                if(contactResult)contactResult[j]={};
                if(!active){status={};continue;}
                status.finite=-1;
                m_link.page->errors|=64;
                continue;
            }
            const char* path=at->GetISkin()->GetModelFilePath();
            if(!state.modifier || !state.modifier->IsConnected() || state.attachment!=at || state.source!=path ||
                state.ordered!=ordered)
            {
                state=DetailPart();
                std::vector<unsigned char> bytes;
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
                auto modifier=std::make_unique<StudioMesh::SurfaceModifier>(slot,ordered?a.contactSurfaces:nullptr);
                if(!modifier->Initialize(*at,bytes.data(),unsigned(bytes.size())))
                {
                    CryLogAlways("[StudioMesh] cannot bind post-skin modifier: %s",path);
                    status.finite=-1;
                    m_link.page->errors|=64;
                    continue;
                }
                state.source=path;
                state.attachment=at;
                state.modifier=std::move(modifier);
                state.ordered=ordered;
            }
            f.wind=Vec3(c.windX*6,c.windY*6,j==3?-9.81f*c.gravity:0);
            f.bounce=j==0?c.recovery:j==3?c.hairStiffness:c.clothStiffness;
            f.damping=j==3?c.hairDrag:c.damping;
            f.strength=clamp_tpl(data.reserved[0],0.f,2.f)*(j==0?c.tissue:j==3?c.hairGain:c.cloth);
            f.simulate=active;
            f.sources=ordered && active && f.strength>0.f && j!=0
                ? (1u | ((j==1 || j==3) && !kit?4u:0u) | (j==3?2u:0u)):0u;
            StudioMesh::ContactTelemetry contacts;
            unsigned consumed=0;
            if(!state.modifier->Submit(f,status,m_link.result(who).compute[j],contacts,consumed)
                  ||status.finite<=0)
            {
                m_link.page->errors|=64;
                if(!state.failure)CryLogAlways("[StudioMesh] stream mismatch: %s, stats %.0f",path,status.finite);
                state.failure=true;
            }
            if(!received){commonRequest=consumed;received=true;}
            else if(consumed!=commonRequest)matched=false;
            if(contactResult)contactResult[j]=contacts;
        }
        return matched?commonRequest:0;
    }
