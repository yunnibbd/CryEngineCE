#pragma once

#include <CryAnimation/ArticulatedSelfCollision.h>

namespace StudioMesh
{
inline JointContactTelemetry JointFeedback(const Contacts::JointContactStats& stats,unsigned seq)
{
    JointContactTelemetry result;
    result.seq=seq;result.proxies=stats.proxies;result.pairs=stats.pairs;
    result.before=stats.before.count;result.after=stats.after.count;
    result.beforeMM=stats.before.depth*1000.f;result.afterMM=stats.after.depth*1000.f;
    result.rotationDeg=RAD2DEG(stats.maxAngle);
    result.errorBefore=float(stats.before.error*1.e6);result.errorAfter=float(stats.after.error*1.e6);
    return result;
}

// Both the imported and native skeleton use these authoring channels. The
// contact solver itself only sees an articulated hierarchy and its limits.
inline const std::array<const char*,32>& HumanoidContactNames()
{
    static const std::array<const char*,32> names={"hip","chest","head","rShldr","rForeArm","rHand",
        "lShldr","lForeArm","lHand","rThigh","rShin","rFoot","lThigh","lShin","lFoot",
        "abdomen","abdomen2","neck","rCollar","lCollar","rToe","lToe",
        "rThumb1","rIndex1","rMid1","rRing1","rPinky1","lThumb1","lIndex1","lMid1","lRing1","lPinky1"};
    return names;
}

struct ContactTipModes
{
    unsigned pinned=0,local=0;
};

inline ContactTipModes ContactTips(const Studio::Parameters::Person& person,const Studio::Parameters::Rig& rig)
{
    const float pins[]={person.follow,person.leftPin,person.footPin,person.leftFootPin};
    ContactTipModes tips;
    for(unsigned i=0;i<4;++i)
    {
        if(rig.mix[i]<=0.f)continue;
        if(pins[i]>1.5f)tips.pinned|=1u<<i;
        else if(pins[i]>.5f)tips.local|=1u<<i;
    }
    return tips;
}

template<class Controls>
std::vector<Contacts::JointContactPlane> FootSupportPlanes(const std::vector<QuatT>& pose,
    const std::vector<QuatT>& reference,const Controls& controls)
{
    std::vector<Contacts::JointContactPlane> planes;
    for(unsigned control:{11u,14u,20u,21u})
    {
        const unsigned joint=unsigned(controls[control]);
        if(joint>=pose.size() || joint>=reference.size())continue;
        if((control==20 || control==21) && joint==unsigned(controls[control==20?11:14]))continue;
        if(control>=20 && joint==unsigned(controls[0]))continue; // Missing imported toe mapping.
        planes.push_back({joint,Vec3(ZERO),Vec3(0,0,1),min(pose[joint].t.z,reference[joint].t.z)-.0005f});
    }
    return planes;
}

template<class Controls>
void ApplyJointAuthoringLimits(std::vector<Contacts::JointContactLimit>& limits,const std::vector<int32>& parents,
    const std::vector<QuatT>& pose,const Controls& controls,const Studio::Parameters::Rig& rig,unsigned pinnedTips=0)
{
    // Derive the elbow/knee hinge from the actual bend plane, using the
    // authored pole at full extension. Preserve local locks and flexion.
    for(unsigned limb=0;limb<4;++limb)
    {
        const unsigned upper=unsigned(controls[3+3*limb]),middle=unsigned(controls[4+3*limb]),tip=unsigned(controls[5+3*limb]);
        if(upper>=pose.size() || middle>=pose.size() || tip>=pose.size() ||
            upper==middle || middle==tip || parents[middle]<0)continue;
        const Vec3 a=(pose[middle].t-pose[upper].t).GetNormalizedSafe(Vec3(0,0,1));
        const Vec3 b=(pose[tip].t-pose[middle].t).GetNormalizedSafe(a);
        const Vec3 pole(rig.pole[limb][0],rig.pole[limb][1],rig.pole[limb][2]);
        const Vec3 axis=a.Cross(b).GetNormalizedSafe(a.Cross(pole).GetNormalizedSafe(a.GetOrthogonal().GetNormalizedSafe(Vec3(1,0,0))));
        const float flex=acosf(clamp_tpl(a.Dot(b),-1.f,1.f));
        auto& hinge=limits[middle];
        hinge.hingeAxis=pose[parents[middle]].q.GetInverted()*axis;
        hinge.minHinge=-flex;
        hinge.maxHinge=max(0.f,DEG2RAD(limb<2?159.f:154.f)-flex);
    }
    const unsigned locked=(unsigned(rig.lockBits[0])&2047u)|((unsigned(rig.lockBits[1])&2047u)<<11);
    static const unsigned channels[]={0,3,5,7,8,9,11,12,13,14,15,16,18,19,20,1,2,4,6,10,17,21};
    for(unsigned i=0;i<22;++i)
        if(unsigned(controls[i])<limits.size() && (locked&(1u<<channels[i])))limits[controls[i]]={};
    // A world-space or prop attachment is an authored positional constraint.
    // Fix its ancestor rotations during self-contact; other limbs and the
    // end joint itself may still correct an overlap.
    for(unsigned limb=0;limb<4;++limb)
    {
        const unsigned tip=unsigned(controls[5+3*limb]);
        if(!(pinnedTips&(1u<<limb)) || tip>=parents.size())continue;
        for(int32 joint=parents[tip];joint>=0;joint=parents[joint])limits[joint]={};
    }
}

template<class Controls>
Contacts::JointContactStats SolveJointPose(const Contacts::ArticulatedSelfCollision& solver,
    std::vector<QuatT>& pose,const std::vector<QuatT>& reference,const std::vector<int32>& parents,
    const Controls& controls,const Studio::Parameters::Rig& rig,ContactTipModes tips,
    std::vector<Contacts::JointContactLimit> limits,bool auditOnly)
{
    const auto authored=pose;
    ApplyJointAuthoringLimits(limits,parents,authored,controls,rig,tips.pinned);
    Contacts::JointContactSettings settings;
    if(auditOnly)settings.iterations=0;
    const auto planes=FootSupportPlanes(authored,reference,controls);
    auto result=solver.Apply(pose,limits,settings,planes);
    if(!auditOnly && (tips.local&3u) && unsigned(controls[1])<authored.size())
    {
        // Preserve the tangential components of an editable hand target.
        // Clearance along the approach direction is free to change.
        auto handPlanes=planes;
        const Quat chest=authored[controls[1]].q;
        const Vec3 side=chest*Vec3(1,0,0),up=chest*Vec3(0,0,1);
        bool displaced=false;
        for(unsigned arm=0;arm<2;++arm)
        {
            const unsigned shoulder=unsigned(controls[3+3*arm]),elbow=unsigned(controls[4+3*arm]),hand=unsigned(controls[5+3*arm]);
            if(!(tips.local&(1u<<arm)) || shoulder>=authored.size() || elbow>=authored.size() || hand>=authored.size())continue;
            const float length=(authored[elbow].t-authored[shoulder].t).GetLength()+(authored[hand].t-authored[elbow].t).GetLength();
            const float tolerance=length*.07f;
            for(const Vec3& normal:{side,-side,up,-up})
            {
                const float offset=normal.Dot(authored[hand].t)-tolerance;
                handPlanes.push_back({hand,Vec3(ZERO),normal,offset});
                displaced|=normal.Dot(pose[hand].t)<offset;
            }
        }
        if(displaced)
        {
            auto candidate=authored;
            settings.coupledSupports=true;
            const auto constrained=solver.Apply(candidate,limits,settings,handPlanes);
            settings.coupledSupports=false;
            if(constrained.proxies && constrained.proxies==result.proxies && constrained.after.depth<=.001f)
            {
                pose=std::move(candidate);
                return constrained;
            }
        }
    }
    if(auditOnly || result.after.depth<=.001f || !(tips.local&3u))return result;

    // An unreachable local hand target can put the upper arm inside the
    // torso. A local target is editable, so allow the arm to return farther
    // towards its reference orientation after the ordinary correction fails.
    // Keep world/prop targets, joint locks, hinge limits and ground support.
    auto localRotation=[&](const std::vector<QuatT>& joints,unsigned j)
    {return parents[j]<0?joints[j].q:joints[parents[j]].q.GetInverted()*joints[j].q;};
    auto angle=[&](const std::vector<QuatT>& joints,unsigned j)
    {
        const Quat rest=localRotation(reference,j),current=localRotation(joints,j);
        return 2.f*acosf(clamp_tpl(fabsf(rest.w*current.w+rest.v.Dot(current.v)),0.f,1.f));
    };
    std::vector<unsigned> relaxed;
    for(unsigned arm=0;arm<2;++arm)
    {
        const unsigned joint=unsigned(controls[3+arm*3]);
        if(!(tips.local&(1u<<arm)) || joint>=limits.size() || limits[joint].mobility<=0.f ||
            limits[joint].maxAngle<=0.f)continue;
        const float available=min(angle(authored,joint),gf_PI*.5f);
        if(available<=limits[joint].maxAngle)continue;
        limits[joint].maxAngle=available;
        relaxed.push_back(joint);
    }
    if(relaxed.empty())return result;
    auto candidate=authored;
    const auto retry=solver.Apply(candidate,limits,settings,planes);
    if(retry.after.error>=result.after.error || retry.after.depth>=result.after.depth)return result;
    for(unsigned j:relaxed)
        if(angle(candidate,j)>angle(authored,j)+1.e-4f)return result;
    pose=std::move(candidate);
    return retry;
}

// The importer provides only rig topology, fitted capsule geometry and
// angular mobility. The engine evaluates the actual submitted pose.
class ImportedJointContacts
{
    struct BindJoint
    {
        int32 parent;
        Vec3 pivot;
        float mobility,maxAngle;
    };
    static_assert(sizeof(BindJoint)==24,"Joint contact rig layout");
    static_assert(sizeof(Contacts::JointCapsule)==32,"Joint contact capsule layout");
    Contacts::ArticulatedSelfCollision m_solver;
    std::vector<int32> m_parents;
    std::vector<QuatT> m_reference;
    std::vector<Contacts::JointContactLimit> m_limits;
    std::vector<Contacts::JointCapsule> m_capsules;
    std::vector<Contacts::JointCapsule> m_clothCapsules;
    std::vector<Contacts::Edge> m_exclusions;
    bool m_ready=false;
public:
    bool Read(ICryPak& fs,const string& key,unsigned bones)
    {
        m_ready=false;
        stack_string path;
        path.Format("objects/studio/imports/%.32s.vsj",key.c_str());
        FILE* fp=fs.FOpen(path.c_str(),"rb");
        if(!fp)return false;
        unsigned header[4]={};
        bool valid=fs.FReadRaw(header,1,sizeof(header),fp)==sizeof(header) && header[0]==0x314a5356 &&
            header[1]==bones && header[2]>0 && header[2]<=256 && header[3]<=header[2]*header[2] &&
            fs.FGetSize(fp)==sizeof(header)+sizeof(BindJoint)*bones+
                sizeof(Contacts::JointCapsule)*header[2]+sizeof(Contacts::Edge)*header[3];
        std::vector<BindJoint> joints;
        std::vector<Contacts::JointCapsule> capsules;
        std::vector<Contacts::Edge> exclusions;
        if(valid)
        {
            joints.resize(bones);capsules.resize(header[2]);exclusions.resize(header[3]);
            valid=fs.FReadRaw(joints.data(),sizeof(BindJoint),joints.size(),fp)==joints.size() &&
                fs.FReadRaw(capsules.data(),sizeof(Contacts::JointCapsule),capsules.size(),fp)==capsules.size() &&
                (exclusions.empty() || fs.FReadRaw(exclusions.data(),sizeof(Contacts::Edge),exclusions.size(),fp)==exclusions.size());
        }
        fs.FClose(fp);
        if(!valid)return false;
        m_parents.resize(bones);m_limits.resize(bones);
        m_reference.resize(bones);
        for(unsigned i=0;i<bones;++i)
        {
            const auto& joint=joints[i];
            if(!joint.pivot.IsValid() || !(joint.mobility>=0.f && joint.mobility<=1.f &&
                joint.maxAngle>=0.f && joint.maxAngle<=gf_PI))return false;
            m_reference[i]=QuatT(Quat(IDENTITY),joint.pivot);
            m_parents[i]=joint.parent;m_limits[i]={joint.mobility,joint.maxAngle};
        }
        m_ready=m_solver.SetRig(m_parents,m_reference,capsules,exclusions);
        if(m_ready)
        {
            m_capsules=std::move(capsules);m_clothCapsules=m_capsules;m_exclusions=std::move(exclusions);
        }
        return m_ready;
    }

