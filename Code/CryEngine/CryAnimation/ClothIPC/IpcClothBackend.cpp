#include <CryAnimation/CryClothIPC.h>
#include "BoundedClothCCD.h"
#include "XpbdClothPredictor.h"

#include <ipc/ipc.hpp>
#include <ipc/barrier/adaptive_stiffness.hpp>
#include <ipc/collisions/normal/normal_collisions.hpp>
#include <ipc/potentials/barrier_potential.hpp>
#include <ipc/potentials/friction_potential.hpp>

#include <Eigen/IterativeLinearSolvers>
#include <Eigen/SparseCholesky>
#include <Eigen/SVD>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

namespace
{
using Points = Eigen::MatrixXd;
using Vector = Eigen::VectorXd;
using Sparse = Eigen::SparseMatrix<double>;
using Triplet = Eigen::Triplet<double>;
using Face = std::array<int, 3>;
using Edge = std::array<int, 2>;

constexpr double kMinimumSingularValue = 0.02;
constexpr double kKinematicWeight = 10000.0;

Points readPoints(const float* source, uint32_t count)
{
    using Input = Eigen::Matrix<float, Eigen::Dynamic, 3, Eigen::RowMajor>;
    return Eigen::Map<const Input>(source, count, 3).cast<double>();
}

void writePoints(const Points& points, float* destination)
{
    using Output = Eigen::Matrix<float, Eigen::Dynamic, 3, Eigen::RowMajor>;
    Eigen::Map<Output>(destination, points.rows(), 3) = points.cast<float>();
}

Vector flatten(const Points& points)
{
    Vector result(points.size());
    for (Eigen::Index i = 0; i < points.rows(); ++i)
        result.segment<3>(3 * i) = points.row(i).transpose();
    return result;
}

Points unflatten(const Vector& vector)
{
    Points points(vector.size() / 3, 3);
    for (Eigen::Index i = 0; i < points.rows(); ++i)
        points.row(i) = vector.segment<3>(3 * i).transpose();
    return points;
}

struct Topology
{
    Points bind;
    Eigen::MatrixXi faces, edges;
    unsigned dynamicCount = 0;

    explicit Topology(const CryClothIPCMesh& input)
    {
        if (!input.bind || !input.triangles || input.vertexCount < 3 || !input.triangleCount ||
            !input.dynamicVertexCount || input.dynamicVertexCount > input.vertexCount ||
            input.vertexCount > static_cast<uint32_t>(std::numeric_limits<int>::max() / 3) ||
            input.triangleCount > static_cast<uint32_t>(std::numeric_limits<int>::max() / 3))
            throw std::invalid_argument("Invalid cloth topology");
        bind = readPoints(input.bind, input.vertexCount);
        dynamicCount = input.dynamicVertexCount;
        if (!bind.allFinite()) throw std::invalid_argument("Non-finite bind positions");
        faces.resize(input.triangleCount, 3);
        std::vector<Edge> uniqueEdges;
        uniqueEdges.reserve(size_t(input.triangleCount) * 3);
        for (unsigned i = 0; i < input.triangleCount; ++i)
        {
            Face face;
            for (unsigned k = 0; k < 3; ++k)
            {
                const auto vertex = input.triangles[3 * i + k];
                if (vertex >= input.vertexCount) throw std::invalid_argument("Invalid face index");
                face[k] = static_cast<int>(vertex);
                faces(i, k) = face[k];
            }
            const Eigen::Vector3d a = bind.row(face[1]) - bind.row(face[0]);
            const Eigen::Vector3d b = bind.row(face[2]) - bind.row(face[0]);
            if (a.cross(b).squaredNorm() <= 1e-24)
                throw std::invalid_argument("Degenerate cloth face");
            for (unsigned k = 0; k < 3; ++k)
                uniqueEdges.push_back({std::min(face[k], face[(k + 1) % 3]),
                                       std::max(face[k], face[(k + 1) % 3])});
        }
        std::sort(uniqueEdges.begin(), uniqueEdges.end());
        uniqueEdges.erase(std::unique(uniqueEdges.begin(), uniqueEdges.end()), uniqueEdges.end());
        edges.resize(uniqueEdges.size(), 2);
        for (size_t i = 0; i < uniqueEdges.size(); ++i)
            edges.row(i) << uniqueEdges[i][0], uniqueEdges[i][1];
    }

    ipc::CollisionMesh collisionMesh() const
    {
        ipc::CollisionMesh mesh(bind, edges, faces);
        mesh.can_collide = ipc::make_static_obstacle_filter(dynamicCount);
        return mesh;
    }
};

struct Membrane
{
    Face vertex;
    Eigen::Matrix<double, 3, 2> gradients; // derivatives of the triangle basis functions
    double area;

    Eigen::Matrix<double, 3, 2> deformation(const Points& positions) const
    {
        Eigen::Matrix3d x;
        for (int i = 0; i < 3; ++i) x.col(i) = positions.row(vertex[i]).transpose();
        return x * gradients;
    }
};

struct Bend
{
    Edge vertex;
    double length;
};

class Solver
{
public:
    Solver(const CryClothIPCMesh& input, const CryClothIPCParameters& config)
        : topology(input), collisionMesh(topology.collisionMesh()), parameters(validateParameters(config)),
          positions(input.initial ? readPoints(input.initial, input.vertexCount) : topology.bind),
          animatedPrevious(positions), velocities(Points::Zero(positions.rows(), 3)),
          contactPotential(parameters.activationDistance, parameters.contactStiffness),
          frictionPotential(parameters.frictionVelocity)
    {
        if (!positions.allFinite()) throw std::invalid_argument("Invalid initial cloth positions");

        const int count = static_cast<int>(positions.rows());
        fixed.resize(count);
        freeIndex.assign(count * 3, -1);
        follow.resize(count);
        areas = Vector::Zero(count);
        for (int i = 0; i < count; ++i)
        {
            fixed[i] = i >= static_cast<int>(topology.dynamicCount) || (input.pinned && input.pinned[i]);
            follow[i] = i < static_cast<int>(topology.dynamicCount) && input.animationWeight
                ? std::clamp<double>(input.animationWeight[i], 0., 1.) : 1.;
            if (!std::isfinite(follow[i])) throw std::invalid_argument("Invalid attachment weight");
            if (!fixed[i]) for (int k = 0; k < 3; ++k) freeIndex[3 * i + k] = freeCount++;
        }
        buildElasticity();
        const double meanArea = areas.head(topology.dynamicCount).sum() / topology.dynamicCount;
        if (meanArea <= 0) throw std::invalid_argument("Cloth has no dynamic triangles");
        for (unsigned i = 0; i < topology.dynamicCount; ++i)
            areas[i] = std::max(0.05, areas[i] / meanArea);
        for (int i = topology.dynamicCount; i < count; ++i) areas[i] = 1.;
        boundingDiagonal = (topology.bind.colwise().maxCoeff() - topology.bind.colwise().minCoeff()).norm();
        buildHessian();
        xpbdPredictor.initialize(topology.bind,topology.faces,topology.dynamicCount);
    }

