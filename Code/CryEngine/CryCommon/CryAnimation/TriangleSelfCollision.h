#pragma once

#include <CryAnimation/DeformedSurfaceCollision.h>
#include <numeric>

namespace CryAnimation
{
namespace SurfaceCollision
{
// Closest points on finite segments, including endpoints, degenerate segments
// and parallel segments. Also used by articulated capsule contacts.
struct SegmentPair
{
	float s = 0.f, t = 0.f;
	Vec3 first = ZERO, second = ZERO;
};

inline SegmentPair ClosestSegmentPair(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d)
{
	const Vec3 u = b-a, v = d-c, r = a-c;
	const float A = u.Dot(u), B = u.Dot(v), C = v.Dot(v), D = u.Dot(r), E = v.Dot(r);
	SegmentPair result;
	if (A > 1.e-16f && C > 1.e-16f)
	{
		const float determinant = A*C-B*B;
		if (determinant > 1.e-7f*A*C)
			result.s = clamp_tpl((B*E-C*D)/determinant,0.f,1.f);
		result.t = clamp_tpl((B*result.s+E)/C,0.f,1.f);
		result.s = clamp_tpl((B*result.t-D)/A,0.f,1.f);
	}
	else if (A > 1.e-16f)
		result.s = clamp_tpl(-D/A,0.f,1.f);
	else if (C > 1.e-16f)
		result.t = clamp_tpl(E/C,0.f,1.f);
	result.first = a+u*result.s;
	result.second = c+v*result.t;
	return result;
}

using Triangle = std::array<Vec3,3>;
using Barycentric = std::array<float,3>;

inline Barycentric TriangleWeights(const Triangle& triangle, const Vec3& point)
{
	const Vec3 u=triangle[1]-triangle[0], v=triangle[2]-triangle[0], p=point-triangle[0];
	const float A=u.Dot(u), B=u.Dot(v), C=v.Dot(v), determinant=A*C-B*B;
	if (determinant <= 1.e-20f)
		return {1.f,0.f,0.f};
	const float s=clamp_tpl((C*u.Dot(p)-B*v.Dot(p))/determinant,0.f,1.f);
	const float t=clamp_tpl((A*v.Dot(p)-B*u.Dot(p))/determinant,0.f,1.f-s);
	return {1.f-s-t,s,t};
}

inline Vec3 InterpolateTriangle(const Triangle& triangle, const Barycentric& weights)
{
	return triangle[0]*weights[0]+triangle[1]*weights[1]+triangle[2]*weights[2];
}

inline bool TrianglesCross(const Triangle& a, const Triangle& b)
{
	Vec3 an,bn;
	if (!TriangleNormal(a[0],a[1],a[2],an) || !TriangleNormal(b[0],b[1],b[2],bn))
		return false;
	auto straddles=[](const Triangle& source,const Vec3& origin,const Vec3& normal)
	{
		const float x=normal.Dot(source[0]-origin), y=normal.Dot(source[1]-origin), z=normal.Dot(source[2]-origin);
		return std::min(x,std::min(y,z)) < -1.e-7f && std::max(x,std::max(y,z)) > 1.e-7f;
	};
	if (!straddles(a,b[0],bn) || !straddles(b,a[0],an))
		return false;
	Contact unused;
	for (int i=0;i<3;++i)
		if (SegmentCrossesTriangle(a[i],a[(i+1)%3],b[0],b[1],b[2],unused) ||
			SegmentCrossesTriangle(b[i],b[(i+1)%3],a[0],a[1],a[2],unused))
			return true;
	return false;
}

// Minimum separating translation of two intersecting finite triangles.
// Face planes alone miss an edge piercing a large triangle near its corner.
inline bool TriangleSeparation(const Triangle& a, const Triangle& b, Vec3& direction, float& depth)
{
	const Vec3 origin=a[0];
	depth=1.e10f;
	auto test=[&](Vec3 axis)
	{
		const float length=axis.GetLengthSquared();
		if (length < 1.e-20f)
			return;
		axis/=sqrtf(length);
		float aMin=0.f,aMax=0.f,bMin=1.e10f,bMax=-1.e10f;
		for (int i=0;i<3;++i)
		{
			const float x=(a[i]-origin).Dot(axis), y=(b[i]-origin).Dot(axis);
			aMin=std::min(aMin,x);aMax=std::max(aMax,x);
			bMin=std::min(bMin,y);bMax=std::max(bMax,y);
		}
		if (bMax-aMin<depth){depth=bMax-aMin;direction=axis;}
		if (aMax-bMin<depth){depth=aMax-bMin;direction=-axis;}
	};
	const Vec3 ea[3]={a[1]-a[0],a[2]-a[1],a[0]-a[2]};
	const Vec3 eb[3]={b[1]-b[0],b[2]-b[1],b[0]-b[2]};
	test(ea[0].Cross(ea[1]));test(eb[0].Cross(eb[1]));
	for (const auto& u:ea)
		for (const auto& v:eb)
			test(u.Cross(v));
	return depth>=-1.e-6f && depth<1.e9f;
}

struct TrianglePointPair
{
	Barycentric a{},b{};
	Vec3 difference=ZERO;
	float distanceSq=1.e10f;
};

inline TrianglePointPair ClosestTrianglePair(const Triangle& a, const Triangle& b, float limitSq)
{
	TrianglePointPair result;
	result.distanceSq=limitSq;
	auto test=[&](const Barycentric& u,const Barycentric& v)
	{
		const Vec3 difference=InterpolateTriangle(a,u)-InterpolateTriangle(b,v);
		const float distance=difference.GetLengthSquared();
		if (distance<result.distanceSq)
			result={u,v,difference,distance};
	};
	Vec3 an,bn;
	if (!TriangleNormal(a[0],a[1],a[2],an) || !TriangleNormal(b[0],b[1],b[2],bn))
		return result;
	for (int i=0;i<3;++i)
	{
		Barycentric vertex{};vertex[i]=1.f;
		test(vertex,TriangleWeights(b,ClosestOnTriangle(a[i],b[0],b[1],b[2],bn)));
		test(TriangleWeights(a,ClosestOnTriangle(b[i],a[0],a[1],a[2],an)),vertex);
		for (int j=0;j<3;++j)
		{
			const auto pair=ClosestSegmentPair(a[i],a[(i+1)%3],b[j],b[(j+1)%3]);
			Barycentric u{},v{};
			u[i]=1.f-pair.s;u[(i+1)%3]=pair.s;
			v[j]=1.f-pair.t;v[(j+1)%3]=pair.t;
			test(u,v);
		}
	}
	return result;
}

struct SelfCollisionSettings
{
	float clearance=.0004f;
	float maxCorrection=.035f;
	float maxEdgeStretch=1.5f;
	uint32 passes=4;
	bool continuous=true;
	bool enforceEdgeBounds=false;
};

struct AcceptClothContactCandidate
{
	bool operator()(const std::vector<Vec3>&,const std::vector<Vec3>&) const { return true; }
};

struct SelfCollisionMeasure
{
	uint32 crossings=0,nearContacts=0,sweptContacts=0;
	float depth=0.f;
	double depthSum=0.;
};

struct SelfCollisionStats
{
	SelfCollisionMeasure before,after;
	float maxCorrection=0.f;
};

// Self collision on every non-adjacent face, including disconnected panels
// in the same garment. Render seam duplicates can share a particle ID.
// Actual triangle geometry is always used, including both sides of a contact.
class TriangleSelfCollision
{
	struct Impulse { uint32 particle; Vec3 delta; };
	struct Work { SelfCollisionMeasure measure; std::vector<Impulse> impulses; };
	TriangleSurface m_surface;
	std::vector<Vec3> m_rest;
	std::vector<uint32> m_particles;
	std::vector<Edge> m_edges;
	std::vector<std::vector<uint32>> m_neighbors;

