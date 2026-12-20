#include "NvClothRealtime.h"

#include <NvCloth/Cloth.h>
#include <NvCloth/Factory.h>
#include <NvCloth/Fabric.h>
#include <NvCloth/PhaseConfig.h>
#include <NvCloth/Solver.h>
#include <NvClothExt/ClothFabricCooker.h>
#include <NvClothExt/ClothMeshDesc.h>
#include <foundation/PxErrorCallback.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <map>
#include <stdexcept>
#include <vector>

namespace
{
using namespace nv::cloth;
using physx::PxVec3;
using physx::PxVec4;

class Allocator final : public physx::PxAllocatorCallback
{
public:
    void* allocate(size_t size, const char*, const char*, int) override { return _aligned_malloc(size, 16); }
    void deallocate(void* p) override { _aligned_free(p); }
};

class Errors final : public physx::PxErrorCallback
{
public:
    void reportError(physx::PxErrorCode::Enum code, const char* message, const char* file, int line) override
    {
        if (code != physx::PxErrorCode::eDEBUG_INFO)
            std::fprintf(stderr, "[StudioNvCloth] %s (%s:%d)\n", message, file, line);
    }
};

class Asserts final : public nv::cloth::PxAssertHandler
{
public:
    void operator()(const char* expression, const char* file, int line, bool&) override
    {
        std::fprintf(stderr, "[StudioNvCloth] assert %s (%s:%d)\n", expression, file, line);
        std::abort();
    }
};

void initializeLibrary()
{
    struct Callbacks
    {
        Allocator allocator;
        Errors errors;
        Asserts asserts;
        Callbacks() { InitializeNvCloth(&allocator, &errors, &asserts, nullptr); }
    };
    static Callbacks callbacks;
}

template<class T> Range<const T> range(const std::vector<T>& data)
{
    if (data.empty()) return {};
    return {data.data(), data.data() + data.size()};
}

PxVec3 point(const float* values, uint32_t i)
{
    return {values[3 * i], values[3 * i + 1], values[3 * i + 2]};
}

struct FactoryDelete { void operator()(Factory* p) const { if (p) NvClothDestroyFactory(p); } };
struct FabricDelete { void operator()(Fabric* p) const { if (p) p->decRefCount(); } };

struct MaterialTriangle
{
    std::array<uint32_t, 3> vertices;
    float inverseLength, inverseHeight, shear;

    float stretch(const float* positions) const
    {
        const PxVec3 a = point(positions, vertices[1]) - point(positions, vertices[0]);
        const PxVec3 b = point(positions, vertices[2]) - point(positions, vertices[0]);
        const PxVec3 u = a * inverseLength;
        const PxVec3 v = (b - u * shear) * inverseHeight;
        const float uu = u.dot(u), vv = v.dot(v), uv = u.dot(v);
        return std::sqrt(std::max(0.f, .5f * (uu + vv + std::hypot(uu - vv, 2.f * uv))));
    }
};

struct Garment
{
    std::vector<uint32_t> vertices;
    std::vector<std::array<uint32_t, 3>> faces;
    std::vector<float> weights;
    std::unique_ptr<Cloth> cloth;
    bool registered = false;
};

float capsuleDistance(const CryClothIPCCapsule& capsule, const PxVec3& lo, const PxVec3& hi)
{
    float squared = 0.f;
    for (unsigned axis = 0; axis < 3; ++axis)
    {
        const float lower = std::min(capsule.a[axis], capsule.b[axis]);
        const float upper = std::max(capsule.a[axis], capsule.b[axis]);
        const float gap = std::max({0.f, lo[axis] - upper, lower - hi[axis]});
        squared += gap * gap;
    }
    return std::sqrt(squared) - capsule.radius;
}

PxVec4 sphere(const float* v, float radius) { return {v[0], v[1], v[2], radius}; }
}

struct NvClothRealtime::State
{
    std::unique_ptr<Factory, FactoryDelete> factory;
    std::unique_ptr<Solver> solver;
    std::vector<Garment> garments;
    std::vector<MaterialTriangle> material;
    std::vector<uint32_t> bodyTriangles;
    std::vector<float> previous;
    std::vector<CryClothIPCCapsule> previousCapsules;
    CryClothIPCParameters parameters;
    uint32_t vertexCount = 0, triangleCount = 0, dynamicCount = 0;

    ~State()
    {
        if (solver)
            for (auto& garment : garments)
                if (garment.registered) solver->removeCloth(garment.cloth.get());
    }

