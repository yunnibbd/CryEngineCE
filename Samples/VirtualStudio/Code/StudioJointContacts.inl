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
    std::vector<Contacts::JointContactLimit> m_limits;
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
        std::vector<QuatT> reference(bones);
        for(unsigned i=0;i<bones;++i)
        {
            const auto& joint=joints[i];
            if(!joint.pivot.IsValid() || !(joint.mobility>=0.f && joint.mobility<=1.f &&
                joint.maxAngle>=0.f && joint.maxAngle<=gf_PI))return false;
            reference[i]=QuatT(Quat(IDENTITY),joint.pivot);
            m_parents[i]=joint.parent;m_limits[i]={joint.mobility,joint.maxAngle};
        }
        m_ready=m_solver.SetRig(m_parents,reference,capsules,exclusions);
        return m_ready;
    }

    JointContactTelemetry Apply(std::vector<Studio::Parameters::BoneFrame>& bones,const unsigned (&controls)[32],
        const Studio::Parameters::Rig& rig,unsigned seq,bool auditOnly) const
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
        auto limits=m_limits;
        // Imported joint transforms use their original pivots. Derive the
        // elbow/knee hinge from the submitted bend plane, with the authored
        // pole as the straight-limb fallback. The rigid contact solve may
        // rotate the shoulders and hips, but cannot twist a hinge sideways.
        for(unsigned limb=0;limb<4;++limb)
        {
            const unsigned upper=controls[3+3*limb],middle=controls[4+3*limb],tip=controls[5+3*limb];
            if(upper==middle || middle==tip || m_parents[middle]<0)continue;
            const Vec3 a=(pose[middle].t-pose[upper].t).GetNormalizedSafe(Vec3(0,0,1));
            const Vec3 b=(pose[tip].t-pose[middle].t).GetNormalizedSafe(a);
            const Vec3 pole(rig.pole[limb][0],rig.pole[limb][1],rig.pole[limb][2]);
            const Vec3 axis=a.Cross(b).GetNormalizedSafe(a.Cross(pole).GetNormalizedSafe(a.GetOrthogonal().GetNormalizedSafe(Vec3(1,0,0))));
            const float flex=acosf(clamp_tpl(a.Dot(b),-1.f,1.f));
            auto& hinge=limits[middle];
            hinge.hingeAxis=pose[m_parents[middle]].q.GetInverted()*axis;
            hinge.minHinge=-flex;
            hinge.maxHinge=max(0.f,DEG2RAD(limb<2?159.f:154.f)-flex);
        }
        const unsigned locked=(unsigned(rig.lockBits[0])&2047u)|((unsigned(rig.lockBits[1])&2047u)<<11);
        static const unsigned channels[]={0,3,5,7,8,9,11,12,13,14,15,16,18,19,20,1,2,4,6,10,17,21};
        for(unsigned i=0;i<22;++i)if(locked&(1u<<channels[i]))limits[controls[i]]={};
        const auto original=pose;
        Contacts::JointContactSettings settings;
        if(auditOnly)settings.iterations=0;
        const auto stats=m_solver.Apply(pose,limits,settings);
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