	static Triangle GetTriangle(const std::vector<Vec3>& points,const Face& f)
	{
		return {points[f[0]],points[f[1]],points[f[2]]};
	}

	static bool InteriorMotion(const Triangle& a,const Triangle& b,const Triangle& oldA,const Triangle& oldB,float minimumSquared)
	{
		const Vec3 common=a[0]-oldA[0];
		float greatest=0.f;
		for (int i=0;i<3;++i)
		{
			greatest=std::max(greatest,(a[i]-oldA[i]-common).GetLengthSquared());
			greatest=std::max(greatest,(b[i]-oldB[i]-common).GetLengthSquared());
		}
		return greatest>minimumSquared;
	}

public:
	// A moving vertex/face or edge/edge pair can cross and end separated.
	// Use both sides' barycentric coordinates at impact and the incident
	// side at the end of the step to construct a two-sided constraint.
	template<class Emit>
	static void SweptContacts(const Triangle& a,const Triangle& b,const Triangle& oldA,const Triangle& oldB,
		float gap,Emit&& emit,float minimumMotionSquared=1.e-8f)
	{
		if (!InteriorMotion(a,b,oldA,oldB,minimumMotionSquared))
			return;
		for (int direction=0;direction<2;++direction)
		{
			const Triangle& face=direction?a:b;
			const Triangle& vertex=direction?b:a;
			const Triangle& oldFace=direction?oldA:oldB;
			const Triangle& oldVertex=direction?oldB:oldA;
			Vec3 endNormal;
			if (!TriangleNormal(face[0],face[1],face[2],endNormal))continue;
			for (int i=0;i<3;++i)
			{
				const Vec3 old[4]={oldFace[0],oldFace[1],oldFace[2],oldVertex[i]};
				const Vec3 next[4]={face[0],face[1],face[2],vertex[i]};
				Contact hit;
				if (!SweptVertexTriangle(old,next,hit))continue;
				Triangle impact;
				for (int j=0;j<3;++j)impact[j]=oldFace[j]+(face[j]-oldFace[j])*hit.time;
				Vec3 impactNormal;
				if (!TriangleNormal(impact[0],impact[1],impact[2],impactNormal))continue;
				const Vec3 normal=endNormal*(impactNormal.Dot(hit.normal)>=0.f?1.f:-1.f);
				const auto weights=TriangleWeights(impact,hit.point);
				const float depth=gap-(vertex[i]-InterpolateTriangle(face,weights)).Dot(normal);
				if (depth<=0.f)continue;
				Barycentric v{};v[i]=1.f;
				if (direction)emit(weights,v,-normal,depth);
				else emit(v,weights,normal,depth);
			}
		}
		for (int i=0;i<3;++i)
			for (int j=0;j<3;++j)
			{
				const int k=(i+1)%3,l=(j+1)%3;
				const Vec3 from[4]={oldA[i],oldA[k],oldB[j],oldB[l]};
				const Vec3 to[4]={a[i],a[k],b[j],b[l]};
				AABB x(from[0]),y(from[2]);
				x.Add(from[1]);x.Add(to[0]);x.Add(to[1]);
				y.Add(from[3]);y.Add(to[2]);y.Add(to[3]);
				if (x.min.x>y.max.x || y.min.x>x.max.x || x.min.y>y.max.y || y.min.y>x.max.y ||
					x.min.z>y.max.z || y.min.z>x.max.z)continue;
				VisitMovingCoplanarity(from,to,[&](float time,bool positive)
				{
					Vec3 impact[4];
					for (int k=0;k<4;++k)impact[k]=from[k]+(to[k]-from[k])*time;
					const auto pair=ClosestSegmentPair(impact[0],impact[1],impact[2],impact[3]);
					if (pair.s<=1.e-5f || pair.s>=1.f-1.e-5f || pair.t<=1.e-5f || pair.t>=1.f-1.e-5f ||
						(pair.first-pair.second).GetLengthSquared()>4.e-10f)return false;
					Vec3 normal=(to[1]-to[0]).Cross(to[3]-to[2]).GetNormalizedSafe(Vec3(ZERO));
					if (normal.GetLengthSquared()<.5f)return false;
					// The coplanarity sign is that of (A1-A0)x(B0-A0) dot (B1-A0).
					// At the beginning it equals the sign of (A0-B0) dot (Aedge x Bedge).
					const Vec3 impactAxis=(impact[1]-impact[0]).Cross(impact[3]-impact[2]);
					if ((impactAxis.Dot(normal)>0.f)!=positive)normal=-normal;
					Barycentric u{},v{};
					u[i]=1.f-pair.s;u[k]=pair.s;v[j]=1.f-pair.t;v[l]=pair.t;
					const float depth=gap-(InterpolateTriangle(a,u)-InterpolateTriangle(b,v)).Dot(normal);
					if (depth>0.f)emit(u,v,normal,depth);
					return true;
				});
			}
	}

private:
	bool Adjacent(const Face& a,const Face& b) const
	{
		for (uint32 i:a)
			for (uint32 j:b)
				if (m_particles[i]==m_particles[j])return true;
		return false;
	}

