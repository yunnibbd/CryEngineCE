#pragma once

#include <CryMemory/CrySizer.h>

namespace StudioMesh
{
// Fit the same articulated contact representation to the engine-native
// reference skeleton. Its joint transforms have real bind orientations,
// unlike the imported runtime's rest-to-current matrices.
struct NativeContactProfile
{
    struct Radius {float low,high,fallback;};
    struct Segment {int32 joint;Vec3 a,b;Radius ratio;};
    const IDefaultSkeleton* skeleton=nullptr;
    std::vector<int32> parents;
    std::vector<QuatT> reference;
    std::array<int32,32> controls{};
    std::vector<Contacts::JointContactLimit> limits;
    Contacts::ArticulatedSelfCollision solver;
    unsigned bodySamples=0;

    static Points ReadBindSurface(ISkin* skin)
    {
        if(!skin)return {};
        // The native solid model stores an embedding for every original SKIN
        // vertex. Reconstruct its reference surface without waiting for the
        // renderer to stream the corresponding GPU mesh.
        string path=skin->GetModelFilePath();
        if(path.size()>5)
        {
            path.replace(path.size()-5,5,".vsm");
            auto* pak=gEnv->pCryPak;
            if(FILE* file=pak->FOpen(path.c_str(),"rb"))
            {
                const size_t size=pak->FGetSize(file);
                std::vector<unsigned char> bytes;
                if(size && size<16*1024*1024)
                {
                    bytes.resize(size);
                    if(pak->FReadRawAll(bytes.data(),size,file)!=size)bytes.clear();
                }
                pak->FClose(file);
                Model model;
                if(!bytes.empty() && model.load(bytes.data(),unsigned(bytes.size())) && model.kind==1)
                {
                    Points reference(model.vertices,Vec3(ZERO));
                    for(unsigned i=0;i<model.vertices;++i)
                        for(unsigned k=0;k<4;++k)reference[i]+=model.bind[model.embedding[i][k]]*model.weights[i][k];
                    return reference;
                }
            }
        }
        Points reference;
        if(auto* mesh=skin->GetIRenderMesh(0))
        {
            IRenderMesh::ThreadAccessLock lock(mesh);
            strided_pointer<Vec3> positions;
            positions.data=(Vec3*)mesh->GetPosPtr(positions.iStride,FSL_READ);
            if(positions.data)
            {
                Vec3 offset=ZERO;
#ifdef EDITOR_PCDEBUGCODE
                offset=skin->GetRenderMeshOffset(0);
#endif
                reference.resize(mesh->GetVerticesCount());
                for(size_t i=0;i<reference.size();++i)reference[i]=positions[i]+offset;
                mesh->UnlockStream(VSF_GENERAL);
            }
        }
        return reference;
    }

