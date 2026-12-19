#pragma once

#include <CryAnimation/DeformedSurfaceCollision.h>

namespace CryAnimation
{
namespace SurfaceCollision
{
// Continuous segments supplement node/node strand separation. Only contacts
// at the segment interiors are handled here, leaving endpoints to the
// particle solver and authored roots to their pinned inverse masses.
struct SegmentContact
{
	float s = 0.f, t = 0.f, depth = 0.f;
	Vec3 normal = ZERO;
};

inline bool InteriorSegmentContact(const Vec3& a, const Vec3& b,
	const Vec3& c, const Vec3& d, float radius, SegmentContact& hit)
{
	const Vec3 u = b-a, v = d-c, r = a-c;
	const float A = u.Dot(u), B = u.Dot(v), C = v.Dot(v);
	if (A < 1.e-14f || C < 1.e-14f)
		return false;
	const float D = u.Dot(r), E = v.Dot(r);
	const float denominator = A*C-B*B;
	if (denominator <= 1.e-6f*A*C)
		return false; // Parallel bundles already use particle separation.
	const float s = (B*E-C*D)/denominator;
	const float t = (A*E-B*D)/denominator;
	if (s <= .01f || s >= .99f || t <= .01f || t >= .99f)
		return false;
	const Vec3 delta = r+u*s-v*t;
	const float distanceSq = delta.GetLengthSquared();
	if (distanceSq >= radius*radius*(1.f-1.e-5f))
		return false;
	const float distance = sqrtf(distanceSq);
	hit.s=s;hit.t=t;hit.depth=radius-distance;
	hit.normal=distance>1.e-7f?delta/distance:u.Cross(v).GetNormalizedSafe(Vec3(0,0,1));
	return true;
}

struct StrandSegment
{
	Edge vertices;
	uint32 strand;
};

struct StrandContactStats
{
	uint32 before = 0, after = 0;
	float depthBefore = 0.f, depthAfter = 0.f, maxCorrection = 0.f;
};

class StrandContactRepair
{
	struct Cell
	{
		int x, y, z;
		bool operator<(const Cell& v) const
		{
			if (x!=v.x) return x<v.x;
			if (y!=v.y) return y<v.y;
			return z<v.z;
		}
		bool operator==(const Cell& v) const { return x==v.x && y==v.y && z==v.z; }
	};
	struct Entry { Cell cell; uint32 edge; };
	struct Range { Cell first,last; AABB bounds; };
	struct PairContact { uint32 a,b; SegmentContact hit; };

public:
	template<class Callback,class Batches=SerialBatches>
	static void Visit(const std::vector<Vec3>& points,const std::vector<StrandSegment>& segments,
		float radius,Callback&& callback,Batches batches={})
	{
		if (segments.empty() || !(radius>0.f))
			return;
		float length=0.f,longest=0.f;
		for (const auto& segment:segments)
		{
			const auto& edge=segment.vertices;
			if(edge[0]>=points.size() || edge[1]>=points.size()) return;
			if(!points[edge[0]].IsValid() || !points[edge[1]].IsValid())return;
			const float l=(points[edge[0]]-points[edge[1]]).GetLength();
			length+=l;longest=std::max(longest,l);
		}
		// Cell size follows the actual strand discretization, with a bound on
		// the number of cells occupied by even the longest segment.
		const float cellSize=std::max(std::max(radius*4.f,length/float(segments.size())*.38f),longest/8.f);
		if(!(cellSize>0.f) || !std::isfinite(cellSize))return;
		auto cell=[&](const Vec3& p)
		{
			return Cell{int(floorf(p.x/cellSize)),int(floorf(p.y/cellSize)),int(floorf(p.z/cellSize))};
		};
		std::vector<Range> ranges(segments.size());
		std::vector<Entry> entries;
		entries.reserve(segments.size()*8);
		for(uint32 i=0;i<segments.size();++i)
		{
			const auto& edge=segments[i].vertices;
			AABB bounds(points[edge[0]]);
			bounds.Add(points[edge[1]]);
			bounds.min-=Vec3(radius*.5f);
			bounds.max+=Vec3(radius*.5f);
			const float limit=cellSize*1.e8f;
			if(bounds.min.x < -limit || bounds.min.y < -limit || bounds.min.z < -limit ||
				bounds.max.x > limit || bounds.max.y > limit || bounds.max.z > limit)return;
			const Cell first=cell(bounds.min),last=cell(bounds.max);
			ranges[i]={first,last,bounds};
			for(int x=first.x;x<=last.x;++x)
				for(int y=first.y;y<=last.y;++y)
					for(int z=first.z;z<=last.z;++z)
						entries.push_back({{x,y,z},i});
		}
		std::sort(entries.begin(),entries.end(),[](const Entry& a,const Entry& b)
		{
			return a.cell==b.cell?a.edge<b.edge:a.cell<b.cell;
		});
		std::vector<std::pair<size_t,size_t>> groups;
		for(size_t begin=0;begin<entries.size();)
		{
			size_t end=begin+1;
			while(end<entries.size() && entries[begin].cell==entries[end].cell)++end;
			if(end>begin+1)groups.emplace_back(begin,end);
			begin=end;
		}
		std::vector<std::vector<PairContact>> contacts(groups.size());
		batches(groups.size(),[&](size_t firstGroup,size_t lastGroup)
		{
			for(size_t group=firstGroup;group<lastGroup;++group)
			{
				const size_t begin=groups[group].first,end=groups[group].second;
				for(size_t i=begin;i<end;++i)
				{
					const uint32 a=entries[i].edge;
					for(size_t j=i+1;j<end;++j)
					{
						const uint32 b=entries[j].edge;
						if(segments[a].strand==segments[b].strand)continue;
						const auto& x=ranges[a];const auto& y=ranges[b];
						const Cell first={std::max(x.first.x,y.first.x),std::max(x.first.y,y.first.y),std::max(x.first.z,y.first.z)};
						// A pair may occupy multiple cells. Test it only in its
						// lexicographically first shared cell.
						if(!(first==entries[i].cell))continue;
						if(x.bounds.min.x>y.bounds.max.x || y.bounds.min.x>x.bounds.max.x ||
							x.bounds.min.y>y.bounds.max.y || y.bounds.min.y>x.bounds.max.y ||
							x.bounds.min.z>y.bounds.max.z || y.bounds.min.z>x.bounds.max.z)continue;
						const auto& p=segments[a].vertices;const auto& q=segments[b].vertices;
						SegmentContact hit;
						if(InteriorSegmentContact(points[p[0]],points[p[1]],points[q[0]],points[q[1]],radius,hit))
							contacts[group].push_back({a,b,hit});
					}
				}
			}
		});
		// Parallel detection is read-only. Replay in a stable cell/pair order
		// so the correction accumulation is deterministic.
		for(const auto& group:contacts)
			for(const auto& contact:group)
				callback(segments[contact.a].vertices,segments[contact.b].vertices,contact.hit);
	}

