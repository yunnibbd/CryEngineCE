#pragma once

#include <CryAnimation/TriangleSelfCollision.h>
#include <map>
#include <queue>

namespace CryAnimation
{
namespace SurfaceCollision
{
struct LayeredClothSettings
{
	float clearance = .0004f;
	float patchSize = .025f;
	float maxStep = .002f;
	float maxCorrection = .012f;
	float maxStretch = 1.5f;
	float bodySearchRadius = .09f;
	float supportRadius = .012f;
	uint32 passes = 3;
	uint32 maxPatches = 0; // zero permits a complete pass
	bool preventTunneling = true;
	// Retain authored intersections in diagnostics but prioritize contacts
	// introduced or made worse by animation. This mode is useful for imported
	// garments with pre-existing seams, decorations and invalid source faces.
	bool prioritizeAnimationContacts = false;
};

struct ClothContactCounts
{
	uint32 self = 0, layers = 0, body = 0;
	uint32 Total() const { return self + layers + body; }
};

struct ClothContactAudit
{
	ClothContactCounts authored, crossing, inherited, introduced, aggravated, swept;
	// Pairs absent from the skinned input and absent from the authored mesh.
	ClothContactCounts correctionIntroduced;
	// A moving contact contour may cross an adjacent material triangle. Keep
	// exact pair counts above, and separately identify locally transferred
	// contacts versus previously disjoint material neighbourhoods.
	ClothContactCounts adjacentSource, unrelatedCorrection;
};

struct LayeredClothStats
{
	uint32 selfBefore = 0, selfAfter = 0;
	uint32 layersBefore = 0, layersAfter = 0;
	uint32 bodyBefore = 0, bodyAfter = 0;
	uint32 patches = 0, accepted = 0, mappedAccepted = 0, rolledBack = 0;
	uint32 strainBlocked = 0, bodyBlocked = 0, topologyBlocked = 0, tunnelBlocked = 0;
	float maxCorrection = 0.f;
	ClothContactAudit before, after;
};

struct ClothProposalStats
{
	uint32 clippedParticles = 0;
	uint32 passes = 0;
	bool retained = false;
	ClothContactAudit audit;
};

struct AdaptiveClothProposalSettings
{
	float maxStretch = 1.10f;
	float quantileStretch = 1.03f;
	uint32 passes = 10;
};

struct AdaptiveClothProposalStats
{
	uint32 requestedParticles = 0, retainedParticles = 0, clippedParticles = 0;
	uint32 supportParticles = 0;
	uint32 passes = 0, blockedContacts = 0, blockedStrain = 0;
	float requestedMotion = 0.f, retainedMotion = 0.f;
	bool verified = false, restoredInput = false;
};

// Length constraints refer to the skinned frame, not to a previously
// stretched correction. Existing strain violations may be reduced without
// allowing new over-stretched edges or an increase in either 99th-percentile
// order statistic. All distances are in metres.
class ClothStrainEnvelope
{
public:
	struct Limit
	{
		float reference = 0.f;
		float minimum = 0.f, maximum = 0.f;
		float strain = 1.f;
	};
	using QuantileChange = std::array<int, 2>;

	ClothStrainEnvelope(const std::vector<Edge>& edges, const std::vector<Vec3>& reference,
	                    const std::vector<Vec3>& baseline, float maxStretch, float quantileFloor = 1.f)
	{
		m_limits.resize(edges.size());
		std::vector<float> ratios;
		for (size_t i = 0; i < edges.size(); ++i)
		{
			const auto& edge = edges[i];
			const float restLength = (reference[edge[1]] - reference[edge[0]]).GetLength();
			const float length = (baseline[edge[1]] - baseline[edge[0]]).GetLength();
			// Coincident render seams and negligible sliver edges have no
			// meaningful strain ratio. Protect their absolute length instead.
			if (restLength < .00025f)
			{
				m_limits[i] = { 0.f, 0.f, std::max(length, .00025f), 1.f };
				continue;
			}
			const float existing = Strain(length, restLength);
			// Leave room for rounding when positions are written back to the
			// float render stream. An already severe edge can only improve.
			const float bound = std::max(existing, std::max(1.f, maxStretch - .0002f));
			m_limits[i] = { restLength, std::min(length, restLength / bound),
			                std::max(length, restLength * bound), bound };
			ratios.push_back(existing);
		}
		if (!ratios.empty())
		{
			const size_t low = size_t(double(ratios.size() - 1) * .99);
			const size_t high = std::min(low + 1, ratios.size() - 1);
			std::nth_element(ratios.begin(), ratios.begin() + low, ratios.end());
			// A rigid translation of a float mesh can change an edge ratio
			// by a few ULPs. Match the full-mesh percentile check's tolerance.
			m_quantile[0] = ratios[low] + 1.e-6f;
			m_quantile[1] = (high == low ? ratios[low] :
			                *std::min_element(ratios.begin() + high, ratios.end())) + 1.e-6f;
			for (float& quantile : m_quantile) quantile = std::max(quantile, quantileFloor);
		}
	}

	const Limit& Get(size_t i) const { return m_limits[i]; }

	bool Check(size_t index, float before, float after, QuantileChange& change) const
	{
		const auto& edge = m_limits[index];
		if (!edge.reference)
			return after <= edge.maximum || after <= before;
		const float a = Strain(before, edge.reference), b = Strain(after, edge.reference);
		if (b > edge.strain && b > a)
			return false;
		for (unsigned i = 0; i < 2; ++i)
			change[i] += int(b > m_quantile[i]) - int(a > m_quantile[i]);
		return true;
	}

	// Whole-mesh acceptance for a proposal from a simulation backend. Use
	// the same material edges and interpolated percentile for every caller.
	static bool Preserves(const std::vector<Edge>& edges, const std::vector<Vec3>& reference,
	                      const std::vector<Vec3>& baseline, const std::vector<Vec3>& candidate,
	                      float maxStretch = 1.5f, float quantileFloor = 1.f)
	{
		std::vector<float> before, after;
		before.reserve(edges.size()); after.reserve(edges.size());
		for (const auto& edge : edges)
		{
			const float length = (reference[edge[1]] - reference[edge[0]]).GetLength();
			if (length < .00025f) continue;
			const float a = Strain((baseline[edge[1]] - baseline[edge[0]]).GetLength(), length);
			const float b = Strain((candidate[edge[1]] - candidate[edge[0]]).GetLength(), length);
			if ((a <= maxStretch && b > maxStretch) || (a > maxStretch && b > a + 1.e-4f)) return false;
			before.push_back(a); after.push_back(b);
		}
		if (before.empty()) return true;
		const auto p99 = [](std::vector<float>& values)
		{
			const double index = double(values.size() - 1) * .99;
			const size_t low = size_t(index), high = std::min(low + 1, values.size() - 1);
			std::nth_element(values.begin(), values.begin() + low, values.end());
			const float first = values[low];
			const float second = high == low ? first : *std::min_element(values.begin() + high, values.end());
			return first + float(index - low) * (second - first);
		};
		return p99(after) <= std::max(p99(before), quantileFloor) + 1.e-6f;
	}

private:
	static float Strain(float length, float reference)
	{
		const float ratio = length / reference;
		return std::max(ratio, 1.f / std::max(ratio, 1.e-8f));
	}
	std::vector<Limit> m_limits;
	std::array<float, 2> m_quantile{};
};

// Actor-local residual contact solver. Group zero is a kinematic skin;
// positive IDs identify distinct cloth layers. A sewn or split UV vertex
// can share a displacement with its copies without removing the real
// collision triangles. The solver does not own any renderer or animation
// resource, so the same entry point can be used after skinning by a native
// cloth component or by a procedural character.
class LayeredClothCollision
{
	using Pair = std::array<uint32, 2>;
	using Points = std::vector<Vec3>;
	using GroupPair = std::array<uint32, 2>;
	using Cell = std::array<int64, 3>;

	struct ContactError
	{
		int count = 0;
		double energy = 0.;
		int swept = 0;
		double sweptEnergy = 0.;
	};
	struct PatchVertex
	{
		uint32 particle;
		Vec3 target = ZERO;
		float weight = 0.f;
		float distance = FLT_MAX;
		uint32 seed = 0;
	};

	TriangleSurface m_surface, m_body;
	Points m_bind;
	std::vector<uint32> m_groups, m_seams, m_particles;
	std::vector<Edge> m_edges;
	std::vector<std::vector<uint32>> m_members, m_neighbors, m_facesByParticle, m_edgesByParticle;
	std::vector<std::vector<uint32>> m_faceNeighbors;
	std::map<uint32, std::vector<uint32>> m_adaptiveEdgesByGroup;
	std::vector<uint32> m_skin;
	std::map<Pair, double> m_sourceContacts;
	bool m_sourceContactsReady = false;
	bool m_ready = false;

	static Triangle At(const Points& points, const Face& face)
	{
		return { points[face[0]], points[face[1]], points[face[2]] };
	}

	bool Collidable(uint32 a, uint32 b) const
	{
		if (!m_groups[a] && !m_groups[b])
			return false;
		const auto& faces = m_surface.Faces();
		for (uint32 i : faces[a])
			for (uint32 j : faces[b])
				if (m_seams[i] == m_seams[j])
					return false;
		return true;
	}

	GroupPair Groups(const Pair& pair) const
	{
		const uint32 a = m_groups[pair[0]], b = m_groups[pair[1]];
		return { std::min(a, b), std::max(a, b) };
	}

