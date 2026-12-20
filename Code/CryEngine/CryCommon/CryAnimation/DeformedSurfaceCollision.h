// Reusable contact queries for an animated triangle surface in mesh-local metres.
#pragma once

#include <CryMath/Cry_Math.h>
#include <CryMath/Cry_Geo.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <utility>
#include <vector>

namespace CryAnimation
{
namespace SurfaceCollision
{
using Face = std::array<uint32, 3>;
using Edge = std::array<uint32, 2>;

struct Contact
{
	Vec3 point = ZERO;
	Vec3 normal = ZERO; // Winding normal of the collider triangle.
	Face face{};
	float distance = 0;
	float time = 0;
};

inline bool TriangleNormal(const Vec3& a, const Vec3& b, const Vec3& c, Vec3& normal)
{
	normal = (b - a).Cross(c - a);
	const float areaSq = normal.GetLengthSquared();
	if (!(areaSq > 1.e-20f))
		return false;
	normal /= sqrtf(areaSq);
	return true;
}

inline bool InsideTriangle(const Vec3& p, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& normal)
{
	// Test in the triangle plane. Scale the tolerance with edge length so
	// that metre-sized geometry and millimetre-size fabric use the same test.
	const Vec3 vertices[] = { a, b, c };
	for (int i = 0; i < 3; ++i)
	{
		const Vec3 edge = vertices[(i + 1) % 3] - vertices[i];
		if (normal.Dot(edge.Cross(p - vertices[i])) < -1.e-6f * edge.GetLength())
			return false;
	}
	return true;
}

inline Vec3 ClosestOnTriangle(const Vec3& point, const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& normal)
{
	const Vec3 ab = b-a, ac = c-a, ap = point-a;
	const float d1 = ab.Dot(ap), d2 = ac.Dot(ap);
	if (d1 <= 0.f && d2 <= 0.f)
		return a;
	const Vec3 bp = point-b;
	const float d3 = ab.Dot(bp), d4 = ac.Dot(bp);
	if (d3 >= 0.f && d4 <= d3)
		return b;
	const float vc = d1*d4-d3*d2;
	if (vc <= 0.f && d1 >= 0.f && d3 <= 0.f)
		return a+ab*(d1/(d1-d3));
	const Vec3 cp = point-c;
	const float d5 = ab.Dot(cp), d6 = ac.Dot(cp);
	if (d6 >= 0.f && d5 <= d6)
		return c;
	const float vb = d5*d2-d1*d6;
	if (vb <= 0.f && d2 >= 0.f && d6 <= 0.f)
		return a+ac*(d2/(d2-d6));
	const float va = d3*d6-d5*d4;
	if (va <= 0.f && d4 >= d3 && d5 >= d6)
		return b+(c-b)*((d4-d3)/(d4-d3+d5-d6));
	return point-normal*normal.Dot(ap);
}

// Proper, two-sided edge/face crossing. Coplanar and endpoint contacts
// belong to the clearance query, and do not count as penetrating faces.
inline bool SegmentCrossesTriangle(const Vec3& from, const Vec3& to, const Vec3& a,
	const Vec3& b, const Vec3& c, Contact& hit)
{
	Vec3 normal;
	if (!TriangleNormal(a, b, c, normal))
		return false;
	const float start = normal.Dot(from - a);
	const float end = normal.Dot(to - a);
	if ((start >= -1.e-7f && end >= -1.e-7f) || (start <= 1.e-7f && end <= 1.e-7f))
		return false;
	const float time = start / (start - end);
	const Vec3 point = from + (to - from) * time;
	if (!InsideTriangle(point, a, b, c, normal))
		return false;
	hit.point = point;
	hit.normal = normal;
	hit.time = time;
	return true;
}

// The coplanarity equation of four linearly moving points is a cubic.
// Visit its sign-changing roots in time order. The callback may accept a
// root and terminate the search, or reject it and continue to the next one.
template<class Callback>
inline bool VisitMovingCoplanarity(const Vec3 (&from)[4], const Vec3 (&to)[4], Callback&& callback)
{
	const Vec3 a = from[1] - from[0], b = from[2] - from[0], c = from[3] - from[0];
	const Vec3 p = to[1] - to[0] - a, q = to[2] - to[0] - b, r = to[3] - to[0] - c;
	const Vec3 n0 = a.Cross(b), n1 = a.Cross(q) + p.Cross(b), n2 = p.Cross(q);
	const double d = n0.Dot(c), C = n0.Dot(r) + n1.Dot(c);
	const double B = n1.Dot(r) + n2.Dot(c), A = n2.Dot(r);
	const double scale = std::max(std::max(fabs(A), fabs(B)), std::max(fabs(C), fabs(d)));
	if (scale < 1.e-24)
		return false;
	const double tolerance = scale * 1.e-10;
	double cuts[4] = { 0., 1. };
	int count = 2;
	auto add = [&](double t) { if (t > 0. && t < 1.) cuts[count++] = t; };
	if (fabs(A) <= tolerance)
	{
		if (fabs(B) > tolerance)
			add(-.5 * C / B);
	}
	else
	{
		const double discriminant = B * B - 3. * A * C;
		if (discriminant > 0.)
		{
			const double root = sqrt(discriminant);
			add((-B - root) / (3. * A));
			add((-B + root) / (3. * A));
		}
	}
	std::sort(cuts, cuts + count);
	auto eval = [&](double t) { return ((A * t + B) * t + C) * t + d; };
	for (int i = 1; i < count; ++i)
	{
		double low = cuts[i - 1], high = cuts[i];
		const double sign = eval(low);
		if (sign * eval(high) >= 0.)
			continue;
		for (int j = 0; j < 20; ++j)
		{
			const double middle = (low + high) * .5;
			if (sign * eval(middle) > 0.)
				low = middle;
			else
				high = middle;
		}
		if (callback(float((low + high) * .5), sign > 0.))
			return true;
	}
	return false;
}

// Continuous vertex/triangle contact, including a vertex that enters and
// exits within one step.
inline bool SweptVertexTriangle(const Vec3 (&from)[4], const Vec3 (&to)[4], Contact& hit)
{
	const Vec3 a = from[1] - from[0], b = from[2] - from[0], c = from[3] - from[0];
	const Vec3 p = to[1] - to[0] - a, q = to[2] - to[0] - b, r = to[3] - to[0] - c;
	return VisitMovingCoplanarity(from, to, [&](float time, bool positive)
	{
		const Vec3 u = a + p * time, v = b + q * time, w = c + r * time;
		Vec3 normal;
		if (!TriangleNormal(Vec3(ZERO), u, v, normal) ||
			!InsideTriangle(w, Vec3(ZERO), u, v, normal))
			return false;
		hit.point = from[3] + (to[3] - from[3]) * time;
		hit.normal = positive ? normal : -normal;
		hit.time = time;
		return true;
	});
}

// Owns a snapshot of the collider, so no renderer stream or resource lock
// is held while a different attachment projects its contacts.
class TriangleSurface
{
public:
	bool SetTopology(uint32 vertexCount, const std::vector<Face>& faces)
	{
		Clear();
		m_vertexCount = vertexCount;
		for (const auto& face : faces)
		{
			if (face[0] >= vertexCount || face[1] >= vertexCount || face[2] >= vertexCount)
			{
				Clear();
				return false;
			}
			if (face[0] != face[1] && face[1] != face[2] && face[0] != face[2])
				m_faces.push_back(face);
		}
		return !m_faces.empty();
	}