    uint32_t initialize(CryClothIPCStats& stats)
    {
        stats.vertices = static_cast<uint32_t>(positions.rows());
        stats.triangles = static_cast<uint32_t>(topology.faces.rows());
        if (ipc::has_intersections(collisionMesh, positions)) return CryClothIPC_InitialIntersection;
        auto strain = strainRange(positions);
        stats.maxStretch = static_cast<float>(strain.second);
        if (!admissible(strain)) return CryClothIPC_InfeasibleStrain;
        ipc::NormalCollisions collisions;
        buildContacts(collisions, positions);
        stats.contacts = static_cast<uint32_t>(collisions.size());
        if (!collisions.empty())
            stats.minDistance = static_cast<float>(std::sqrt(std::max(0., collisions.compute_minimum_distance(collisionMesh, positions))));
        if ((!collisions.empty() && stats.minDistance <= parameters.minimumDistance) ||
            !std::isfinite(contactPotential(collisions, collisionMesh, positions)))
            return CryClothIPC_InitialIntersection;
        return CryClothIPC_Ok;
    }

    uint32_t step(const Points& animated, double dt, CryClothIPCStats& stats)
    {
        stats.vertices = static_cast<uint32_t>(positions.rows());
        stats.triangles = static_cast<uint32_t>(topology.faces.rows());
        if (animated.rows() != positions.rows() || !animated.allFinite() || !std::isfinite(dt) || dt < 0)
            return CryClothIPC_InvalidMesh;

        struct Transaction
        {
            Points& positions;
            Points& velocities;
            ipc::BarrierPotential& barrier;
            Points savedPositions;
            Points savedVelocities;
            double savedStiffness;
            bool committed = false;
            ~Transaction()
            {
                if (!committed)
                {
                    positions = std::move(savedPositions);
                    velocities = std::move(savedVelocities);
                    barrier.set_stiffness(savedStiffness);
                }
            }
        } transaction{positions, velocities, contactPotential, positions, velocities, contactPotential.stiffness()};
        // Contact stiffness is the configured floor. Retain the adaptive
        // stiffness across frames while a moving obstacle is in sustained
        // contact, and recover the original material response away from it.
        if (contactPotential.stiffness() > parameters.contactStiffness)
        {
            ipc::NormalCollisions frameContacts;
            buildContacts(frameContacts, positions);
            const double relaxedDistance = parameters.minimumDistance + .5 * parameters.activationDistance;
            if (frameContacts.empty() || frameContacts.compute_minimum_distance(collisionMesh, positions) > relaxedDistance * relaxedDistance)
                contactPotential.set_stiffness(parameters.contactStiffness);
        }
        const Points motion = animated - animatedPrevious;
        const bool prescribedMotion = kinematicError(animatedPrevious, animated) > 0.;
        // A prescribed-motion continuation is a numerical path to the
        // boundary of one implicit Euler step. Subdividing that path must
        // not repeatedly integrate gravity or shorten its physical time:
        // doing so makes the inertial term diverge as the collision search
        // halves the prescribed displacement.
        const double time = dt > 0. ? std::min(dt, 0.1) : 0.;
        Points inertia = time > 0. ? Points(positions + velocities * time) : animated;
        if (time > 0.) inertia.topRows(topology.dynamicCount).col(2).array() += parameters.gravity * time * time;
        ipc::TangentialCollisions frameFriction;
        if (time > 0. && parameters.friction > 0.)
        {
            // Lag friction at the previously committed physical pose.
            // Numerical continuation can adapt the normal barrier, but it
            // must not repeatedly change the tangential force of this same
            // physical time step using those temporary barrier stiffnesses.
            ipc::NormalCollisions contacts;
            buildContacts(contacts, transaction.savedPositions);
            frameFriction.build(collisionMesh, transaction.savedPositions, contacts, contactPotential, parameters.friction);
        }
        const double maxMotion = motion.rowwise().norm().maxCoeff();
        const unsigned substeps = std::clamp<unsigned>(
            static_cast<unsigned>(std::min<double>(parameters.substeps, std::ceil(maxMotion / parameters.maxKinematicStep))),
            1u, parameters.substeps);
        const double nominalFraction = 1. / substeps;
        double completed = 0., fraction = nominalFraction;
        bool recoveringBoundary = false;
        const unsigned maximumAttempts = parameters.substeps * 4;
        const uint64_t maximumIterations=2*uint64_t(parameters.iterations)*parameters.substeps;
        for (unsigned attempt = 0; attempt < maximumAttempts && stats.iterations<maximumIterations && completed < 1. - 1e-10; ++attempt)
        {
            fraction = std::min(fraction, 1. - completed);
            const Points target = animatedPrevious + motion * (completed + fraction);
            const Points previousTarget = animatedPrevious + motion * completed;
            const Points before = positions;
            const bool finalBoundary = !prescribedMotion || completed + fraction >= 1. - 1e-10;
            if (!solveSubstep(target, previousTarget, inertia, transaction.savedPositions, frameFriction,
                    time, finalBoundary, recoveringBoundary, stats))
            {
                recoveringBoundary = true;
                // Each line search moves prescribed vertices by one common
                // fraction and certifies the entire cloth segment. Keep a
                // verified intermediate boundary inside this frame's
                // transaction. Restarting each failed substep from `before`
                // discards the clearance just established at the contact
                // and repeatedly approaches the same obstruction.
                if (prescribedMotion)
                {
                    const double remaining = kinematicError(positions, target);
                    const double requested = kinematicError(before, target);
                    if (remaining == 0.)
                    {
                        // The prescribed coordinates are reached; retry the
                        // constrained relaxation before marking the boundary
                        // complete.
                        continue;
                    }
                    const double progress = requested > 0. ? std::clamp(1. - remaining / requested, 0., 1.) : 0.;
                    const double nextCompleted = completed + fraction * progress;
                    const Points reached = animatedPrevious + motion * nextCompleted;
                    if (kinematicError(positions, reached) <= parameters.tolerance && commitKinematicTarget(reached))
                    {
                        if (progress > 1e-6)
                        {
                            if (finalBoundary && nextCompleted >= 1. - 1e-10) continue;
                            completed = nextCompleted;
                            ++stats.substeps;
                            fraction = std::min(nominalFraction, std::max(2. * fraction * progress, .5 * fraction));
                            continue;
                        }
                        // Fixed geometry is unchanged. Retain collision-free
                        // free-vertex relaxation while reducing the next
                        // prescribed increment.
                    }
                    else positions = before;
                }
                else positions = before;
                fraction *= 0.5;
                if (fraction < 1e-4) break;
                continue;
            }
            ++stats.substeps;
            completed += fraction;
            recoveringBoundary = false;
            fraction = std::min(nominalFraction, fraction * 1.5);
        }
        // The public mesh is float precision. A feasible double candidate
        // can cross the material limit or a neighbouring triangle when
        // rounded for the engine. Validate the exact positions being
        // returned and use those same positions for the next CCD step.
        const bool boundaryCommitted = completed >= 1. - 1e-10 && commitKinematicTarget(animated);
        Points serialized = positions.cast<float>().cast<double>();
        const auto strain = strainRange(serialized);
        stats.maxStretch = static_cast<float>(strain.second);
        stats.maxKinematicError = static_cast<float>(kinematicError(serialized, animated));
        stats.maxTargetError = static_cast<float>((serialized - animated).topRows(topology.dynamicCount).rowwise().norm().maxCoeff());
        if (!boundaryCommitted || !admissible(strain) ||
            stats.maxKinematicError != 0.f || ipc::has_intersections(collisionMesh, serialized))
        {
            return CryClothIPC_MotionBlocked;
        }
        if ((serialized - positions).squaredNorm() > 0. &&
            (!admissibleMotion(serialized) || ipc::compute_collision_free_stepsize(collisionMesh, positions, serialized,
                parameters.minimumDistance, nullptr, continuousContact) < 1.)) return CryClothIPC_MotionBlocked;
        positions = std::move(serialized);
        ipc::NormalCollisions collisions;
        buildContacts(collisions, positions);
        stats.contacts = static_cast<uint32_t>(collisions.size());
        if (!collisions.empty())
            stats.minDistance = static_cast<float>(std::sqrt(std::max(0., collisions.compute_minimum_distance(collisionMesh, positions))));
        if ((!collisions.empty() && stats.minDistance <= parameters.minimumDistance) ||
            !std::isfinite(contactPotential(collisions, collisionMesh, positions)))
            return CryClothIPC_MotionBlocked;
        if (time > 0.)
        {
            velocities = (positions - transaction.savedPositions) / time * parameters.damping;
            for (size_t i = 0; i < fixed.size(); ++i) if (fixed[i]) velocities.row(i).setZero();
        }
        animatedPrevious = animated;
        transaction.committed = true;
        return CryClothIPC_Ok;
    }