	// Use the authored incident side where neighbouring layers were disjoint
	// before skinning. Fall back to the minimum separating axis for remote
	// panels that have come together only as a result of the pose.
	bool ReferenceSeparation(const Pair& pair, const Triangle& a, const Triangle& b,
	                         float radius, Vec3& normal, float& depth) const
	{
		const bool firstInner = m_groups[pair[0]] < m_groups[pair[1]];
		const auto& faces = m_surface.Faces();
		const Triangle restInner = At(m_bind, faces[pair[firstInner ? 0 : 1]]);
		const Triangle restOuter = At(m_bind, faces[pair[firstInner ? 1 : 0]]);
		Vec3 referenceNormal;
		if (!TriangleNormal(restInner[0], restInner[1], restInner[2], referenceNormal)) return false;
		float lo = FLT_MAX, hi = -FLT_MAX;
		for (const auto& v : restOuter)
		{
			const float distance = (v - restInner[0]).Dot(referenceNormal);
			lo = std::min(lo, distance); hi = std::max(hi, distance);
		}
		if (lo <= 1.e-6f && hi >= -1.e-6f) return false;
		if (ClosestTrianglePair(restInner, restOuter, radius * radius).distanceSq >= radius * radius) return false;
		const Triangle& inner = firstInner ? a : b;
		if (!TriangleNormal(inner[0], inner[1], inner[2], normal)) return false;
		if ((hi < 0.f) != firstInner) normal = -normal;
		lo = FLT_MAX; hi = -FLT_MAX;
		for (unsigned i = 0; i < 3; ++i)
		{
			lo = std::min(lo, (a[i] - inner[0]).Dot(normal));
			hi = std::max(hi, (b[i] - inner[0]).Dot(normal));
		}
		depth = hi - lo;
		return depth >= 0.f;
	}

	static double CrossingEnergy(const Triangle& a, const Triangle& b)
	{
		Vec3 normal;
		float depth;
		if (!TriangleSeparation(a, b, normal, depth))
			depth = 0.f;
		std::array<Vec3, 6> points;
		unsigned count = 0;
		for (unsigned direction = 0; direction < 2; ++direction)
		{
			const auto& edges = direction ? a : b;
			const auto& face = direction ? b : a;
			for (unsigned i = 0; i < 3; ++i)
			{
				Contact hit;
				if (SegmentCrossesTriangle(edges[i], edges[(i + 1) % 3], face[0], face[1], face[2], hit))
					points[count++] = hit.point;
			}
		}
		float contourSq = 0.f;
		for (unsigned i = 0; i < count; ++i)
			for (unsigned j = 0; j < i; ++j)
				contourSq = std::max(contourSq, (points[i] - points[j]).GetLengthSquared());
		return double(std::max(0.f, depth)) * std::max(0.f, depth) + contourSq;
	}

	static bool SweptBoundsOverlap(const Triangle& a, const Triangle& b, const Triangle& nextA, const Triangle& nextB)
	{
		AABB x(a[0]), y(b[0]);
		for (unsigned i = 0; i < 3; ++i)
		{
			x.Add(a[i]); x.Add(nextA[i]);
			y.Add(b[i]); y.Add(nextB[i]);
		}
		return x.min.x <= y.max.x && y.min.x <= x.max.x &&
		       x.min.y <= y.max.y && y.min.y <= x.max.y &&
		       x.min.z <= y.max.z && y.min.z <= x.max.z;
	}

	static double MotionEnergy(const Triangle& a, const Triangle& b, const Triangle& oldA, const Triangle& oldB)
	{
		if (!SweptBoundsOverlap(oldA, oldB, a, b) || TrianglesCross(oldA, oldB)) return 0.;
		double energy = 0.;
		TriangleSelfCollision::SweptContacts(a, b, oldA, oldB, 0.f,
			[&](const Barycentric&, const Barycentric&, const Vec3&, float depth)
			{ energy = std::max(energy, double(depth) * depth); }, 1.e-12f);
		return energy;
	}

	ContactError MeasurePair(const Pair& pair, const Triangle& a, const Triangle& b, const Points* previous) const
	{
		if (TrianglesCross(a, b)) return { 1, CrossingEnergy(a, b) };
		ContactError result;
		if (previous)
		{
			const auto& faces = m_surface.Faces();
			result.sweptEnergy = MotionEnergy(a, b, At(*previous, faces[pair[0]]), At(*previous, faces[pair[1]]));
			result.swept = result.sweptEnergy > 0.;
		}
		return result;
	}

	static bool Aggravated(double source, double current)
	{
		// Squared penetration/contour energy. Allow sub-millimetre numerical
		// noise without treating a larger authored overlap as a free contact.
		return current > source + std::max(1.e-8, source * .02);
	}

	template<class Contains>
	bool AdjacentContact(const Pair& pair, Contains contains) const
	{
		for (uint32 a : m_faceNeighbors[pair[0]]) for (uint32 b : m_faceNeighbors[pair[1]])
			if (a != b && contains(Pair{std::min(a,b),std::max(a,b)})) return true;
		return false;
	}

	template<class Batches>
	std::vector<Pair> Scan(const Points& positions, Batches batches, bool clothFirst = false, const Points* previous = nullptr,
	                       bool sortPairs = false)
	{
		if (previous && !m_surface.Refit(*previous, false, true)) return {};
		if (!m_surface.Refit(positions, previous != nullptr, previous == nullptr))
			return {};
		const auto& faces = m_surface.Faces();
		std::vector<std::vector<uint32>> contacts(faces.size());
		batches(faces.size(), [&](size_t first, size_t last)
		{
			for (uint32 i = uint32(first); i < last; ++i)
			{
				if (clothFirst && !m_groups[i]) continue;
				const auto triangle = At(positions, faces[i]);
				const auto visit = [&](uint32 j)
				{
					if (!Collidable(i, j)) return;
					const auto other = At(positions, faces[j]);
					if (i < j ? TrianglesCross(triangle, other) : TrianglesCross(other, triangle))
						contacts[i].push_back(j);
					else if (previous && MotionEnergy(triangle, other, At(*previous, faces[i]), At(*previous, faces[j])) > 0.)
						contacts[i].push_back(j);
				};
				if (clothFirst)
					m_surface.VisitFaceCandidates(i, 0.f, previous != nullptr, [&](uint32 j)
					{
						// Skin/skin pairs never participate. Start each skin
						// contact from its fabric face; retain unique fabric pairs.
						if (!m_groups[j] || j > i) visit(j);
					});
				else m_surface.VisitSelfCandidates(i, 0.f, previous != nullptr, visit);
			}
		});
		std::vector<Pair> result;
		for (uint32 i = 0; i < faces.size(); ++i)
			for (uint32 j : contacts[i])
				result.push_back({ std::min(i, j), std::max(i, j) });
		if (clothFirst || previous || sortPairs) std::sort(result.begin(), result.end());
		return result;
	}

	void Increment(ClothContactCounts& counts, const Pair& pair) const
	{
		const auto group = Groups(pair);
		if (!group[0]) ++counts.body;
		else if (group[0] == group[1]) ++counts.self;
		else ++counts.layers;
	}

	template<class Batches>
	void PrepareSourceContacts(Batches batches)
	{
		if (m_sourceContactsReady) return;
		const auto pairs = Scan(m_bind, batches, true);
		const auto& faces = m_surface.Faces();
		for (const auto& pair : pairs)
			m_sourceContacts.emplace(pair, CrossingEnergy(At(m_bind, faces[pair[0]]), At(m_bind, faces[pair[1]])));
		m_sourceContactsReady = true;
	}

	ClothContactAudit Classify(const Points& positions, const std::vector<Pair>& contacts, const Points* previous,
	                          const std::vector<Pair>* correctionBaseline = nullptr) const
	{
		ClothContactAudit audit;
		const auto& faces = m_surface.Faces();
		for (const auto& original : m_sourceContacts) Increment(audit.authored, original.first);
		for (const auto& pair : contacts)
		{
			const auto error = MeasurePair(pair, At(positions, faces[pair[0]]), At(positions, faces[pair[1]]), previous);
			if (error.swept) Increment(audit.swept, pair);
			if (!error.count) continue;
			Increment(audit.crossing, pair);
			const auto original = m_sourceContacts.find(pair);
			if (original == m_sourceContacts.end())
			{
				Increment(audit.introduced, pair);
				const bool adjacentSource = AdjacentContact(pair, [&](const Pair& p) { return m_sourceContacts.find(p) != m_sourceContacts.end(); });
				if (adjacentSource) Increment(audit.adjacentSource, pair);
				if (correctionBaseline && !std::binary_search(correctionBaseline->begin(), correctionBaseline->end(), pair))
				{
					Increment(audit.correctionIntroduced, pair);
					if (!adjacentSource && !AdjacentContact(pair, [&](const Pair& p)
					    { return std::binary_search(correctionBaseline->begin(), correctionBaseline->end(), p); }))
						Increment(audit.unrelatedCorrection, pair);
				}
			}
			else
			{
				Increment(audit.inherited, pair);
				if (Aggravated(original->second, error.energy)) Increment(audit.aggravated, pair);
			}
		}
		return audit;
	}

	bool Active(const Pair& pair, const Points& positions, const Points* previous) const
	{
		const auto original = m_sourceContacts.find(pair);
		if (original == m_sourceContacts.end()) return true;
		const auto& faces = m_surface.Faces();
		const auto error = MeasurePair(pair, At(positions, faces[pair[0]]), At(positions, faces[pair[1]]), previous);
		return error.swept || (error.count && Aggravated(original->second, error.energy));
	}

