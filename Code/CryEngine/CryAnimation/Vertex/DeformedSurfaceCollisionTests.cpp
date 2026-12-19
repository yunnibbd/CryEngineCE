#include "stdafx.h"

#ifdef CRY_TESTING
#include <CryAnimation/DeformedSurfaceCollision.h>
#include <CryAnimation/StrandSegmentCollision.h>
#include <CrySystem/Testing/CryTest.h>

CRY_TEST_SUITE(DeformedSurfaceCollisionTests)
{
	using namespace CryAnimation::SurfaceCollision;

	CRY_TEST(RefitAndContinuousContact)
	{
		TriangleSurface surface;
		std::vector<Vec3> plane = { Vec3(0, 0, -.02f), Vec3(.1f, 0, -.02f), Vec3(0, .1f, -.02f) };
		CRY_TEST_ASSERT(surface.SetTopology(3, { Face{0, 1, 2} }));
		CRY_TEST_ASSERT(surface.Refit(plane));
		Contact hit;
		const Vec3 point(.02f, .02f, 0);
		CRY_TEST_ASSERT(surface.Closest(point, .04f, hit));
		CRY_TEST_CHECK_CLOSE(hit.distance, .02f, 1.e-6f);
		CRY_TEST_CHECK_CLOSE(hit.normal.z, 1.f, 1.e-6f);
		for (auto& v : plane)
			v.z = .02f;
		CRY_TEST_ASSERT(surface.Refit(plane, true));
		CRY_TEST_ASSERT(surface.Sweep(point, point, hit));
		CRY_TEST_CHECK_CLOSE(hit.time, .5f, 1.e-5f);
		CRY_TEST_CHECK_CLOSE(hit.normal.z, 1.f, 1.e-6f);
		std::vector<Vec3> movable = { point };
		const std::vector<Vec3> previous = movable;
		RepairSettings settings;
		settings.clearance = .001f;
		settings.searchRadius = .03f;
		settings.maxCorrection = .03f;
		const auto stats = Repair::Apply(surface, movable, {}, {}, {}, settings, &previous);
		CRY_TEST_CHECK_EQUAL(stats.sweptContacts, 1u);
		CRY_TEST_CHECK_CLOSE(movable[0].z, .021f, 1.e-5f);
		CRY_TEST_CHECK_CLOSE(stats.depthAfter, 0.f, 1.e-6f);
		CRY_TEST_ASSERT(surface.Refit(plane, false, true));
		CRY_TEST_ASSERT(!surface.Sweep(point, point, hit));
		CRY_TEST_ASSERT(!surface.SetTopology(3, { Face{0, 1, 3} }));
		CRY_TEST_ASSERT(!surface.IsReady());
	}

	CRY_TEST(TriangleAndStrandPiercing)
	{
		TriangleSurface surface;
		CRY_TEST_ASSERT(surface.SetTopology(3, { Face{0, 1, 2} }));
		CRY_TEST_ASSERT(surface.Refit({ Vec3(-.02f, -.02f, 0), Vec3(.02f, -.02f, 0), Vec3(0, .02f, 0) }));
		// All three movable vertices are outside the finite collider. Its
		// interior still pierces the larger perpendicular fabric triangle.
		std::vector<Vec3> points = { Vec3(-.04f, 0, -.008f), Vec3(.04f, 0, -.008f), Vec3(0, 0, .018f) };
		const std::vector<Face> faces = { Face{0, 1, 2} };
		RepairSettings settings;
		settings.clearance = .001f;
		settings.searchRadius = .003f;
		settings.maxCorrection = .03f;
		const auto repaired = Repair::Apply(surface, points, faces, {}, {}, settings);
		CRY_TEST_CHECK_EQUAL(repaired.crossingsBefore, 1u);
		CRY_TEST_CHECK_EQUAL(repaired.crossingsAfter, 0u);

		std::vector<Vec3> strand = { Vec3(0, 0, .012f), Vec3(0, 0, -.012f) };
		const auto root = strand[0];
		const auto result = Repair::Apply(surface, strand, {}, { Edge{0, 1} }, { 0.f, 1.f }, settings);
		CRY_TEST_CHECK_EQUAL(result.crossingsBefore, 1u);
		CRY_TEST_CHECK_EQUAL(result.crossingsAfter, 0u);
		CRY_TEST_ASSERT(strand[0] == root);
		CRY_TEST_CHECK_CLOSE(strand[1].z, .001f, 1.e-6f);
	}

	CRY_TEST(SharedBoundaryAndDisplacementLimit)
	{
		TriangleSurface surface;
		const std::vector<Vec3> mesh = { Vec3(0, 0, 0), Vec3(.1f, 0, 0), Vec3(0, .1f, 0),
			Vec3(.02f, .02f, -.02f), Vec3(.02f, .04f, .02f) };
		CRY_TEST_ASSERT(surface.SetTopology(uint32(mesh.size()), { Face{0, 1, 2} }));
		CRY_TEST_ASSERT(surface.Refit(mesh));
		const std::vector<Face> sewn = { Face{0, 3, 4} };
		CRY_TEST_CHECK_EQUAL(Repair::CountCrossings(surface, mesh, sewn, {}, true), 0u);
		CRY_TEST_CHECK_EQUAL(Repair::CountCrossings(surface, mesh, sewn, {}, false), 1u);
		auto point = mesh;
		RepairSettings settings;
		settings.clearance = .001f;
		settings.searchRadius = .04f;
		settings.maxCorrection = .005f;
		settings.passes = 4;
		const auto limited = Repair::Apply(surface, point, {}, {}, {0, 0, 0, 1, 0}, settings);
		CRY_TEST_CHECK_CLOSE(limited.maxCorrection, .005f, 1.e-6f);
		CRY_TEST_CHECK_CLOSE(limited.depthAfter, .016f, 1.e-6f);
		for (int i : { 0, 1, 2, 4 })
			CRY_TEST_ASSERT(point[i] == mesh[i]);
	}

	CRY_TEST(StrandInteriorContactAndPinnedRoot)
	{
		std::vector<Vec3> points = { Vec3(-.02f, 0, 0), Vec3(.02f, 0, 0),
			Vec3(0, -.02f, .0001f), Vec3(0, .02f, .0001f) };
		const std::vector<StrandSegment> segments = { {{0,1},0},{{2,3},1} };
		const Vec3 root = points[0];
		const auto result = StrandContactRepair::Apply(points, segments, {0.f,1.f,1.f,1.f}, .001f, .003f);
		CRY_TEST_CHECK_EQUAL(result.before,1u);
		CRY_TEST_CHECK_EQUAL(result.after,0u);
		CRY_TEST_ASSERT(points[0]==root);
		CRY_TEST_ASSERT(result.maxCorrection<=.003f);
	}

	CRY_TEST(SharedParticleRibbonWidth)
	{
		TriangleSurface surface;
		CRY_TEST_ASSERT(surface.SetTopology(3,{Face{0,1,2}}));
		CRY_TEST_ASSERT(surface.Refit({Vec3(0,0,0),Vec3(.1f,0,0),Vec3(0,.1f,0)}));
		std::vector<Vec3> ribbon={Vec3(.02f,.02f,-.002f),Vec3(.025f,.02f,.001f)};
		const Vec3 width=ribbon[1]-ribbon[0];
		const std::vector<uint32> particles={0,0};
		RepairSettings settings;
		settings.clearance=.001f;
		const auto result=Repair::Apply(surface,ribbon,{},{},{1.f,1.f},settings,nullptr,SerialBatches(),&particles);
		CRY_TEST_ASSERT(result.depthAfter<.00001f);
		CRY_TEST_ASSERT((ribbon[1]-ribbon[0]-width).GetLengthSquared()<1.e-12f);
	}
}
#endif