    Topology topology;
    ipc::CollisionMesh collisionMesh;
    CryClothIPCParameters parameters;
    Points positions;

private:
    static CryClothIPCParameters validateParameters(const CryClothIPCParameters& config)
    {
        if (!std::isfinite(config.activationDistance) || config.activationDistance <= 0 ||
            !std::isfinite(config.contactStiffness) || config.contactStiffness <= 0 ||
            !std::isfinite(config.maxStretch) || config.maxStretch <= 1.0f ||
            !std::isfinite(config.maxKinematicStep) || config.maxKinematicStep <= 0 ||
            !std::isfinite(config.tolerance) || config.tolerance <= 0 ||
            !std::isfinite(config.membraneStiffness) || config.membraneStiffness < 0 ||
            !std::isfinite(config.strainStiffness) || config.strainStiffness <= 0 ||
            !std::isfinite(config.bendingStiffness) || config.bendingStiffness < 0 ||
            !std::isfinite(config.animationStiffness) || config.animationStiffness < 0 ||
            !std::isfinite(config.minimumDistance) || config.minimumDistance < 0 ||
            !std::isfinite(config.friction) || config.friction < 0 ||
            !std::isfinite(config.frictionVelocity) || config.frictionVelocity <= 0 ||
            !std::isfinite(config.gravity) || !std::isfinite(config.damping) ||
            config.damping < 0 || config.damping > 1 || !config.iterations || !config.substeps ||
            config.substeps > std::numeric_limits<unsigned>::max() / 4)
            throw std::invalid_argument("Invalid cloth parameters");
        return config;
    }

    Points animatedPrevious, velocities;
    ipc::BarrierPotential contactPotential;
    ipc::FrictionPotential frictionPotential;
    BoundedClothCCD continuousContact;
    XpbdClothPredictor xpbdPredictor;
    std::vector<Membrane> membranes;
    std::vector<Bend> bends;
    std::vector<uint8_t> fixed;
    std::vector<int> freeIndex;
    std::vector<double> follow;
    Vector areas;
    Sparse elasticHessian;
    double boundingDiagonal = 0.;
    int freeCount = 0;

    void buildContacts(ipc::NormalCollisions& contacts, const Points& points) const
    {
        contacts.build(collisionMesh, points, parameters.activationDistance, parameters.minimumDistance);
    }

    void adaptContactStiffness(const ipc::NormalCollisions& contacts, double& previousDistance)
    {
        const double distance = contacts.empty() ? std::numeric_limits<double>::infinity() :
            contacts.compute_minimum_distance(collisionMesh, positions);
        // IPC's adaptive stiffness is designed for shrinking positive gaps.
        // A float presentation mesh needs a margin relative to the material
        // activation distance, rather than waiting for the double precision
        // roundoff scale before increasing the contact response.
        const double threshold = parameters.minimumDistance + .1 * parameters.activationDistance;
        const double oldStiffness = contactPotential.stiffness();
        const double stiffness = ipc::update_barrier_stiffness(previousDistance, distance,
            100. * parameters.contactStiffness, oldStiffness, boundingDiagonal,
            threshold / (boundingDiagonal + parameters.minimumDistance), parameters.minimumDistance);
        previousDistance = distance;
        if (stiffness > oldStiffness) contactPotential.set_stiffness(stiffness);
    }

    void buildElasticity()
    {
        std::map<Edge, int> oppositeVertices;
        for (int i = 0; i < topology.faces.rows(); ++i)
        {
            Face vertices = {topology.faces(i, 0), topology.faces(i, 1), topology.faces(i, 2)};
            if (std::any_of(vertices.begin(), vertices.end(), [&](int v) { return v >= static_cast<int>(topology.dynamicCount); }))
                continue;
            const Eigen::Vector3d e0 = topology.bind.row(vertices[1]) - topology.bind.row(vertices[0]);
            const Eigen::Vector3d e1 = topology.bind.row(vertices[2]) - topology.bind.row(vertices[0]);
            const Eigen::Vector3d u = e0.normalized();
            const Eigen::Vector3d normal = e0.cross(e1);
            const Eigen::Vector3d v = normal.normalized().cross(u);
            Eigen::Matrix2d rest;
            rest << e0.norm(), u.dot(e1), 0., v.dot(e1);
            Membrane triangle;
            triangle.vertex = vertices;
            triangle.area = normal.norm() * 0.5;
            triangle.gradients.bottomRows<2>() = rest.inverse();
            triangle.gradients.row(0) = -triangle.gradients.row(1) - triangle.gradients.row(2);
            membranes.push_back(triangle);
            for (int vertex : vertices) areas[vertex] += triangle.area / 3.;
            // Adjacent triangles share a bend spring across their common
            // hinge, as with the distance constraints in native VCloth.
            for (int k = 0; k < 3; ++k)
            {
                const int a = vertices[k], b = vertices[(k + 1) % 3], c = vertices[(k + 2) % 3];
                const Edge edge = {std::min(a, b), std::max(a, b)};
                auto item = oppositeVertices.emplace(edge, c);
                if (!item.second && item.first->second != c)
                {
                    const int other = item.first->second;
                    const double length = (topology.bind.row(c) - topology.bind.row(other)).norm();
                    if (length > 1e-8) bends.push_back({{c, other}, length});
                }
            }
        }
    }

    double membraneWeight(const Membrane& triangle) const
    {
        return parameters.membraneStiffness * triangle.area;
    }