	void Count(const std::vector<Pair>& contacts, uint32& self, uint32& layers, uint32& body) const
	{
		self = layers = body = 0;
		for (const auto& contact : contacts)
		{
			const auto group = Groups(contact);
			if (!group[0]) ++body;
			else if (group[0] == group[1]) ++self;
			else ++layers;
		}
	}

	static void Unique(std::vector<uint32>& items)
	{
		std::sort(items.begin(), items.end());
		items.erase(std::unique(items.begin(), items.end()), items.end());
	}

	// Scale a displacement along its original direction so that both the
	// immutable broad-phase snapshot and the total correction remain valid.
	static void LimitMove(Vec3& delta, const Vec3& offset, float radius)
	{
		if ((offset + delta).GetLengthSquared() <= radius * radius)
			return;
		const double a = delta.GetLengthSquared();
		if (a <= 1.e-20)
			return;
		const double b = offset.Dot(delta), c = double(offset.GetLengthSquared()) - double(radius) * radius;
		delta *= float(clamp_tpl((-b + sqrt(std::max(0., b * b - a * c))) / a, 0., 1.));
	}

	float BodyDepth(const Vec3& point, const LayeredClothSettings& settings) const
	{
		Contact hit;
		if (!m_body.Closest(point, settings.bodySearchRadius, hit))
			return 0.f;
		return std::max(0.f, -(point - hit.point).Dot(hit.normal) - settings.clearance);
	}

