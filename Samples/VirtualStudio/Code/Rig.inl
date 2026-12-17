    static const char* Bone(int k)
    {
        static const char* names[]={"hip","abdomen","abdomen2","chest","neck","head",
            "rCollar","rShldr","rForeArm","rHand","lCollar","lShldr","lForeArm","lHand",
            "rThigh","rShin","rFoot","rToe","lThigh","lShin","lFoot","lToe"};
        return names[k];
    }
    static const char* Digit(int k)
    {
        static const char* digits[]={"Thumb","Index","Mid","Ring","Pinky"};
        return digits[k];
    }
    static void SpringAngles(Actor& a,Parameters::Rig& rig)
    {
        for(int j=0;j<22;++j)
        {
            auto& dst=rig.angles[j];
            const Vec3 goal(dst[0],dst[1],dst[2]);
            Vec3& angles=a.turns[j];
            Vec3& velocity=a.angularVelocity[j];
            float stiffness=clamp_tpl(rig.rotSpring[j],0.f,2000.f);
            if(a.snap || stiffness<=0)
            {
                angles=goal;
                velocity=ZERO;
            }
            else if(a.elapsed>0.f)
            {
                const int steps=clamp_tpl(int(ceilf(a.elapsed*120.f)),1,20);
                const float h=min(.16f,a.elapsed)/steps;
                for(int k=0;k<steps;++k)
                {
                    velocity+=(goal-angles)*stiffness*h;
                    velocity*=expf(-h*clamp_tpl(rig.rotDrag[j],0.f,120.f));
                    const Vec3 next=angles+velocity*h;
                    for(int c=0;c<3;++c)
                    {
                        // Do not overshoot the artist's joint envelope.
                        if((next[c]-goal[c])*(angles[c]-goal[c])<=0.f)
                        {
                            angles[c]=goal[c];velocity[c]=0.f;
                        }
                        else angles[c]=next[c];
                    }
                }
            }
            memcpy(dst,&angles.x,12);
        }
    }

    static void HoldJoints(Actor& a,const Parameters::Rig& r,const IDefaultSkeleton& s,ISkeletonPose& pose)
    {
        unsigned mask=(unsigned(r.lockBits[0])&2047u)|((unsigned(r.lockBits[1])&2047u)<<11);
        // Let a newly spawned character publish its authored pose first.
        if(a.snap){a.locks=0;return;}
        for(int j=0;j<22;++j)if(mask&(1u<<j))
        {
            int id=s.GetJointIDByName(Bone(j));
            if(id<0)continue;
            if(!(a.locks&(1u<<j)))a.held[j]=pose.GetRelJointByID(id).q;
            a.faceQueue->PushOrientation(id,IAnimationOperatorQueue::eOp_OverrideRelative,a.held[j]);
        }
        a.locks=mask;
    }
    static Quat FK(const Parameters::Rig& r,int i)
    {
        const auto& a=r.angles[i];
        return Quat::CreateRotationXYZ(Ang3(DEG2RAD(a[0]),DEG2RAD(a[1]),DEG2RAD(a[2])));
    }
    void ReadRig(ISkeletonPose& pose,const IDefaultSkeleton& skel,IEntity& entity,int i)
    {
        auto& out=m_link.result(i);
        auto store=[](float* dst,const Quat& q){dst[0]=q.w;dst[1]=q.v.x;dst[2]=q.v.y;dst[3]=q.v.z;};
        int extra=0;
        for(int j=0;j<22;j++)
        {
            int b=skel.GetJointIDByName(Bone(j));
            if(b>=0)store(out.rotation[j],pose.GetRelJointByID(b).q);
            if(j==1||j==2||j==4||j==6||j==10||j==17||j==21)
            {
                Vec3 v=b<0?Vec3(ZERO):entity.GetWorldTM().TransformPoint(pose.GetAbsJointByID(b).t)-m_center;
                memcpy(out.extra[extra++],&v.x,12);
            }
        }
        for(int j=0;j<10;j++)
        {
            stack_string digit;digit.Format("%c%s1",j<5?'r':'l',Digit(j%5));
            int b=skel.GetJointIDByName(digit.c_str());
            if(b>=0)store(out.fingers[j],pose.GetRelJointByID(b).q);
        }
        for(int j=0;j<4;j++)
        {
            const Vec3& point=m_actors[i].targets[j];
            memcpy(out.extra[extra++],&point.x,12);
        }
    }
    static Vec3 Reach(Actor& a,int k,Vec3 to,const Parameters::Rig& rig)
    {
        auto& value=a.targets[k];
        auto& speed=a.velocity[k];
        const float stiffness=clamp_tpl(rig.spring[k],0.f,2000.f);
        if(a.snap || stiffness<=0 || (value-to).GetLengthSquared()>2.25f)
        {
            value=to;speed=ZERO;
        }
        else if(a.elapsed>0)
        {
            int count=clamp_tpl(int(ceilf(a.elapsed*120.f)),1,20);
            float h=min(a.elapsed,.16f)/count;
            for(int i=0;i<count;i++)
            {
                speed+=h*stiffness*(to-value);
                speed*=expf(-h*clamp_tpl(rig.drag[k],0.f,120.f));
                value+=speed*h;
            }
        }
        return value;
    }