	template<class Batches>
	SelfCollisionMeasure Scan(const std::vector<Vec3>& points,const std::vector<float>& mass,
		const SelfCollisionSettings& settings,const std::vector<Vec3>* previous,
		std::vector<Vec3>* deltas,Batches batches)
	{
		SelfCollisionMeasure result;
		if (!m_surface.Refit(points))return result;
		const auto& faces=m_surface.Faces();
		std::vector<Work> work(faces.size());
		const float gap=settings.clearance, gapSq=gap*gap;
		const bool swept=previous && m_surface.HasHistory();
		batches(faces.size(),[&](size_t begin,size_t end)
		{
			for (uint32 i=uint32(begin);i<end;++i)
			{
				auto& w=work[i];
				const Face& f=faces[i];
				const Triangle a=GetTriangle(points,f);
				m_surface.VisitSelfCandidates(i,gap,swept,[&](uint32 j)
				{
					const Face& g=faces[j];
					if (Adjacent(f,g))return;
					const Triangle b=GetTriangle(points,g);
					bool currentOverlap=true;
					if(swept)
					{
						AABB x(a[0]),y(b[0]);
						for(int k=1;k<3;++k){x.Add(a[k]);y.Add(b[k]);}
						currentOverlap=x.min.x<=y.max.x+gap && y.min.x<=x.max.x+gap &&
							x.min.y<=y.max.y+gap && y.min.y<=x.max.y+gap &&
							x.min.z<=y.max.z+gap && y.min.z<=x.max.z+gap;
					}
					auto add=[&](uint32 v,const Vec3& delta)
					{
						if (deltas && mass[m_particles[v]]>0.f && delta.GetLengthSquared()>1.e-16f)
							w.impulses.push_back({m_particles[v],delta});
					};
					auto depth=[&](float d)
					{
						w.measure.depth=std::max(w.measure.depth,d);
						w.measure.depthSum+=double(d)*d;
					};
					auto pairImpulse=[&](const Barycentric& u,const Barycentric& v,const Vec3& n,float d)
					{
						float total=0.f;
						for(int k=0;k<3;++k)total+=mass[m_particles[f[k]]]*u[k]*u[k]+mass[m_particles[g[k]]]*v[k]*v[k];
						if(total<=1.e-8f)return;
						for(int k=0;k<3;++k)
						{
							add(f[k],n*(mass[m_particles[f[k]]]*u[k]*d/total));
							add(g[k],-n*(mass[m_particles[g[k]]]*v[k]*d/total));
						}
					};
					if (currentOverlap && TrianglesCross(a,b))
					{
						++w.measure.crossings;
						float d;Vec3 normal;
						if (!TriangleSeparation(a,b,normal,d))return;
						d=std::max(0.f,d)+gap;
						depth(d);
						if (!deltas)return;
						float ma=0.f,mb=0.f;
						float aMin=1.e10f,bMax=-1.e10f;
						for(int k=0;k<3;++k)
						{
							aMin=std::min(aMin,a[k].Dot(normal));bMax=std::max(bMax,b[k].Dot(normal));
							ma+=mass[m_particles[f[k]]];mb+=mass[m_particles[g[k]]];
						}
						if(ma+mb<=0.f)return;
						const float plane=aMin+d*ma/(ma+mb);
						for(int k=0;k<3;++k)
						{
							add(f[k],normal*(std::max(0.f,plane-a[k].Dot(normal))*mass[m_particles[f[k]]]));
							add(g[k],-normal*(std::max(0.f,b[k].Dot(normal)-plane+gap)*mass[m_particles[g[k]]]));
						}
						return;
					}
					if (currentOverlap && gap>0.f)
					{
						const auto nearest=ClosestTrianglePair(a,b,gapSq);
						// Preserve intentional close rest-space seams and layers. This
						// exception applies only to the clearance, never a proper crossing.
						if(nearest.distanceSq<gapSq && ClosestTrianglePair(GetTriangle(m_rest,f),GetTriangle(m_rest,g),gapSq).distanceSq>=gapSq)
						{
							++w.measure.nearContacts;
							const float d=gap-sqrtf(nearest.distanceSq);
							Vec3 n;
							TriangleNormal(a[0],a[1],a[2],n);
							depth(d);pairImpulse(nearest.a,nearest.b,nearest.difference.GetNormalizedSafe(n),d);
						}
					}
					if (swept)
						SweptContacts(a,b,GetTriangle(*previous,f),GetTriangle(*previous,g),gap,
							[&](const Barycentric& u,const Barycentric& v,const Vec3& n,float d)
							{++w.measure.sweptContacts;depth(d);pairImpulse(u,v,n,d);});
				});
			}
		});
		std::vector<float> weights;
		if(deltas){deltas->assign(points.size(),Vec3(ZERO));weights.assign(points.size(),0.f);}
		for(const auto& w:work)
		{
			result.crossings+=w.measure.crossings;result.nearContacts+=w.measure.nearContacts;
			result.sweptContacts+=w.measure.sweptContacts;result.depth=std::max(result.depth,w.measure.depth);
			result.depthSum+=w.measure.depthSum;
			if(deltas)
				for(const auto& impulse:w.impulses)
				{
					const float weight=impulse.delta.GetLengthSquared()+1.e-12f;
					(*deltas)[impulse.particle]+=impulse.delta*weight;weights[impulse.particle]+=weight;
				}
		}
		if(deltas)
			for(uint32 i=0;i<points.size();++i)
				if(weights[i]>0.f)(*deltas)[i]/=weights[i];
		return result;
	}

public:
	bool SetTopology(const std::vector<Vec3>& rest,const std::vector<Face>& faces,
		const std::vector<uint32>& particleIds={})
	{
		m_rest=rest;m_particles=particleIds;
		m_edges.clear();m_neighbors.clear();m_surface.Clear();
		if(m_particles.empty()){m_particles.resize(rest.size());std::iota(m_particles.begin(),m_particles.end(),0u);}
		if(m_particles.size()!=rest.size() || rest.empty())return false;
		for(uint32 id:m_particles)if(id>=rest.size() || m_particles[id]!=id)return false;
		for(const auto& p:rest)if(!p.IsValid())return false;
		if(!m_surface.SetTopology(uint32(rest.size()),faces))return false;
		for(const auto& f:m_surface.Faces())
			for(int i=0;i<3;++i)
			{
				uint32 a=m_particles[f[i]],b=m_particles[f[(i+1)%3]];
				if(a!=b)m_edges.push_back({std::min(a,b),std::max(a,b)});
			}
		std::sort(m_edges.begin(),m_edges.end());
		m_edges.erase(std::unique(m_edges.begin(),m_edges.end()),m_edges.end());
		m_neighbors.resize(rest.size());
		for(const auto& e:m_edges){m_neighbors[e[0]].push_back(e[1]);m_neighbors[e[1]].push_back(e[0]);}
		return true;
	}