	void Clear()
	{
		m_vertexCount = 0;
		m_faces.clear();
		m_faceBounds.clear();
		m_points.clear();
		m_previous.clear();
		m_faceOrder.clear();
		m_nodes.clear();
	}

	// advanceHistory is true only for consecutive simulation poses. On a
	// discontinuity, previous geometry must be discarded by the caller.
	bool Refit(const std::vector<Vec3>& points, bool advanceHistory = false, bool resetHistory = false)
	{
		if (points.size() != m_vertexCount || m_faces.empty())
			return false;
		for (const auto& p : points)
			if (!p.IsValid())
				return false;
		if (resetHistory)
			m_previous.clear();
		else if (advanceHistory)
			m_previous = m_points;
		if (!m_nodes.empty() && points == m_points && !advanceHistory && !resetHistory)
			return true;
		m_points = points;
		if (m_nodes.empty())
		{
			m_faceOrder.resize(m_faces.size());
			for (uint32 i = 0; i < m_faceOrder.size(); ++i)
				m_faceOrder[i] = i;
			Build(0, uint32(m_faceOrder.size()));
		}
		UpdateBounds();
		return true;
	}

	bool IsReady() const { return !m_nodes.empty(); }
	bool HasHistory() const { return m_previous.size() == m_points.size() && !m_previous.empty(); }
	const std::vector<Vec3>& Points() const { return m_points; }
	const std::vector<Face>& Faces() const { return m_faces; }