    bool Build(const IDefaultSkeleton& skel,ISkin* skin)
    {
        const unsigned count=skel.GetJointCount();
        if(!count || count>2048)return false;
        parents.resize(count);reference.resize(count);limits.assign(count,Contacts::JointContactLimit());
        for(unsigned i=0;i<count;++i)
        {
            parents[i]=skel.GetJointParentIDByID(i);
            reference[i]=skel.GetDefaultAbsJointByID(i);
        }
        const auto& names=HumanoidContactNames();
        for(unsigned i=0;i<names.size();++i)controls[i]=skel.GetJointIDByName(names[i]);
        if(controls[0]<0 || controls[2]<0 || controls[11]<0 || controls[14]<0)return false;
        const float height=max(.2f,reference[controls[2]].t.z-min(reference[controls[11]].t.z,reference[controls[14]].t.z));
        std::vector<Segment> segments;
        auto joint=[&](const char* name){return skel.GetJointIDByName(name);};
        auto add=[&](int32 owner,const Vec3& a,const Vec3& b,Radius ratio)
        {
            if(owner<0 || (b-a).GetLengthSquared()<sqr(height*.003f))return;
            for(const auto& segment:segments)if(segment.joint==owner)return;
            segments.push_back({owner,a,b,ratio});
        };
        auto between=[&](int32 a,int32 b,Radius ratio)
        {if(a>=0 && b>=0)add(a,reference[a].t,reference[b].t,ratio);};
        auto allow=[&](int32 id,float weight,float angle){if(id>=0)limits[id]={weight,angle};};
        const Radius pelvis{.055f,.108f,.076f},trunk{.045f,.112f,.070f},headRadius{.035f,.075f,.053f},neck{.018f,.045f,.027f};
        const Radius upper{.018f,.055f,.034f},lower{.014f,.040f,.026f},palm{.010f,.032f,.021f};
        const Radius thigh{.032f,.083f,.055f},calf{.020f,.056f,.035f},foot{.012f,.047f,.028f},toe{.007f,.031f,.018f};
        const Radius finger{.0025f,.011f,.0055f};
        const Vec3 hip=reference[controls[0]].t,head=reference[controls[2]].t;
        add(controls[0],hip-Vec3(0,0,height*.055f),hip+Vec3(0,0,height*.025f),pelvis);
        std::vector<std::vector<int32>> chains;
        std::vector<int32> spine;
        for(unsigned i:{0u,15u,16u,1u,17u,2u})
            if(controls[i]>=0)spine.push_back(controls[i]);
        for(size_t i=1;i+1<spine.size();++i)
        {
            const bool isNeck=spine[i]==controls[17];
            between(spine[i],spine[i+1],isNeck?neck:trunk);
            allow(spine[i],isNeck?.25f:.1f,isNeck?.38f:.22f);
        }
        chains.push_back(spine);
        add(controls[2],head+Vec3(0,0,height*.022f),head+Vec3(0,0,height*.095f),headRadius);
        allow(controls[2],.28f,.45f);
        for(unsigned side=0;side<2;++side)
        {
            const unsigned arm=3+side*3,leg=9+side*3;
            const int32 shoulder=controls[arm],elbow=controls[arm+1],hand=controls[arm+2];
            const int32 hipJoint=controls[leg],knee=controls[leg+1],ankle=controls[leg+2],toes=controls[20+side];
            between(shoulder,elbow,upper);between(elbow,hand,lower);
            between(hipJoint,knee,thigh);between(knee,ankle,calf);between(ankle,toes,foot);
            allow(shoulder,1.f,.95f);allow(elbow,.7f,.65f);allow(hand,.65f,.62f);
            allow(hipJoint,1.f,.85f);allow(knee,.65f,.55f);allow(ankle,.5f,.48f);
            allow(controls[18+side],.25f,.38f);allow(toes,.22f,.3f);
            if(hand>=0 && elbow>=0)
            {
                Vec3 center=ZERO;unsigned fingers=0;
                for(unsigned i=0;i<5;++i)
                {
                    const int32 digit=controls[22+side*5+i];
                    if(digit>=0){center+=reference[digit].t;++fingers;}
                }
                const Vec3 origin=reference[hand].t;
                const Vec3 direction=(origin-reference[elbow].t).GetNormalizedSafe(Vec3(side?1.f:-1.f,0,0));
                center=fingers?center/float(fingers):origin+direction*height*.05f;
                if((center-origin).GetLengthSquared()<sqr(height*.015f))center=origin+direction*height*.04f;
                add(hand,origin,center,palm);
            }
            if(toes>=0 && ankle>=0)
            {
                const Vec3 origin=reference[toes].t;
                add(toes,origin,origin+(origin-reference[ankle].t).GetNormalizedSafe(Vec3(0,-1,0))*height*.025f,toe);
            }
            chains.push_back({shoulder,elbow,hand});chains.push_back({hipJoint,knee,ankle,toes});
            static const char* digits[]={"Thumb","Index","Mid","Ring","Pinky"};
            for(const char* digit:digits)
            {
                std::vector<int32> chain;
                for(unsigned k=1;k<=3;++k)
                {
                    stack_string name;name.Format("%c%s%u",side?'l':'r',digit,k);
                    const int32 id=joint(name.c_str());
                    if(id>=0)chain.push_back(id);
                }
                if(chain.empty())continue;
                for(size_t k=0;k+1<chain.size();++k){between(chain[k],chain[k+1],finger);allow(chain[k],.32f,.48f);}
                const int32 end=chain.back(),parent=chain.size()>1?chain[chain.size()-2]:hand;
                if(parent>=0)
                {
                    const Vec3 origin=reference[end].t,direction=origin-reference[parent].t;
                    add(end,origin,origin+direction.GetNormalizedSafe(Vec3(side?1.f:-1.f,0,0))*max(height*.007f,direction.GetLength()*.72f),finger);
                    allow(end,.25f,.42f);
                }
                chains.push_back(std::move(chain));
            }
        }
        limits[controls[0]]={};

        // Fit radii to the nearest reference axis samples. A covered body
        // can omit some regions, so retain the proportions for those segments.
        std::vector<std::vector<float>> radii(segments.size());
        const auto bindSurface=ReadBindSurface(skin);
        const size_t stride=max(size_t(1),bindSurface.size()/20000);
        for(size_t i=0;i<bindSurface.size();i+=stride)
        {
            const Vec3 point=bindSurface[i];
            if(!point.IsValid() || (point-hip).GetLengthSquared()>sqr(height*1.5f))continue;
            float nearest=1.e10f;size_t owner=segments.size();
            for(size_t j=0;j<segments.size();++j)
            {
                const auto& s=segments[j];const Vec3 edge=s.b-s.a;
                const float t=(point-s.a).Dot(edge)/edge.GetLengthSquared();
                if(t<-.18f || t>1.18f)continue;
                const float distance=(point-s.a-edge*t).GetLengthSquared();
                if(distance<nearest){nearest=distance;owner=j;}
            }
            if(owner<segments.size()){radii[owner].push_back(sqrtf(nearest));++bodySamples;}
        }
        std::vector<Contacts::JointCapsule> capsules;
        std::unordered_map<int32,uint32> proxy;
        for(size_t i=0;i<segments.size();++i)
        {
            const auto& s=segments[i];float radius=s.ratio.fallback*height;
            auto& samples=radii[i];
            if(samples.size()>=6)
            {
                auto at=samples.begin()+size_t(float(samples.size()-1)*.7f);
                std::nth_element(samples.begin(),at,samples.end());radius=*at*.92f;
            }
            radius=clamp_tpl(radius,height*s.ratio.low,height*s.ratio.high);
            const float length=(s.b-s.a).GetLength(),trim=min(radius*.54f,length*.23f);
            const Vec3 axis=(s.b-s.a)/length;
            const QuatT inverse=reference[s.joint].GetInverted();
            proxy[s.joint]=uint32(capsules.size());
            capsules.push_back({uint32(s.joint),inverse*(s.a+axis*trim),inverse*(s.b-axis*trim),radius});
        }
        std::vector<Contacts::Edge> excluded;
        for(const auto& chain:chains)
            for(size_t i=1;i<chain.size();++i)
            {
                const auto a=proxy.find(chain[i-1]),b=proxy.find(chain[i]);
                if(a!=proxy.end() && b!=proxy.end())excluded.push_back({a->second,b->second});
            }
        if(!solver.SetRig(parents,reference,capsules,excluded))return false;
        skeleton=&skel;
        return true;
    }
};

// Executed by CryAnimation after the ordinary Studio IK / expression queue
// and before the attachment transforms and software/GPU skinning jobs.
// The profile and the submitted request are instance-owned snapshots.
class NativeJointPoseModifier final : public IAnimationPoseModifier
{
public:
    CRYINTERFACE_SIMPLE(IAnimationPoseModifier)
    CRYGENERATE_CLASS_GUID(NativeJointPoseModifier,"StudioNativeJointContacts","9b154aa2-3d1e-4d57-bafa-bd76e073d53b"_cry_guid)