    void initialize(const CryClothIPCMesh& mesh, const uint32_t* groups, const CryClothIPCParameters& config)
    {
        if (!mesh.bind || !mesh.triangles || !groups || !mesh.dynamicVertexCount ||
            mesh.dynamicVertexCount > mesh.vertexCount || mesh.vertexCount > UINT32_MAX / 3 ||
            mesh.triangleCount > UINT32_MAX / 3 || !std::isfinite(config.maxStretch) || config.maxStretch <= 1.f ||
            !std::isfinite(config.activationDistance) || config.activationDistance <= 0.f ||
            !std::isfinite(config.gravity) || !std::isfinite(config.maxKinematicStep) ||
            !std::isfinite(config.damping) || !std::isfinite(config.friction))
            throw std::invalid_argument("Invalid NvCloth mesh or material");
        parameters = config;
        vertexCount = mesh.vertexCount; triangleCount = mesh.triangleCount; dynamicCount = mesh.dynamicVertexCount;
        const float* initial = mesh.initial ? mesh.initial : mesh.bind;
        previous.assign(initial, initial + 3 * vertexCount);
        for (uint32_t i = 0; i < vertexCount; ++i)
            if (!point(mesh.bind, i).isFinite() || !point(initial, i).isFinite())
                throw std::invalid_argument("Invalid NvCloth positions");
        if (mesh.animationWeight)
            for (uint32_t i = 0; i < dynamicCount; ++i)
                if (!std::isfinite(mesh.animationWeight[i])) throw std::invalid_argument("Invalid NvCloth animation weight");

        std::map<uint32_t, size_t> byGroup;
        std::vector<uint32_t> local(dynamicCount);
        for (uint32_t i = 0; i < dynamicCount; ++i)
        {
            auto inserted = byGroup.emplace(groups[i], garments.size());
            if (!groups[i]) throw std::invalid_argument("Missing NvCloth garment group");
            if (inserted.second) garments.emplace_back();
            auto& garment = garments[inserted.first->second];
            local[i] = static_cast<uint32_t>(garment.vertices.size());
            garment.vertices.push_back(i);
        }
        if (garments.size() > 32) throw std::invalid_argument("NvCloth inter-collision supports 32 garments per solver");
        std::vector<float> area(dynamicCount, 0.f);
        for (uint32_t i = 0; i < triangleCount; ++i)
        {
            std::array<uint32_t, 3> face;
            std::copy_n(mesh.triangles + 3 * i, 3, face.begin());
            if (*std::max_element(face.begin(), face.end()) >= vertexCount)
                throw std::invalid_argument("Invalid NvCloth triangle");
            if (*std::min_element(face.begin(), face.end()) >= dynamicCount)
            {
                bodyTriangles.insert(bodyTriangles.end(), face.begin(), face.end());
                continue;
            }
            if (*std::max_element(face.begin(), face.end()) >= dynamicCount ||
                groups[face[0]] != groups[face[1]] || groups[face[0]] != groups[face[2]])
                throw std::invalid_argument("Triangle crosses NvCloth garment boundaries");
            const PxVec3 a = point(mesh.bind, face[1]) - point(mesh.bind, face[0]);
            const PxVec3 b = point(mesh.bind, face[2]) - point(mesh.bind, face[0]);
            const float length = a.magnitude(), height = length > 0.f ? a.cross(b).magnitude() / length : 0.f;
            if (length < 1.e-7f || height < 1.e-7f) throw std::invalid_argument("Degenerate NvCloth fabric");
            material.push_back({face, 1.f / length, 1.f / height, a.dot(b) / length});
            for (uint32_t v : face) area[v] += length * height / 6.f;
            garments[byGroup.at(groups[face[0]])].faces.push_back({local[face[0]], local[face[1]], local[face[2]]});
        }

        initializeLibrary();
        factory.reset(NvClothCreateFactoryCPU());
        if (!factory) throw std::runtime_error("NvCloth CPU factory creation failed");
        solver.reset(factory->createSolver());
        if (!solver) throw std::runtime_error("NvCloth solver creation failed");

        for (auto& garment : garments)
        {
            const uint32_t count = static_cast<uint32_t>(garment.vertices.size());
            if (count > 65535 || garment.faces.empty()) throw std::invalid_argument("NvCloth fabric vertex limit or missing faces");
            float average = 0.f;
            for (uint32_t v : garment.vertices) average += area[v];
            average /= count;
            std::vector<PxVec4> rest, particles;
            for (uint32_t v : garment.vertices)
            {
                const float mass = mesh.pinned && mesh.pinned[v] ? 0.f : std::clamp(average / std::max(area[v], 1.e-12f), .1f, 10.f);
                rest.emplace_back(point(mesh.bind, v), mass);
                particles.emplace_back(point(initial, v), mass);
                garment.weights.push_back(mesh.animationWeight ? std::clamp(mesh.animationWeight[v], 0.f, 1.f) : 1.f);
            }
            ClothMeshDesc desc;
            desc.points.data = rest.data(); desc.points.count = count; desc.points.stride = sizeof(PxVec4);
            desc.invMasses.data = &rest.front().w; desc.invMasses.count = count; desc.invMasses.stride = sizeof(PxVec4);
            desc.triangles.data = garment.faces.data(); desc.triangles.count = static_cast<uint32_t>(garment.faces.size());
            desc.triangles.stride = sizeof(garment.faces.front());
            nv::cloth::Vector<int32_t>::Type phaseTypes;
            std::unique_ptr<Fabric, FabricDelete> fabric(NvClothCookFabricFromMesh(factory.get(), desc, PxVec3(0, 0, -1), &phaseTypes, false));
            if (!fabric || fabric->getNumPhases() > 65535) throw std::runtime_error("NvCloth fabric cooking failed");
            garment.cloth.reset(factory->createCloth(range(particles), *fabric));
            if (!garment.cloth) throw std::runtime_error("NvCloth garment creation failed");
            auto& cloth = *garment.cloth;
            std::vector<PhaseConfig> phases;
            for (uint32_t i = 0; i < fabric->getNumPhases(); ++i)
            {
                PhaseConfig phase(static_cast<uint16_t>(i));
                const bool bend = phaseTypes[i] == ClothFabricPhaseType::eBENDING;
                phase.mStiffness = bend ? .35f : 1.f;
                phase.mCompressionLimit = .9f;
                phase.mStretchLimit = config.maxStretch;
                phases.push_back(phase);
            }
            cloth.setPhaseConfig(range(phases));
            cloth.setGravity(PxVec3(0, 0, config.gravity));
            cloth.setDamping(PxVec3(std::clamp(1.f - config.damping, 0.f, 1.f)));
            cloth.setSolverFrequency(360.f);
            cloth.setStiffnessFrequency(60.f);
            cloth.setFriction(std::clamp(config.friction, 0.f, 1.f));
            cloth.enableContinuousCollision(true);
            cloth.setSelfCollisionDistance(config.activationDistance);
            cloth.setSelfCollisionStiffness(.9f);
            cloth.setRestPositions(range(rest));
            cloth.setMotionConstraintStiffness(.9f);
            // Virtual particles add triangle-interior contacts against the
            // body proxy, in addition to the real particle collisions.
            std::vector<std::array<uint32_t, 4>> virtualParticles;
            virtualParticles.reserve(garment.faces.size());
            for (const auto& f : garment.faces) virtualParticles.push_back({f[0], f[1], f[2], 0});
            const auto* triples = reinterpret_cast<const uint32_t (*)[4]>(virtualParticles.data());
            const PxVec3 barycentre(1.f / 3.f);
            cloth.setVirtualParticles({triples, triples + virtualParticles.size()}, {&barycentre, &barycentre + 1});
            solver->addCloth(&cloth);
            garment.registered = true;
        }
        solver->setInterCollisionDistance(config.activationDistance);
        solver->setInterCollisionStiffness(.9f);
        solver->setInterCollisionNbIterations(3);
        solver->setInterCollisionFilter([](void*, void*) { return true; });
    }