	// Unique pairs for surface self-contact; both sides use the same
	// refitted geometry. The narrow phase owns topology exclusions.
	template<class Callback>
	void VisitSelfCandidates(uint32 face, float padding, bool swept, Callback&& callback) const
	{
		if (!IsReady() || face >= m_faces.size() || !m_faceBounds[face].valid)
			return;
		const auto& geometry = m_faceBounds[face];
		AABB box = swept ? geometry.swept : geometry.bounds;
		box.min -= Vec3(padding);
		box.max += Vec3(padding);
		VisitBounds(0, box, swept, [&](uint32 other)
		{
			if (other <= face || !m_faceBounds[other].valid)
				return;
			const auto& candidate = m_faceBounds[other];
			if (Overlaps(box, swept ? candidate.swept : candidate.bounds))
				callback(other);
		});
	}

	// Query both directions of the pair. The bounds belong to a snapshot;
	// callers applying local edits can expand them by the maximum relative
	// movement and evaluate the narrow phase against their live positions.
	template<class Callback>
	void VisitFaceCandidates(uint32 face, float padding, Callback&& callback) const
	{
		VisitFaceCandidates(face, padding, false, std::forward<Callback>(callback));
	}

	template<class Callback>
	void VisitFaceCandidates(uint32 face, float padding, bool swept, Callback&& callback) const
	{
		if (!IsReady() || face >= m_faces.size() || padding < 0.f)
			return;
		AABB bounds = swept ? m_faceBounds[face].swept : m_faceBounds[face].bounds;
		bounds.min -= Vec3(padding);
		bounds.max += Vec3(padding);
		VisitBounds(0, bounds, swept, [&](uint32 other)
		{
			if (other != face)
				callback(other);
		});
	}
	bool Overlaps(const AABB& bounds, float padding) const
	{
		return IsReady() && Overlaps(m_nodes[0].bounds, AABB(bounds.min-Vec3(padding), bounds.max+Vec3(padding)));
	}

	bool Closest(const Vec3& point, float radius, Contact& hit) const
	{
		if (!IsReady() || !(radius > 0.f))
			return false;
		float best = radius * radius;
		bool found = false;
		auto visit = [&](uint32 index)
		{
			const auto& geometry = m_faceBounds[index];
			if (!geometry.valid || DistanceSq(geometry.bounds, point) >= best)
				return;
			const Face& f = m_faces[index];
			const Vec3 &a = m_points[f[0]], &b = m_points[f[1]], &c = m_points[f[2]];
			const Vec3 normal = geometry.normal;
			const Vec3 closest = ClosestOnTriangle(point, a, b, c, normal);
			const float distanceSq = (closest - point).GetLengthSquared();
			if (distanceSq >= best)
				return;
			best = distanceSq;
			hit.point = closest;
			hit.normal = normal;
			hit.face = f;
			found = true;
		};
		VisitNearest(0, point, best, visit);
		if (found)
			hit.distance = sqrtf(best);
		return found;
	}