    void buildHessian()
    {
        std::vector<Triplet> entries;
        const int dofs = static_cast<int>(positions.size());
        entries.reserve(membranes.size() * 27 + bends.size() * 12 + dofs);
        for (const auto& triangle : membranes)
        {
            const Eigen::Matrix3d stiffness = membraneWeight(triangle) * triangle.gradients * triangle.gradients.transpose();
            for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) for (int k = 0; k < 3; ++k)
                entries.emplace_back(3 * triangle.vertex[i] + k, 3 * triangle.vertex[j] + k, stiffness(i, j));
        }
        for (const auto& bend : bends)
            for (int k = 0; k < 3; ++k)
            {
                const int a = 3 * bend.vertex[0] + k, b = 3 * bend.vertex[1] + k;
                entries.emplace_back(a, a, parameters.bendingStiffness);
                entries.emplace_back(b, b, parameters.bendingStiffness);
                entries.emplace_back(a, b, -parameters.bendingStiffness);
                entries.emplace_back(b, a, -parameters.bendingStiffness);
            }
        for (int i = 0; i < positions.rows(); ++i)
        {
            const double weight = fixed[i] ? kKinematicWeight : areas[i] * (1. + parameters.animationStiffness * follow[i]);
            for (int k = 0; k < 3; ++k) entries.emplace_back(3 * i + k, 3 * i + k, weight);
        }
        elasticHessian.resize(dofs, dofs);
        elasticHessian.setFromTriplets(entries.begin(), entries.end());
    }

    std::pair<double, double> strainRange(const Points& points) const
    {
        double smallest = 1., largest = 1.;
        for (const auto& triangle : membranes)
        {
            const auto f = triangle.deformation(points);
            const Eigen::Matrix2d g = f.transpose() * f;
            const double trace = g.trace();
            const double discriminant = std::hypot(g(0, 0) - g(1, 1), 2. * g(0, 1));
            smallest = std::min(smallest, std::sqrt(std::max(0., 0.5 * (trace - discriminant))));
            largest = std::max(largest, std::sqrt(std::max(0., 0.5 * (trace + discriminant))));
        }
        return {smallest, largest};
    }

    bool admissible(const std::pair<double, double>& strain) const
    {
        return strain.first > kMinimumSingularValue && strain.second < parameters.maxStretch;
    }

    bool admissiblePresentation(const Points& points) const
    {
        // Check the actual material domain at both solver and presentation
        // precision. A second, tighter acceptance limit would create a
        // finite-energy wall that the Newton method cannot anticipate.
        return admissible(strainRange(points)) &&
            admissible(strainRange(points.cast<float>().cast<double>()));
    }

    using Deformation = Eigen::Matrix<double, 3, 2>;

    static double minimumStretch(const Deformation& deformation)
    {
        const Eigen::Matrix2d metric = deformation.transpose() * deformation;
        const double largest = .5 * (metric.trace() + std::hypot(metric(0, 0) - metric(1, 1), 2. * metric(0, 1)));
        return largest > 0. ? std::sqrt(std::max(0., metric.determinant() / largest)) : 0.;
    }

    // Singular values are Lipschitz continuous in the matrix norm. A bound
    // from both endpoints proves non-collapse of a linear membrane motion.
    // Subdivide only when the bound is inconclusive, so a triangle rotating
    // away from a compressed pose need not take an infinitesimal step.
    static bool certifiesMinimumStretch(const Deformation& first, const Deformation& last,
                                        double firstStretch, double lastStretch, unsigned depth)
    {
        if (std::min(firstStretch, lastStretch) <= kMinimumSingularValue) return false;
        if (std::min(firstStretch, lastStretch) - .5 * (last - first).norm() > kMinimumSingularValue) return true;
        if (depth == 0) return false;
        const Deformation middle = .5 * (first + last);
        const double middleStretch = minimumStretch(middle);
        return certifiesMinimumStretch(first, middle, firstStretch, middleStretch, depth - 1) &&
            certifiesMinimumStretch(middle, last, middleStretch, lastStretch, depth - 1);
    }

    bool admissibleMotion(const Points& candidate) const
    {
        if (!admissiblePresentation(candidate)) return false;
        // The maximum singular value is convex along the linear path.
        // For the lower material bound, explicitly certify each interval.
        for (const auto& triangle : membranes)
        {
            const Deformation first = triangle.deformation(positions);
            const Deformation last = triangle.deformation(candidate);
            if (!certifiesMinimumStretch(first,last,minimumStretch(first),minimumStretch(last),8)) return false;
        }
        return true;
    }

    double kinematicError(const Points& points, const Points& target) const
    {
        double error = 0.;
        for (size_t i = 0; i < fixed.size(); ++i)
            if (fixed[i]) error = std::max(error, (points.row(i) - target.row(i)).norm());
        return error;
    }

    bool commitKinematicTarget(const Points& target)
    {
        Points candidate = positions;
        for (size_t i = 0; i < fixed.size(); ++i)
            if (fixed[i]) candidate.row(i) = target.row(i);
        if ((candidate - positions).squaredNorm() == 0.) return true;
        // A tolerance is suitable for Newton convergence, but the body
        // rendered by the engine uses the actual animation coordinates.
        // Certify the remaining prescribed displacement before publishing.
        if (!admissibleMotion(candidate) ||
            ipc::compute_collision_free_stepsize(collisionMesh, positions, candidate,
                parameters.minimumDistance, nullptr, continuousContact) < 1.) return false;
        ipc::NormalCollisions contacts;
        buildContacts(contacts, candidate);
        if (!std::isfinite(contactPotential(contacts, collisionMesh, candidate))) return false;
        positions = std::move(candidate);
        return true;
    }

    double inverseMass(int vertex) const { return fixed[vertex] ? 0. : 1. / areas[vertex]; }

    // Edge length projections alone do not bound the principal stretches
    // of a membrane with shear or a narrow rest triangle. The same spectral
    // constraints used by the IPC material provide a better soft animation
    // target and a contact-aware kinematic predictor.
    bool projectStrainSweep(Points& candidate, double lower, double upper) const
    {
        bool corrected = false;
        for (const auto& triangle : membranes)
        {
            const Deformation deformation = triangle.deformation(candidate);
            const Eigen::Matrix2d metric = deformation.transpose() * deformation;
            const double difference = std::hypot(metric(0, 0) - metric(1, 1), 2. * metric(0, 1));
            if (metric.trace() + difference <= 2. * upper * upper &&
                metric.trace() - difference >= 2. * lower * lower) continue;
            const Eigen::JacobiSVD<Deformation> svd(deformation, Eigen::ComputeFullU | Eigen::ComputeFullV);
            for (int axis = 0; axis < 2; ++axis)
            {
                const double sigma = svd.singularValues()[axis];
                const double error = sigma - std::clamp(sigma, lower, upper);
                if (error == 0.) continue;
                std::array<Eigen::Vector3d, 3> gradients;
                double weight = 0.;
                for (int k = 0; k < 3; ++k)
                {
                    gradients[k] = svd.matrixU().col(axis) * triangle.gradients.row(k).dot(svd.matrixV().col(axis));
                    weight += inverseMass(triangle.vertex[k]) * gradients[k].squaredNorm();
                }
                if (weight <= 1e-12) continue;
                for (int k = 0; k < 3; ++k)
                    candidate.row(triangle.vertex[k]) -= (error / weight * inverseMass(triangle.vertex[k]) * gradients[k]).transpose();
                corrected = true;
            }
        }
        return corrected;
    }

