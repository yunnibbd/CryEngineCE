#pragma once

#include <CryAnimation/TriangleSelfCollision.h>

namespace CryAnimation
{
namespace SurfaceCollision
{
struct JointCapsule
{
	uint32 joint=0;
	Vec3 a=ZERO,b=ZERO; // Capsule axis in the owning joint's local space.
	float radius=0.f;
};

struct JointContactLimit
{
	float mobility=0.f;
	float maxAngle=0.f; // Maximum local rotation away from the authored pose.
	Vec3 hingeAxis=ZERO; // Optional rotation axis in parent space.
	float minHinge=-gf_PI,maxHinge=gf_PI; // Signed changes from the supplied pose.
};

struct JointContactSettings
{
	uint32 iterations=32;
	float maxStep=.16f;
	uint32 refinementIterations=96; // Bounded continuation for competing contacts after the simultaneous projection.
	bool coupledSupports=false; // Solve multiple positional supports in the shared articulated coordinates.
};

struct JointContactPlane
{
	uint32 joint=0;
	Vec3 point=ZERO,normal=Vec3(0,0,1); // Joint-local point and model-space plane normal.
	float offset=0.f;
};

struct JointContactMeasure
{
	uint32 count=0;
	float depth=0.f;
	double error=0.;
};

struct JointContactStats
{
	uint32 proxies=0,pairs=0;
	JointContactMeasure before,after;
	float maxAngle=0.f;
	uint32 refinements=0;
};

// Refine a broad circular proxy where the actual rest surface is much
// narrower. A torso, for example, is rarely circular in cross section.
// Use a compound of inscribed capsules, preserving the original joint
// ownership and anatomical exclusions. Unusable or open regions keep the
// authored proxy so that missing skin cannot disable joint contacts.
inline void FitJointContactCapsules(const TriangleSurface& skin,const std::vector<int32>& parents,const std::vector<QuatT>& reference,
	const std::vector<JointCapsule>& source,const std::vector<Edge>& exclusions,
	std::vector<JointCapsule>& output,std::vector<Edge>& outputExclusions)
{
	output.clear();outputExclusions.clear();
	if(!skin.IsReady() || parents.size()!=reference.size() ||
		std::any_of(source.begin(),source.end(),[&](const JointCapsule& c){return c.joint>=reference.size();}) ||
		std::any_of(exclusions.begin(),exclusions.end(),[&](const Edge& e){return e[0]>=source.size() || e[1]>=source.size();}) ||
		std::any_of(parents.begin(),parents.end(),[&](int32 p){return p<-1 || p>=int32(parents.size());}))
	{
		output=source;outputExclusions=exclusions;return;
	}
	std::vector<std::pair<uint32,uint32>> ranges;
	for(const auto& capsule:source)
	{
		const uint32 begin=uint32(output.size());
		const QuatT& joint=reference[capsule.joint];
		const Vec3 delta=capsule.b-capsule.a;
		const Vec3 axis=delta.GetNormalizedSafe(Vec3(0,0,1));
		const Vec3 u=axis.GetOrthogonal().GetNormalizedSafe(Vec3(1,0,0)),v=axis.Cross(u);
		const unsigned segments=delta.GetLength()>capsule.radius?3u:1u;
		auto fit=[&](const Vec3& a,const Vec3& b,float maximum)
		{
			float radius=maximum;
			for(unsigned i=0;i<=4;++i)
			{
				Contact hit;
				const Vec3 point=joint*(a+(b-a)*(float(i)*.25f));
				if(!skin.Closest(point,capsule.radius*1.5f,hit) || (point-hit.point).Dot(hit.normal)>.0005f)
					return 0.f;
				radius=std::min(radius,hit.distance*.95f);
			}
			return radius;
		};
		std::vector<JointCapsule> central;
		bool overfills=false,valid=skin.IsReady();
		for(unsigned segment=0;segment<segments && valid;++segment)
		{
			const Vec3 a=capsule.a+delta*(float(segment)/segments);
			const Vec3 b=capsule.a+delta*(float(segment+1)/segments);
			const float radius=fit(a,b,capsule.radius);
			valid=radius>.001f;
			overfills|=radius<capsule.radius*.7f;
			central.push_back({capsule.joint,a,b,radius});
		}
		if(!valid || !overfills)output.push_back(capsule);
		else
		{
			for(const auto& core:central)
			{
				output.push_back(core);
				for(const Vec3& direction:{u,-u,v,-v})
				{
					const float distance=capsule.radius*.5f;
					const Vec3 offset=direction*distance;
					const float radius=fit(core.a+offset,core.b+offset,capsule.radius-distance);
					// Keep only a primitive which covers more of the rest surface
					// than the central inscribed capsule does on this side.
					if(radius>.001f && distance+radius>core.radius+.001f)
						output.push_back({capsule.joint,core.a+offset,core.b+offset,radius});
				}
			}
		}
		ranges.emplace_back(begin,uint32(output.size()));
	}
	for(const auto& edge:exclusions)
		for(uint32 a=ranges[edge[0]].first;a<ranges[edge[0]].second;++a)
			for(uint32 b=ranges[edge[1]].first;b<ranges[edge[1]].second;++b)
				outputExclusions.push_back({a,b});

	// A skin is continuous at an articulated junction. Proximal pieces
	// of a compound limb and its nearest articulated ancestor describe
	// overlapping material in that junction (including a shoulder whose
	// clavicle is a helper bone). They are not independent rigid surfaces.
	// Retain contact on the rest of the limb and against unrelated bones.
	std::vector<std::vector<uint32>> owners(parents.size());
	for(uint32 i=0;i<source.size();++i)owners[source[i].joint].push_back(i);
	for(uint32 i=0;i<source.size();++i)
	{
		const auto& child=source[i];
		const auto range=ranges[i];
		if(range.second-range.first<2)continue; // Do not exclude an entire limb.
		int32 ancestor=parents[child.joint];
		for(size_t hop=0;ancestor>=0 && owners[ancestor].empty() && hop<parents.size();++hop)ancestor=parents[ancestor];
		if(ancestor<0 || owners[ancestor].empty())continue;
		const float junction=std::min(3.f*child.radius,child.a.GetLength()+.45f*(child.b-child.a).GetLength());
		const Vec3 pivot=reference[child.joint].t;
		Contact hit;
		if(!skin.Closest(pivot,2.f*child.radius,hit) || (pivot-hit.point).Dot(hit.normal)>.001f)continue;
		for(uint32 a=range.first;a<range.second;++a)
		{
			const auto& proximal=output[a];
			if(std::max(proximal.a.GetLength(),proximal.b.GetLength())>junction)continue;
			for(uint32 owner:owners[ancestor])
				for(uint32 b=ranges[owner].first;b<ranges[owner].second;++b)
				{
					const auto& connected=output[b];
					const auto closest=ClosestSegmentPair(pivot,pivot,reference[ancestor]*connected.a,reference[ancestor]*connected.b);
					if((closest.first-closest.second).GetLength()<=connected.radius+junction)
						outputExclusions.push_back({std::min(a,b),std::max(a,b)});
				}
		}
	}
}

// Contacts are solved through local rotations of a hierarchy. Rigidly
// moving every descendant preserves the authored parent-space offsets and
// the geometry of connected bones. A joint with zero mobility is locked.
// The reference-pose separation defines the allowable rest overlap at an
// anatomical joint, so adjacent capsules need not continually repel it.
class ArticulatedSelfCollision
{
	struct Pair {uint32 a,b;float minDistance;};
	struct Hit {uint32 a,b;Vec3 pointA,pointB,normal;float depth;};
	std::vector<int32> m_parent;
	std::vector<uint32> m_order;
	std::vector<JointCapsule> m_capsules;
	std::vector<Pair> m_pairs;