	bool Crosses(const Vec3& a, const Vec3& b, Contact& hit) const
	{
		if (!IsReady())
			return false;
		AABB bounds(a);
		bounds.Add(b);
		float first = 2.f;
		VisitBounds(0, bounds, false, [&](uint32 index)
		{
			const Face& f = m_faces[index];
			Contact candidate;
			if (SegmentCrossesTriangle(a, b, m_points[f[0]], m_points[f[1]], m_points[f[2]], candidate) &&
				candidate.time < first)
			{
				first = candidate.time;
				hit = candidate;
				hit.face = f;
			}
		});
		return first <= 1.f;
	}

	// Report a triangle pair once, including a collider edge crossing the
	// interior of a larger movable triangle. Shared source indices may be
	// supplied for meshes sewn together; those neighbours are excluded.
	template<class Callback>
	void VisitCrossings(const Vec3 (&triangle)[3], const Face* sharedIndices, Callback&& callback) const
	{
		if (!IsReady())
			return;
		Vec3 normal;
		if (!TriangleNormal(triangle[0], triangle[1], triangle[2], normal))
			return;
		AABB bounds(triangle[0]);
		bounds.Add(triangle[1]);
		bounds.Add(triangle[2]);
		VisitBounds(0, bounds, false, [&](uint32 index)
		{
			const Face& f = m_faces[index];
			if (sharedIndices)
				for (uint32 i : *sharedIndices)
					for (uint32 j : f)
						if (i == j)
							return;
			const Vec3 collider[3] = { m_points[f[0]], m_points[f[1]], m_points[f[2]] };
			const auto& geometry = m_faceBounds[index];
			if (!geometry.valid)
				return;
			const Vec3 colliderNormal = geometry.normal;
			auto sameSide = [](const Vec3 (&p)[3], const Vec3& origin, const Vec3& n)
			{
				const float a = n.Dot(p[0]-origin), b = n.Dot(p[1]-origin), c = n.Dot(p[2]-origin);
				return ((a>=-1.e-7f && b>=-1.e-7f && c>=-1.e-7f) ||
						(a<=1.e-7f && b<=1.e-7f && c<=1.e-7f));
			};
			if (sameSide(triangle, collider[0], colliderNormal) || sameSide(collider, triangle[0], normal))
				return;
			Contact hit;
			for (int i = 0; i < 3; ++i)
			{
				if (SegmentCrossesTriangle(triangle[i], triangle[(i + 1) % 3],
					collider[0], collider[1], collider[2], hit) ||
					SegmentCrossesTriangle(collider[i], collider[(i + 1) % 3],
					triangle[0], triangle[1], triangle[2], hit))
				{
					hit.face = f;
					hit.normal = colliderNormal;
					callback(hit);
					return;
				}
			}
		});
	}

	bool Sweep(const Vec3& from, const Vec3& to, Contact& hit) const
	{
		if (!IsReady() || !HasHistory())
			return false;
		AABB bounds(from);
		bounds.Add(to);
		float first = 2.f;
		VisitBounds(0, bounds, true, [&](uint32 index)
		{
			const Face& f = m_faces[index];
			const Vec3 old[4] = { m_previous[f[0]], m_previous[f[1]], m_previous[f[2]], from };
			const Vec3 next[4] = { m_points[f[0]], m_points[f[1]], m_points[f[2]], to };
			Contact candidate;
			if (SweptVertexTriangle(old, next, candidate) && candidate.time < first)
			{
				Vec3 normal;
				if (!TriangleNormal(next[0], next[1], next[2], normal))
					return;
				// Preserve the incident side with respect to the final face,
				// rather than projecting onto an obsolete position in space.
				Vec3 impact[3];
				for (int i = 0; i < 3; ++i)
					impact[i] = old[i] + (next[i] - old[i]) * candidate.time;
				Vec3 impactNormal;
				if (!TriangleNormal(impact[0], impact[1], impact[2], impactNormal))
					return;
				candidate.normal = candidate.normal.Dot(impactNormal) >= 0.f ? normal : -normal;
				candidate.point = next[0];
				candidate.face = f;
				first = candidate.time;
				hit = candidate;
			}
		});
		return first <= 1.f;
	}

private:
	struct Node
	{
		AABB bounds, swept;
		uint32 begin = 0, end = 0, left = 0, right = 0;
	};
	struct FaceBounds
	{
		AABB bounds, swept;
		Vec3 normal = ZERO;
		bool valid = false;
	};