    bool projectAnimationGoal(Points& goal) const
    {
        if (!xpbdPredictor.limitTargetStrain(goal, fixed, areas, parameters.maxStretch)) return false;
        const double upper = 1. + .85 * (parameters.maxStretch - 1.);
        for (unsigned sweep = 0; sweep < 48; ++sweep)
            if (!projectStrainSweep(goal, .1, upper)) break;
        return goal.allFinite();
    }

    struct MotionContact
    {
        std::array<int, 4> vertices;
        std::array<Eigen::Vector3d, 4> gradients;
        double minimumDisplacement;
        double inverseMass;
        int count;

        double displacement(const Points& delta) const
        {
            double value = 0.;
            for (int k = 0; k < count; ++k) value += gradients[k].dot(delta.row(vertices[k]));
            return value;
        }
    };

    std::vector<MotionContact> motionContacts(const Points& candidate) const
    {
        const double displacement = (candidate - positions).rowwise().norm().maxCoeff();
        const double reach = std::min<double>(displacement, parameters.maxKinematicStep) + 2. * parameters.activationDistance;
        ipc::Candidates swept;
        swept.build(collisionMesh, positions, candidate, parameters.minimumDistance + parameters.activationDistance);
        ipc::NormalCollisions nearby;
        nearby.build(swept, collisionMesh, positions, reach, parameters.minimumDistance);
        std::vector<MotionContact> contacts;
        contacts.reserve(nearby.size());
        for (size_t i = 0; i < nearby.size(); ++i)
        {
            const auto& collision = nearby[i];
            const auto dof = collision.dof(positions, collisionMesh.edges(), collisionMesh.faces());
            const double gap = std::sqrt(std::max(0., collision.compute_distance(dof)));
            if (gap <= 0.) continue;
            const auto vertices = collision.vertex_ids(collisionMesh.edges(), collisionMesh.faces());
            const auto gradient = (collision.compute_distance_gradient(dof) / (2. * gap)).eval();
            MotionContact contact{};
            contact.count = collision.num_vertices();
            // Restore an interior contact gap where the constraints permit
            // it. Merely preserving a microscopic current gap can make a
            // tangential continuation need hundreds of very short prefixes.
            // This is a predictor goal; the configured contact thickness
            // remains the actual hard constraint of the line search.
            contact.minimumDisplacement = parameters.minimumDistance + .15 * parameters.activationDistance - gap;
            for (int j = 0; j < contact.count; ++j)
            {
                const int vertex = static_cast<int>(vertices[j]);
                contact.vertices[j] = vertex;
                contact.gradients[j] = gradient.segment<3>(3 * j);
                contact.inverseMass += inverseMass(vertex) * contact.gradients[j].squaredNorm();
            }
            if (contact.inverseMass > 1e-12) contacts.push_back(contact);
        }
        return contacts;
    }

    // Newton directions based on the barrier Hessian are local. A rapidly
    // moving prescribed collider can approach a new contact before that
    // contact contributes any stiffness. Project the proposed displacement
    // against nearby unilateral contact normals and membrane strain before
    // certifying its straight-line path with IPC.
    void projectKinematicMotion(Points& candidate) const
    {
        if (!candidate.allFinite()) return;
        const auto contacts = motionContacts(candidate);
        const double upper = 1. + .85 * (parameters.maxStretch - 1.);
        const double lower = .1;
        for (unsigned sweep = 0; sweep < 48; ++sweep)
        {
            projectStrainSweep(candidate, lower, upper);
            for (const auto& contact : contacts)
            {
                double displacement = 0.;
                for (int k = 0; k < contact.count; ++k)
                    displacement += contact.gradients[k].dot(candidate.row(contact.vertices[k]) - positions.row(contact.vertices[k]));
                const double deficit = contact.minimumDisplacement - displacement;
                if (deficit <= 0.) continue;
                for (int k = 0; k < contact.count; ++k)
                    candidate.row(contact.vertices[k]) += (deficit / contact.inverseMass * inverseMass(contact.vertices[k]) * contact.gradients[k]).transpose();
            }
        }
    }

    static Deformation projectDeformation(const Deformation& deformation, double lower, double upper)
    {
        const Eigen::JacobiSVD<Deformation> svd(deformation, Eigen::ComputeFullU | Eigen::ComputeFullV);
        return svd.matrixU().leftCols<2>() * svd.singularValues().cwiseMax(lower).cwiseMin(upper).asDiagonal() * svd.matrixV().transpose();
    }

    // A global alternating-direction projection distributes a contact
    // displacement across the connected material surface. Local projections
    // can otherwise exhaust their sweeps while a row of nearby membrane
    // elements is already at its strain limit. Eliminate the prescribed
    // coordinates exactly, solve one sparse global system, and project
    // membrane and linearized contact constraints in the local step. IPC
    // still certifies the resulting displacement before it is accepted.
    bool projectKinematicMotionGlobal(Points& candidate, const std::vector<MotionContact>& contacts) const
    {
        if (!candidate.allFinite() || !freeCount) return false;
        struct MembraneProjection
        {
            Deformation base, value, dual;
            double weight;
        };
        struct ContactProjection
        {
            double base, value, dual, weight;
        };
        const double upper = 1. + .85 * (parameters.maxStretch - 1.);
        constexpr double lower = .1;
        Points delta = candidate - positions;
        Points fixedDelta = delta;
        std::vector<Triplet> entries;
        entries.reserve(membranes.size() * 27 + contacts.size() * 36 + freeCount);
        Vector baseRhs(freeCount);
        for (size_t i = 0; i < fixed.size(); ++i)
        {
            const int index = freeIndex[3 * i];
            if (index < 0) continue;
            fixedDelta.row(i).setZero();
            baseRhs.segment<3>(index) = areas[i] * delta.row(i).transpose();
            for (int axis = 0; axis < 3; ++axis) entries.emplace_back(index + axis, index + axis, areas[i]);
        }
        const Points fixedPose = positions + fixedDelta;
        std::vector<MembraneProjection> membraneProjection;
        membraneProjection.reserve(membranes.size());
        for (const auto& triangle : membranes)
        {
            const double weight = 16. * triangle.area;
            membraneProjection.push_back({triangle.deformation(fixedPose),
                projectDeformation(triangle.deformation(candidate), lower, upper), Deformation::Zero(), weight});
            for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
            {
                const int a = freeIndex[3 * triangle.vertex[i]], b = freeIndex[3 * triangle.vertex[j]];
                if (a < 0 || b < 0) continue;
                const double value = weight * triangle.gradients.row(i).dot(triangle.gradients.row(j));
                for (int axis = 0; axis < 3; ++axis) entries.emplace_back(a + axis, b + axis, value);
            }
        }
        std::vector<ContactProjection> contactProjection;
        contactProjection.reserve(contacts.size());
        for (const auto& contact : contacts)
        {
            const double weight = std::min(1e5, 16. / contact.inverseMass);
            contactProjection.push_back({contact.displacement(fixedDelta),
                std::max(contact.minimumDisplacement, contact.displacement(delta)), 0., weight});
            for (int i = 0; i < contact.count; ++i) for (int j = 0; j < contact.count; ++j)
            {
                const int a = freeIndex[3 * contact.vertices[i]], b = freeIndex[3 * contact.vertices[j]];
                if (a < 0 || b < 0) continue;
                for (int k = 0; k < 3; ++k) for (int l = 0; l < 3; ++l)
                    entries.emplace_back(a+k,b+l,weight*contact.gradients[i][k]*contact.gradients[j][l]);
            }
        }
        Sparse system(freeCount,freeCount);
        system.setFromTriplets(entries.begin(),entries.end());
        Eigen::SimplicialLDLT<Sparse> factor;
        factor.compute(system);
        if (factor.info() != Eigen::Success) return false;
        for (unsigned sweep = 0; sweep < 64; ++sweep)
        {
            Vector rhs = baseRhs;
            for (size_t i = 0; i < membranes.size(); ++i)
            {
                const auto& triangle = membranes[i];
                const auto& projection = membraneProjection[i];
                const Deformation target = projection.value - projection.dual - projection.base;
                for (int k = 0; k < 3; ++k)
                {
                    const int index = freeIndex[3 * triangle.vertex[k]];
                    if (index >= 0) rhs.segment<3>(index) += projection.weight * target * triangle.gradients.row(k).transpose();
                }
            }
            for (size_t i = 0; i < contacts.size(); ++i)
            {
                const auto& contact = contacts[i];
                const auto& projection = contactProjection[i];
                const double target = projection.weight * (projection.value - projection.dual - projection.base);
                for (int k = 0; k < contact.count; ++k)
                {
                    const int index = freeIndex[3 * contact.vertices[k]];
                    if (index >= 0) rhs.segment<3>(index) += target * contact.gradients[k];
                }
            }
            const Vector solution = factor.solve(rhs);
            if (factor.info() != Eigen::Success || !solution.allFinite()) return false;
            for (size_t i = 0; i < fixed.size(); ++i)
            {
                const int index = freeIndex[3*i];
                if (index >= 0) delta.row(i) = solution.segment<3>(index).transpose();
            }
            candidate = positions + delta;
            double strainResidual = 0., contactResidual = 0.;
            for (size_t i = 0; i < membranes.size(); ++i)
            {
                auto& projection = membraneProjection[i];
                const Deformation deformation = membranes[i].deformation(candidate);
                projection.value = projectDeformation(deformation + projection.dual, lower, upper);
                const Deformation residual = deformation - projection.value;
                projection.dual += residual;
                strainResidual = std::max(strainResidual, residual.norm());
            }
            for (size_t i = 0; i < contacts.size(); ++i)
            {
                auto& projection = contactProjection[i];
                const double value = contacts[i].displacement(delta);
                projection.value = std::max(contacts[i].minimumDisplacement, value + projection.dual);
                projection.dual += value - projection.value;
                contactResidual = std::max(contactResidual, std::abs(value - projection.value));
            }
            if (strainResidual < 1e-4 && contactResidual < 1e-6) break;
        }
        return candidate.allFinite();
    }