	bool RepairPatch(Points& positions, const Points& entry, const Points& snapshot,
	                 const std::vector<float>& mass, const ClothStrainEnvelope& strain,
	                 const std::vector<Pair>& contacts, std::vector<int32>& lookup,
	                 const LayeredClothSettings& settings, bool referenceSide, const Points* preferred,
	                 std::vector<float>& baselineBodyDepth, double& bodyDepthChange,
	                 LayeredClothStats& stats, uint32 activeGroup = ~0u, const Points* previous = nullptr,
	                 const std::vector<Pair>* referenceContacts = nullptr)
	{
		const auto& faces = m_surface.Faces();
		std::vector<PatchVertex> patch;
		auto add = [&](uint32 particle) -> PatchVertex&
		{
			int32& index = lookup[particle];
			if (index < 0)
			{
				index = int32(patch.size());
				patch.push_back({ particle });
			}
			return patch[index];
		};

		// Solve all of the contacting layers in this region together. Mass
		// belongs to the shared particle; skin and authored anchors stay fixed.
		for (const auto& pair : contacts)
		{
			const Face& f = faces[pair[0]], &g = faces[pair[1]];
			const Triangle a = At(positions, f), b = At(positions, g);
			Vec3 normal;
			float depth;
			if (!TrianglesCross(a, b))
			{
				if (!previous) continue;
				const Triangle oldA = At(*previous, f), oldB = At(*previous, g);
				if (TrianglesCross(oldA, oldB)) continue;
				TriangleSelfCollision::SweptContacts(a, b, oldA, oldB, settings.clearance,
					[&](const Barycentric& u, const Barycentric& v, const Vec3& n, float d)
					{
						float total = 0.f;
						for (unsigned side = 0; side < 2; ++side)
						{
							if (activeGroup != ~0u && m_groups[pair[side]] != activeGroup) continue;
							const auto& face = side ? g : f;
							const auto& bary = side ? v : u;
							for (unsigned i = 0; i < 3; ++i) total += mass[m_particles[face[i]]] * bary[i] * bary[i];
						}
						if (total <= 1.e-8f) return;
						for (unsigned side = 0; side < 2; ++side)
						{
							if (activeGroup != ~0u && m_groups[pair[side]] != activeGroup) continue;
							const auto& face = side ? g : f;
							const auto& bary = side ? v : u;
							for (unsigned i = 0; i < 3; ++i)
							{
								const uint32 particle = m_particles[face[i]];
								if (mass[particle] <= 0.f || bary[i] <= 0.f) continue;
								Vec3 delta = n * (d * mass[particle] * bary[i] / total * (side ? -1.f : 1.f));
								delta.ClampLength(settings.maxStep);
								const float weight = delta.GetLengthSquared() + 1.e-12f;
								auto& item = add(particle);
								item.target += delta * weight;
								item.weight += weight;
							}
						}
					}, 1.e-12f);
				continue;
			}
			if (!TriangleSeparation(a, b, normal, depth)) continue;
			if (!m_groups[pair[0]] || !m_groups[pair[1]])
			{
				const bool skinA = m_groups[pair[0]] == 0;
				const auto& skin = skinA ? a : b;
				if (!TriangleNormal(skin[0], skin[1], skin[2], normal))
					continue;
				if (skinA) normal = -normal;
				const Vec3 origin = skin[0];
				float lo = FLT_MAX, hi = -FLT_MAX;
				for (unsigned i = 0; i < 3; ++i)
				{
					lo = std::min(lo, (a[i] - origin).Dot(normal));
					hi = std::max(hi, (b[i] - origin).Dot(normal));
				}
				depth = hi - lo;
			}
			else if (referenceSide && m_groups[pair[0]] != m_groups[pair[1]])
			{
				Vec3 side;
				float separation;
				if (ReferenceSeparation(pair, a, b, settings.patchSize * 2.f, side, separation))
				{
					normal = side;
					depth = separation;
				}
			}
			depth = std::max(0.f, depth) + settings.clearance;
			float totalMass = 0.f;
			for (unsigned side = 0; side < 2; ++side)
				if (activeGroup == ~0u || m_groups[pair[side]] == activeGroup)
					for (uint32 vertex : side ? g : f) totalMass += mass[m_particles[vertex]];
			if (totalMass <= 1.e-8f) continue;
			for (unsigned side = 0; side < 2; ++side)
			{
				if (activeGroup != ~0u && m_groups[pair[side]] != activeGroup) continue;
				for (uint32 vertex : side ? g : f)
				{
					const uint32 particle = m_particles[vertex];
					if (mass[particle] <= 0.f) continue;
					Vec3 delta = normal * (depth * mass[particle] * 3.f / totalMass * (side ? -1.f : 1.f));
					delta.ClampLength(settings.maxStep);
					const float weight = delta.GetLengthSquared() + 1.e-12f;
					auto& v = add(particle);
					v.target += delta * weight;
					v.weight += weight;
				}
			}
		}
		if (patch.empty()) return false;

		// Extend the contact support along the material neighbourhood. This
		// spreads a correction over a panel instead of pulling a single tip.
		// Distance on the material graph makes the correction footprint
		// independent of the render mesh's tessellation density.
		using Route = std::pair<float, uint32>;
		std::priority_queue<Route, std::vector<Route>, std::greater<Route>> routes;
		for (uint32 i = 0; i < patch.size(); ++i)
		{
			patch[i].distance = 0.f;
			patch[i].seed = i;
			routes.emplace(0.f, i);
		}
		while (!routes.empty())
		{
			const auto route = routes.top(); routes.pop();
			const auto source = patch[route.second];
			if (route.first > source.distance) continue;
			for (uint32 neighbor : m_neighbors[source.particle])
			{
				if (mass[neighbor] <= 0.f) continue;
				const float edgeLength = (m_bind[neighbor] - m_bind[source.particle]).GetLength();
				const float distance = source.distance + std::max(edgeLength, .00025f);
				if (distance >= settings.supportRadius) continue;
				auto& node = add(neighbor);
				if (distance >= node.distance) continue;
				node.distance = distance;
				node.seed = source.seed;
				routes.emplace(distance, uint32(lookup[neighbor]));
			}
		}
		Points target(patch.size(), Vec3(ZERO));
		for (size_t i = 0; i < patch.size(); ++i)
			if (patch[i].weight > 0.f) target[i] = patch[i].target / patch[i].weight;
		const auto distribute = [&](const Points& seed)
		{
			Points base = seed;
			for (size_t i = 0; i < patch.size(); ++i)
			{
				const float t = clamp_tpl(patch[i].distance / settings.supportRadius, 0.f, 1.f);
				base[i] = seed[patch[i].seed] * ((1.f - t) * (1.f - t) * (1.f + 2.f * t));
			}
			Points field = base, smooth = base;
			for (unsigned iteration = 0; iteration < 4; ++iteration)
			{
				for (size_t i = 0; i < patch.size(); ++i)
				{
					const auto& neighbors = m_neighbors[patch[i].particle];
					Vec3 average = ZERO;
					for (uint32 n : neighbors)
						if (lookup[n] >= 0) average += field[lookup[n]];
					if (!neighbors.empty()) average /= float(neighbors.size());
					smooth[i] = base[i] * .65f + average * .35f;
				}
				field.swap(smooth);
			}
			return field;
		};
		target = distribute(target);
		Points guided;
		if (preferred)
		{
			// The physical proxy and visible mesh have different topology.
			// Transfer a mapped simulation displacement locally through the
			// same contact and strain constraints as a direct projection.
			guided.assign(patch.size(), Vec3(ZERO));
			for (size_t i = 0; i < patch.size(); ++i)
				if (patch[i].weight > 0.f)
				{
					const auto& members = m_members[patch[i].particle];
					for (uint32 v : members) guided[i] += (*preferred)[v] - positions[v];
					guided[i] /= float(members.size());
					guided[i].ClampLength(settings.maxStep);
				}
			guided = distribute(guided);
		}

		std::vector<uint32> affectedFaces, affectedEdges;
		for (const auto& v : patch)
		{
			const auto& f = m_facesByParticle[v.particle];
			affectedFaces.insert(affectedFaces.end(), f.begin(), f.end());
			const auto& e = m_edgesByParticle[v.particle];
			affectedEdges.insert(affectedEdges.end(), e.begin(), e.end());
		}
		Unique(affectedFaces); Unique(affectedEdges);
		std::vector<Pair> candidates;
		for (uint32 i : affectedFaces)
			m_surface.VisitFaceCandidates(i, settings.maxStep * 2.f + 1.e-6f, previous != nullptr, [&](uint32 j)
			{
				if (Collidable(i, j)) candidates.push_back({ std::min(i, j), std::max(i, j) });
			});
		std::sort(candidates.begin(), candidates.end());
		candidates.erase(std::unique(candidates.begin(), candidates.end()), candidates.end());

		// Cache the old narrow phase of every potentially changed pair. The
		// snapshot's inflated bounds also cover pairs moved by earlier edits.
		std::vector<ContactError> before(candidates.size());
		for (size_t i = 0; i < candidates.size(); ++i)
		{
			const auto& pair = candidates[i];
			const Triangle a = At(positions, faces[pair[0]]), b = At(positions, faces[pair[1]]);
			before[i] = MeasurePair(pair, a, b, previous);
		}
		std::vector<std::pair<uint32, float>> skinDepths;
		if (m_body.IsReady())
			for (const auto& v : patch)
				for (uint32 member : m_members[v.particle])
				{
					if (baselineBodyDepth[member] < 0.f) baselineBodyDepth[member] = BodyDepth(entry[member], settings);
					skinDepths.push_back({ member, BodyDepth(positions[member], settings) });
				}

		Points moves = target;
		const auto offset = [&](uint32 v)
		{
			const int32 index = lookup[m_particles[v]];
			return index < 0 ? Vec3(ZERO) : moves[index];
		};
		const auto limit = [&](size_t i)
		{
			const uint32 v = patch[i].particle;
			LimitMove(moves[i], positions[v] - snapshot[v], settings.maxStep);
			LimitMove(moves[i], positions[v] - entry[v], settings.maxCorrection);
		};
		const auto nextTriangle = [&](const Face& f)
		{
			return Triangle{ positions[f[0]] + offset(f[0]), positions[f[1]] + offset(f[1]), positions[f[2]] + offset(f[2]) };
		};

		bool accepted = false;
		const Points* proposals[] = { preferred ? &guided : &target, &target };
		const unsigned proposalCount = preferred ? 2u : 1u;
		for (unsigned proposal = 0; proposal < proposalCount && !accepted; ++proposal)
		for (float scale : { 1.f, .5f, .25f, .125f, .0625f })
		{
			for (size_t i = 0; i < patch.size(); ++i) { moves[i] = (*proposals[proposal])[i] * scale; limit(i); }
			// Project the trial into the exact per-edge length envelope. The
			// final check below is still required after competing constraints.
			for (unsigned iteration = 0; iteration < 4; ++iteration)
				for (uint32 index : affectedEdges)
				{
					const auto& bounds = strain.Get(index);
					const auto& edge = m_edges[index];
					const uint32 a = m_particles[edge[0]], b = m_particles[edge[1]];
					const int32 i = lookup[a], j = lookup[b];
					if (a == b) continue;
					const float wa = i < 0 ? 0.f : mass[a], wb = j < 0 ? 0.f : mass[b];
					const Vec3 direction = positions[edge[1]] + offset(edge[1]) - positions[edge[0]] - offset(edge[0]);
					const float length = direction.GetLength();
					if (length < 1.e-9f || wa + wb <= 0.f) continue;
					const float desired = clamp_tpl(length, bounds.minimum, bounds.maximum);
					const Vec3 correction = direction * ((length - desired) / (length * (wa + wb)));
					if (i >= 0) { moves[i] += correction * wa; limit(i); }
					if (j >= 0) { moves[j] -= correction * wb; limit(j); }
				}
			ClothStrainEnvelope::QuantileChange quantile{};
			bool valid = true;
			for (uint32 index : affectedEdges)
			{
				const auto& e = m_edges[index];
				const Vec3 direction = positions[e[1]] - positions[e[0]];
				const Vec3 next = (positions[e[1]] + offset(e[1])) - (positions[e[0]] + offset(e[0]));
				if (!strain.Check(index, direction.GetLength(), next.GetLength(), quantile))
				{
					valid = false; break;
				}
			}
			if (!valid || quantile[0] > 0 || quantile[1] > 0) { ++stats.strainBlocked; continue; }

			double depthChange = 0.;
			for (const auto& skin : skinDepths)
			{
				const float current = BodyDepth(positions[skin.first] + offset(skin.first), settings);
				const float limit = std::max(settings.clearance, std::min(skin.second, baselineBodyDepth[skin.first]) + .0001f);
				if (current > limit) { valid = false; break; }
				depthChange += double(current) * current - double(skin.second) * skin.second;
			}
			if (!valid || depthChange > 1.e-10 || bodyDepthChange + depthChange > 1.e-10) { ++stats.bodyBlocked; continue; }

			std::map<GroupPair, ContactError> changes;
			bool blockedTopology = false;
			for (size_t i = 0; i < candidates.size(); ++i)
			{
				const auto& pair = candidates[i];
				const auto& f = faces[pair[0]], &g = faces[pair[1]];
				const Triangle a = nextTriangle(f), b = nextTriangle(g);
				const ContactError after = MeasurePair(pair, a, b, previous);
				if (settings.prioritizeAnimationContacts && !before[i].count && after.count &&
				    m_sourceContacts.find(pair) == m_sourceContacts.end())
				{
					const bool sameRegion = AdjacentContact(pair, [&](const Pair& p)
					{
						if (m_sourceContacts.find(p) != m_sourceContacts.end()) return true;
						return referenceContacts && std::binary_search(referenceContacts->begin(), referenceContacts->end(), p);
					});
					if (!sameRegion) { valid = false; blockedTopology = true; break; }
				}
				if (settings.prioritizeAnimationContacts && after.count)
				{
					const auto authored = m_sourceContacts.find(pair);
					if (authored != m_sourceContacts.end() && Aggravated(std::max(authored->second, before[i].energy), after.energy))
					{
						valid = false; blockedTopology = true; break;
					}
				}
				if (previous && !before[i].swept && !before[i].count && after.swept)
				{
					valid = false; break;
				}
				// A proposal that has already tunneled needs to return to its
				// incident side. Validate against the last real animation pose;
				// treating the undo segment as a second physical motion would
				// forbid the very correction of this swept pair.
				if (!before[i].count && !after.count && !before[i].swept && settings.preventTunneling)
				{
					const Triangle oldA = At(positions, f), oldB = At(positions, g);
					if (SweptBoundsOverlap(oldA, oldB, a, b))
						TriangleSelfCollision::SweptContacts(a, b, oldA, oldB, 0.f,
							[&](const Barycentric&, const Barycentric&, const Vec3&, float) { valid = false; }, 1.e-12f);
					if (!valid) break;
				}
				if (before[i].count || after.count || before[i].swept || after.swept)
				{
					auto& change = changes[Groups(pair)];
					change.count += after.count - before[i].count;
					change.energy += after.energy - before[i].energy;
					change.swept += after.swept - before[i].swept;
					change.sweptEnergy += after.sweptEnergy - before[i].sweptEnergy;
				}
			}
			if (!valid)
			{
				if (blockedTopology) ++stats.topologyBlocked;
				else ++stats.tunnelBlocked;
				continue;
			}
			int crossingChange = 0;
			double energyChange = 0.;
			for (const auto& change : changes)
			{
				if (change.second.count > 0 || change.second.swept > 0) valid = false;
				crossingChange += change.second.count + change.second.swept;
				energyChange += change.second.energy + change.second.sweptEnergy;
			}
			if (!valid || (crossingChange == 0 && energyChange >= -1.e-11)) { ++stats.topologyBlocked; continue; }
			for (size_t i = 0; i < patch.size(); ++i)
				for (uint32 v : m_members[patch[i].particle])
					positions[v] += moves[i];
			bodyDepthChange += depthChange;
			if (preferred && proposal == 0) ++stats.mappedAccepted;
			accepted = true;
			break;
		}
		for (const auto& v : patch) lookup[v.particle] = -1;
		return accepted;
	}

public:
	// faceGroups must correspond to the supplied source triangles. Seam IDs
	// are stable canonical indices. Linked displacement IDs may additionally
	// couple the two sides of a thick panel without exempting their contacts.
	bool SetTopology(const Points& bind, const std::vector<Face>& faces, const std::vector<uint32>& faceGroups,
	                 const std::vector<uint32>& seams = {}, const std::vector<uint32>& linked = {})
	{
		const uint32 vertexCount = uint32(bind.size());
		m_ready = false;
		m_sourceContacts.clear(); m_sourceContactsReady = false;
		m_bind.clear();
		m_surface.Clear(); m_body.Clear();
		m_groups.clear(); m_edges.clear(); m_skin.clear();
		m_faceNeighbors.clear();
		m_adaptiveEdgesByGroup.clear();
		m_seams = seams;
		if (m_seams.empty()) { m_seams.resize(vertexCount); std::iota(m_seams.begin(), m_seams.end(), 0u); }
		m_particles = linked.empty() ? m_seams : linked;
		if (!vertexCount || faceGroups.size() != faces.size() ||
		    m_seams.size() != vertexCount || m_particles.size() != vertexCount) return false;
		for (const auto& p : bind) if (!p.IsValid()) return false;
		m_bind = bind;
		for (uint32 i = 0; i < vertexCount; ++i)
			if (m_seams[i] >= vertexCount || m_particles[i] >= vertexCount ||
			    m_seams[m_seams[i]] != m_seams[i] || m_particles[m_particles[i]] != m_particles[i] ||
			    m_particles[m_seams[i]] != m_particles[i]) return false;
		std::vector<Face> source, skin;
		for (size_t i = 0; i < faces.size(); ++i)
		{
			const auto& f = faces[i];
			if (f[0] >= vertexCount || f[1] >= vertexCount || f[2] >= vertexCount) return false;
			if (f[0] == f[1] || f[1] == f[2] || f[0] == f[2]) continue;
			source.push_back(f); m_groups.push_back(faceGroups[i]);
			if (!faceGroups[i])
			{
				skin.push_back(f);
				m_skin.insert(m_skin.end(), f.begin(), f.end());
			}
			else for (unsigned j = 0; j < 3; ++j)
			{
				const uint32 a = f[j], b = f[(j + 1) % 3];
				m_edges.push_back({ std::min(a, b), std::max(a, b) });
			}
		}
		if (!m_surface.SetTopology(vertexCount, source)) return false;
		if (!skin.empty()) m_body.SetTopology(vertexCount, skin);
		Unique(m_skin);
		std::sort(m_edges.begin(), m_edges.end());
		m_edges.erase(std::unique(m_edges.begin(), m_edges.end()), m_edges.end());
		m_members.assign(vertexCount, {}); m_neighbors.assign(vertexCount, {});
		m_facesByParticle.assign(vertexCount, {}); m_edgesByParticle.assign(vertexCount, {});
		for (uint32 i = 0; i < vertexCount; ++i) m_members[m_particles[i]].push_back(i);
		for (uint32 i = 0; i < source.size(); ++i)
			for (uint32 v : source[i]) m_facesByParticle[m_particles[v]].push_back(i);
		for (uint32 i = 0; i < m_edges.size(); ++i)
		{
			const uint32 a = m_particles[m_edges[i][0]], b = m_particles[m_edges[i][1]];
			m_edgesByParticle[a].push_back(i);
			if (a != b)
			{
				m_edgesByParticle[b].push_back(i);
				m_neighbors[a].push_back(b); m_neighbors[b].push_back(a);
			}
		}
		for (auto& neighbors : m_neighbors) Unique(neighbors);
		for (auto& incident : m_facesByParticle) Unique(incident);
		// Contact provenance follows real material edges. Connected components
		// sharing only a position (or linked displacement) are not neighbours.
		m_faceNeighbors.resize(source.size());
		std::map<std::array<uint32,3>, std::vector<uint32>> materialEdges;
		for (uint32 i = 0; i < source.size(); ++i)
		{
			m_faceNeighbors[i].push_back(i);
			for (unsigned k = 0; k < 3; ++k)
			{
				const uint32 a = m_seams[source[i][k]], b = m_seams[source[i][(k+1)%3]];
				if (a != b) materialEdges[{m_groups[i],std::min(a,b),std::max(a,b)}].push_back(i);
			}
		}
		for (const auto& edge : materialEdges)
			for (uint32 face : edge.second) m_faceNeighbors[face].insert(m_faceNeighbors[face].end(),edge.second.begin(),edge.second.end());
		for (auto& adjacent : m_faceNeighbors) Unique(adjacent);
		m_ready = !m_edges.empty();
		return m_ready;
	}