    void FitClothColliders(const Contacts::TriangleSurface& skin)
    {
        if(!m_ready || !skin.IsReady())return;
        std::vector<Contacts::JointCapsule> contactCapsules;
        std::vector<Contacts::Edge> contactExclusions;
        Contacts::FitJointContactCapsules(skin,m_parents,m_reference,m_capsules,m_exclusions,contactCapsules,contactExclusions);
        if(m_solver.SetRig(m_parents,m_reference,contactCapsules,contactExclusions))
            CryLogAlways("[StudioJointContact] fitted joint colliders=%u authored=%u",unsigned(contactCapsules.size()),unsigned(m_capsules.size()));
        else m_solver.SetRig(m_parents,m_reference,m_capsules,m_exclusions);
        std::vector<Contacts::JointCapsule> fitted;
        for(const auto& capsule:m_capsules)
        {
            const QuatT& reference=m_reference[capsule.joint];
            const float length=(capsule.b-capsule.a).GetLength();
            // Joint self-test capsules are sized to constrain the articulated
            // skeleton. They can overfill a narrow torso or groin. Use a
            // separate cloth collider fitted inside the actual bind surface.
            const unsigned segments=length>capsule.radius?3u:1u;
            for(unsigned segment=0;segment<segments;++segment)
            {
                const Vec3 a=capsule.a+(capsule.b-capsule.a)*(float(segment)/segments);
                const Vec3 b=capsule.a+(capsule.b-capsule.a)*(float(segment+1)/segments);
                float radius=capsule.radius;
                unsigned outside=0;
                for(unsigned i=0;i<=4;++i)
                {
                    const Vec3 point=reference*(a+(b-a)*(float(i)*.25f));
                    Contacts::Contact hit;
                    if(!skin.Closest(point,capsule.radius*1.5f,hit))continue;
                    radius=min(radius,hit.distance*.9f);
                    if((point-hit.point).Dot(hit.normal)>.001f)++outside;
                }
                if(radius>.0005f && outside<3)
                    fitted.push_back({capsule.joint,a,b,radius});
            }
        }
        if(!fitted.empty())m_clothCapsules=std::move(fitted);
        CryLogAlways("[CryClothIPC] fitted rigid cloth colliders=%u jointProxies=%u",unsigned(m_clothCapsules.size()),unsigned(m_capsules.size()));
    }