    // A spectral strain barrier is activated before the material's hard
    // limit. Its reciprocal tail leaves an interior margin under a strong
    // animation target: a logarithmic singularity can otherwise settle
    // within float round-off of the bound and prevent the next moving
    // boundary from advancing. The cubic onset preserves the smooth
    // activation of the original barrier, while its first and second
    // derivatives steer Newton away from the actual material limit.
    double strainBarrier(double sigma, double lower, double upper, double weight,
                         double& derivative, double& curvature) const
    {
        double t = 0., scale = 0.;
        const double activationUpper = 1. + (upper - 1.) * .6;
        constexpr double activationLower = .25;
        if (sigma > activationUpper)
        {
            scale = 1. / (upper - activationUpper);
            t = (sigma - activationUpper) * scale;
        }
        else if (sigma < activationLower)
        {
            scale = -1. / (activationLower - lower);
            t = (sigma - activationLower) * scale;
        }
        derivative = curvature = 0.;
        if (t <= 0.) return 0.;
        if (t >= 1.) return std::numeric_limits<double>::infinity();
        const double inverse = 1. / (1. - t), squared = t * t, cubed = squared * t;
        derivative = weight * (3. * squared * inverse + cubed * inverse * inverse) * scale;
        curvature = weight * (6. * t * inverse + 6. * squared * inverse * inverse +
            2. * cubed * inverse * inverse * inverse) * scale * scale;
        return weight * cubed * inverse;
    }

