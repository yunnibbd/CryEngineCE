#include "stdafx.h"

#ifdef CRY_TESTING
#include <CryAnimation/DeformedSurfaceCollision.h>
#include <CryAnimation/StrandSegmentCollision.h>
#include <CryAnimation/TriangleSelfCollision.h>
#include <CryAnimation/LayeredClothCollision.h>
#include <CryAnimation/ArticulatedSelfCollision.h>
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

	CRY_TEST(ConcaveGarmentSelfContact)
	{
		// Separate panels may intersect even when no vertex is inside the
		// other panel. Both triangles and all their edges are considered.
		const std::vector<Vec3> rest={Vec3(-.02f,-.02f,0),Vec3(.02f,-.02f,0),Vec3(0,.02f,0),
			Vec3(-.04f,0,.018f),Vec3(.04f,0,.018f),Vec3(0,0,.044f)};
		std::vector<Vec3> points=rest;
		for(uint32 i=3;i<6;++i)points[i].z-=.026f;
		const auto input=points;
		TriangleSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(rest,{Face{0,1,2},Face{3,4,5}}));
		SelfCollisionSettings settings;
		settings.clearance=.001f;settings.maxCorrection=.035f;settings.passes=6;settings.maxEdgeStretch=2.f;
		const auto stats=solver.Apply(points,{0.f,0.f,0.f,1.f,1.f,1.f},settings);
		CRY_TEST_CHECK_EQUAL(stats.before.crossings,1u);
		CRY_TEST_CHECK_EQUAL(stats.after.crossings,0u);
		for(uint32 i=0;i<3;++i)CRY_TEST_ASSERT(points[i]==input[i]);
		CRY_TEST_ASSERT(stats.maxCorrection<=settings.maxCorrection+1.e-6f);
		CRY_TEST_ASSERT(solver.Measure(points).crossings==0u);
	}

	CRY_TEST(SelfContactWeldedSeam)
	{
		const std::vector<Vec3> rest={Vec3(0,0,0),Vec3(.1f,0,0),Vec3(0,.1f,0),
			Vec3(0,0,0),Vec3(.02f,.02f,-.02f),Vec3(.02f,.04f,.02f)};
		TriangleSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(rest,{Face{0,1,2},Face{3,4,5}}));
		CRY_TEST_CHECK_EQUAL(solver.Measure(rest).crossings,1u);
		CRY_TEST_ASSERT(solver.SetTopology(rest,{Face{0,1,2},Face{3,4,5}},{0,1,2,0,4,5}));
		CRY_TEST_CHECK_EQUAL(solver.Measure(rest).crossings,0u);
	}

	CRY_TEST(ContinuousSelfContact)
	{
		const std::vector<Vec3> rest={Vec3(-.04f,-.04f,0),Vec3(.04f,-.04f,0),Vec3(0,.04f,0),
			Vec3(-.006f,-.006f,.010f),Vec3(.006f,-.006f,.010f),Vec3(0,.006f,.010f)};
		std::vector<Vec3> points=rest;
		for(uint32 i=3;i<6;++i)points[i].z=-.010f;
		TriangleSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(rest,{Face{0,1,2},Face{3,4,5}}));
		SelfCollisionSettings settings;
		settings.clearance=.001f;settings.maxCorrection=.025f;settings.passes=2;
		const auto stats=solver.Apply(points,{0.f,0.f,0.f,1.f,1.f,1.f},settings,&rest);
		CRY_TEST_ASSERT(stats.before.sweptContacts>0);
		CRY_TEST_CHECK_EQUAL(stats.after.crossings,0u);
		// A point starting 10 mm below the plane needs 11 mm to regain
		// its incident side and the 1 mm contact clearance.
		CRY_TEST_ASSERT(stats.maxCorrection>=.0109f);
		for(uint32 i=0;i<3;++i)CRY_TEST_ASSERT(points[i]==rest[i]);
		for(uint32 i=3;i<6;++i)CRY_TEST_ASSERT(points[i].z>=.0009f);
		auto fastStart=rest;
		for(uint32 i=3;i<6;++i){fastStart[i].z=.10f;points[i].z=-.10f;}
		CRY_TEST_ASSERT(solver.SetTopology(fastStart,{Face{0,1,2},Face{3,4,5}}));
		settings.maxCorrection=.12f;
		const auto fast=solver.Apply(points,{0.f,0.f,0.f,1.f,1.f,1.f},settings,&fastStart);
		CRY_TEST_ASSERT(fast.before.sweptContacts>0 && fast.maxCorrection>=.1009f);
		CRY_TEST_CHECK_EQUAL(fast.after.crossings,0u);
		const auto parallel=ClosestSegmentPair(Vec3(0,0,0),Vec3(1,0,0),Vec3(.2f,.1f,0),Vec3(.8f,.1f,0));
		CRY_TEST_CHECK_CLOSE((parallel.first-parallel.second).GetLength(),.1f,1.e-6f);
	}

	CRY_TEST(ContinuousSelfEdgeCrossing)
	{
		// None of the vertices is inside the opposing triangle at impact.
		// The two long panel edges pass one another during the step.
		const std::vector<Vec3> rest={Vec3(-.04f,-.004f,0),Vec3(.04f,-.004f,0),Vec3(-.04f,.004f,0),
			Vec3(-.004f,-.04f,.01f),Vec3(-.004f,.04f,.01f),Vec3(.004f,-.04f,.01f)};
		auto points=rest;
		for(uint32 i=3;i<6;++i)points[i].z=-.01f;
		TriangleSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(rest,{Face{0,1,2},Face{3,4,5}}));
		SelfCollisionSettings settings;
		settings.clearance=.0005f;settings.maxCorrection=.025f;settings.passes=2;
		const auto stats=solver.Apply(points,{0.f,0.f,0.f,1.f,1.f,1.f},settings,&rest);
		CRY_TEST_ASSERT(stats.before.sweptContacts>0);
		CRY_TEST_ASSERT(stats.maxCorrection>0.f);
		CRY_TEST_CHECK_EQUAL(stats.after.crossings,0u);
	}

	CRY_TEST(GuardedClothContactPreservesConstraints)
	{
		const std::vector<Vec3> rest={Vec3(-.04f,-.04f,0),Vec3(.04f,-.04f,0),Vec3(0,.04f,0),
			Vec3(-.006f,-.006f,.010f),Vec3(.006f,-.006f,.010f),Vec3(0,.006f,.010f)};
		auto input=rest;
		for(uint32 i=3;i<6;++i)input[i].z=-.010f;
		auto points=input;
		TriangleSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(rest,{Face{0,1,2},Face{3,4,5}}));
		SelfCollisionSettings settings;
		settings.clearance=.001f;settings.maxCorrection=.025f;settings.passes=4;
		settings.maxEdgeStretch=1.10f;settings.enforceEdgeBounds=true;
		const std::vector<float> mass={0.f,0.f,0.f,1.f,1.f,1.f};
		unsigned rejected=0;
		const auto blocked=solver.Apply(points,mass,settings,&rest,SerialBatches{},
			[&](const std::vector<Vec3>&,const std::vector<Vec3>&){++rejected;return false;});
		CRY_TEST_ASSERT(blocked.before.sweptContacts>0 && rejected>0);
		CRY_TEST_ASSERT(points==input && blocked.maxCorrection==0.f);
		const auto corrected=solver.Apply(points,mass,settings,&rest);
		CRY_TEST_ASSERT(corrected.before.sweptContacts>0 && corrected.maxCorrection>=.0109f);
		CRY_TEST_CHECK_EQUAL(corrected.after.crossings,0u);
		for(uint32 i=0;i<3;++i)
		{
			CRY_TEST_ASSERT(points[i]==input[i]);
			const auto a=3+i,b=3+(i+1)%3;
			const float before=(input[a]-input[b]).GetLength();
			const float after=(points[a]-points[b]).GetLength();
			CRY_TEST_ASSERT(after<=before*settings.maxEdgeStretch+1.e-6f);
			CRY_TEST_ASSERT(after>=before/settings.maxEdgeStretch-1.e-6f);
			CRY_TEST_ASSERT(points[a].z>=.0009f);
		}
	}

	CRY_TEST(LayeredClothCompetingPanels)
	{
		// A middle garment crosses both neighbours. The two sides cannot
		// always move with equal mass without reintroducing the other contact.
		const std::vector<Vec3> bind = {
			Vec3(-.07f,-.07f,0), Vec3(.07f,-.07f,0), Vec3(0,.07f,0),
			Vec3(-.035f,-.035f,.015f), Vec3(.035f,-.035f,.015f), Vec3(0,.035f,.015f),
			Vec3(-.028f,-.028f,.025f), Vec3(.028f,-.028f,.025f), Vec3(0,.028f,.025f),
			Vec3(-.025f,-.025f,.038f), Vec3(.025f,-.025f,.038f), Vec3(0,.025f,.038f),
			Vec3(.46f,-.03f,.02f), Vec3(.54f,-.03f,.02f), Vec3(.50f,.03f,.02f),
			Vec3(.48f,-.02f,.03f), Vec3(.52f,-.02f,.03f), Vec3(.50f,.02f,.03f) };
		const std::vector<Face> faces = {{0,1,2},{3,4,5},{6,7,8},{9,10,11},{12,13,14},{15,16,17}};
		auto pose = bind;
		pose[6].z = .008f; pose[7].z = pose[8].z = .031f;
		pose[9].z = pose[10].z = pose[11].z = .028f;
		// A spatially independent, authored locked region is infeasible.
		pose[15].z = .01f;
		const auto input = pose;
		std::vector<float> inverseMass(bind.size(), 1.f);
		for (uint32 i = 12; i < bind.size(); ++i) inverseMass[i] = 0.f;
		LayeredClothSettings settings;
		settings.patchSize = .06f; settings.supportRadius = .025f;
		settings.maxStep = .004f; settings.passes = 20;
		LayeredClothCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(bind, faces, {0,1,2,3,4,5}));
		const auto result = solver.Apply(pose, input, inverseMass, settings);
		CRY_TEST_CHECK_EQUAL(result.layersBefore, 3u);
		CRY_TEST_CHECK_EQUAL(result.layersAfter, 1u);
		CRY_TEST_CHECK_EQUAL(result.bodyAfter, 0u);
		CRY_TEST_CHECK_EQUAL(result.selfAfter, 0u);
		CRY_TEST_ASSERT(result.accepted > 0 && solver.PreservesStrain(input, input, pose));
		for (uint32 i : {0u,1u,2u,12u,13u,14u,15u,16u,17u}) CRY_TEST_ASSERT(pose[i] == input[i]);
		CRY_TEST_ASSERT(result.maxCorrection <= settings.maxCorrection + 1.e-6f);

		// An external constraint can reject an otherwise valid full solve.
		// Earlier admissible passes must survive the fallback transaction.
		pose = input;
		const auto limited = solver.Apply(pose, input, inverseMass, settings, SerialBatches{}, nullptr,
			[&](const std::vector<Vec3>&, const std::vector<Vec3>& candidate)
			{
				for (size_t i = 0; i < input.size(); ++i)
					if ((candidate[i] - input[i]).GetLength() > .0041f) return false;
				return true;
			});
		CRY_TEST_ASSERT(limited.rolledBack > 0 && limited.accepted > 0);
		CRY_TEST_ASSERT(limited.layersAfter <= limited.layersBefore && limited.maxCorrection <= .004101f);
		CRY_TEST_ASSERT(solver.PreservesStrain(input, input, pose));
	}

	CRY_TEST(LayeredClothAuthoredContacts)
	{
		const std::vector<Vec3> bind = {
			Vec3(-.05f,-.05f,0), Vec3(.05f,-.05f,0), Vec3(0,.05f,0),
			Vec3(-.015f,-.015f,-.003f), Vec3(.015f,-.015f,.003f), Vec3(0,.015f,.003f),
			Vec3(.45f,-.05f,0), Vec3(.55f,-.05f,0), Vec3(.5f,.05f,0),
			Vec3(.485f,-.015f,.004f), Vec3(.515f,-.015f,.004f), Vec3(.5f,.015f,.004f) };
		const std::vector<Face> faces={{0,1,2},{3,4,5},{6,7,8},{9,10,11}};
		LayeredClothCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(bind, faces, {1,1,2,3}));
		const auto authored=solver.Audit(bind);
		CRY_TEST_CHECK_EQUAL(authored.authored.self,1u);
		CRY_TEST_CHECK_EQUAL(authored.introduced.Total(),0u);
		auto proposed=bind;
		proposed[9].z=-.004f;
		const auto before=solver.Audit(proposed,&bind);
		CRY_TEST_CHECK_EQUAL(before.introduced.layers,1u);
		CRY_TEST_CHECK_EQUAL(before.correctionIntroduced.layers,1u);
		const auto guard=solver.ConstrainProposal(proposed,bind);
		CRY_TEST_ASSERT(guard.clippedParticles>0);
		CRY_TEST_CHECK_EQUAL(guard.audit.inherited.self,1u);
		CRY_TEST_CHECK_EQUAL(guard.audit.introduced.Total(),0u);
		CRY_TEST_CHECK_EQUAL(guard.audit.correctionIntroduced.Total(),0u);
		for (uint32 i=0;i<9;++i) CRY_TEST_ASSERT(proposed[i]==bind[i]);
		CRY_TEST_ASSERT(solver.PreservesStrain(bind,bind,proposed,1.5f,1.03f));
		const std::vector<Vec3> panel={Vec3(-.08f,-.08f,0),Vec3(.08f,-.08f,0),Vec3(.08f,.08f,0),Vec3(-.08f,.08f,0),
			Vec3(.02f,-.03f,-.004f),Vec3(.03f,-.03f,.004f),Vec3(.025f,-.02f,.004f)};
		CRY_TEST_ASSERT(solver.SetTopology(panel,{{0,1,2},{0,2,3},{4,5,6}},{1,1,2}));
		auto migrated=panel;
		for(uint32 i=4;i<7;++i)migrated[i]+=Vec3(-.05f,.06f,0);
		const auto transfer=solver.Audit(migrated,&panel);
		CRY_TEST_CHECK_EQUAL(transfer.introduced.layers,1u);
		CRY_TEST_CHECK_EQUAL(transfer.adjacentSource.layers,1u);
		CRY_TEST_CHECK_EQUAL(transfer.unrelatedCorrection.Total(),0u);
		const auto accepted=solver.ConstrainProposal(migrated,panel);
		CRY_TEST_ASSERT(accepted.retained && accepted.clippedParticles==0);
	}

	CRY_TEST(LayeredClothContinuousPanels)
	{
		const std::vector<Vec3> bind={Vec3(-.04f,-.04f,0),Vec3(.04f,-.04f,0),Vec3(0,.04f,0),
			Vec3(-.006f,-.006f,.010f),Vec3(.006f,-.006f,.010f),Vec3(0,.006f,.010f)};
		auto pose=bind;
		for(uint32 i=3;i<6;++i)pose[i].z=-.010f;
		const auto input=pose;
		LayeredClothCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(bind,{{0,1,2},{3,4,5}},{1,2}));
		const auto tunneled=solver.Audit(pose,nullptr,&bind);
		CRY_TEST_CHECK_EQUAL(tunneled.crossing.Total(),0u);
		CRY_TEST_CHECK_EQUAL(tunneled.swept.layers,1u);
		LayeredClothSettings settings;
		settings.prioritizeAnimationContacts=true;
		settings.maxCorrection=.025f;settings.maxStep=.021f;settings.patchSize=.06f;
		settings.supportRadius=.025f;settings.passes=4;
		const auto result=solver.Apply(pose,input,{0,0,0,1,1,1},settings,SerialBatches{},nullptr,
			AcceptClothContactCandidate{},&bind);
		CRY_TEST_CHECK_EQUAL(result.before.swept.layers,1u);
		CRY_TEST_CHECK_EQUAL(result.after.swept.Total(),0u);
		CRY_TEST_CHECK_EQUAL(result.after.crossing.Total(),0u);
		CRY_TEST_ASSERT(result.accepted>0 && result.maxCorrection>0.f);
		for(uint32 i=0;i<3;++i)CRY_TEST_ASSERT(pose[i]==input[i]);
	}

	CRY_TEST(AdaptiveClothPublicationProtectsRawFrame)
	{
		const std::vector<Vec3> input={
			Vec3(-.04f,-.04f,0),Vec3(.04f,-.04f,0),Vec3(0,.04f,0),
			Vec3(-.006f,-.006f,.010f),Vec3(.006f,-.006f,.010f),Vec3(0,.006f,.010f),
			Vec3(.2f,0,.02f),Vec3(.22f,0,.02f),Vec3(.2f,.02f,.02f),
			Vec3(.4f,0,.02f),Vec3(.42f,0,.02f),Vec3(.4f,.02f,.02f)};
		LayeredClothCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(input,{{0,1,2},{3,4,5},{6,7,8},{9,10,11}},{1,1,2,3}));
		auto candidate=input;
		// The first proposal crosses a previously clear skin patch completely.
		// The second is an admissible rigid translation on another panel.
		for(uint32 v=3;v<6;++v)candidate[v].z-=.020f;
		for(uint32 v=6;v<9;++v)candidate[v].z+=.010f;
		candidate[10].x+=.060f;
		const auto stats=solver.ConstrainAdaptiveProposal(candidate,input);
		CRY_TEST_ASSERT(stats.verified && !stats.restoredInput && stats.blockedContacts && stats.blockedStrain);
		const auto contacts=solver.Audit(candidate,&input,&input);
		CRY_TEST_CHECK_EQUAL(contacts.crossing.Total(),0u);
		CRY_TEST_CHECK_EQUAL(contacts.swept.Total(),0u);
		CRY_TEST_ASSERT(solver.PreservesStrain(input,input,candidate,1.10f,1.03f));
		for(uint32 v=6;v<9;++v)CRY_TEST_ASSERT((candidate[v]-input[v]-Vec3(0,0,.010f)).GetLength()<1.e-6f);
	}

	CRY_TEST(AdaptiveClothPublicationRetainsSafeContactRepair)
	{
		const std::vector<Vec3> input={
			Vec3(-.04f,-.04f,0),Vec3(.04f,-.04f,0),Vec3(0,.04f,0),
			Vec3(-.008f,-.008f,-.003f),Vec3(.008f,-.008f,.003f),Vec3(0,.008f,.003f),
			Vec3(-.008f,-.008f,-.003f)};
		LayeredClothCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(input,{{0,1,2},{3,4,5},{6,4,5}},{1,2,2},{0,1,2,3,4,5,3}));
		CRY_TEST_ASSERT(solver.Audit(input).crossing.Total()>0);
		auto candidate=input;
		for(uint32 v=3;v<candidate.size();++v)candidate[v].z+=.008f;
		const auto result=solver.ConstrainAdaptiveProposal(candidate,input);
		CRY_TEST_ASSERT(result.verified && !result.restoredInput);
		CRY_TEST_CHECK_EQUAL(solver.Audit(candidate,&input).crossing.Total(),0u);
		CRY_TEST_ASSERT(candidate[3]==candidate[6] && candidate[3].z>.004f);
	}

	CRY_TEST(AdaptiveClothPublicationUsesPublishedMotion)
	{
		const std::vector<Vec3> input={
			Vec3(-.04f,-.04f,0),Vec3(.04f,-.04f,0),Vec3(0,.04f,0),
			Vec3(.038f,-.002f,.02f),Vec3(.042f,-.002f,.02f),Vec3(.040f,.002f,.02f)};
		LayeredClothCollision solver;
		CRY_TEST_ASSERT(solver.SetTopology(input,{{0,1,2},{3,4,5}},{0,1}));
		auto previous=input,candidate=input;
		for(uint32 v=3;v<6;++v){previous[v].x-=.055f;candidate[v].z-=.040f;}
		CRY_TEST_CHECK_EQUAL(solver.Audit(input,nullptr,&previous).swept.Total(),0u);
		CRY_TEST_CHECK_EQUAL(solver.Audit(candidate,nullptr,&input).swept.Total(),0u);
		CRY_TEST_ASSERT(solver.Audit(candidate,nullptr,&previous).swept.Total()>0);
		candidate[0].z+=.005f; // An explicitly kinematic collision layer.
		const auto result=solver.ConstrainAdaptiveProposal(candidate,input,{},&previous);
		CRY_TEST_ASSERT(result.verified && result.blockedContacts>0);
		CRY_TEST_CHECK_EQUAL(solver.Audit(candidate,nullptr,&previous).swept.Total(),0u);
		CRY_TEST_ASSERT(candidate[0]==input[0]);
	}

	CRY_TEST(LayeredClothSeamsAndRejectedProposal)
	{
		const std::vector<Vec3> bind = {
			Vec3(-.04f,-.04f,0), Vec3(.04f,-.04f,0), Vec3(0,.04f,0),
			Vec3(-.015f,-.015f,.01f), Vec3(.015f,-.015f,.01f), Vec3(0,.015f,.01f),
			Vec3(-.015f,-.015f,.01f) };
		auto pose = bind;
		pose[3].z = pose[6].z = -.002f;
		const auto input = pose;
		const std::vector<float> mass = {0,0,0,1,1,1,1};
		LayeredClothCollision solver;
		CRY_TEST_ASSERT(!solver.SetTopology(bind, {{0,1,2},{3,4,5}}, {0}));
		CRY_TEST_ASSERT(solver.SetTopology(bind, {{0,1,2},{3,4,5}}, {0,1}, {0,1,2,3,4,5,3}));
		LayeredClothSettings settings;
		settings.patchSize = .06f; settings.supportRadius = .025f;
		settings.maxStep = .004f; settings.passes = 8;
		auto bounded = settings;
		bounded.passes = 0; bounded.maxPatches = 1;
		const auto counted = solver.Apply(pose, input, mass, bounded);
		CRY_TEST_CHECK_EQUAL(counted.bodyBefore, 1u);
		CRY_TEST_CHECK_EQUAL(counted.bodyAfter, 1u);
		CRY_TEST_ASSERT(pose == input);
		const auto rejected = solver.Apply(pose, input, mass, settings, SerialBatches{}, nullptr,
			[](const std::vector<Vec3>&, const std::vector<Vec3>&) { return false; });
		CRY_TEST_ASSERT(rejected.bodyBefore > 0 && rejected.rolledBack > 0);
		CRY_TEST_ASSERT(pose == input && rejected.bodyAfter == rejected.bodyBefore);
		const auto accepted = solver.Apply(pose, input, mass, settings);
		CRY_TEST_CHECK_EQUAL(accepted.bodyAfter, 0u);
		CRY_TEST_ASSERT(accepted.accepted > 0 && solver.PreservesStrain(input, input, pose));
		CRY_TEST_ASSERT(pose[3] == pose[6]);
		for (uint32 i = 0; i < 3; ++i) CRY_TEST_ASSERT(pose[i] == input[i]);
	}

	CRY_TEST(ArticulatedCapsulesAndLockedJoint)
	{
		const std::vector<int32> parents={-1,0,1,0,3};
		const std::vector<QuatT> bind={QuatT(Quat(IDENTITY),Vec3(ZERO)),
			QuatT(Quat(IDENTITY),Vec3(-.1f,0,0)),QuatT(Quat(IDENTITY),Vec3(-.1f,.28f,0)),
			QuatT(Quat(IDENTITY),Vec3(.1f,0,0)),QuatT(Quat(IDENTITY),Vec3(.1f,.28f,0))};
		const std::vector<JointCapsule> capsules={{1,Vec3(0,.025f,0),Vec3(0,.255f,0),.04f},
			{3,Vec3(0,.025f,0),Vec3(0,.255f,0),.04f}};
		ArticulatedSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetRig(parents,bind,capsules));
		auto pose=bind;
		pose[1].q=Quat::CreateRotationZ(-.64f);pose[3].q=Quat::CreateRotationZ(.64f);
		pose[2]=pose[1]*QuatT(Quat(IDENTITY),Vec3(0,.28f,0));
		pose[4]=pose[3]*QuatT(Quat(IDENTITY),Vec3(0,.28f,0));
		const auto input=pose;
		std::vector<JointContactLimit> limits(5);
		limits[1]={1.f,.95f};
		const auto stats=solver.Apply(pose,limits);
		CRY_TEST_CHECK_EQUAL(stats.before.count,1u);
		CRY_TEST_ASSERT(stats.after.error<stats.before.error*.05);
		CRY_TEST_ASSERT(stats.maxAngle<=limits[1].maxAngle+1.e-5f);
		CRY_TEST_ASSERT((pose[0].t-input[0].t).GetLengthSquared()<1.e-12f);
		CRY_TEST_ASSERT((pose[4].t-input[4].t).GetLengthSquared()<1.e-12f);
		CRY_TEST_CHECK_CLOSE((pose[2].t-pose[1].t).GetLength(),.28f,1.e-5f);
		CRY_TEST_CHECK_CLOSE(pose[3].q.w,input[3].q.w,1.e-6f);
		pose=input;
		limits[1].hingeAxis=Vec3(0,0,1);limits[1].minHinge=0.f;limits[1].maxHinge=.15f;
		const auto hinge=solver.Apply(pose,limits);
		const Quat change=pose[1].q*input[1].q.GetInverted();
		CRY_TEST_ASSERT(fabsf(change.v.x)<1.e-6f && fabsf(change.v.y)<1.e-6f && change.v.z>=-1.e-6f);
		CRY_TEST_ASSERT(hinge.maxAngle<=.1501f);
		pose=input;
		limits[1]={1.f,.95f};limits[3]={1.f,.95f};
		const std::vector<JointContactPlane> support={{2,Vec3(ZERO),Vec3(1,0,0),input[2].t.x-.0005f}};
		const auto supported=solver.Apply(pose,limits,{},support);
		CRY_TEST_ASSERT(supported.after.error<supported.before.error);
		CRY_TEST_ASSERT(pose[2].t.x>=support[0].offset-.00002f);
		pose=input;
		JointContactSettings coupled;coupled.coupledSupports=true;
		const auto coupledResult=solver.Apply(pose,limits,coupled,support);
		CRY_TEST_ASSERT(coupledResult.after.error<coupledResult.before.error);
		CRY_TEST_ASSERT(pose[2].t.x>=support[0].offset-.00002f);
		CRY_TEST_ASSERT(!solver.SetRig({-1,2,1,0,3},bind,capsules));
	}

	CRY_TEST(ArticulatedSkinJunctionPreservesDistalCollision)
	{
		// A narrow rest skin has an articulated limb joined to the torso
		// through a helper joint. The broad input capsules overfill the
		// cross-section; fitting should omit only the proximal junction.
		TriangleSurface skin;
		const std::vector<Vec3> points={Vec3(-.1f,-.025f,-.08f),Vec3(.45f,-.025f,-.08f),
			Vec3(.45f,.025f,-.08f),Vec3(-.1f,.025f,-.08f),Vec3(-.1f,-.025f,.08f),
			Vec3(.45f,-.025f,.08f),Vec3(.45f,.025f,.08f),Vec3(-.1f,.025f,.08f)};
		const std::vector<Face> faces={{0,2,1},{0,3,2},{4,5,6},{4,6,7},{0,1,5},{0,5,4},
			{3,7,6},{3,6,2},{0,4,7},{0,7,3},{1,2,6},{1,6,5}};
		CRY_TEST_ASSERT(skin.SetTopology(uint32(points.size()),faces) && skin.Refit(points));
		const std::vector<int32> parents={-1,0,1,0};
		const std::vector<QuatT> bind={QuatT(Quat(IDENTITY),Vec3(ZERO)),
			QuatT(Quat(IDENTITY),Vec3(.08f,0,0)),QuatT(Quat(IDENTITY),Vec3(.1f,0,0)),
			QuatT(Quat(IDENTITY),Vec3(.32f,0,.05f))};
		const std::vector<JointCapsule> source={{0,Vec3(0,0,-.05f),Vec3(0,0,.05f),.09f},
			{2,Vec3(.02f,0,0),Vec3(.25f,0,0),.055f},{3,Vec3(ZERO),Vec3(.06f,0,0),.025f}};
		std::vector<JointCapsule> fitted;
		std::vector<Edge> exclusions;
		FitJointContactCapsules(skin,parents,bind,source,{},fitted,exclusions);
		CRY_TEST_ASSERT(fitted.size()>source.size());
		bool connected=false,distal=false;
		for(const auto& e:exclusions)
		{
			const auto& a=fitted[e[0]];const auto& b=fitted[e[1]];
			if(a.joint!=2 && b.joint!=2)continue;
			const auto& limb=a.joint==2?a:b;
			const auto& other=a.joint==2?b:a;
			CRY_TEST_CHECK_EQUAL(other.joint,0u);
			CRY_TEST_ASSERT(std::max(limb.a.GetLength(),limb.b.GetLength())<.125f);
			connected=true;
		}
		for(const auto& c:fitted)if(c.joint==2 && c.b.GetLength()>.18f)distal=true;
		CRY_TEST_ASSERT(connected && distal);
		ArticulatedSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetRig(parents,bind,fitted,exclusions));
		auto pose=bind;
		pose[2].q=Quat::CreateRotationZ(gf_PI);
		CRY_TEST_ASSERT(solver.Evaluate(pose).depth>.005f);
	}

	CRY_TEST(ArticulatedCompetingJointContacts)
	{
		// Two folded arms compete for clearance around the torso. A single
		// simultaneous projection stalls, even though a feasible pose exists.
		const std::vector<int32> parents={-1,0,1,2,0,4,5};
		std::vector<QuatT> bind;
		for(const Vec3& p:{Vec3(ZERO),Vec3(-.16f,0,0),Vec3(-.16f,.25f,0),Vec3(-.16f,.5f,0),
			Vec3(.16f,0,0),Vec3(.16f,.25f,0),Vec3(.16f,.5f,0)})bind.emplace_back(Quat(IDENTITY),p);
		const std::vector<JointCapsule> capsules={{0,Vec3(0,.04f,0),Vec3(0,.36f,0),.065f},
			{1,Vec3(0,.02f,0),Vec3(0,.23f,0),.04f},{2,Vec3(0,.02f,0),Vec3(0,.23f,0),.037f},
			{4,Vec3(0,.02f,0),Vec3(0,.23f,0),.04f},{5,Vec3(0,.02f,0),Vec3(0,.23f,0),.037f}};
		ArticulatedSelfCollision solver;
		CRY_TEST_ASSERT(solver.SetRig(parents,bind,capsules,{{1,2},{3,4}}));
		auto pose=bind;
		for(uint32 j=1;j<pose.size();++j)
		{
			const auto p=parents[j];
			const float angle=j==1?-.68f:j==4?.68f:0.f;
			pose[j]=pose[p]*QuatT(Quat::CreateRotationZ(angle),bind[j].t-bind[p].t);
		}
		auto input=pose;
		std::vector<JointContactLimit> limits(pose.size());
		limits[1]={1.f,.75f};limits[4]={1.f,.55f};
		limits[2]={.7f,.5f,Vec3(0,0,1),-.5f,.3f};limits[5]={.7f,.5f,Vec3(0,0,1),-.3f,.5f};
		JointContactSettings settings;
		settings.iterations=1;
		settings.refinementIterations=0;
		const auto simultaneous=solver.Apply(pose,limits,settings);
		CRY_TEST_ASSERT(simultaneous.after.count>1);
		pose=input;
		settings.refinementIterations=96;
		const auto refined=solver.Apply(pose,limits,settings);
		CRY_TEST_CHECK_EQUAL(refined.after.count,0u);
		CRY_TEST_ASSERT(refined.refinements>0);
		for(uint32 j=1;j<pose.size();++j)
		{
			const auto p=parents[j];
			const auto old=input[p].GetInverted()*input[j],now=pose[p].GetInverted()*pose[j];
			CRY_TEST_ASSERT((old.t-now.t).GetLengthSquared()<1.e-10f);
			const Quat change=now.q*old.q.GetInverted();
			const float angle=2.f*atan2f(change.v.GetLength(),fabsf(change.w));
			CRY_TEST_ASSERT(angle<=limits[j].maxAngle+.0001f);
			if(j==2 || j==5)
			{
				CRY_TEST_ASSERT(fabsf(change.v.x)<1.e-6f && fabsf(change.v.y)<1.e-6f);
				const float signedAngle=change.v.z*change.w<0.f?-angle:angle;
				CRY_TEST_ASSERT(signedAngle>=limits[j].minHinge-.0001f && signedAngle<=limits[j].maxHinge+.0001f);
			}
		}
	}
}
#endif