    void ClothColliders(const std::vector<Studio::Parameters::BoneFrame>& bones,ClothColliderGeometry& geometry) const
    {
        if(!m_ready || m_reference.size()!=bones.size())return;
        for(const auto& capsule:m_clothCapsules)
        {
            const unsigned joint=capsule.joint;
            const auto& reference=m_reference[joint];
            const auto& bone=bones[joint];
            const Vec3 difference=capsule.b-capsule.a;
            const Vec3 axis=difference.GetNormalizedSafe(Vec3(0,0,1));
            const Vec3 u=axis.GetOrthogonal().GetNormalizedSafe(Vec3(1,0,0)),v=axis.Cross(u);
            const float radius=capsule.radius;
            const unsigned segments=radius>.02f?12u:8u,hemisphere=radius>.02f?3u:2u;
            const auto append=[&](const Vec3& local)
            {
                const Vec3 rest=reference*local;
                geometry.bind.push_back(rest);geometry.pose.push_back(bone.Apply(rest));
                return unsigned(geometry.bind.size()-1);
            };
            const unsigned bottom=append(capsule.a-axis*radius);
            unsigned first=0,previous=0;
            const auto ring=[&](const Vec3& origin,float angle)
            {
                const Vec3 center=origin+axis*(radius*sin_tpl(angle));
                const float r=radius*cos_tpl(angle);
                const unsigned start=unsigned(geometry.bind.size());
                for(unsigned j=0;j<segments;++j)
                {
                    const float phi=gf_PI2*float(j)/float(segments);
                    append(center+(u*cos_tpl(phi)+v*sin_tpl(phi))*r);
                }
                if(previous)
                    for(unsigned j=0;j<segments;++j)
                    {
                        const unsigned next=(j+1)%segments;
                        geometry.faces.push_back({previous+j,previous+next,start+j});
                        geometry.faces.push_back({previous+next,start+next,start+j});
                    }
                else first=start;
                previous=start;
            };
            for(unsigned j=1;j<=hemisphere;++j)
                ring(capsule.a,-gf_PI*.5f+gf_PI*.5f*float(j)/hemisphere);
            if(difference.GetLengthSquared()>1.e-10f)ring(capsule.b,0.f);
            for(unsigned j=1;j<hemisphere;++j)ring(capsule.b,gf_PI*.5f*float(j)/hemisphere);
            const unsigned top=append(capsule.b+axis*radius);
            for(unsigned j=0;j<segments;++j)
            {
                const unsigned next=(j+1)%segments;
                geometry.faces.push_back({bottom,first+next,first+j});
                geometry.faces.push_back({top,previous+j,previous+next});
            }
            const Vec3 a=bone.Apply(reference*capsule.a),b=bone.Apply(reference*capsule.b);
            geometry.capsules.push_back({{a.x,a.y,a.z},{b.x,b.y,b.z},radius});
        }
    }