    double energy(const Points& points, const Points& target, const Points& inertia, double inertiaWeight,
                  Vector* gradient = nullptr, std::vector<Triplet>* strainHessian = nullptr) const
    {
        double value = 0.;
        if (gradient) gradient->setZero(points.size());
        auto add = [&](int vertex, const Eigen::Vector3d& g)
        { if (gradient) gradient->segment<3>(3 * vertex) += g; };
        for (int i = 0; i < points.rows(); ++i)
        {
            const Eigen::Vector3d residual = points.row(i) - target.row(i);
            const double attachment = fixed[i] ? kKinematicWeight : areas[i] * parameters.animationStiffness * follow[i];
            value += 0.5 * attachment * residual.squaredNorm();
            add(i, attachment * residual);
            if (!fixed[i])
            {
                const Eigen::Vector3d d = points.row(i) - inertia.row(i);
                value += 0.5 * areas[i] * inertiaWeight * d.squaredNorm();
                add(i, areas[i] * inertiaWeight * d);
            }
        }
        for (const auto& triangle : membranes)
        {
            using Matrix32 = Eigen::Matrix<double, 3, 2>;
            const Matrix32 deformation = triangle.deformation(points);
            const Eigen::JacobiSVD<Matrix32> svd(deformation, Eigen::ComputeFullU | Eigen::ComputeFullV);
            const Matrix32 rotation = svd.matrixU().leftCols<2>() * svd.matrixV().transpose();
            const Matrix32 residual = deformation - rotation;
            const double stiffness = membraneWeight(triangle);
            value += 0.5 * stiffness * residual.squaredNorm();
            if (gradient)
                for (int i = 0; i < 3; ++i)
                    add(triangle.vertex[i], stiffness * residual * triangle.gradients.row(i).transpose());
            for (int axis = 0; axis < 2; ++axis)
            {
                double derivative, curvature;
                // The constitutive barrier, CCD line search and exported
                // mesh all share the same feasible strain domain. An
                // acceptance bound inside the energy domain can stop a
                // prescribed collider at a finite-energy artificial wall.
                value += strainBarrier(svd.singularValues()[axis], kMinimumSingularValue, parameters.maxStretch,
                                       parameters.strainStiffness * triangle.area, derivative, curvature);
                if (!gradient || curvature <= 0.) continue;
                std::array<Eigen::Vector3d, 3> directions;
                for (int i = 0; i < 3; ++i)
                {
                    directions[i] = svd.matrixU().col(axis) * triangle.gradients.row(i).dot(svd.matrixV().col(axis));
                    add(triangle.vertex[i], derivative * directions[i]);
                }
                if (strainHessian)
                    for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j)
                        for (int k = 0; k < 3; ++k) for (int l = 0; l < 3; ++l)
                            strainHessian->emplace_back(3 * triangle.vertex[i] + k, 3 * triangle.vertex[j] + l,
                                curvature * directions[i][k] * directions[j][l]);
            }
        }
        for (const auto& bend : bends)
        {
            const Eigen::Vector3d delta = points.row(bend.vertex[0]) - points.row(bend.vertex[1]);
            const double length = delta.norm();
            const double error = length - bend.length;
            value += 0.5 * parameters.bendingStiffness * error * error;
            if (gradient && length > 1e-12)
            {
                const Eigen::Vector3d g = parameters.bendingStiffness * error / length * delta;
                add(bend.vertex[0], g); add(bend.vertex[1], -g);
            }
        }
        return value;
    }

    Vector direction(const Points& target, const Vector& gradient, const Sparse& hessian, bool advanceKinematic) const
    {
        Vector step = Vector::Zero(gradient.size());
        for (size_t i = 0; i < fixed.size(); ++i)
            if (fixed[i] && advanceKinematic) step.segment<3>(3 * i) = (target.row(i) - positions.row(i)).transpose();
        if (!freeCount) return step;

        const Vector rhs = -gradient - hessian * step;
        Vector reducedRhs(freeCount);
        std::vector<Triplet> entries;
        entries.reserve(hessian.nonZeros());
        for (int i = 0; i < rhs.size(); ++i)
            if (freeIndex[i] >= 0) reducedRhs[freeIndex[i]] = rhs[i];
        for (int j = 0; j < hessian.outerSize(); ++j)
        {
            if (freeIndex[j] < 0) continue;
            for (Sparse::InnerIterator entry(hessian, j); entry; ++entry)
                if (freeIndex[entry.row()] >= 0)
                    entries.emplace_back(freeIndex[entry.row()], freeIndex[j], entry.value());
        }
        Sparse reduced(freeCount, freeCount);
        reduced.setFromTriplets(entries.begin(), entries.end());
        Vector solution = solveDirection(reduced, reducedRhs);
        if (!solution.allFinite() || reducedRhs.dot(solution) <= 0.)
            solution = reducedRhs.cwiseQuotient(reduced.diagonal().cwiseMax(1e-8));
        for (int i = 0; i < step.size(); ++i) if (freeIndex[i] >= 0) step[i] = solution[freeIndex[i]];
        return step;
    }

    static Vector solveDirection(const Sparse& hessian, const Vector& rhs)
    {
        // The contact and singular-value barriers have very different
        // eigenvalues near their feasible boundary. A direct sparse SPD
        // solve gives a dependable reference direction in that regime.
        Eigen::SimplicialLDLT<Sparse> factorization;
        factorization.compute(hessian);
        if (factorization.info() == Eigen::Success)
        {
            Vector solution = factorization.solve(rhs);
            if (factorization.info() == Eigen::Success && solution.allFinite() && rhs.dot(solution) > 0.)
                return solution;
        }
        Eigen::ConjugateGradient<Sparse, Eigen::Lower | Eigen::Upper> pcg;
        pcg.setTolerance(1e-6);
        pcg.setMaxIterations(320);
        pcg.compute(hessian);
        return pcg.solve(rhs);
    }

    struct Substep
    {
        const Points& target;
        const Points& inertia;
        const Points& start;
        double time;
        double inertiaWeight;
        const ipc::TangentialCollisions& tangential;
    };

    double frictionEnergy(const Substep& substep, const Points& points) const
    {
        if (!substep.time || substep.tangential.empty()) return 0.;
        const Points velocity = (points - substep.start) / substep.time;
        return substep.time * frictionPotential(substep.tangential, collisionMesh, velocity);
    }

    bool lineSearch(const Vector& vector, const Vector& gradient, double previousEnergy,
                    const Substep& substep, CryClothIPCStats& stats, bool prescribedAdvance = false,
                    double minimumStep = 1e-8)
    {
        if (!vector.allFinite() || vector.squaredNorm() < 1e-22 || (!prescribedAdvance && gradient.dot(vector) >= 0.)) return false;
        const Points delta = unflatten(vector);
        double alpha = ipc::compute_collision_free_stepsize(collisionMesh, positions, positions + delta,
                                                           parameters.minimumDistance, nullptr, continuousContact);
        if (alpha < 1.) { ++stats.ccdLimits; alpha *= .99; }
        const double derivative = gradient.dot(vector);
        for (unsigned trial = 0; trial < 24 && alpha >= minimumStep; ++trial, alpha *= 0.5)
        {
            Points candidate = positions + alpha * delta;
            if (!admissibleMotion(candidate)) { ++stats.strainLimits; continue; }
            ipc::NormalCollisions collisions;
            buildContacts(collisions, candidate);
            const double next = energy(candidate, substep.target, substep.inertia, substep.inertiaWeight) +
                contactPotential(collisions, collisionMesh, candidate) + frictionEnergy(substep, candidate);
            // While enforcing the prescribed boundary, a feasible advance
            // can require increasing the cloth's inertial energy. Armijo on
            // the unconstrained objective is only meaningful with the
            // prescribed coordinates satisfied. The subsequent fixed-boundary
            // iterations minimize the original implicit time-step energy.
            if (std::isfinite(next) && (prescribedAdvance || next <= previousEnergy + 1e-4 * alpha * derivative))
            {
                positions = std::move(candidate);
                return true;
            }
        }
        return false;
    }

    bool solveSubstep(const Points& target, const Points& previousTarget, const Points& inertia,
                      const Points& frameStart, const ipc::TangentialCollisions& frameFriction,
                      double time, bool finalBoundary, bool recoveringBoundary, CryClothIPCStats& stats)
    {
        Points projectedTarget, projectedPrevious;
        if (parameters.projectAnimationTargets)
        {
            projectedTarget = target;
            projectedPrevious = previousTarget;
            if (!projectAnimationGoal(projectedTarget) || !projectAnimationGoal(projectedPrevious)) return false;
        }
        const Points& goal = parameters.projectAnimationTargets ? projectedTarget : target;
        const Points& precedingGoal = parameters.projectAnimationTargets ? projectedPrevious : previousTarget;
        const Points& inertiaGoal = time > 0. ? inertia : goal;
        // The normalized material parameters are referenced to a 60 Hz
        // time step. Implicit Euler increases the mass term as h decreases;
        // static fitting keeps the existing unit attachment/inertia weight.
        const double inertiaWeight = time > 0. ? std::pow((1. / 60.) / time, 2.) : 1.;
        Substep substep{goal, inertiaGoal, frameStart, time, inertiaWeight, frameFriction};
        const ipc::TangentialCollisions noFriction;
        unsigned relaxed = 0;
        bool usedGlobalProjection = false;
        double previousContactDistance = std::numeric_limits<double>::infinity();
        for (uint64_t iteration = 0; iteration < 2 * uint64_t(parameters.iterations) && relaxed < parameters.iterations; ++iteration)
        {
            ++stats.iterations;
            if (kinematicError(positions, target) <= parameters.tolerance) commitKinematicTarget(target);
            const double fixedError = kinematicError(positions, target);
            if (fixedError == 0.) ++relaxed;
            else if (iteration >= parameters.iterations) return false;
            // During continuation solve for the smallest feasible correction
            // of the current configuration. An intermediate collider pose
            // is a constraint of the numerical path, not a second physical
            // time step or a new animation spring target. Apply inertia,
            // animation and friction on the fully prescribed boundary.
            Substep feasibility{positions, positions, positions, 0., 1., noFriction};
            const Substep& objective = fixedError > 0. && recoveringBoundary ? feasibility : substep;
            ipc::NormalCollisions contacts;
            buildContacts(contacts, positions);
            adaptContactStiffness(contacts, previousContactDistance);
            Vector gradient;
            std::vector<Triplet> strainEntries;
            const double value = energy(positions, objective.target, objective.inertia, objective.inertiaWeight, &gradient, &strainEntries) +
                contactPotential(contacts, collisionMesh, positions) + frictionEnergy(objective, positions);
            if (!std::isfinite(value)) return false;
            gradient += contactPotential.gradient(contacts, collisionMesh, positions);
            if (objective.time > 0. && !objective.tangential.empty())
            {
                const Points velocity = (positions - objective.start) / objective.time;
                gradient += frictionPotential.gradient(objective.tangential, collisionMesh, velocity);
            }
            if (!gradient.allFinite()) return false;
            double maxFreeGradient = 0.;
            for (int i = 0; i < gradient.size(); ++i)
                if (freeIndex[i] >= 0) maxFreeGradient = std::max(maxFreeGradient, std::abs(gradient[i]));
            if (fixedError == 0. && maxFreeGradient < parameters.tolerance) return true;
            if (fixedError == 0. && !finalBoundary && relaxed >= 6 &&
                strainRange(positions).second < 1. + .90 * (parameters.maxStretch - 1.)) return true;
            if(iteration==0 && fixedError>0.)
            {
                // The animation itself can provide a useful initial
                // displacement of both cloth and rigid moving colliders.
                // Prescribed motion first needs a collision-free feasible
                // start for the constrained energy minimization.
                Points predicted=goal-precedingGoal;
                for(size_t i=0;i<fixed.size();++i)
                {
                    if(fixed[i])predicted.row(i)=target.row(i)-positions.row(i);
                    else predicted.row(i)*=follow[i];
                }
                Points projected=positions+predicted;
                projectKinematicMotion(projected);
                if(lineSearch(flatten(projected-positions),gradient,value,objective,stats,true,.5))
                {
                    ++stats.xpbdSteps;continue;
                }
            }
            Sparse strainHessian(positions.size(), positions.size());
            if (objective.inertiaWeight != 1.)
                for (size_t i = 0; i < fixed.size(); ++i) if (!fixed[i])
                    for (int k = 0; k < 3; ++k)
                        strainEntries.emplace_back(3 * i + k, 3 * i + k, areas[i] * (objective.inertiaWeight - 1.));
            strainHessian.setFromTriplets(strainEntries.begin(), strainEntries.end());
            Sparse hessian = elasticHessian + strainHessian + contactPotential.hessian(contacts, collisionMesh, positions, ipc::PSDProjectionMethod::CLAMP);
            if (objective.time > 0. && !objective.tangential.empty())
            {
                const Points velocity = (positions - objective.start) / objective.time;
                hessian += frictionPotential.hessian(objective.tangential, collisionMesh, velocity, ipc::PSDProjectionMethod::CLAMP) * (1. / objective.time);
            }
            if (fixedError > 0.)
            {
                const Vector prescribed = direction(target, gradient, hessian, true);
                if (lineSearch(prescribed, gradient, value, objective, stats, true, .05)) continue;
                Points projected = positions + unflatten(prescribed);
                projectKinematicMotion(projected);
                if (lineSearch(flatten(projected - positions), gradient, value, objective, stats, true, .002))
                {
                    ++stats.xpbdSteps;
                    continue;
                }
                if (recoveringBoundary && !usedGlobalProjection && projected.allFinite())
                {
                    usedGlobalProjection = true;
                    if (projectKinematicMotionGlobal(projected, motionContacts(projected)) &&
                        lineSearch(flatten(projected - positions), gradient, value, objective, stats, true, .002))
                    {
                        ++stats.xpbdSteps;
                        continue;
                    }
                }
                // When a collider is nearly wedged, first open contact
                // clearance and unload strain with its present position
                // held fixed. This is a feasible initialization of the
                // boundary solve, followed by the original physical energy.
                Points separated = positions;
                projectKinematicMotion(separated);
                Vector clearanceGradient;
                const double clearanceEnergy = energy(positions, feasibility.target, feasibility.inertia, 1., &clearanceGradient) +
                    contactPotential(contacts, collisionMesh, positions);
                clearanceGradient += contactPotential.gradient(contacts, collisionMesh, positions);
                if (lineSearch(flatten(separated - positions), clearanceGradient, clearanceEnergy, feasibility, stats))
                {
                    ++stats.xpbdSteps;
                    continue;
                }
            }
            // A moving collider may need the cloth to slide away before it
            // can advance. Relax with its current position as a hard bound.
            if (!lineSearch(direction(target, gradient, hessian, false), gradient, value, objective, stats)) break;
        }
        return (!finalBoundary || relaxed > 0) && kinematicError(positions, target) == 0.;
    }
};