    void updateCollisions(Garment& garment, const float* target, const CryClothIPCCapsule* capsules, uint32_t count)
    {
        auto& cloth = *garment.cloth;
        if (count)
        {
            PxVec3 lo(std::numeric_limits<float>::max()), hi(-std::numeric_limits<float>::max());
            for (uint32_t index : garment.vertices)
            {
                const PxVec3 a = point(previous.data(), index), b = point(target, index);
                for (unsigned axis = 0; axis < 3; ++axis)
                {
                    lo[axis] = std::min({lo[axis], a[axis], b[axis]});
                    hi[axis] = std::max({hi[axis], a[axis], b[axis]});
                }
            }
            // NvCloth has 32 analytic spheres per cloth. Choose the closest
            // swept capsules per garment, keeping each start/target pair
            // together when the selection changes on the next frame.
            std::vector<std::pair<float, uint32_t>> ranked;
            const auto* old = previousCapsules.size() == count ? previousCapsules.data() : capsules;
            for (uint32_t i = 0; i < count; ++i)
                ranked.emplace_back(std::min(capsuleDistance(old[i], lo, hi), capsuleDistance(capsules[i], lo, hi)), i);
            std::sort(ranked.begin(), ranked.end());
            if (ranked.size() > 16) ranked.resize(16);
            std::vector<PxVec4> start, end;
            std::vector<uint32_t> connections;
            for (const auto& entry : ranked)
            {
                const auto& a = old[entry.second]; const auto& b = capsules[entry.second];
                const auto index = static_cast<uint32_t>(start.size());
                connections.insert(connections.end(), {index, index + 1});
                start.push_back(sphere(a.a, a.radius)); start.push_back(sphere(a.b, a.radius));
                end.push_back(sphere(b.a, b.radius)); end.push_back(sphere(b.b, b.radius));
            }
            if (cloth.getNumCapsules()) cloth.setCapsules({}, 0, cloth.getNumCapsules());
            cloth.setSpheres(range(start), range(end));
            cloth.setCapsules(range(connections), 0, 0);
            if (cloth.getNumTriangles()) cloth.setTriangles({}, 0, cloth.getNumTriangles());
        }
        else
        {
            if (cloth.getNumCapsules()) cloth.setCapsules({}, 0, cloth.getNumCapsules());
            if (cloth.getNumSpheres()) cloth.setSpheres({}, 0, cloth.getNumSpheres());
            std::vector<PxVec3> start, end;
            for (uint32_t index : bodyTriangles)
            {
                start.push_back(point(previous.data(), index)); end.push_back(point(target, index));
            }
            if (!start.empty()) cloth.setTriangles(range(start), range(end), 0);
        }
    }