    struct Result
    {
        unsigned request=0,refinements=0,bodySamples=0;
        bool valid=false;
        JointContactTelemetry feedback;
        std::vector<QuatT> pose;
    };

    void Prime(ICharacterInstance& character,ISkin* skin)
    {
        const auto& skeleton=character.GetIDefaultSkeleton();
        const auto* resident=skin?skin->GetIRenderMesh(0):nullptr;
        if(m_profile && m_profile->skeleton==&skeleton && m_profile->reference.size()==skeleton.GetJointCount() &&
            (m_profile->bodySamples || resident==m_fitMesh))return;
        m_fitMesh=resident;
        auto profile=std::make_shared<NativeContactProfile>();
        if(profile->Build(skeleton,skin))m_profile=std::move(profile);
        else m_profile.reset();
    }

    void Submit(ICharacterInstance& character,ISkin* skin,const Studio::Parameters::Rig& rig,
                unsigned pinnedTips,unsigned request,bool enabled,bool auditOnly)
    {
        Prime(character,skin);
        CryAutoLock<CryCriticalSection> lock(m_lock);
        m_pending={m_profile,rig,pinnedTips,request,enabled,auditOnly};
    }

    bool Prepare(const SAnimationPoseModifierParams&) override
    {
        CryAutoLock<CryCriticalSection> lock(m_lock);
        m_active=m_pending;
        return true;
    }