	SegmentPair Closest(const JointCapsule& a,const JointCapsule& b,const std::vector<QuatT>& pose) const
	{
		return ClosestSegmentPair(pose[a.joint]*a.a,pose[a.joint]*a.b,pose[b.joint]*b.a,pose[b.joint]*b.b);
	}

	void Rebuild(const std::vector<QuatT>& local,std::vector<QuatT>& absolute) const
	{
		for(uint32 i:m_order)
			absolute[i]=m_parent[i]<0?local[i]:absolute[m_parent[i]]*local[i];
	}

	JointContactMeasure Measure(const std::vector<QuatT>& pose,std::vector<Hit>* hits=nullptr) const
	{
		JointContactMeasure result;
		if(hits)hits->clear();
		struct PosedCapsule {Vec3 a,b,minimum,maximum;};
		std::vector<PosedCapsule> world;world.reserve(m_capsules.size());
		for(const auto& capsule:m_capsules)
		{
			const Vec3 a=pose[capsule.joint]*capsule.a,b=pose[capsule.joint]*capsule.b;
			world.push_back({a,b,Vec3(std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)),
				Vec3(std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z))});
		}
		for(const auto& pair:m_pairs)
		{
			const auto& a=m_capsules[pair.a];const auto& b=m_capsules[pair.b];
			const auto& first=world[pair.a];const auto& second=world[pair.b];
			const float d=pair.minDistance;
			// A fitted compound contains more primitive pairs. Reject the
			// non-overlapping axis bounds before the finite segment query.
			if(first.minimum.x-second.maximum.x>d || second.minimum.x-first.maximum.x>d ||
				first.minimum.y-second.maximum.y>d || second.minimum.y-first.maximum.y>d ||
				first.minimum.z-second.maximum.z>d || second.minimum.z-first.maximum.z>d)continue;
			const auto closest=ClosestSegmentPair(first.a,first.b,second.a,second.b);
			const Vec3 difference=closest.first-closest.second;
			const float distance=difference.GetLength();
			const float depth=pair.minDistance-distance;
			if(depth<=1.e-5f)continue;
			++result.count;result.depth=std::max(result.depth,depth);result.error+=double(depth)*depth;
			if(!hits)continue;
			const Vec3 u=pose[a.joint].q*(a.b-a.a),v=pose[b.joint].q*(b.b-b.a);
			Vec3 normal=difference.GetNormalizedSafe(Vec3(ZERO));
			if(normal.GetLengthSquared()<.5f)
			{
				// A coincident pair still needs a deterministic separation axis.
				normal=u.Cross(v).GetNormalizedSafe(Vec3(ZERO));
				if(normal.GetLengthSquared()<.5f)
				{
					const Vec3 axis=(u.GetLengthSquared()>v.GetLengthSquared()?u:v).GetNormalizedSafe(Vec3(0,0,1));
					normal=axis.GetOrthogonal().GetNormalizedSafe(Vec3(1,0,0));
					const Vec3 centers=(pose[a.joint]*((a.a+a.b)*.5f))-(pose[b.joint]*((b.a+b.b)*.5f));
					if(centers.Dot(normal)<0.f)normal=-normal;
				}
			}
			hits->push_back({a.joint,b.joint,closest.first,closest.second,normal,depth});
		}
		return result;
	}