	static float DistanceSq(const AABB& box, const Vec3& p)
	{
		const Vec3 d = p - box.max, e = box.min - p;
		const Vec3 gap(std::max(0.f, std::max(d.x, e.x)),
			std::max(0.f, std::max(d.y, e.y)), std::max(0.f, std::max(d.z, e.z)));
		return gap.GetLengthSquared();
	}

	static bool Overlaps(const AABB& a, const AABB& b)
	{
		return a.min.x <= b.max.x && b.min.x <= a.max.x &&
			a.min.y <= b.max.y && b.min.y <= a.max.y &&
			a.min.z <= b.max.z && b.min.z <= a.max.z;
	}

	Vec3 Center(uint32 index) const
	{
		const Face& f = m_faces[index];
		return (m_points[f[0]] + m_points[f[1]] + m_points[f[2]]) / 3.f;
	}

	uint32 Build(uint32 begin, uint32 end)
	{
		const uint32 index = uint32(m_nodes.size());
		m_nodes.emplace_back();
		m_nodes[index].begin = begin;
		m_nodes[index].end = end;
		if (end - begin > 8)
		{
			AABB bounds(AABB::RESET);
			for (uint32 i = begin; i < end; ++i)
				bounds.Add(Center(m_faceOrder[i]));
			const Vec3 size = bounds.GetSize();
			int axis = size.x > size.y ? 0 : 1;
			if (size.z > size[axis])
				axis = 2;
			const uint32 middle = (begin + end) / 2;
			std::nth_element(m_faceOrder.begin() + begin, m_faceOrder.begin() + middle, m_faceOrder.begin() + end,
				[&](uint32 a, uint32 b) { return Center(a)[axis] < Center(b)[axis]; });
			const uint32 left = Build(begin, middle);
			const uint32 right = Build(middle, end);
			m_nodes[index].left = left;
			m_nodes[index].right = right;
		}
		return index;
	}

	void UpdateBounds()
	{
		const bool history = HasHistory();
		m_faceBounds.resize(m_faces.size());
		for (uint32 i = 0; i < m_faces.size(); ++i)
		{
			auto& geometry = m_faceBounds[i];
			const Face& f = m_faces[i];
			geometry.bounds = AABB(m_points[f[0]]);
			geometry.bounds.Add(m_points[f[1]]);
			geometry.bounds.Add(m_points[f[2]]);
			geometry.swept = geometry.bounds;
			if (history)
				for (uint32 v : f)
					geometry.swept.Add(m_previous[v]);
			geometry.valid = TriangleNormal(m_points[f[0]], m_points[f[1]], m_points[f[2]], geometry.normal);
		}
		for (size_t i = m_nodes.size(); i-- > 0;)
		{
			Node& node = m_nodes[i];
			node.bounds.Reset();
			node.swept.Reset();
			if (node.left)
			{
				node.bounds.Add(m_nodes[node.left].bounds);
				node.bounds.Add(m_nodes[node.right].bounds);
				node.swept.Add(m_nodes[node.left].swept);
				node.swept.Add(m_nodes[node.right].swept);
			}
			else
			{
				for (uint32 j = node.begin; j < node.end; ++j)
				{
					const auto& geometry=m_faceBounds[m_faceOrder[j]];
					node.bounds.Add(geometry.bounds);
					node.swept.Add(geometry.swept);
				}
			}
		}
	}