	template<class Batches=SerialBatches>
	SelfCollisionMeasure Measure(const std::vector<Vec3>& points,Batches batches={})
	{
		if(points.size()!=m_rest.size() || m_neighbors.empty())return {};
		SelfCollisionSettings settings;
		settings.clearance=0.f;
		return Scan(points,std::vector<float>(points.size(),0.f),settings,nullptr,nullptr,batches);
	}

	template<class Batches=SerialBatches,class CandidateFilter=AcceptClothContactCandidate>
	SelfCollisionStats Apply(std::vector<Vec3>& points,const std::vector<float>& inverseMass,
		const SelfCollisionSettings& settings,const std::vector<Vec3>* previous=nullptr,Batches batches={},CandidateFilter filter={})
	{
		SelfCollisionStats result;
		if(points.size()!=m_rest.size() || points.size()!=inverseMass.size() || m_neighbors.empty() ||
			!(settings.clearance>=0.f && std::isfinite(settings.clearance) && settings.maxCorrection>=0.f &&
				std::isfinite(settings.maxCorrection) && settings.maxEdgeStretch>=1.f && std::isfinite(settings.maxEdgeStretch)))return result;
		for(const auto& p:points)if(!p.IsValid())return result;
		for(float weight:inverseMass)if(!std::isfinite(weight))return result;
		std::vector<float> mass(points.size(),1.f);
		for(uint32 i=0;i<points.size();++i)mass[m_particles[i]]=std::min(mass[m_particles[i]],clamp_tpl(inverseMass[i],0.f,1.f));
		const std::vector<Vec3> input=points;
		const bool continuous=settings.continuous && previous && previous->size()==points.size() && *previous!=points &&
			m_surface.Refit(*previous,false,true);
		if(!m_surface.Refit(points,continuous,!continuous))return result;
		std::vector<Vec3> delta;
		result.before=Scan(points,mass,settings,continuous?previous:nullptr,settings.passes?&delta:nullptr,batches);
		if(!settings.passes || settings.maxCorrection==0.f){result.after=result.before;return result;}
		// Clearance alone must not introduce a new true intersection. Each
		// accepted iterate is checked against all faces in the updated BVH.
		SelfCollisionMeasure current=continuous?Scan(points,mass,settings,nullptr,nullptr,batches):result.before;
		std::vector<float> lengths(m_edges.size());
		for(size_t i=0;i<m_edges.size();++i)lengths[i]=(input[m_edges[i][0]]-input[m_edges[i][1]]).GetLength();
		for(uint32 pass=0;pass<settings.passes;++pass)
		{
			if(pass)current=Scan(points,mass,settings,nullptr,&delta,batches);
			if(!current.crossings && !current.nearContacts && !(pass==0 && result.before.sweptContacts))break;
			const std::vector<Vec3> saved=points;
			std::vector<Vec3> move(points.size());
			for(uint32 i=0;i<points.size();++i)
				if(m_particles[i]==i && mass[i]>0.f)
				{
					Vec3 neighbor=ZERO;
					for(uint32 j:m_neighbors[i])neighbor+=delta[j];
					if(!m_neighbors[i].empty())neighbor/=float(m_neighbors[i].size());
					move[i]=delta[i]+neighbor*.35f;
				}
			bool accepted=false;
			for(float scale:{1.f,.5f,.25f,.125f})
			{
				std::vector<Vec3> displacement(points.size(),Vec3(ZERO));
				for(uint32 i=0;i<points.size();++i)
					if(m_particles[i]==i && mass[i]>0.f)
					{
						displacement[i]=saved[i]-input[i]+move[i]*scale;
						displacement[i].ClampLength(settings.maxCorrection);
					}
				// Keep the skinned edge lengths within a bounded envelope. Spread
				// corrections through the surface instead of stretching a lone tip.
				for(int iteration=0;iteration<2;++iteration)
					for(size_t j=0;j<m_edges.size();++j)
					{
						const auto e=m_edges[j];const float w=mass[e[0]]+mass[e[1]];
						if(w<=0.f || lengths[j]<1.e-7f)continue;
						const Vec3 edge=input[e[1]]+displacement[e[1]]-input[e[0]]-displacement[e[0]];
						const float l=edge.GetLength();
						if(l<1.e-7f)continue;
						const float target=clamp_tpl(l,lengths[j]/settings.maxEdgeStretch,lengths[j]*settings.maxEdgeStretch);
						const Vec3 shift=edge*((l-target)/(l*w));
						displacement[e[0]]+=shift*mass[e[0]];displacement[e[1]]-=shift*mass[e[1]];
					}
				for(uint32 i=0;i<points.size();++i)
				{
					Vec3 d=displacement[m_particles[i]];d.ClampLength(settings.maxCorrection);
					points[i]=input[i]+d;
				}
				if(settings.enforceEdgeBounds)
				{
					bool admissible=true;
					for(size_t j=0;j<m_edges.size();++j)
					{
						const auto& edge=m_edges[j];
						const float length=(points[edge[0]]-points[edge[1]]).GetLength();
						const float tolerance=std::max(1.e-7f,lengths[j]*1.e-5f);
						if(length>lengths[j]*settings.maxEdgeStretch+tolerance || length+tolerance<lengths[j]/settings.maxEdgeStretch)
						{
							admissible=false;break;
						}
					}
					if(!admissible)continue;
				}
				// The caller may preserve other contacts, for example the native
				// VCloth articulated body proxies. A rejected trial is never published.
				if(!filter(input,points))continue;
				const auto candidate=Scan(points,mass,settings,nullptr,nullptr,batches);
				if(candidate.crossings<current.crossings || (candidate.crossings==current.crossings &&
					(candidate.depthSum<current.depthSum || (pass==0 && result.before.sweptContacts && candidate.depthSum<=current.depthSum+1.e-10))))
				{
					current=candidate;accepted=true;break;
				}
			}
			if(!accepted){points=saved;break;}
		}
		result.after=Scan(points,mass,settings,nullptr,nullptr,batches);
		for(uint32 i=0;i<points.size();++i)result.maxCorrection=std::max(result.maxCorrection,(points[i]-input[i]).GetLength());
		return result;
	}
};
}
}