	bool PreservesStrain(const Points& reference, const Points& baseline, const Points& candidate,
	                     float limit = 1.5f, float quantileFloor = 1.f) const
	{
		if (!m_ready || reference.size() != m_bind.size() || baseline.size() != m_bind.size() ||
		    candidate.size() != m_bind.size() || !(limit >= 1.f && std::isfinite(limit))) return false;
		for (size_t i = 0; i < candidate.size(); ++i)
			if (!reference[i].IsValid() || !baseline[i].IsValid() || !candidate[i].IsValid()) return false;
		return ClothStrainEnvelope::Preserves(m_edges, reference, baseline, candidate, limit, quantileFloor);
	}

	// Classify actual face pairs against an immutable authored reference, and
	// optionally against the frame's uncorrected skinned vertices. The caller
	// supplies the last published continuous pose, never an unrelated seek.
	template<class Batches = SerialBatches>
	ClothContactAudit Audit(const Points& positions, const Points* baseline = nullptr,
	                       const Points* previous = nullptr, Batches batches = {})
	{
		if (!m_ready || positions.size() != m_bind.size() ||
		    (baseline && baseline->size() != positions.size()) || (previous && previous->size() != positions.size())) return {};
		PrepareSourceContacts(batches);
		std::vector<Pair> baselinePairs;
		if (baseline) baselinePairs = Scan(*baseline, batches, true);
		const auto contacts = Scan(positions, batches, true, previous);
		return Classify(positions, contacts, previous, baseline ? &baselinePairs : nullptr);
	}

	// Importers and simulation backends may propose a full-resolution cloth
	// deformation. Clip only the displacement of involved material particles
	// when it introduces a previously clear pair, aggravates an authored
	// intersection, or crosses the preceding continuous pose. The immutable
	// skinned input remains available as the final conservative fallback.
	template<class Batches = SerialBatches>
	ClothProposalStats ConstrainProposal(Points& proposed, const Points& baseline, float maxStretch = 1.5f,
	                                    const Points* previous = nullptr, Batches batches = {})
	{
		ClothProposalStats stats;
		if (!m_ready || proposed.size() != m_bind.size() || baseline.size() != proposed.size() ||
		    (previous && previous->size() != proposed.size()) || !std::isfinite(maxStretch) || maxStretch < 1.f) return stats;
		PrepareSourceContacts(batches);
		const auto& faces = m_surface.Faces();
		const auto baselinePairs = Scan(baseline, batches, true, previous);
		std::map<Pair, ContactError> baselineErrors;
		std::map<GroupPair, ContactError> baselineTotals;
		std::vector<Pair> baselineCrossings;
		for (const auto& pair : baselinePairs)
		{
			const auto error = MeasurePair(pair, At(baseline, faces[pair[0]]), At(baseline, faces[pair[1]]), previous);
			baselineErrors.emplace(pair, error);
			auto& total = baselineTotals[Groups(pair)];
			total.count += error.count; total.energy += error.energy;
			total.swept += error.swept; total.sweptEnergy += error.sweptEnergy;
			if (error.count) baselineCrossings.push_back(pair);
		}
		const Points requested = proposed;
		std::vector<float> scale(proposed.size(), 1.f);
		std::vector<uint8> used(proposed.size(), 0), blocked(proposed.size(), 0);
		for (const auto& face : faces) for (uint32 v : face) used[m_particles[v]] = 1;
		const float quantileFloor = 1.f + std::min(.03f, (maxStretch - 1.f) * .1f);
		const ClothStrainEnvelope envelope(m_edges, baseline, requested, maxStretch, quantileFloor);
		for (unsigned pass = 0; pass < 7; ++pass)
		{
			++stats.passes;
			std::fill(blocked.begin(), blocked.end(), 0);
			const auto pairs = Scan(proposed, batches, true, previous);
			std::map<GroupPair, ContactError> totals;
			std::vector<std::pair<Pair,ContactError>> measured;
			measured.reserve(pairs.size());
			bool valid = true;
			for (const auto& pair : pairs)
			{
				const auto error = MeasurePair(pair, At(proposed, faces[pair[0]]), At(proposed, faces[pair[1]]), previous);
				measured.emplace_back(pair,error);
				auto& total = totals[Groups(pair)];
				total.count += error.count; total.energy += error.energy;
				total.swept += error.swept; total.sweptEnergy += error.sweptEnergy;
				const auto raw = baselineErrors.find(pair);
				const ContactError before = raw == baselineErrors.end() ? ContactError{} : raw->second;
				const auto source = m_sourceContacts.find(pair);
				const bool newCrossing = error.count && !before.count && source == m_sourceContacts.end() &&
					!AdjacentContact(pair, [&](const Pair& p)
					{
						const auto existing = baselineErrors.find(p);
						return (existing != baselineErrors.end() && existing->second.count) || m_sourceContacts.find(p) != m_sourceContacts.end();
					});
				const bool swept = error.swept && !before.swept && !before.count;
				if (!newCrossing && !swept) continue;
				valid = false;
				for (uint32 index : pair) for (uint32 v : faces[index])
					if (proposed[v] != baseline[v]) blocked[m_particles[v]] = 1;
			}
			for (const auto& group : totals)
			{
				const auto previousTotal = baselineTotals.find(group.first);
				const ContactError before = previousTotal == baselineTotals.end() ? ContactError{} : previousTotal->second;
				const auto& after = group.second;
				if (after.count <= before.count && (after.count < before.count || !Aggravated(before.energy, after.energy)) &&
				    after.swept <= before.swept) continue;
				valid = false;
				for (const auto& contact : measured)
				{
					if (Groups(contact.first) != group.first) continue;
					const auto raw = baselineErrors.find(contact.first);
					const ContactError prior = raw == baselineErrors.end() ? ContactError{} : raw->second;
					if (contact.second.count <= prior.count && !Aggravated(prior.energy,contact.second.energy) &&
					    contact.second.swept <= prior.swept && !Aggravated(prior.sweptEnergy,contact.second.sweptEnergy)) continue;
					for (uint32 index : contact.first) for (uint32 v : faces[index])
						if (proposed[v] != baseline[v]) blocked[m_particles[v]] = 1;
				}
			}
			// Clipping a valid fitted proposal must not create severe strain
			// that the proposal itself did not have. The uncorrected skinned
			// geometry may already have a substantial material-space error.
			const bool strain = PreservesStrain(baseline, requested, proposed, maxStretch, quantileFloor);
			if (valid && strain)
			{
				stats.retained = true;
				stats.audit = Classify(proposed, pairs, previous, &baselineCrossings);
				return stats;
			}
			if (!strain)
			{
				// A local contact rollback can strain edges where its blended
				// displacement meets the retained proposal. Revert those material
				// particles too, without discarding unrelated corrected panels.
				bool found = false;
				for (size_t i = 0; i < m_edges.size(); ++i)
				{
					const auto& e = m_edges[i];
					const float before = (requested[e[1]] - requested[e[0]]).GetLength();
					const float after = (proposed[e[1]] - proposed[e[0]]).GetLength();
					ClothStrainEnvelope::QuantileChange change{};
					if (envelope.Check(i,before,after,change) && change[0]<=0 && change[1]<=0) continue;
					blocked[m_particles[e[0]]] = blocked[m_particles[e[1]]] = 1;
					found = true;
				}
				if (!found) for (uint32 i = 0; i < used.size(); ++i) blocked[i] |= used[i];
			}
			bool changed = false;
			for (uint32 i = 0; i < scale.size(); ++i)
			{
				if (!used[i] || !scale[i] || !blocked[i]) continue;
				if (scale[i] == 1.f) ++stats.clippedParticles;
				scale[i] = pass >= 4 ? 0.f : scale[i] * .5f;
				for (uint32 v : m_members[i]) proposed[v] = baseline[v] + (requested[v] - baseline[v]) * scale[i];
				changed = true;
			}
			if (!changed) break;
		}
		for (uint32 i = 0; i < used.size(); ++i)
			if (used[i]) for (uint32 v : m_members[i]) proposed[v] = baseline[v];
		stats.audit = Classify(proposed, baselinePairs, previous, &baselineCrossings);
		return stats;
	}