	template<class Callback>
	void VisitNearest(uint32 index, const Vec3& p, float& best, Callback& callback) const
	{
		const Node& node = m_nodes[index];
		if (DistanceSq(node.bounds, p) >= best)
			return;
		if (node.left)
		{
			const bool leftFirst = DistanceSq(m_nodes[node.left].bounds, p) < DistanceSq(m_nodes[node.right].bounds, p);
			VisitNearest(leftFirst ? node.left : node.right, p, best, callback);
			VisitNearest(leftFirst ? node.right : node.left, p, best, callback);
		}
		else
			for (uint32 i = node.begin; i < node.end; ++i)
				callback(m_faceOrder[i]);
	}

	template<class Callback>
	void VisitBounds(uint32 index, const AABB& bounds, bool swept, Callback&& callback) const
	{
		const Node& node = m_nodes[index];
		if (!Overlaps(swept ? node.swept : node.bounds, bounds))
			return;
		if (node.left)
		{
			VisitBounds(node.left, bounds, swept, callback);
			VisitBounds(node.right, bounds, swept, callback);
		}
		else
			for (uint32 i = node.begin; i < node.end; ++i)
			{
				const uint32 face = m_faceOrder[i];
				const auto& geometry = m_faceBounds[face];
				if (Overlaps(swept ? geometry.swept : geometry.bounds, bounds))
					callback(face);
			}
	}

	uint32 m_vertexCount = 0;
	std::vector<Face> m_faces;
	std::vector<FaceBounds> m_faceBounds;
	std::vector<Vec3> m_points, m_previous;
	std::vector<uint32> m_faceOrder;
	std::vector<Node> m_nodes;
};

struct RepairSettings
{
	float clearance = .0005f;
	float searchRadius = .025f;
	float maxCorrection = .025f;
	uint32 passes = 2;
	bool outward = true;           // Closed/oriented solid, or an inner garment with outward winding.
	bool sharedIndices = false;   // For separate material regions of the same vertex buffer.
};

struct RepairStats
{
	uint32 crossingsBefore = 0;
	uint32 crossingsAfter = 0;
	uint32 pointContacts = 0;
	uint32 sweptContacts = 0;
	float depthBefore = 0.f;
	float depthAfter = 0.f;
	float maxCorrection = 0.f;
};

struct SerialBatches
{
	template<class Callback>
	void operator()(size_t count, Callback&& callback) const { callback(size_t(0), count); }
};

// Small, reusable final-position projection. Movable faces and segments are
// authored independently of the collider, and inverse masses are supplied
// by the caller. Zero mass keeps seams, rigid details and strand roots fixed.
// The displacement cap is relative to the input of the entire repair, not
// the number of intersecting triangles or the number of passes.
class Repair
{
public:
	template<class Batches = SerialBatches>
	static uint32 CountCrossings(const TriangleSurface& collider, const std::vector<Vec3>& points,
		const std::vector<Face>& faces, const std::vector<Edge>& edges, bool sharedIndices, Batches batches = {})
	{
		std::atomic<uint32> count{0};
		batches(faces.size(), [&](size_t begin, size_t end)
		{
			uint32 local = 0;
			for (size_t i = begin; i < end; ++i)
			{
				const auto& f = faces[i];
				const Vec3 tri[3] = { points[f[0]], points[f[1]], points[f[2]] };
				collider.VisitCrossings(tri, sharedIndices ? &f : nullptr, [&](const Contact&) { ++local; });
			}
			count.fetch_add(local, std::memory_order_relaxed);
		});
		batches(edges.size(), [&](size_t begin, size_t end)
		{
			uint32 local = 0;
			for (size_t i = begin; i < end; ++i)
			{
				const auto& edge = edges[i];
				Contact hit;
				if (collider.Crosses(points[edge[0]], points[edge[1]], hit))
					++local;
			}
			count.fetch_add(local, std::memory_order_relaxed);
		});
		return count.load(std::memory_order_relaxed);
	}