	static float AngleBetween(const Quat& a,const Quat& b)
	{
		return 2.f*acosf(clamp_tpl(fabsf(a.w*b.w+a.v.Dot(b.v)),0.f,1.f));
	}

	static float SignedHingeAngle(const Quat& initial,const Quat& current,const Vec3& axis)
	{
		const Quat change=current*initial.GetInverted();
		return change.v.Dot(axis)*change.w>=0.f?AngleBetween(initial,current):-AngleBetween(initial,current);
	}

	// Remove the component which a saturated joint cannot execute. Leaving
	// it in the denominator distributes a contact impulse to a motion that
	// is then discarded by the angle clamp, particularly at a bent elbow.
	static Vec3 FeasibleGradient(Vec3 gradient,const Quat& initial,const Quat& current,
		const Quat& parent,const JointContactLimit& limit)
	{
		if(limit.mobility<=0.f || limit.maxAngle<=0.f)return Vec3(ZERO);
		if(limit.hingeAxis.GetLengthSquared()>.5f)
		{
			const Vec3 hinge=limit.hingeAxis.GetNormalizedSafe(Vec3(1,0,0));
			const Vec3 axis=parent*hinge;
			const float along=gradient.Dot(axis),angle=SignedHingeAngle(initial,current,hinge);
			const float low=std::max(limit.minHinge,-limit.maxAngle),high=std::min(limit.maxHinge,limit.maxAngle);
			if((along<0.f && angle<=low+1.e-4f) || (along>0.f && angle>=high-1.e-4f))return Vec3(ZERO);
			return axis*along;
		}
		if(AngleBetween(initial,current)>=limit.maxAngle-1.e-4f)
		{
			const Quat change=current*initial.GetInverted();
			const Vec3 axis=parent*(change.v* (change.w>=0.f?1.f:-1.f)).GetNormalizedSafe(Vec3(ZERO));
			gradient-=axis*std::max(0.f,gradient.Dot(axis));
		}
		return gradient;
	}