	// Certify the entire adaptive render displacement against the original
	// skinned frame. For this entry point all independently deforming surfaces
	// (including the skin, if it is corrected) have positive material IDs.
	// The regular layered solver can continue to use a pinned group-zero skin.
	template<class Batches = SerialBatches>
	AdaptiveClothProposalStats ConstrainAdaptiveProposal(Points& proposed, const Points& input,
		const AdaptiveClothProposalSettings& settings = {}, const Points* previous = nullptr, Batches batches = {})
	{
		AdaptiveClothProposalStats stats;
		if (!m_ready || proposed.size() != m_bind.size() || input.size() != proposed.size() ||
		    (previous && previous->size() != input.size()) || !std::isfinite(settings.maxStretch) ||
		    !std::isfinite(settings.quantileStretch) || settings.quantileStretch <= 1.f ||
		    settings.maxStretch < settings.quantileStretch) return stats;
		for (size_t i = 0; i < input.size(); ++i)
			if (!input[i].IsValid() || !proposed[i].IsValid() || (previous && !(*previous)[i].IsValid())) return stats;

		const auto& faces = m_surface.Faces();
		if (m_adaptiveEdgesByGroup.empty())
		{
			for (uint32 f = 0; f < faces.size(); ++f)
			{
				if (!m_groups[f]) continue;
				auto& indices = m_adaptiveEdgesByGroup[m_groups[f]];
				for (unsigned k = 0; k < 3; ++k)
				{
					const uint32 a = faces[f][k], b = faces[f][(k + 1) % 3];
					const Edge edge{ std::min(a, b), std::max(a, b) };
					const auto found = std::lower_bound(m_edges.begin(), m_edges.end(), edge);
					if (found != m_edges.end() && *found == edge) indices.push_back(uint32(found - m_edges.begin()));
				}
			}
			for (auto& group : m_adaptiveEdgesByGroup) Unique(group.second);
		}

		// A particle includes UV copies and, when supplied, linked backing
		// material. Share a displacement so projection cannot split a seam.
		Points delta(input.size(), Vec3(ZERO));
		std::vector<uint8> used(input.size(), 0), pinned(input.size(), 0), locked(input.size(), 1), rejects(input.size(), 0);
		for (const auto& f : faces) for (uint32 v : f) used[m_particles[v]] = 1;
		for (uint32 v : m_skin) pinned[m_particles[v]] = 1;
		std::vector<float> movementLimit(input.size(), 0.f), requestedLength(input.size(), 0.f);
		for (uint32 p = 0; p < input.size(); ++p)
		{
			if (!used[p] || pinned[p]) continue;
			for (uint32 v : m_members[p]) delta[p] += proposed[v] - input[v];
			delta[p] /= float(m_members[p].size());
			const float length = delta[p].GetLength();
			if (length <= 1.e-7f) { delta[p] = ZERO; continue; }
			locked[p] = 0;
			requestedLength[p] = length;
			movementLimit[p] = length * 1.25f;
			stats.requestedMotion += length * float(m_members[p].size());
			++stats.requestedParticles;
		}

		// Provide strain projection with a connected material support region.
		// A correction that ends at an arbitrary vertex boundary otherwise
		// creates a short, severely stretched edge. The available displacement
		// decays with geodesic distance, and does not cross a material gap.
		using Support = std::pair<float, uint32>;
		std::priority_queue<Support> support;
		for (uint32 p = 0; p < input.size(); ++p)
			if (movementLimit[p] > 0.f) support.emplace(movementLimit[p], p);
		while (!support.empty())
		{
			const auto next = support.top(); support.pop();
			const uint32 p = next.second;
			if (next.first < movementLimit[p]) continue;
			for (uint32 n : m_neighbors[p])
			{
				if (pinned[n]) continue;
				const float distance = (input[m_members[n].front()] - input[m_members[p].front()]).GetLength();
				const float allowance = next.first - std::max(.35f, settings.maxStretch - 1.f) * distance;
				if (allowance <= std::max(.0001f, movementLimit[n] + 1.e-6f)) continue;
				movementLimit[n] = allowance;
				locked[n] = 0;
				support.emplace(allowance, n);
			}
		}

		struct EdgeBound { float length, lo, hi, desiredStrain; };
		std::vector<EdgeBound> bounds(m_edges.size());
		for (size_t i = 0; i < m_edges.size(); ++i)
		{
			const auto& e = m_edges[i];
			const Vec3 original = input[e[1]] - input[e[0]];
			const float length = original.GetLength();
			const float desired = (original + delta[m_particles[e[1]]] - delta[m_particles[e[0]]]).GetLength();
			const float ratio = length >= .00025f ? desired / length : 1.f;
			bounds[i] = { length, 0.f, std::max(length, .00025f), std::max(ratio, 1.f / std::max(ratio, 1.e-8f)) };
		}
		// Reserve the material hard strain allowance for at most the upper
		// one percent of actual edges in each layer. Shared material edges
		// obey the more restrictive of their layers' limits.
		std::vector<uint8> relaxed(m_edges.size(), 1);
		for (const auto& group : m_adaptiveEdgesByGroup)
		{
			std::vector<uint32> ranked;
			for (uint32 e : group.second) if (bounds[e].length >= .00025f) ranked.push_back(e);
			if (ranked.empty()) continue;
			const size_t count = ranked.size();
			const size_t allowance = (count - 1) / 100;
			if (allowance)
				std::nth_element(ranked.begin(), ranked.begin() + allowance, ranked.end(), [&](uint32 a, uint32 b)
				{
					return bounds[a].desiredStrain == bounds[b].desiredStrain ? a < b : bounds[a].desiredStrain > bounds[b].desiredStrain;
				});
			for (size_t i = allowance; i < count; ++i) relaxed[ranked[i]] = 0;
		}
		for (size_t i = 0; i < bounds.size(); ++i)
		{
			auto& bound = bounds[i];
			if (bound.length < .00025f) continue;
			const float limit = std::max(1.f, (relaxed[i] ? settings.maxStretch : settings.quantileStretch) - .0002f);
			bound.lo = bound.length / limit;
			bound.hi = bound.length * limit;
		}

		const auto edgeVector = [&](size_t i)
		{
			const auto& e = m_edges[i];
			return input[e[1]] - input[e[0]] + delta[m_particles[e[1]]] - delta[m_particles[e[0]]];
		};
		const auto projectStrain = [&]()
		{
			// A few Gauss-Seidel strain projections smooth the boundary of a
			// rejected region. Frozen particles are the current frame's skinning
			// positions, and can no longer be moved by their neighbours.
			for (unsigned sweep = 0; sweep < 6; ++sweep)
			{
				bool changed = false;
				for (size_t i = 0; i < m_edges.size(); ++i)
				{
					const auto& e = m_edges[i];
					const uint32 a = m_particles[e[0]], b = m_particles[e[1]];
					const unsigned mobility = unsigned(!locked[a]) + unsigned(!locked[b]);
					if (!mobility || a == b) continue;
					const Vec3 edge = edgeVector(i);
					const float length = edge.GetLength();
					const auto& limit = bounds[i];
					const float target = clamp_tpl(length, limit.lo, limit.hi);
					if (fabsf(length - target) <= 1.e-8f) continue;
					const Vec3 direction = edge.GetNormalizedSafe((input[e[1]] - input[e[0]]).GetNormalizedSafe(Vec3(1, 0, 0)));
					const Vec3 correction = direction * ((length - target) / float(mobility));
					if (!locked[a]) { delta[a] += correction; delta[a].ClampLength(movementLimit[a]); }
					if (!locked[b]) { delta[b] -= correction; delta[b].ClampLength(movementLimit[b]); }
					changed = true;
				}
				if (!changed) break;
			}
		};

		std::vector<uint8> blocked(input.size(), 0), activeFace(faces.size(), 0);
		std::vector<uint32> activeFaces;
		const auto blockFace = [&](uint32 f)
		{
			for (uint32 v : faces[f]) if (!locked[m_particles[v]]) blocked[m_particles[v]] = 1;
		};
		const auto materialPair = [&](uint32 a, uint32 b)
		{
			for (uint32 i : faces[a]) for (uint32 j : faces[b])
				if (i == j || (m_groups[a] == m_groups[b] && m_seams[i] == m_seams[j])) return false;
			return true;
		};
		const auto crosses = [](const Triangle& a, const Triangle& b, bool inputContact)
		{
			// Require an unambiguous input intersection before granting an
			// exception. The candidate uses a conservative edge/plane test,
			// including near-edge intersections of thin render triangles.
			const float plane = inputContact ? 5.e-7f : 5.e-8f;
			const float margin = inputContact ? -1.e-6f : 1.5e-6f;
			for (unsigned side = 0; side < 2; ++side)
			{
				const auto& source = side ? b : a;
				const auto& target = side ? a : b;
				Vec3 normal;
				if (!TriangleNormal(target[0], target[1], target[2], normal)) continue;
				for (unsigned i = 0; i < 3; ++i)
				{
					const Vec3 from = source[i], to = source[(i + 1) % 3];
					const float x = normal.Dot(from - target[0]), y = normal.Dot(to - target[0]);
					if (std::min(x, y) >= -plane || std::max(x, y) <= plane) continue;
					const Vec3 point = from + (to - from) * (x / (x - y));
					bool inside = true;
					for (unsigned k = 0; k < 3; ++k)
					{
						const Vec3 edge = target[(k + 1) % 3] - target[k];
						inside &= normal.Dot(edge.Cross(point - target[k])) >= -margin * edge.GetLength();
					}
					if (inside) return true;
				}
			}
			return false;
		};

		const auto validate = [&]()
		{
			std::fill(blocked.begin(), blocked.end(), 0);
			proposed = input;
			for (uint32 p = 0; p < input.size(); ++p)
				if (!locked[p]) for (uint32 v : m_members[p]) proposed[v] += delta[p];
			activeFaces.clear();
			for (uint32 i = 0; i < faces.size(); ++i)
			{
				const auto& f = faces[i];
				activeFace[i] = proposed[f[0]] != input[f[0]] || proposed[f[1]] != input[f[1]] || proposed[f[2]] != input[f[2]];
				if (activeFace[i]) activeFaces.push_back(i);
			}
			if (activeFaces.empty()) return true;
			bool valid = true;
			for (size_t i = 0; i < m_edges.size(); ++i)
			{
				const auto& e = m_edges[i];
				const float length = (proposed[e[1]] - proposed[e[0]]).GetLength();
				const auto& limit = bounds[i];
				// Bounds already carry a margin for the float render stream.
				if (length >= limit.lo - 1.e-8f && length <= limit.hi + 1.e-8f) continue;
				if (!locked[m_particles[e[0]]]) blocked[m_particles[e[0]]] = 1;
				if (!locked[m_particles[e[1]]]) blocked[m_particles[e[1]]] = 1;
				valid = false; ++stats.blockedStrain;
			}
			for (uint32 i : activeFaces)
			{
				const Triangle a = At(input, faces[i]), b = At(proposed, faces[i]);
				const Vec3 e = a[1] - a[0], f = a[2] - a[0];
				const float length = e.GetLength();
				if (length < .00025f) continue;
				const float x = f.Dot(e) / length;
				const float height = (f - e * (x / length)).GetLength();
				if (height < .00025f) continue;
				// The two singular values also bound in-plane shear, which
				// three edge lengths alone cannot reliably constrain.
				const Vec3 u = (b[1] - b[0]) / length, v = (b[2] - b[0] - u * x) / height;
				const double uu = u.Dot(u), vv = v.Dot(v), uv = u.Dot(v);
				const double radius = sqrt(std::max(0., (uu - vv) * (uu - vv) + 4. * uv * uv));
				const double upper = .5 * (uu + vv + radius), lower = .5 * (uu + vv - radius);
				const double limit = settings.maxStretch;
				const Vec3 normal = e.Cross(f), candidateNormal = (b[1] - b[0]).Cross(b[2] - b[0]);
				if (upper <= limit * limit && lower >= 1. / (limit * limit) && normal.Dot(candidateNormal) > 0.f) continue;
				blockFace(i); valid = false; ++stats.blockedStrain;
			}

			// Only pairs touching an actually changed triangle can acquire a
			// new correction contact. Test the complete correction segment and
			// the motion from the previous published pose, with the raw frame
			// as the independent reference in the latter test.
			const auto checkMotion = [&](const Points& start, bool temporal)
			{
				if (!m_surface.Refit(start, false, true) || !m_surface.Refit(proposed, true, false)) return false;
				std::vector<std::vector<uint32>> violations(activeFaces.size());
				batches(activeFaces.size(), [&](size_t begin, size_t end)
				{
					for (size_t n = begin; n < end; ++n)
					{
						const uint32 i = activeFaces[n];
						const Triangle a = At(proposed, faces[i]), rawA = At(input, faces[i]), oldA = At(start, faces[i]);
						m_surface.VisitFaceCandidates(i, 2.e-6f, true, [&](uint32 j)
						{
							if (i == j || (activeFace[j] && j < i) || !materialPair(i, j)) return;
							const Triangle b = At(proposed, faces[j]), rawB = At(input, faces[j]), oldB = At(start, faces[j]);
							const bool rawCross = crosses(rawA, rawB, true), candidateCross = crosses(a, b, false);
							bool invalid = false;
							if (!temporal && candidateCross)
								invalid = !rawCross || Aggravated(CrossingEnergy(rawA, rawB), CrossingEnergy(a, b));
							if (!invalid && !rawCross && !candidateCross)
							{
								const double next = MotionEnergy(a, b, oldA, oldB);
								if (next > 0.)
								{
									const double raw = temporal ? MotionEnergy(rawA, rawB, oldA, oldB) : 0.;
									invalid = raw <= 0. || Aggravated(raw, next);
								}
							}
							if (invalid) violations[n].push_back(j);
						});
					}
				});
				bool clear = true;
				for (size_t i = 0; i < violations.size(); ++i)
					for (uint32 j : violations[i])
					{
						blockFace(activeFaces[i]); blockFace(j);
						clear = false; ++stats.blockedContacts;
					}
				return clear;
			};
			if (!checkMotion(input, false)) valid = false;
			if (previous && !checkMotion(*previous, true)) valid = false;
			return valid;
		};

		const auto restore = [&](uint32 p) { delta[p] = ZERO; locked[p] = 1; };
		for (uint32 pass = 0; pass < settings.passes; ++pass)
		{
			++stats.passes;
			projectStrain();
			if (validate()) { stats.verified = true; break; }
			for (uint32 p = 0; p < blocked.size(); ++p)
			{
				if (!blocked[p] || locked[p]) continue;
				++rejects[p];
				if (rejects[p] >= 4 || delta[p].GetLengthSquared() < 1.e-12f) restore(p);
				else delta[p] *= .5f;
			}
		}
		// If a highly folded panel is still infeasible, close the rollback
		// over its connected *moving* region. Independent regions retain all
		// verified corrections. Every restored particle is the current input.
		for (unsigned pass = 0; !stats.verified && pass < 3; ++pass)
		{
			std::vector<uint32> pending;
			for (uint32 p = 0; p < blocked.size(); ++p)
				if (blocked[p] && !locked[p]) { pending.push_back(p); restore(p); }
			for (size_t i = 0; i < pending.size(); ++i)
				for (uint32 n : m_neighbors[pending[i]])
					if (!locked[n] && delta[n].GetLengthSquared() > 1.e-14f) { pending.push_back(n); restore(n); }
			++stats.passes;
			stats.verified = validate();
		}
		if (!stats.verified)
		{
			proposed = input;
			stats.verified = true;
			stats.restoredInput = true;
		}
		for (uint32 p = 0; p < input.size(); ++p)
		{
			if (!used[p] || !movementLimit[p]) continue;
			const uint32 representative = m_members[p].front();
			const float length = (proposed[representative] - input[representative]).GetLength();
			if (length > 1.e-7f)
			{
				if (requestedLength[p]) ++stats.retainedParticles;
				else ++stats.supportParticles;
			}
			stats.retainedMotion += length * float(m_members[p].size());
			if (requestedLength[p] && (rejects[p] || !length || length + 1.e-7f < requestedLength[p])) ++stats.clippedParticles;
		}
		stats.restoredInput |= stats.requestedParticles && !stats.retainedParticles && !stats.supportParticles;
		return stats;
	}