    bool Execute(const SAnimationPoseModifierParams& params) override
    {
        Request request;
        {CryAutoLock<CryCriticalSection> lock(m_lock);request=m_active;}
        Result result;result.request=request.serial;
        auto* data=params.pPoseData;
        if(data)
        {
            result.pose.resize(data->GetJointCount());
            for(unsigned i=0;i<result.pose.size();++i)result.pose[i]=data->GetJointAbsolute(i);
            result.valid=true;
            if(request.enabled)
            {
                if(!request.profile || request.profile->skeleton!=&params.GetIDefaultSkeleton() ||
                    request.profile->reference.size()!=result.pose.size())result.valid=false;
                else
                {
                    const auto& profile=*request.profile;
                    auto limits=profile.limits;
                    ApplyJointAuthoringLimits(limits,profile.parents,result.pose,profile.controls,request.rig,request.pinnedTips);
                    Contacts::JointContactSettings settings;
                    if(request.auditOnly)settings.iterations=0;
                    const auto stats=profile.solver.Apply(result.pose,limits,settings,FootSupportPlanes(result.pose,profile.reference,profile.controls));
                    result.feedback=JointFeedback(stats,0);result.refinements=stats.refinements;result.bodySamples=profile.bodySamples;
                    result.valid=stats.proxies>0;
                    if(stats.after.error<stats.before.error)
                        for(unsigned i=0;i<result.pose.size();++i)
                        {
                            const int32 parent=profile.parents[i];
                            const Quat relative=parent<0?result.pose[i].q:result.pose[parent].q.GetInverted()*result.pose[i].q;
                            data->SetJointRelativeO(i,relative);
                            data->SetJointAbsolute(i,result.pose[i]);
                        }
                }
            }
        }
        const bool valid=result.valid;
        {CryAutoLock<CryCriticalSection> lock(m_lock);m_result=std::move(result);}
        return valid;
    }

    void Synchronize() override {}
    void GetMemoryUsage(ICrySizer* sizer) const override{sizer->AddObject(this,sizeof(*this));}
    Result Read()
    {
        CryAutoLock<CryCriticalSection> lock(m_lock);
        return m_result;
    }

private:
    struct Request
    {
        std::shared_ptr<const NativeContactProfile> profile;
        Studio::Parameters::Rig rig{};
        unsigned pinnedTips=0,serial=0;
        bool enabled=false,auditOnly=false;
    };
    std::shared_ptr<const NativeContactProfile> m_profile;
    const IRenderMesh* m_fitMesh=nullptr;
    CryCriticalSection m_lock;
    Request m_pending,m_active;
    Result m_result;
};
CRYREGISTER_CLASS(NativeJointPoseModifier)
}