	template<class Batches=SerialBatches>
	static StrandContactStats Apply(std::vector<Vec3>& points,const std::vector<StrandSegment>& segments,
		const std::vector<float>& inverseMass,float radius,float maximum,Batches batches={})
	{
		StrandContactStats result;
		if(inverseMass.size()!=points.size() || !(maximum>=0.f))return result;
		std::vector<Vec3> correction(points.size(),Vec3(ZERO));
		std::vector<float> weights(points.size(),0.f);
		Visit(points,segments,radius,[&](const Edge& a,const Edge& b,const SegmentContact& hit)
		{
			++result.before;result.depthBefore=std::max(result.depthBefore,hit.depth);
			const uint32 indices[]={a[0],a[1],b[0],b[1]};
			const float shape[]={1.f-hit.s,hit.s,hit.t-1.f,-hit.t};
			float denominator=0.f;
			for(int i=0;i<4;++i) denominator+=shape[i]*shape[i]*inverseMass[indices[i]];
			if(denominator<=1.e-8f)return;
			// Endpoint weighting also changes segment direction slightly.
			// Add a sub-millimetre numerical slop to settle the contact.
			const float depth=hit.depth+std::min(2.e-6f,radius*.002f);
			const Vec3 delta=hit.normal*(depth/denominator);
			const float coefficient=hit.depth*hit.depth;
			for(int i=0;i<4;++i)
			{
				const uint32 v=indices[i];
				if(inverseMass[v]<=0.f)continue;
				correction[v]+=delta*(shape[i]*inverseMass[v]*coefficient);
				weights[v]+=coefficient;
			}
		},batches);
		if(!result.before || maximum==0.f)
		{
			result.after=result.before;result.depthAfter=result.depthBefore;
			return result;
		}
		const std::vector<Vec3> initial=points;
		for(uint32 i=0;i<points.size();++i)
			if(weights[i]>0.f)
			{
				Vec3 delta=correction[i]/weights[i];
				delta.ClampLength(maximum);
				points[i]+=delta;
				result.maxCorrection=std::max(result.maxCorrection,delta.GetLength());
			}
		Visit(points,segments,radius,[&](const Edge&,const Edge&,const SegmentContact& hit)
		{
			++result.after;result.depthAfter=std::max(result.depthAfter,hit.depth);
		},batches);
		if(result.after>result.before)
		{
			points=initial;
			result.after=result.before;result.depthAfter=result.depthBefore;result.maxCorrection=0.f;
		}
		return result;
	}
};
}
}