	template<class Batches = SerialBatches>
	static RepairStats Apply(const TriangleSurface& collider, std::vector<Vec3>& points,
		const std::vector<Face>& faces, const std::vector<Edge>& edges, const std::vector<float>& inverseMass,
		const RepairSettings& settings, const std::vector<Vec3>* previous = nullptr, Batches batches = {},
		const std::vector<uint32>* particleIds = nullptr)
	{
		RepairStats result;
		if (!collider.IsReady() || points.empty() ||
			(!inverseMass.empty() && inverseMass.size() != points.size()) ||
			!(settings.clearance >= 0.f && settings.searchRadius >= settings.clearance && settings.maxCorrection >= 0.f))
			return result;
		for (const auto& face : faces)
			for (uint32 i : face)
				if (i >= points.size())
					return result;
		for (const auto& edge : edges)
			for (uint32 i : edge)
				if (i >= points.size())
					return result;
		for (const auto& point : points)
			if (!point.IsValid())
				return result;
		std::vector<int> first, next;
		if (particleIds)
		{
			if (particleIds->size()!=points.size())
				return result;
			first.assign(points.size(),-1);
			next.resize(points.size());
			for (uint32 i=0;i<points.size();++i)
			{
				const uint32 particle=(*particleIds)[i];
				if (particle>=first.size())
					return result;
				if (!inverseMass.empty() && first[particle]>=0 && inverseMass[i]!=inverseMass[first[particle]])
					return result;
				next[i]=first[particle];
				first[particle]=int(i);
			}
		}
		const std::vector<Vec3> initial = points;
		auto weight = [&](uint32 i) { return inverseMass.empty() ? 1.f : clamp_tpl(inverseMass[i], 0.f, 1.f); };
		auto move = [&](uint32 i, const Vec3& delta)
		{
			Vec3 displacement = points[i] + delta * weight(i) - initial[i];
			displacement.ClampLength(settings.maxCorrection);
			if (particleIds)
			{
				// A particle may drive multiple UV seam vertices or both
				// sides of a hair ribbon. Preserve their authored separation.
				for (int v=first[(*particleIds)[i]];v>=0;v=next[v])
					points[v]=initial[v]+displacement;
			}
			else
				points[i] = initial[i] + displacement;
		};
		auto pointContact = [&](uint32 i, Vec3& delta)
		{
			Contact contact;
			if (!collider.Closest(points[i], settings.searchRadius, contact))
				return 0.f;
			const Vec3 difference = points[i] - contact.point;
			const bool inside = settings.outward && difference.Dot(contact.normal) < 0.f;
			const float depth = settings.clearance + (inside ? contact.distance : -contact.distance);
			if (depth <= 0.f)
				return 0.f;
			Vec3 direction = difference.GetNormalizedSafe(contact.normal);
			if (inside)
				direction = -direction;
			delta = direction * depth;
			return depth;
		};
		auto projectPlane = [&](const Contact& hit, const uint32* indices, unsigned count)
		{
			Vec3 normal = hit.normal;
			if (!settings.outward)
			{
				float side = 0.f;
				for (unsigned i = 0; i < count; ++i)
					side += (initial[indices[i]] - hit.point).Dot(normal);
				if (side < 0.f)
					normal = -normal;
			}
			for (unsigned j = 0; j < count; ++j)
			{
				const uint32 v = indices[j];
				const float depth = settings.clearance - (points[v] - hit.point).Dot(normal);
				if (depth > 0.f && weight(v) > 0.f)
					move(v, normal * depth);
			}
		};

		struct Candidate { Vec3 delta = ZERO; float depth = 0.f; };
		std::vector<Candidate> candidates(points.size());
		auto gatherPoints = [&]()
		{
			batches(points.size(), [&](size_t begin, size_t end)
			{
				for (size_t i = begin; i < end; ++i)
					candidates[i].depth = weight(uint32(i)) > 0.f ? pointContact(uint32(i), candidates[i].delta) : 0.f;
			});
		};
		result.crossingsBefore = CountCrossings(collider, points, faces, edges, settings.sharedIndices, batches);
		gatherPoints();
		for (uint32 i = 0; i < points.size(); ++i)
		{
			const auto& candidate = candidates[i];
			if (candidate.depth <= 0.f)
				continue;
			++result.pointContacts;
			result.depthBefore = std::max(result.depthBefore, candidate.depth);
			if (settings.passes)
				move(i, candidate.delta);
		}
		if (!settings.passes || settings.maxCorrection == 0.f)
		{
			result.crossingsAfter = result.crossingsBefore;
			result.depthAfter = result.depthBefore;
			return result;
		}
		if (previous && previous->size() == points.size() && collider.HasHistory())
		{
			batches(points.size(), [&](size_t begin, size_t end)
			{
				for (size_t i = begin; i < end; ++i)
				{
					auto& candidate = candidates[i];
					candidate.depth = 0.f;
					// Resolve discontinuous poses discretely.
					if (weight(uint32(i)) <= 0.f || ((*previous)[i] - initial[i]).GetLengthSquared() > .04f)
						continue;
					Contact hit;
					if (!collider.Sweep((*previous)[i], initial[i], hit))
						continue;
					if (settings.outward)
					{
						Vec3 normal;
						const auto& vertices = collider.Points();
						if (!TriangleNormal(vertices[hit.face[0]], vertices[hit.face[1]], vertices[hit.face[2]], normal) ||
							hit.normal.Dot(normal) < 0.f)
							continue; // Inside-to-outside motion is allowed.
					}
					candidate.depth = settings.clearance - (initial[i] - hit.point).Dot(hit.normal);
					candidate.delta = hit.normal * std::max(0.f,settings.clearance-(points[i]-hit.point).Dot(hit.normal));
				}
			});
			for (uint32 i = 0; i < points.size(); ++i)
			{
				if (candidates[i].depth > 0.f)
				{
					move(i, candidates[i].delta);
					++result.sweptContacts;
					result.depthBefore = std::max(result.depthBefore, candidates[i].depth);
				}
			}
		}
		if (!result.crossingsBefore && !result.pointContacts && !result.sweptContacts)
			return result;
		for (uint32 pass = 0; pass < settings.passes; ++pass)
		{
			if (pass)
			{
				gatherPoints();
				for (uint32 i = 0; i < points.size(); ++i)
					if (candidates[i].depth > 0.f)
						move(i, candidates[i].delta);
			}
			for (const auto& f : faces)
			{
				if (weight(f[0]) + weight(f[1]) + weight(f[2]) <= 0.f)
					continue;
				const Vec3 tri[3] = { points[f[0]], points[f[1]], points[f[2]] };
				collider.VisitCrossings(tri, settings.sharedIndices ? &f : nullptr, [&](const Contact& hit)
				{
					projectPlane(hit, f.data(), 3);
				});
			}
			for (const auto& edge : edges)
			{
				if (weight(edge[0]) + weight(edge[1]) <= 0.f)
					continue;
				Contact hit;
				if (collider.Crosses(points[edge[0]], points[edge[1]], hit))
					projectPlane(hit, edge.data(), 2);
			}
		}
		result.crossingsAfter = CountCrossings(collider, points, faces, edges, settings.sharedIndices, batches);
		if (result.crossingsAfter > result.crossingsBefore)
		{
			// Multiple simultaneous constraints can fold an adjacent triangle.
			// Backtrack the projection rather than introduce new intersections.
			const std::vector<Vec3> projected = points;
			for (float t : { .5f, .25f, .125f })
			{
				for (size_t i = 0; i < points.size(); ++i)
					points[i] = initial[i] + (projected[i] - initial[i]) * t;
				result.crossingsAfter = CountCrossings(collider, points, faces, edges, settings.sharedIndices, batches);
				if (result.crossingsAfter <= result.crossingsBefore)
					break;
			}
			if (result.crossingsAfter > result.crossingsBefore)
			{
				points = initial;
				result.crossingsAfter = result.crossingsBefore;
			}
		}
		gatherPoints();
		for (uint32 i = 0; i < points.size(); ++i)
		{
			if (weight(i) <= 0.f)
				continue;
			result.depthAfter = std::max(result.depthAfter, candidates[i].depth);
			result.maxCorrection = std::max(result.maxCorrection, (points[i] - initial[i]).GetLength());
		}
		return result;
	}
};
}
}