	static Quat ConstrainRotation(const Quat& initial,Quat q,const JointContactLimit& limit)
	{
		q=q.GetNormalizedSafe();
		const float total=AngleBetween(initial,q);
		if(limit.hingeAxis.GetLengthSquared()>.5f)
		{
			const Vec3 hinge=limit.hingeAxis.GetNormalizedSafe(Vec3(1,0,0));
			const float angle=SignedHingeAngle(initial,q,hinge);
			return Quat::CreateRotationAA(clamp_tpl(angle,std::max(limit.minHinge,-limit.maxAngle),
				std::min(limit.maxHinge,limit.maxAngle)),hinge)*initial;
		}
		return total>limit.maxAngle?Quat::CreateSlerp(initial,q,limit.maxAngle/total):q;
	}

public:
	JointContactMeasure Evaluate(const std::vector<QuatT>& pose) const
	{
		return pose.size()==m_parent.size()?Measure(pose):JointContactMeasure{};
	}

	bool SetRig(const std::vector<int32>& parents,const std::vector<QuatT>& reference,
		const std::vector<JointCapsule>& capsules,const std::vector<Edge>& exclusions={})
	{
		m_parent.clear();m_order.clear();m_pairs.clear();m_capsules.clear();
		if(parents.empty() || parents.size()!=reference.size() || capsules.empty())return false;
		std::vector<unsigned char> visit(parents.size(),0);
		for(uint32 i=0;i<parents.size();++i)
		{
			if(parents[i]<-1 || parents[i]>=int32(parents.size()) || !reference[i].IsValid())return false;
			std::vector<uint32> chain;
			for(int32 j=int32(i);j>=0 && visit[j]!=2;j=parents[j])
			{
				if(j>=int32(parents.size()) || visit[j]==1)return false;
				if(parents[j]<-1 || parents[j]>=int32(parents.size()))return false;
				visit[j]=1;chain.push_back(uint32(j));
			}
			for(auto j=chain.rbegin();j!=chain.rend();++j){m_order.push_back(*j);visit[*j]=2;}
		}
		for(const auto& capsule:capsules)
			if(capsule.joint>=parents.size() || !capsule.a.IsValid() || !capsule.b.IsValid() ||
				!(capsule.radius>0.f && std::isfinite(capsule.radius)))return false;
		for(const auto& e:exclusions)if(e[0]>=capsules.size() || e[1]>=capsules.size())return false;
		m_parent=parents;m_capsules=capsules;
		std::vector<Edge> ignored=exclusions;
		for(auto& e:ignored)if(e[0]>e[1])std::swap(e[0],e[1]);
		std::sort(ignored.begin(),ignored.end());
		for(uint32 i=0;i<capsules.size();++i)
			for(uint32 j=i+1;j<capsules.size();++j)
			{
				const auto& a=capsules[i];const auto& b=capsules[j];
				if(a.joint==b.joint || std::binary_search(ignored.begin(),ignored.end(),Edge{i,j}))continue;
				const auto closest=Closest(a,b,reference);
				const float referenceDistance=(closest.first-closest.second).GetLength();
				const float threshold=std::min(a.radius+b.radius,std::max(0.f,referenceDistance-.0005f));
				if(threshold>1.e-5f)m_pairs.push_back({i,j,threshold});
			}
		return true;
	}

