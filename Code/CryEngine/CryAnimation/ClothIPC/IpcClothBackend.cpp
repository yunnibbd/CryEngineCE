#include <CryAnimation/CryClothIPC.h>
#include "BoundedClothCCD.h"
#include "XpbdClothPredictor.h"

#include <ipc/ipc.hpp>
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
            Points savedPositions;
            Points savedVelocities;
            bool committed = false;
            ~Transaction()
            {
                if (!committed)
                {
                    positions = std::move(savedPositions);
                    velocities = std::move(savedVelocities);
                }
            }
        } transaction{positions, velocities, positions, velocities};
        const Points motion = animated - animatedPrevious;
        const double maxMotion = motion.rowwise().norm().maxCoeff();
        const unsigned substeps = std::clamp<unsigned>(
            static_cast<unsigned>(std::min<double>(parameters.substeps, std::ceil(maxMotion / parameters.maxKinematicStep))),
            1u, parameters.substeps);
        const double nominalFraction = 1. / substeps;
        double completed = 0., fraction = nominalFraction;
        const unsigned maximumAttempts = parameters.substeps * 4;
        const uint64_t maximumIterations=uint64_t(parameters.iterations)*parameters.substeps;
        for (unsigned attempt = 0; attempt < maximumAttempts && stats.iterations<maximumIterations && completed < 1. - 1e-10; ++attempt)
        {
            fraction = std::min(fraction, 1. - completed);
            const double h = dt > 0 ? std::min(dt, 0.1) * fraction : 0.;
            const Points target = animatedPrevious + motion * (completed + fraction);
            const Points previousTarget = animatedPrevious + motion * completed;
            Points inertia = h > 0 ? Points(positions + velocities * h) : target;
            if (h > 0) inertia.topRows(topology.dynamicCount).col(2).array() += parameters.gravity * h * h;
            const Points before = positions;
            if (!solveSubstep(target, previousTarget, inertia, h, stats))
            {
                positions = before;
                fraction *= 0.5;
                if (fraction < 1e-4) break;
                continue;
            }
            ++stats.substeps;
            completed += fraction;
            if (h > 0)
            {
                velocities = (positions - before) / h * parameters.damping;
                for (size_t i = 0; i < fixed.size(); ++i) if (fixed[i]) velocities.row(i).setZero();
            }
            fraction = std::min(nominalFraction, fraction * 1.5);
        }
        // The public mesh is float precision. A feasible double candidate
        // can cross the material limit or a neighbouring triangle when
        // rounded for the engine. Validate the exact positions being
        // returned and use those same positions for the next CCD step.
        Points serialized = positions.cast<float>().cast<double>();
        const auto strain = strainRange(serialized);
        stats.maxStretch = static_cast<float>(strain.second);
        stats.maxKinematicError = static_cast<float>(kinematicError(serialized, animated));
        stats.maxTargetError = static_cast<float>((serialized - animated).topRows(topology.dynamicCount).rowwise().norm().maxCoeff());
        if (completed < 1. - 1e-10 || strain.first <= kMinimumSingularValue || strain.second >= parameters.maxStretch ||
            stats.maxKinematicError > parameters.tolerance || ipc::has_intersections(collisionMesh, serialized))
        {
            return CryClothIPC_MotionBlocked;
        }
        positions = std::move(serialized);
        ipc::NormalCollisions collisions;
        buildContacts(collisions, positions);
        stats.contacts = static_cast<uint32_t>(collisions.size());
        if (!collisions.empty())
            stats.minDistance = static_cast<float>(std::sqrt(std::max(0., collisions.compute_minimum_distance(collisionMesh, positions))));
        if ((!collisions.empty() && stats.minDistance <= parameters.minimumDistance) ||
            !std::isfinite(contactPotential(collisions, collisionMesh, positions)))
            return CryClothIPC_MotionBlocked;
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
    int freeCount = 0;

    void buildContacts(ipc::NormalCollisions& contacts, const Points& points) const
    {
        contacts.build(collisionMesh, points, parameters.activationDistance, parameters.minimumDistance);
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
        return strain.first > kMinimumSingularValue && strain.second < stretchLimit();
    }

    double stretchLimit() const
    {
        // Reserve a small fraction of the allowed strain for the float
        // presentation mesh; the exact exported state is checked separately.
        return parameters.maxStretch - std::min(.00025, (parameters.maxStretch - 1.) * .05);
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
        if (!admissible(strainRange(candidate)) ||
            ipc::compute_collision_free_stepsize(collisionMesh, positions, candidate,
                parameters.minimumDistance, nullptr, continuousContact) < 1.) return false;
        ipc::NormalCollisions contacts;
        buildContacts(contacts, candidate);
        if (!std::isfinite(contactPotential(contacts, collisionMesh, candidate))) return false;
        positions = std::move(candidate);
        return true;
    }

    // A spectral strain barrier is activated before the material's hard
    // limit, so the Newton direction is steered away from the boundary.
    // C-IPC uses this type of logarithmic potential directly on the shell's
    // principal stretches. We use a positive Gauss-Newton Hessian of the
    // singular-value terms, coupled to the actual IPC contact Hessian.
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
        const double log = std::log1p(-t), inverse = 1. / (1. - t);
        derivative = weight * (-2. * t * log + t * t * inverse) * scale;
        curvature = weight * (-2. * log + 4. * t * inverse + t * t * inverse * inverse) * scale * scale;
        return -weight * t * t * log;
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
                // The constitutive potential has its singularity at the
                // material limit. The line search reserves a smaller
                // acceptance limit for float conversion. A rounded state
                // inside the material limit must remain in the domain of
                // the energy on the next animation substep.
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
        Points start;
        double time;
        double inertiaWeight;
        ipc::TangentialCollisions tangential;
    };

    double frictionEnergy(const Substep& substep, const Points& points) const
    {
        if (!substep.time || substep.tangential.empty()) return 0.;
        const Points velocity = (points - substep.start) / substep.time;
        return substep.time * frictionPotential(substep.tangential, collisionMesh, velocity);
    }

    bool lineSearch(const Vector& vector, const Vector& gradient, double previousEnergy,
                    const Substep& substep, CryClothIPCStats& stats)
    {
        if (!vector.allFinite() || vector.squaredNorm() < 1e-22 || gradient.dot(vector) >= 0.) return false;
        const Points delta = unflatten(vector);
        double alpha = ipc::compute_collision_free_stepsize(collisionMesh, positions, positions + delta,
                                                           parameters.minimumDistance, nullptr, continuousContact);
        if (alpha < 1.) { ++stats.ccdLimits; alpha *= .99; }
        // A bound on the spectral motion prevents a membrane element from
        // collapsing anywhere along the accepted linear segment.
        for (const auto& triangle : membranes)
        {
            const auto f0 = triangle.deformation(positions);
            const double minimum = Eigen::JacobiSVD<Eigen::Matrix<double, 3, 2>>(f0).singularValues().minCoeff();
            const double change = triangle.deformation(delta).norm();
            if (change > 1e-12)
                alpha = std::min(alpha, std::max(0., minimum - kMinimumSingularValue) / change);
        }
        const double derivative = gradient.dot(vector);
        for (unsigned trial = 0; trial < 24 && alpha >= 1e-8; ++trial, alpha *= 0.5)
        {
            Points candidate = positions + alpha * delta;
            // The spectral norm is convex along a linear deformation path:
            // this endpoint test bounds the maximum strain of the entire step.
            if (!admissible(strainRange(candidate))) { ++stats.strainLimits; continue; }
            ipc::NormalCollisions collisions;
            buildContacts(collisions, candidate);
            const double next = energy(candidate, substep.target, substep.inertia, substep.inertiaWeight) +
                contactPotential(collisions, collisionMesh, candidate) + frictionEnergy(substep, candidate);
            if (std::isfinite(next) && next <= previousEnergy + 1e-4 * alpha * derivative)
            {
                positions = std::move(candidate);
                return true;
            }
        }
        return false;
    }

    bool solveSubstep(const Points& target, const Points& previousTarget, const Points& inertia,
                      double time, CryClothIPCStats& stats)
    {
        Points projectedTarget, projectedPrevious;
        if (parameters.projectAnimationTargets)
        {
            projectedTarget = target;
            projectedPrevious = previousTarget;
            if (!xpbdPredictor.limitTargetStrain(projectedTarget, fixed, areas, parameters.maxStretch) ||
                !xpbdPredictor.limitTargetStrain(projectedPrevious, fixed, areas, parameters.maxStretch)) return false;
        }
        const Points& goal = parameters.projectAnimationTargets ? projectedTarget : target;
        const Points& precedingGoal = parameters.projectAnimationTargets ? projectedPrevious : previousTarget;
        const Points& inertiaGoal = time > 0. ? inertia : goal;
        // The normalized material parameters are referenced to a 60 Hz
        // time step. Implicit Euler increases the mass term as h decreases;
        // static fitting keeps the existing unit attachment/inertia weight.
        const double inertiaWeight = time > 0. ? std::pow((1. / 60.) / time, 2.) : 1.;
        Substep substep{goal, inertiaGoal, positions, time, inertiaWeight, {}};
        if (time > 0. && parameters.friction > 0.)
        {
            ipc::NormalCollisions contacts;
            buildContacts(contacts, positions);
            substep.tangential.build(collisionMesh, positions, contacts, contactPotential, parameters.friction);
        }
        for (unsigned iteration = 0; iteration < parameters.iterations; ++iteration)
        {
            ++stats.iterations;
            ipc::NormalCollisions contacts;
            buildContacts(contacts, positions);
            Vector gradient;
            std::vector<Triplet> strainEntries;
            const double value = energy(positions, goal, inertiaGoal, inertiaWeight, &gradient, &strainEntries) +
                contactPotential(contacts, collisionMesh, positions) + frictionEnergy(substep, positions);
            if (!std::isfinite(value)) return false;
            gradient += contactPotential.gradient(contacts, collisionMesh, positions);
            if (time > 0. && !substep.tangential.empty())
            {
                const Points velocity = (positions - substep.start) / time;
                gradient += frictionPotential.gradient(substep.tangential, collisionMesh, velocity);
            }
            if (!gradient.allFinite()) return false;
            double maxFreeGradient = 0.;
            for (int i = 0; i < gradient.size(); ++i)
                if (freeIndex[i] >= 0) maxFreeGradient = std::max(maxFreeGradient, std::abs(gradient[i]));
            const double fixedError = kinematicError(positions, target);
            if (fixedError <= parameters.tolerance && maxFreeGradient < parameters.tolerance && commitKinematicTarget(target)) return true;
            if(iteration==0 && fixedError>parameters.tolerance)
            {
                // The animation itself can provide a useful initial
                // displacement of both cloth and rigid moving colliders.
                // Accept it only with the same CCD, strain and energy line
                // search used by Newton, otherwise use the coupled solve.
                Points predicted=goal-precedingGoal;
                for(size_t i=0;i<fixed.size();++i)
                {
                    if(fixed[i])predicted.row(i)=target.row(i)-positions.row(i);
                    else predicted.row(i)*=follow[i];
                }
                Points projected=positions+predicted;
                if(xpbdPredictor.project(projected,fixed,areas,time,parameters.bendingStiffness) &&
                   lineSearch(flatten(projected-positions),gradient,value,substep,stats))
                {
                    ++stats.xpbdSteps;continue;
                }
                if(lineSearch(flatten(predicted),gradient,value,substep,stats))continue;
            }
            Sparse strainHessian(positions.size(), positions.size());
            if (inertiaWeight != 1.)
                for (size_t i = 0; i < fixed.size(); ++i) if (!fixed[i])
                    for (int k = 0; k < 3; ++k)
                        strainEntries.emplace_back(3 * i + k, 3 * i + k, areas[i] * (inertiaWeight - 1.));
            strainHessian.setFromTriplets(strainEntries.begin(), strainEntries.end());
            Sparse hessian = elasticHessian + strainHessian + contactPotential.hessian(contacts, collisionMesh, positions, ipc::PSDProjectionMethod::CLAMP);
            if (time > 0. && !substep.tangential.empty())
            {
                const Points velocity = (positions - substep.start) / time;
                hessian += frictionPotential.hessian(substep.tangential, collisionMesh, velocity, ipc::PSDProjectionMethod::CLAMP) * (1. / time);
            }
            if (lineSearch(direction(target, gradient, hessian, true), gradient, value, substep, stats)) continue;
            // During a blocked prescribed displacement, solve the positive
            // kinematic penalty together with the membrane and contact
            // terms. Hard elimination alone requires all prescribed points
            // to move by the same fraction, even if only one is constrained.
            // The substep is still committed only at the prescribed target.
            if (fixedError > parameters.tolerance && lineSearch(solveDirection(hessian, -gradient), gradient, value, substep, stats)) continue;
            // A moving collider may need the cloth to slide away before it
            // can advance. Relax with its current position as a hard bound.
            if (!lineSearch(direction(target, gradient, hessian, false), gradient, value, substep, stats)) break;
        }
        return kinematicError(positions, target) <= parameters.tolerance && commitKinematicTarget(target);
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