    uint32_t step(const float* target, const CryClothIPCCapsule* capsules, uint32_t count,
                  float dt, float* positions, CryClothIPCStats& stats)
    {
        stats.vertices = vertexCount; stats.triangles = triangleCount;
        if (!target || !positions || (count && !capsules) || count > 256 || !std::isfinite(dt))
            return CryClothIPC_InvalidMesh;
        for (uint32_t i = 0; i < vertexCount; ++i)
            if (!point(target, i).isFinite()) return CryClothIPC_InvalidMesh;
        for (uint32_t i = 0; i < count; ++i)
            if (!point(capsules[i].a, 0).isFinite() || !point(capsules[i].b, 0).isFinite() ||
                !std::isfinite(capsules[i].radius) || capsules[i].radius <= 0.f) return CryClothIPC_InvalidMesh;
        for (auto& garment : garments)
        {
            updateCollisions(garment, target, capsules, count);
            auto& cloth = *garment.cloth;
            auto constraints = cloth.getMotionConstraints();
            auto particles = cloth.getCurrentParticles();
            for (uint32_t i = 0; i < garment.vertices.size(); ++i)
            {
                const PxVec3 p = point(target, garment.vertices[i]);
                const float radius = std::clamp(parameters.maxKinematicStep * 2.f, .005f, .10f);
                constraints[i] = PxVec4(p, particles[i].w > 0.f ? radius / std::max(.1f, garment.weights[i]) : 0.f);
                if (particles[i].w == 0.f) particles[i] = PxVec4(p, 0.f);
            }
        }
        const float stepTime = std::clamp(dt > 0.f ? dt : 1.f / 60.f, 1.f / 240.f, .1f);
        if (!solver->beginSimulation(stepTime)) return CryClothIPC_NumericalFailure;
        for (int chunk = 0; chunk < solver->getSimulationChunkCount(); ++chunk) solver->simulateChunk(chunk);
        solver->endSimulation();
        if (solver->hasError()) return CryClothIPC_NumericalFailure;
        std::copy_n(target, 3 * vertexCount, positions);
        for (auto& garment : garments)
        {
            const auto particles = static_cast<const Cloth&>(*garment.cloth).getCurrentParticles();
            for (uint32_t i = 0; i < garment.vertices.size(); ++i)
            {
                const auto& p = particles[i]; const uint32_t v = garment.vertices[i];
                if (!p.isFinite()) return CryClothIPC_NumericalFailure;
                positions[3 * v] = p.x; positions[3 * v + 1] = p.y; positions[3 * v + 2] = p.z;
                stats.maxTargetError = std::max(stats.maxTargetError, (point(positions, v) - point(target, v)).magnitude());
            }
        }
        stats.maxStretch = 1.f;
        for (const auto& triangle : material) stats.maxStretch = std::max(stats.maxStretch, triangle.stretch(positions));
        if (!std::isfinite(stats.maxStretch) || !std::isfinite(stats.maxTargetError)) return CryClothIPC_NumericalFailure;
        stats.substeps = 1;
        previous.assign(positions, positions + 3 * vertexCount);
        previousCapsules.clear();
        if (count) previousCapsules.assign(capsules, capsules + count);
        return CryClothIPC_Ok;
    }
};

NvClothRealtime::NvClothRealtime(const CryClothIPCMesh& mesh, const uint32_t* groups,
                                 const CryClothIPCParameters& parameters)
    : m_state(std::make_unique<State>())
{
    m_state->initialize(mesh, groups, parameters);
}

NvClothRealtime::~NvClothRealtime() = default;

uint32_t NvClothRealtime::Step(const float* animated, const CryClothIPCCapsule* capsules, uint32_t capsuleCount,
                               float dt, float* positions, CryClothIPCStats& stats)
{
    stats = {};
    return stats.status = m_state->step(animated, capsules, capsuleCount, dt, positions, stats);
}