	JointContactStats Apply(std::vector<QuatT>& pose,const std::vector<JointContactLimit>& limits,
		const JointContactSettings& settings={},const std::vector<JointContactPlane>& planes={}) const
	{
		JointContactStats result;
		if(m_parent.empty() || pose.size()!=m_parent.size() || limits.size()!=pose.size() ||
			!(settings.maxStep>0.f && std::isfinite(settings.maxStep)))return result;
		for(const auto& joint:pose)if(!joint.IsValid())return result;
		for(const auto& limit:limits)
			if(!(limit.mobility>=0.f && std::isfinite(limit.mobility) && limit.maxAngle>=0.f && limit.maxAngle<=gf_PI &&
				limit.hingeAxis.IsValid() && limit.minHinge>=-gf_PI && limit.minHinge<=0.f &&
				limit.maxHinge>=0.f && limit.maxHinge<=gf_PI))return result;
		std::vector<std::vector<uint32>> support(pose.size());
		for(uint32 i=0;i<planes.size();++i)
		{
			const auto& plane=planes[i];
			if(plane.joint>=pose.size() || !plane.point.IsValid() || !plane.normal.IsValid() ||
				fabsf(plane.normal.GetLengthSquared()-1.f)>.001f || !std::isfinite(plane.offset))return result;
			for(int32 j=int32(plane.joint);j>=0;j=m_parent[j])support[j].push_back(i);
		}
		auto supportsPose=[&](const std::vector<QuatT>& positions)
		{
			for(const auto& plane:planes)
				if((positions[plane.joint]*plane.point).Dot(plane.normal)<plane.offset-1.e-5f)return false;
			return true;
		};
		if(!supportsPose(pose))return result;
		result.proxies=uint32(m_capsules.size());result.pairs=uint32(m_pairs.size());
		std::vector<Hit> hits;
		result.before=result.after=Measure(pose,&hits);
		if(!settings.iterations || hits.empty())return result;
		std::vector<QuatT> local(pose.size());
		for(uint32 i:m_order)local[i]=m_parent[i]<0?pose[i]:pose[m_parent[i]].GetInverted()*pose[i];
		const auto input=local;
		std::vector<Vec3> gradients(pose.size()),corrections(pose.size());
		std::vector<float> weights(pose.size());
		std::vector<QuatT> trial(pose.size()),trialPose(pose.size());
		std::vector<QuatT> bestPose=pose,bestLocal=local;
		JointContactMeasure current=result.before,best=current;
		auto gradientFor=[&](const Hit& hit,bool constrainSupports=true)
		{
			std::fill(gradients.begin(),gradients.end(),Vec3(ZERO));
			for(int32 j=int32(hit.a);j>=0;j=m_parent[j])gradients[j]+=(hit.pointA-pose[j].t).Cross(hit.normal);
			for(int32 j=int32(hit.b);j>=0;j=m_parent[j])gradients[j]-=(hit.pointB-pose[j].t).Cross(hit.normal);
			float norm=0.f;
			for(uint32 j=0;j<pose.size();++j)
			{
				gradients[j]=m_parent[j]<0?Vec3(ZERO):FeasibleGradient(gradients[j],input[j].q,local[j].q,
					pose[m_parent[j]].q,limits[j]);
				// At a planted foot, remove rotations which lower its
				// support point. Finite trial poses also check every plane,
				// including the coupled motion of multiple ancestor joints.
				bool constrained=false;
				if(constrainSupports)for(uint32 index:support[j])
				{
					const auto& plane=planes[index];
					const Vec3 point=pose[plane.joint]*plane.point;
					if(point.Dot(plane.normal)>plane.offset+.001f)continue;
					const Vec3 up=(point-pose[j].t).Cross(plane.normal);
					const float direction=gradients[j].Dot(up);
					if(direction>=0.f || up.GetLengthSquared()<1.e-10f)continue;
					constrained=true;
					if(limits[j].hingeAxis.GetLengthSquared()>.5f)gradients[j]=ZERO;
					else gradients[j]-=up*(direction/up.GetLengthSquared());
				}
				if(constrained && m_parent[j]>=0)gradients[j]=FeasibleGradient(gradients[j],input[j].q,local[j].q,pose[m_parent[j]].q,limits[j]);
				norm+=limits[j].mobility*gradients[j].GetLengthSquared();
			}
			return norm;
		};
		auto applyRotation=[&](uint32 j,const Vec3& worldRotation,float step)
		{
			if(m_parent[j]<0 || limits[j].mobility<=0.f || limits[j].maxAngle<=0.f)return;
			const float angle=worldRotation.GetLength()*step;
			if(angle<1.e-7f)return;
			const Vec3 axis=pose[m_parent[j]].q.GetInverted()*worldRotation.GetNormalizedSafe(Vec3(1,0,0));
			trial[j].q=ConstrainRotation(input[j].q,Quat::CreateRotationAA(angle,axis)*local[j].q,limits[j]);
		};
		auto projectSupports=[&]()
		{
			Rebuild(trial,trialPose);
			if(supportsPose(trialPose))return true;
			// A proposed leg rotation may cross a support plane while the
			// simultaneous arm/torso corrections are still feasible. Reduce
			// only the rotations which can move a supported point.
			const auto proposed=trial;
			for(float scale:{.5f,.25f,.125f,.0625f,0.f})
			{
				for(uint32 j:m_order)
					if(!support[j].empty())trial[j].q=Quat::CreateSlerp(local[j].q,proposed[j].q,scale);
				Rebuild(trial,trialPose);
				if(supportsPose(trialPose))return true;
			}
			return false;
		};
		auto acceptTrial=[&]()
		{
			if(!projectSupports())return false;
			const auto next=Measure(trialPose);
			if(next.error+1.e-12>=current.error)return false;
			current=next;local=trial;pose=trialPose;
			if(current.count<=result.before.count && current.error<best.error)
			{best=current;bestPose=pose;bestLocal=local;}
			return true;
		};

		// One positional constraint can be satisfied by opposing rotations of
		// several ancestors. Projecting each joint independently discards
		// those directions and can push editable hands away from the goal.
		// Solve the linearized contact and support inequalities together, then
		// verify the finite pose with the existing angular and support limits.
		if(settings.coupledSupports && !planes.empty())
		{
			struct Constraint
			{
				std::vector<Vec3> gradient;
				float rhs,diagonal,impulse=0.f;
			};
			for(uint32 iteration=0;iteration<settings.iterations && !hits.empty();++iteration)
			{
				std::vector<Constraint> constraints;
				for(const auto& hit:hits)
				{
					const float norm=gradientFor(hit,false);
					if(norm>1.e-10f)constraints.push_back({gradients,hit.depth,norm});
				}
				for(const auto& plane:planes)
				{
					std::fill(gradients.begin(),gradients.end(),Vec3(ZERO));
					const Vec3 point=pose[plane.joint]*plane.point;
					float norm=0.f;
					for(int32 j=int32(plane.joint);j>=0 && m_parent[j]>=0;j=m_parent[j])
					{
						gradients[j]=FeasibleGradient((point-pose[j].t).Cross(plane.normal),input[j].q,
								local[j].q,pose[m_parent[j]].q,limits[j]);
						norm+=limits[j].mobility*gradients[j].GetLengthSquared();
					}
					if(norm>1.e-10f)constraints.push_back({gradients,plane.offset-point.Dot(plane.normal)+.0001f,norm});
				}
				std::fill(corrections.begin(),corrections.end(),Vec3(ZERO));
				for(unsigned sweep=0;sweep<48;++sweep)
					for(auto& constraint:constraints)
					{
						float displacement=0.f;
						for(uint32 j:m_order)displacement+=constraint.gradient[j].Dot(corrections[j]);
						const float impulse=std::max(0.f,constraint.impulse+(constraint.rhs-displacement)/(constraint.diagonal+1.e-7f));
						const float change=impulse-constraint.impulse;
						constraint.impulse=impulse;
						for(uint32 j:m_order)corrections[j]+=constraint.gradient[j]*(limits[j].mobility*change);
					}
				float maximum=0.f;
				for(const auto& correction:corrections)maximum=std::max(maximum,correction.GetLength());
				if(maximum<1.e-7f)break;
				const float scale=std::min(1.f,settings.maxStep/maximum);
				bool accepted=false;
				for(float step:{1.f,.5f,.25f,.125f,.0625f})
				{
					trial=local;
					for(uint32 j:m_order)applyRotation(j,corrections[j],step*scale);
					if(acceptTrial()){accepted=true;break;}
				}
				if(!accepted)break;
				Measure(pose,&hits);
			}
		}
		for(uint32 iteration=0;iteration<settings.iterations && !hits.empty();++iteration)
		{
			std::fill(corrections.begin(),corrections.end(),Vec3(ZERO));
			std::fill(weights.begin(),weights.end(),0.f);
			for(const auto& hit:hits)
			{
				const float norm=gradientFor(hit);
				if(norm<1.e-10f)continue;
				for(uint32 j=0;j<pose.size();++j)
				{
					if(m_parent[j]<0 || limits[j].mobility<=0.f || limits[j].maxAngle<=0.f || gradients[j].GetLengthSquared()<1.e-12f)continue;
					const Vec3 change=gradients[j]*(limits[j].mobility*hit.depth/(norm+1.e-7f));
					const float importance=hit.depth*hit.depth;
					corrections[j]+=change*importance;weights[j]+=importance;
				}
			}
			for(uint32 j=0;j<pose.size();++j)
			{
				if(weights[j]>0.f)corrections[j]/=weights[j];
				corrections[j].ClampLength(settings.maxStep);
			}
			bool accepted=false;
			for(float step:{1.f,.5f,.25f,.125f})
			{
				trial=local;
				for(uint32 j:m_order)if(weights[j]>0.f)applyRotation(j,corrections[j],step);
				if(acceptTrial()){accepted=true;break;}
			}
			if(!accepted)break;
			Measure(pose,&hits);
		}

		// Opposing contacts can cancel in the simultaneous average. Refine the
		// deepest constraints individually, checking the whole articulated pose.
		// At a contact with a zero first derivative, try feasible joint axes
		// instead of arbitrarily relaxing an anatomical or user lock bound.
		for(uint32 iteration=0;iteration<settings.refinementIterations && !hits.empty();++iteration)
		{
			// A settled sub-millimetre contact doesn't need the expensive
			// coordinate search used for mutually constrained limbs.
			if(iteration>=12 && best.depth<=.0001f)break;
			std::stable_sort(hits.begin(),hits.end(),[](const Hit& a,const Hit& b){return a.depth>b.depth;});
			bool accepted=false;
			for(size_t n=0;n<std::min(size_t(6),hits.size()) && !accepted;++n)
			{
				const auto& hit=hits[n];
				const float norm=gradientFor(hit);
				if(norm<=1.e-10f)continue;
				for(float step:{1.f,.5f,.25f,.125f})
				{
					trial=local;
					for(uint32 j:m_order)
					{
						Vec3 change=gradients[j]*(limits[j].mobility*hit.depth/(norm+1.e-7f));
						change.ClampLength(settings.maxStep);
						applyRotation(j,change,step);
					}
					if(acceptTrial()){accepted=true;break;}
				}
			}
			if(!accepted && current.depth>.001f)
			{
				std::vector<uint32> candidates;
				for(size_t n=0;n<std::min(size_t(3),hits.size());++n)
				{
					for(uint32 end:{hits[n].a,hits[n].b})
						for(int32 j=int32(end);j>=0;j=m_parent[j])
							if(m_parent[j]>=0 && limits[j].mobility>0.f && limits[j].maxAngle>0.f &&
								std::find(candidates.begin(),candidates.end(),uint32(j))==candidates.end())candidates.push_back(uint32(j));
				}
				double lowest=current.error;
				std::vector<QuatT> candidateLocal;
				for(uint32 j:candidates)
				{
					const bool hinge=limits[j].hingeAxis.GetLengthSquared()>.5f;
					for(unsigned axis=0;axis<(hinge?1u:3u);++axis)
					{
						const Vec3 localAxis=hinge?limits[j].hingeAxis.GetNormalizedSafe(Vec3(1,0,0)):
							Vec3(axis==0?1.f:0.f,axis==1?1.f:0.f,axis==2?1.f:0.f);
						for(float magnitude:{-.5f,.5f,-1.f,1.f})
						{
							trial=local;
							applyRotation(j,pose[m_parent[j]].q*localAxis*(settings.maxStep*magnitude),1.f);
							if(!projectSupports())continue;
							const auto next=Measure(trialPose);
							if(next.error+1.e-12<lowest){lowest=next.error;candidateLocal=trial;}
						}
					}
				}
				if(!candidateLocal.empty()){trial=std::move(candidateLocal);accepted=acceptTrial();}
			}
			if(!accepted)break;
			++result.refinements;
			Measure(pose,&hits);
		}
		pose=std::move(bestPose);result.after=best;
		for(uint32 j:m_order)result.maxAngle=std::max(result.maxAngle,AngleBetween(input[j].q,bestLocal[j].q));
		return result;
	}
};
}
}