uint32_t setStatus(CryClothIPCStats* destination, uint32_t status)
{
    if (destination) destination->status = status;
    return status;
}
}

extern "C" uint32_t CryClothIPCVersion() { return CRY_CLOTH_IPC_VERSION; }

extern "C" void* CryClothIPCCreate(const CryClothIPCMesh* mesh,
                                      const CryClothIPCParameters* parameters, CryClothIPCStats* stats)
{
    CryClothIPCStats scratch;
    if (!stats) stats = &scratch;
    *stats = {};
    if (!mesh || !parameters) return nullptr;
    try
    {
        auto solver = std::make_unique<Solver>(*mesh, *parameters);
        stats->status = solver->initialize(*stats);
        if (stats->status == CryClothIPC_Ok) return solver.release();
    }
    catch (const std::invalid_argument&) { stats->status = CryClothIPC_InvalidMesh; }
    catch (...) { stats->status = CryClothIPC_NumericalFailure; }
    return nullptr;
}

extern "C" void CryClothIPCDestroy(void* solver) { delete static_cast<Solver*>(solver); }

extern "C" uint32_t CryClothIPCStep(void* handle, const float* animated, float dt, float* positions,
                                       CryClothIPCStats* stats)
{
    CryClothIPCStats scratch;
    if (!stats) stats = &scratch;
    *stats = {};
    if (!handle || !animated || !positions) return setStatus(stats, CryClothIPC_InvalidMesh);
    try
    {
        auto& solver = *static_cast<Solver*>(handle);
        const auto target = readPoints(animated, static_cast<uint32_t>(solver.positions.rows()));
        const auto status = solver.step(target, dt, *stats);
        writePoints(solver.positions, positions);
        return setStatus(stats, status);
    }
    catch (...) { return setStatus(stats, CryClothIPC_NumericalFailure); }
}

extern "C" uint32_t CryClothIPCCheck(const CryClothIPCMesh* input)
{
    if (!input) return CryClothIPC_InvalidMesh;
    try
    {
        Topology topology(*input);
        const auto mesh = topology.collisionMesh();
        const auto points = input->initial ? readPoints(input->initial, input->vertexCount) : topology.bind;
        if (!points.allFinite()) return CryClothIPC_InvalidMesh;
        return ipc::has_intersections(mesh, points) ? CryClothIPC_InitialIntersection : CryClothIPC_Ok;
    }
    catch (const std::invalid_argument&) { return CryClothIPC_InvalidMesh; }
    catch (...) { return CryClothIPC_NumericalFailure; }
}