	template<class Batches = SerialBatches, class CandidateFilter = AcceptClothContactCandidate>
	LayeredClothStats Apply(Points& positions, const Points& reference, const std::vector<float>& inverseMass,
	                        const LayeredClothSettings& settings = {}, Batches batches = {},
	                        const Points* preferred = nullptr, CandidateFilter filter = {}, const Points* previous = nullptr)
	{
		LayeredClothStats stats;
		if (!m_ready || positions.size() != m_particles.size() || reference.size() != positions.size() ||
		    inverseMass.size() != positions.size() || !(settings.patchSize >= .001f && settings.maxStep > 0.f &&
		    settings.maxCorrection > 0.f && settings.maxStretch >= 1.f && settings.clearance >= 0.f && settings.supportRadius > 0.f &&
		    settings.bodySearchRadius > 0.f) || !std::isfinite(settings.patchSize + settings.maxStep + settings.maxCorrection +
		    settings.maxStretch + settings.clearance + settings.supportRadius + settings.bodySearchRadius))
			return stats;
		for (size_t i = 0; i < positions.size(); ++i)
			if (!positions[i].IsValid() || !reference[i].IsValid() || !std::isfinite(inverseMass[i])) return stats;
		if (preferred && (preferred->size() != positions.size() ||
		    std::any_of(preferred->begin(), preferred->end(), [](const Vec3& p) { return !p.IsValid(); }))) preferred = nullptr;
		if (previous && (previous->size() != positions.size() ||
		    std::any_of(previous->begin(), previous->end(), [](const Vec3& p) { return !p.IsValid(); }))) previous = nullptr;
		const bool classify = settings.prioritizeAnimationContacts || previous;
		if (classify) PrepareSourceContacts(batches);
		std::vector<float> mass(positions.size(), 1.f);
		for (uint32 i = 0; i < positions.size(); ++i)
			mass[m_particles[i]] = std::min(mass[m_particles[i]], clamp_tpl(inverseMass[i], 0.f, 1.f));
		for (uint32 v : m_skin) mass[m_particles[v]] = 0.f;
		const Points entry = positions;
		const float quantileFloor = settings.prioritizeAnimationContacts ?
			1.f + std::min(.03f, (settings.maxStretch - 1.f) * .1f) : 1.f;
		const ClothStrainEnvelope strain(m_edges, reference, entry, settings.maxStretch, quantileFloor);
		if (!m_skin.empty()) m_body.Refit(entry);
		std::vector<float> baselineBodyDepth;
		double bodyDepthChange = 0.;
		if (m_body.IsReady())
		{
			baselineBodyDepth.assign(positions.size(), -1.f);
			// Fixed quality can use parallel full preparation. A bounded
			// interactive solve only needs the vertices in its active patches.
			if (!settings.maxPatches)
				batches(positions.size(), [&](size_t begin, size_t end)
				{
					for (size_t i = begin; i < end; ++i)
						if (mass[m_particles[i]] > 0.f) baselineBodyDepth[i] = BodyDepth(entry[i], settings);
				});
		}
		std::vector<int32> lookup(positions.size(), -1);
		const bool clothFirst = settings.maxPatches && !m_skin.empty();
		std::vector<Pair> entryCrossings;
		if (classify && previous) entryCrossings = Scan(positions, batches, clothFirst);
		auto contacts = Scan(positions, batches, clothFirst, previous, classify);
		if (classify)
		{
			if (!previous) entryCrossings = contacts;
			std::sort(entryCrossings.begin(), entryCrossings.end());
			stats.before = Classify(positions, contacts, previous);
			stats.selfBefore = stats.before.crossing.self;
			stats.layersBefore = stats.before.crossing.layers;
			stats.bodyBefore = stats.before.crossing.body;
		}
		else Count(contacts, stats.selfBefore, stats.layersBefore, stats.bodyBefore);
		const auto* contactReference = settings.prioritizeAnimationContacts ? &entryCrossings : nullptr;
		const auto solvePasses = [&](const Points* hint, bool validatePasses)
		{
			LayeredClothSettings iterationSettings = settings;
			for (uint32 pass = 0; pass < settings.passes && !contacts.empty(); ++pass)
			{
				const Points snapshot = positions;
				std::map<Cell, std::vector<Pair>> patches;
				const auto& faces = m_surface.Faces();
				for (const auto& pair : contacts)
				{
					if (settings.prioritizeAnimationContacts && !Active(pair, snapshot, previous)) continue;
					Vec3 center = ZERO;
					for (uint32 v : faces[pair[0]]) center += snapshot[v];
					for (uint32 v : faces[pair[1]]) center += snapshot[v];
					center /= 6.f * settings.patchSize;
					// Stagger patch boundaries across iterations so a contact at a
					// cell edge can be handled with both surrounding panels.
					center += Vec3(pass & 1u ? .5f : 0.f);
					patches[{ int64(floorf(center.x)), int64(floorf(center.y)), int64(floorf(center.z)) }].push_back(pair);
				}
				const uint32 before = stats.accepted, beforeMapped = stats.mappedAccepted;
				const double beforeBodyDepthChange = bodyDepthChange;
				const auto tryPatch = [&](const std::vector<Pair>& pairs, bool referenceSide, uint32 active = ~0u)
				{
					if (settings.maxPatches && stats.patches >= settings.maxPatches) return false;
					++stats.patches;
					const bool solved = RepairPatch(positions, entry, snapshot, mass, strain, pairs, lookup,
					                                iterationSettings, referenceSide, active == ~0u ? hint : nullptr,
					                                baselineBodyDepth, bodyDepthChange, stats, active, previous, contactReference);
					if (solved) ++stats.accepted;
					return solved;
				};
				struct PatchWork
				{
					const std::vector<Pair>* pairs;
					uint32 layerContacts;
				};
				std::vector<PatchWork> work;
				work.reserve(patches.size());
				for (const auto& patch : patches)
				{
					uint32 inter = 0;
					for (const auto& pair : patch.second)
					{
						const auto group = Groups(pair);
						if (group[0] && group[0] != group[1]) ++inter;
					}
					work.push_back({ &patch.second, inter });
				}
				if (settings.maxPatches)
					std::stable_sort(work.begin(), work.end(), [](const PatchWork& a, const PatchWork& b)
					{
						return a.layerContacts != b.layerContacts ? a.layerContacts > b.layerContacts : a.pairs->size() > b.pairs->size();
					});
				for (const auto& patch : work)
				{
					if (settings.maxPatches && stats.patches >= settings.maxPatches) break;
					std::vector<Pair> layers;
					for (const auto& pair : *patch.pairs)
					{
						const auto group = Groups(pair);
						if (group[0] && group[0] != group[1]) layers.push_back(pair);
					}
					// Inter-layer constraints can otherwise be overwhelmed by
					// numerous small intra-panel contacts in the same region.
					// Both trials still check every affected pair, including skin.
					if (!layers.empty())
					{
						if (!tryPatch(layers, true))
						{
							// A sandwich contact may trap one panel between its
							// neighbours. A simultaneous impulse can then stall.
							// Solve each material pair with one side movable and
							// retain the full multi-layer acceptance constraints.
							std::map<GroupPair, std::vector<Pair>> byLayer;
							for (const auto& contact : layers) byLayer[Groups(contact)].push_back(contact);
							for (const auto& group : byLayer)
								if (!tryPatch(group.second, true, group.first[1]))
									tryPatch(group.second, true, group.first[0]);
						}
					}
					if (settings.maxPatches && stats.patches >= settings.maxPatches) break;
					tryPatch(*patch.pairs, false);
				}
				if (stats.accepted == before) break;
				if (validatePasses && !filter(snapshot, positions))
				{
					// Retain any earlier valid passes. Reduce the trust region
					// after a failed external constraint, without carrying a
					// rejected displacement or its contact history forward.
					stats.rolledBack += stats.accepted - before;
					stats.accepted = before;
					stats.mappedAccepted = beforeMapped;
					positions = snapshot;
					bodyDepthChange = beforeBodyDepthChange;
					iterationSettings.maxStep *= .5f;
				}
				contacts = Scan(positions, batches, clothFirst, previous, classify);
			}
		};
		solvePasses(preferred, false);
		if (stats.accepted && !filter(entry, positions))
		{
			positions = entry;
			stats.rolledBack = stats.accepted;
			stats.accepted = 0;
			stats.mappedAccepted = 0;
			bodyDepthChange = 0.;
			contacts = Scan(positions, batches, clothFirst, previous, classify);
			// An external collider or whole-surface quality check can reject
			// a mapped proposal despite valid local contacts. Retry directly
			// on the visible mesh, validating each completed pass. Keep a
			// caller's explicit real-time patch budget bounded.
			if (!settings.maxPatches && settings.passes > 1) solvePasses(nullptr, true);
		}
		if (classify)
		{
			stats.after = Classify(positions, contacts, previous, &entryCrossings);
			stats.selfAfter = stats.after.crossing.self;
			stats.layersAfter = stats.after.crossing.layers;
			stats.bodyAfter = stats.after.crossing.body;
		}
		else Count(contacts, stats.selfAfter, stats.layersAfter, stats.bodyAfter);
		for (size_t i = 0; i < positions.size(); ++i)
			stats.maxCorrection = std::max(stats.maxCorrection, (positions[i] - entry[i]).GetLength());
		return stats;
	}
};
}
}