    JointContactTelemetry Apply(std::vector<Studio::Parameters::BoneFrame>& bones,const unsigned (&controls)[32],
        const Studio::Parameters::Rig& rig,ContactTipModes tips,unsigned seq,bool auditOnly) const
    {
        JointContactTelemetry empty;
        if(!m_ready || bones.size()!=m_parents.size())return empty;
        std::vector<QuatT> pose(bones.size());
        for(unsigned i=0;i<bones.size();++i)
        {
            const auto& b=bones[i];
            Matrix33 matrix;
            matrix.SetRow(0,Vec3(b.rows[0][0],b.rows[0][1],b.rows[0][2]));
            matrix.SetRow(1,Vec3(b.rows[1][0],b.rows[1][1],b.rows[1][2]));
            matrix.SetRow(2,Vec3(b.rows[2][0],b.rows[2][1],b.rows[2][2]));
            if(!matrix.IsOrthonormalRH(.0001f))return empty;
            pose[i]=QuatT(Quat(matrix),Vec3(b.point[0],b.point[1],b.point[2]));
        }
        const auto original=pose;
        const auto stats=SolveJointPose(m_solver,pose,m_reference,m_parents,controls,rig,tips,m_limits,auditOnly);
        if(stats.after.error<stats.before.error)
            for(unsigned i=0;i<bones.size();++i)
            {
                auto& b=bones[i];
                const QuatT correction=pose[i]*original[i].GetInverted();
                const Vec3 translation=correction*Vec3(b.rows[0][3],b.rows[1][3],b.rows[2][3]);
                const Matrix33 rotation(pose[i].q);
                for(int row=0;row<3;++row)
                {
                    const Vec3 axis=rotation.GetRow(row);
                    for(int column=0;column<3;++column)b.rows[row][column]=axis[column];
                    b.rows[row][3]=translation[row];b.point[row]=pose[i].t[row];
                }
                const Quat relative=m_parents[i]<0?pose[i].q:pose[m_parents[i]].q.GetInverted()*pose[i].q;
                b.rotation[0]=relative.w;b.rotation[1]=relative.v.x;
                b.rotation[2]=relative.v.y;b.rotation[3]=relative.v.z;
            }
        return JointFeedback(stats,seq);
    }
};
}
