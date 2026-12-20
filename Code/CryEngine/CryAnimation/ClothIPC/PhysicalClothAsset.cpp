#include <CryAnimation/CryClothIPC.h>
#if defined(CRY_CLOTH_WITH_NVCLOTH)
#include "NvClothRealtime.h"
#endif

#include <igl/decimate.h>
#include <igl/facet_components.h>
#include <igl/marching_tets.h>
#include <igl/point_mesh_squared_distance.h>

#include <Eigen/Core>
#include <Eigen/Geometry>
#include <Eigen/SVD>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <vector>

namespace
{
using Points = Eigen::MatrixXd;
using Faces = Eigen::MatrixXi;
using Face = std::array<int, 3>;

Points readPoints(const float* data, size_t count)
{
    using Input = Eigen::Matrix<float, Eigen::Dynamic, 3, Eigen::RowMajor>;
    return Eigen::Map<const Input>(data, count, 3).cast<double>();
}

void writePoints(const Points& points, float* data)
{
    using Output = Eigen::Matrix<float, Eigen::Dynamic, 3, Eigen::RowMajor>;
    Eigen::Map<Output>(data, points.rows(), 3) = points.cast<float>();
}

struct Part
{
    uint32_t group = 0;
    Faces sourceFaces;
    std::vector<uint32_t> sourceFaceIds;
    Points physical;
    Faces faces;
    std::vector<int> sourceVertex;
    std::vector<uint32_t> physicalSourceFaces;
    int offset = 0;
};

// Remove only physically degenerate faces and duplicate triangle instances.
// Every retained face is still checked by IPC during asset initialization.
void compactSurface(Points& vertices, Faces& faces, std::vector<int>* sourceVertices = nullptr,
                    std::vector<uint32_t>* sourceFaces = nullptr)
{
    std::set<Face> seen;
    std::vector<Face> valid;
    std::vector<uint32_t> keptFaces;
    std::vector<int> ids(vertices.rows(), -1);
    for (int i = 0; i < faces.rows(); ++i)
    {
        Face face = {faces(i, 0), faces(i, 1), faces(i, 2)};
        const Eigen::Vector3d a = vertices.row(face[1]) - vertices.row(face[0]);
        const Eigen::Vector3d b = vertices.row(face[2]) - vertices.row(face[0]);
        if (a.cross(b).squaredNorm() <= 1e-24) continue;
        Face key = face;
        std::sort(key.begin(), key.end());
        if (seen.insert(key).second)
        {
            valid.push_back(face);
            if (sourceFaces) keptFaces.push_back((*sourceFaces)[i]);
        }
    }
    Points compact(vertices.rows(), 3);
    std::vector<int> keptVertices;
    int next = 0;
    faces.resize(valid.size(), 3);
    for (int i = 0; i < static_cast<int>(valid.size()); ++i)
        for (int k = 0; k < 3; ++k)
        {
            const int v = valid[i][k];
            if (ids[v] < 0)
            {
                ids[v] = next;
                compact.row(next++) = vertices.row(v);
                if (sourceVertices) keptVertices.push_back((*sourceVertices)[v]);
            }
            faces(i, k) = ids[v];
        }
    compact.conservativeResize(next, 3);
    vertices = std::move(compact);
    if (sourceVertices) *sourceVertices = std::move(keptVertices);
    if (sourceFaces) *sourceFaces = std::move(keptFaces);
}

// Articulated collider vertices are already an authored physical topology.
// Two neighbouring capsules may occupy the same point while belonging to
// different joints, so do not spatially weld their vertices together.
void copyRigidSource(const Points& source, Part& part)
{
    std::vector<int> mapping(source.rows(), -1);
    part.sourceVertex.clear();part.faces.resize(part.sourceFaces.rows(),3);
    for(int i=0;i<part.sourceFaces.rows();++i)for(int k=0;k<3;++k)
    {
        const int v=part.sourceFaces(i,k);
        if(mapping[v]<0)
        {
            mapping[v]=static_cast<int>(part.sourceVertex.size());
            part.sourceVertex.push_back(v);
        }
        part.faces(i,k)=mapping[v];
    }
    part.physical.resize(part.sourceVertex.size(),3);
    for(int i=0;i<part.physical.rows();++i)part.physical.row(i)=source.row(part.sourceVertex[i]);
    part.physicalSourceFaces = part.sourceFaceIds;
}

// Authoring meshes that already form an admissible surface can retain their
// actual topology after welding coincident render vertices. Welding is per
// garment so separate clothing layers never become one physical particle.
void weldSource(const Points& source, Part& part)
{
    using Cell = std::array<int64_t, 3>;
    std::map<Cell, int> cells;
    std::vector<int> mapping(source.rows(), -1);
    std::vector<Eigen::Vector3d> vertices;
    part.sourceVertex.clear();
    part.faces.resize(part.sourceFaces.rows(), 3);
    for (int i = 0; i < part.sourceFaces.rows(); ++i)
        for (int k = 0; k < 3; ++k)
        {
            const int v = part.sourceFaces(i, k);
            if (mapping[v] < 0)
            {
                const Eigen::Vector3d p = source.row(v);
                Cell cell = {int64_t(std::llround(p.x() * 1e6)), int64_t(std::llround(p.y() * 1e6)), int64_t(std::llround(p.z() * 1e6))};
                const auto entry = cells.emplace(cell, static_cast<int>(vertices.size()));
                if (entry.second)
                {
                    vertices.push_back(p);
                    part.sourceVertex.push_back(v);
                }
                mapping[v] = entry.first->second;
            }
            part.faces(i, k) = mapping[v];
        }
    part.physical.resize(vertices.size(), 3);
    for (int i = 0; i < static_cast<int>(vertices.size()); ++i) part.physical.row(i) = vertices[i];
    part.physicalSourceFaces = part.sourceFaceIds;
    compactSurface(part.physical, part.faces, &part.sourceVertex, &part.physicalSourceFaces);
}

struct CombinedMesh
{
    std::vector<float> vertices;
    std::vector<uint32_t> triangles;
    std::vector<uint32_t> labels;
    std::vector<float> animationWeights;
    std::vector<uint8_t> pins;
    uint32_t dynamicCount = 0;

    CryClothIPCMesh view() const
    {
        CryClothIPCMesh desc;
        desc.vertexCount = static_cast<uint32_t>(vertices.size() / 3);
        desc.dynamicVertexCount = dynamicCount;
        desc.triangleCount = static_cast<uint32_t>(triangles.size() / 3);
        desc.bind = vertices.data();
        desc.triangles = triangles.data();
        desc.animationWeight = animationWeights.empty() ? nullptr : animationWeights.data();
        desc.pinned = pins.empty() ? nullptr : pins.data();
        return desc;
    }
};

bool insideCapsule(const Eigen::Vector3d& point, const CryClothIPCCapsule& capsule)
{
    const Eigen::Vector3d a=Eigen::Map<const Eigen::Vector3f>(capsule.a).cast<double>();
    const Eigen::Vector3d axis=Eigen::Map<const Eigen::Vector3f>(capsule.b).cast<double>()-a;
    const Eigen::Vector3d relative=point-a;
    const double length=axis.squaredNorm();
    const double t=length>1e-16?std::clamp(relative.dot(axis)/length,0.,1.):0.;
    return (relative-axis*t).squaredNorm()<double(capsule.radius)*capsule.radius;
}

bool outsideCapsules(const std::vector<Part>& parts, const std::vector<CryClothIPCCapsule>& capsules,
                     const Points* source=nullptr)
{
    if(capsules.empty())return true;
    for(const auto& part:parts)if(part.group)
    {
        if(source)
        {
            for(int i=0;i<part.sourceFaces.rows();++i)for(int k=0;k<3;++k)
                for(const auto& capsule:capsules)if(insideCapsule(source->row(part.sourceFaces(i,k)),capsule))return false;
        }
        else
        {
            for(int i=0;i<part.physical.rows();++i)
                for(const auto& capsule:capsules)if(insideCapsule(part.physical.row(i),capsule))return false;
        }
    }
    return true;
}

Points fitPhysicalReference(const Points& source,const Part& part,const std::vector<CryClothIPCCapsule>& capsules,
                            double spacing)
{
    Points fitted=source;
    if(capsules.empty() || !part.group)return fitted;
    std::vector<int> vertices;
    for(int i=0;i<part.sourceFaces.rows();++i)for(int k=0;k<3;++k)vertices.push_back(part.sourceFaces(i,k));
    std::sort(vertices.begin(),vertices.end());vertices.erase(std::unique(vertices.begin(),vertices.end()),vertices.end());
    // Prepare a draped physical reference outside the solid body. Merely
    // clipping buried source triangles removes whole pieces of tight fabric
    // and leaves their render vertices bound to distant parts of the mesh.
    // The original render reference is retained for the subsequent mapping.
    for(int v:vertices)
    {
        Eigen::Vector3d point=source.row(v);
        for(unsigned pass=0;pass<12;++pass)
        {
            bool moved=false;
            for(const auto& capsule:capsules)
            {
                const Eigen::Vector3d a=Eigen::Map<const Eigen::Vector3f>(capsule.a).cast<double>();
                const Eigen::Vector3d axis=Eigen::Map<const Eigen::Vector3f>(capsule.b).cast<double>()-a;
                const double length=axis.squaredNorm();
                const double relative=length>1e-16?std::clamp((point-a).dot(axis)/length,0.,1.):0.;
                const Eigen::Vector3d center=a+axis*relative;
                Eigen::Vector3d normal=point-center;
                const double distance=normal.norm(),radius=capsule.radius+.85*spacing;
                if(distance>=radius)continue;
                if(distance>1e-10)normal/=distance;
                else if(length>1e-16)normal=axis.unitOrthogonal();
                else normal=Eigen::Vector3d::UnitX();
                point=center+normal*radius;moved=true;
            }
            if(!moved)break;
        }
        fitted.row(v)=point;
    }
    return fitted;
}

CombinedMesh combine(std::vector<Part>& parts)
{
    CombinedMesh result;
    for (auto& part : parts)
    {
        part.offset = static_cast<int>(result.vertices.size() / 3);
        for (int i = 0; i < part.physical.rows(); ++i)
        {
            for (int k = 0; k < 3; ++k) result.vertices.push_back(static_cast<float>(part.physical(i, k)));
            result.labels.push_back(part.group);
        }
        for (int i = 0; i < part.faces.rows(); ++i) for (int k = 0; k < 3; ++k)
            result.triangles.push_back(static_cast<uint32_t>(part.offset + part.faces(i, k)));
        if (part.group) result.dynamicCount += static_cast<uint32_t>(part.physical.rows());
    }
    return result;
}

// Use a common tetrahedral sampling lattice for every garment and the body.
// The offset of the closest-surface partition leaves a finite gap between
// any two groups, including panels whose authored geometry already overlaps.
// Each extracted surface is verified against the other surfaces by IPC.
void reconstruct(const Points& source, std::vector<Part>& parts, double spacing, double clearance,
                 const std::vector<CryClothIPCCapsule>& capsules)
{
    Eigen::Vector3d lo = Eigen::Vector3d::Constant(std::numeric_limits<double>::max());
    Eigen::Vector3d hi = -lo;
    for (auto& part : parts) for (int i = 0; i < part.sourceFaces.rows(); ++i) for (int k = 0; k < 3; ++k)
    {
        const Eigen::Vector3d point = source.row(part.sourceFaces(i, k));
        lo = lo.cwiseMin(point); hi = hi.cwiseMax(point);
    }
    const Eigen::Vector3d origin = lo.array() - 3. * spacing;
    const Eigen::Vector3i dimensions = (((hi - lo) / spacing).array().ceil().cast<int>() + 7).matrix();
    const size_t count = size_t(dimensions[0]) * dimensions[1] * dimensions[2];
    if (count > 6000000) throw std::invalid_argument("Cloth sampling grid too large");
    Points grid(count, 3);
    const auto index = [&](int x, int y, int z) { return x + dimensions[0] * (y + dimensions[1] * z); };
    for (int z = 0; z < dimensions[2]; ++z) for (int y = 0; y < dimensions[1]; ++y) for (int x = 0; x < dimensions[0]; ++x)
        grid.row(index(x, y, z)) = origin + spacing * Eigen::Vector3d(x, y, z);

    Eigen::MatrixXf distances(count, parts.size());
    for (int role = 0; role < static_cast<int>(parts.size()); ++role)
    {
        Eigen::VectorXd squared;
        Eigen::VectorXi indices;
        Points closest;
        const Points fitted=fitPhysicalReference(source,parts[role],capsules,spacing);
        igl::point_mesh_squared_distance(grid, fitted, parts[role].sourceFaces, squared, indices, closest);
        distances.col(role) = squared.cwiseMax(0.).cwiseSqrt().cast<float>();
    }
    const double radius = spacing * .95;
    const double margin = std::min(spacing * .15, std::max(0.0001, clearance * .2));
    // The articulated proxies describe solid volumes, including intentionally
    // overlapping neighbouring joint capsules. A garment surface rebuilt
    // from a tangled render mesh must stay outside this union.
    Eigen::VectorXd bodyInterior = Eigen::VectorXd::Constant(count, -std::numeric_limits<double>::infinity());
    for (const auto& capsule : capsules)
    {
        const Eigen::Vector3d a = Eigen::Map<const Eigen::Vector3f>(capsule.a).cast<double>();
        const Eigen::Vector3d b = Eigen::Map<const Eigen::Vector3f>(capsule.b).cast<double>();
        const Eigen::Vector3d axis = b-a;
        const double squaredLength = axis.squaredNorm();
        // A contour point can be displaced by at most one third of a
        // lattice diagonal from a negative sample. Reserve that distance
        // so interpolation stays outside even a narrow curved capsule.
        const double outerRadius = capsule.radius + margin + .6*spacing;
        Eigen::Vector3d lo = a.cwiseMin(b).array() - outerRadius;
        Eigen::Vector3d hi = a.cwiseMax(b).array() + outerRadius;
        const Eigen::Vector3i start = ((lo-origin)/spacing).array().floor().cast<int>().matrix().cwiseMax(Eigen::Vector3i::Zero());
        const Eigen::Vector3i end = ((hi-origin)/spacing).array().ceil().cast<int>().matrix().cwiseMin(dimensions-Eigen::Vector3i::Ones());
        for (int z=start[2]; z<=end[2]; ++z) for (int y=start[1]; y<=end[1]; ++y) for (int x=start[0]; x<=end[0]; ++x)
        {
            const int i=index(x,y,z);
            const Eigen::Vector3d delta=grid.row(i).transpose()-a;
            const double t=squaredLength>1e-16?std::clamp(delta.dot(axis)/squaredLength,0.,1.):0.;
            bodyInterior[i]=std::max(bodyInterior[i],outerRadius-(delta-axis*t).norm());
        }
    }
    constexpr int decomposition[6][4] = {{0, 1, 3, 7}, {0, 3, 2, 7}, {0, 2, 6, 7},
                                         {0, 6, 4, 7}, {0, 4, 5, 7}, {0, 5, 1, 7}};
    for (int role = 0; role < static_cast<int>(parts.size()); ++role)
    {
        if (!parts[role].group && !capsules.empty())
        {
            // Preserve the original rigid collision geometry and mapping.
            copyRigidSource(source, parts[role]);
            continue;
        }
        Eigen::VectorXd field(count);
        for (int i = 0; i < static_cast<int>(count); ++i)
        {
            double value = distances(i, role) - radius;
            for (int other = 0; other < static_cast<int>(parts.size()); ++other)
                if (other != role) value = std::max(value, double(distances(i, role)) + margin - distances(i, other));
            if (!capsules.empty()) value = std::max(value, bodyInterior[i]);
            // Keep the contour away from tetrahedron corners. The ordinary
            // closest-surface isovalue can produce arbitrarily small slivers
            // and almost touching shells, which makes a membrane Jacobian
            // singular before it ever encounters a moving character. A
            // lattice vertex belongs to at most one part; its negative value
            // has magnitude at most one and all exterior values are at least
            // two. The interiors therefore occupy disjoint subsets of every
            // tetrahedron, with a finite separation before simplification.
            field[i] = value < 0.
                ? -std::clamp(-value / spacing, .5, 1.)
                : std::clamp(2. + value / spacing, 2., 3.);
        }
        std::vector<std::array<int, 4>> tets;
        for (int z = 0; z + 1 < dimensions[2]; ++z)
            for (int y = 0; y + 1 < dimensions[1]; ++y)
                for (int x = 0; x + 1 < dimensions[0]; ++x)
                {
                    std::array<int, 8> corners;
                    unsigned inside = 0;
                    for (int v = 0; v < 8; ++v)
                    {
                        corners[v] = index(x + (v & 1), y + ((v >> 1) & 1), z + (v >> 2));
                        inside += field[corners[v]] < 0.;
                    }
                    if (!inside || inside == 8) continue;
                    for (const auto& tet : decomposition)
                        tets.push_back({corners[tet[0]], corners[tet[1]], corners[tet[2]], corners[tet[3]]});
                }
        if (tets.empty()) throw std::invalid_argument("Unresolved physical garment surface");
        Eigen::MatrixXi tetrahedra(tets.size(), 4);
        for (int i = 0; i < tetrahedra.rows(); ++i) for (int k = 0; k < 4; ++k) tetrahedra(i, k) = tets[i][k];
        Eigen::VectorXi birth;
        auto& part = parts[role];
        part.sourceVertex.clear();
        part.physicalSourceFaces.clear();
        igl::marching_tets(grid, tetrahedra, field, 0., part.physical, part.faces, birth);
        compactSurface(part.physical, part.faces);
        if (!part.faces.rows()) throw std::invalid_argument("Empty physical garment surface");
    }
}

uint32_t sampledFaceBudget(const std::vector<Part>& parts, uint32_t maximum, double spacing)
{
    if (!maximum || !(spacing > 0.)) return maximum;
    // The face budget is an upper bound, not a desired count for every
    // actor. A small reconstructed wardrobe with the same 16k faces as a
    // coat is heavily oversampled relative to its simulation spacing. Its
    // very short rest edges make continuous strain constraints unnecessarily
    // ill-conditioned. Retain the requested physical sampling density
    // while the original render topology and mapping stay independent.
    double area = 0.;
    for (const auto& part : parts) if (part.group)
        for (int i = 0; i < part.faces.rows(); ++i)
        {
            const Eigen::Vector3d a = part.physical.row(part.faces(i,1)) - part.physical.row(part.faces(i,0));
            const Eigen::Vector3d b = part.physical.row(part.faces(i,2)) - part.physical.row(part.faces(i,0));
            area += .5 * a.cross(b).norm();
        }
    const double nominalArea = std::sqrt(3.) * .25 * spacing * spacing;
    const double count = std::ceil(area / nominalArea / 128.) * 128.;
    return static_cast<uint32_t>(std::clamp(count, std::min(256., double(maximum)), double(maximum)));
}

// Simplify the *combined* mesh, so the library's intersection-blocking edge
// collapses also see the neighbouring garment layers. Independently validate
// the resulting topology with the IPC collision check.
void simplify(std::vector<Part>& parts, uint32_t budget, CryClothIPCAssetStats& stats,
              const std::vector<CryClothIPCCapsule>& capsules)
{
    // Do not collapse triangles between two rigid body proxies. The skin
    // mapping of a resulting mixed joint face would no longer be rigid.
    auto simplifiedParts = parts;
    const bool preserveBody = !capsules.empty();
    if (preserveBody)
        simplifiedParts.erase(std::remove_if(simplifiedParts.begin(), simplifiedParts.end(),
            [](const Part& part){return part.group==0;}),
            simplifiedParts.end());
    auto full = combine(simplifiedParts);
    const auto desc = full.view();
    if (!budget || desc.triangleCount <= budget) return;
    Points vertices = readPoints(full.vertices.data(), desc.vertexCount);
    Faces faces(desc.triangleCount, 3);
    for (int i = 0; i < faces.rows(); ++i) for (int k = 0; k < 3; ++k)
        faces(i, k) = full.triangles[3 * i + k];
    Points simplified;
    Faces triangles;
    Eigen::VectorXi birthFace, birthVertex;
    igl::decimate(vertices, faces, static_cast<int>(budget), true, simplified, triangles, birthFace, birthVertex);
    stats.decimatedFaces = static_cast<uint32_t>(triangles.rows());
    stats.decimationStatus = CryClothIPC_InvalidMesh;
    if (!triangles.rows() || triangles.rows() >= faces.rows()) return;
    if (birthVertex.size() != simplified.rows() || birthVertex.minCoeff() < 0 ||
        birthVertex.maxCoeff() >= static_cast<int>(full.labels.size())) return;

    auto candidate = parts;
    for (size_t partIndex = 0; partIndex < candidate.size(); ++partIndex)
    {
        auto& part = candidate[partIndex];
        if (preserveBody && !part.group) continue;
        std::vector<Face> selected;
        for (int i = 0; i < triangles.rows(); ++i)
        {
            Face face = {triangles(i, 0), triangles(i, 1), triangles(i, 2)};
            if (std::all_of(face.begin(), face.end(), [&](int v) { return full.labels[birthVertex[v]] == part.group; }))
                selected.push_back(face);
        }
        if (selected.empty()) return;
        part.physical = simplified;
        part.sourceVertex.clear();
        part.physicalSourceFaces.clear();
        part.faces.resize(selected.size(), 3);
        for (int i = 0; i < part.faces.rows(); ++i) for (int k = 0; k < 3; ++k) part.faces(i, k) = selected[i][k];
        compactSurface(part.physical, part.faces);
        if (stats.reconstructed && part.group)
        {
            Eigen::VectorXi originalComponents, reducedComponents;
            if (igl::facet_components(parts[partIndex].faces, originalComponents) !=
                igl::facet_components(part.faces, reducedComponents)) return;
        }
    }
    auto mesh = combine(candidate);
    auto test = mesh.view();
    stats.decimationStatus = CryClothIPCCheck(&test);
    if (stats.decimationStatus == CryClothIPC_Ok && outsideCapsules(candidate,capsules)) parts = std::move(candidate);
    else if(stats.decimationStatus==CryClothIPC_Ok)stats.decimationStatus=CryClothIPC_InitialIntersection;
}

// The unsigned-distance reconstruction is a solid tube around each source
// garment, with two membranes joined along the source's open edges. Treating
// both of those membranes as cloth changes the topology and prevents them
// from sliding independently of the body at a cuff or an overlapping panel.
// Retain the surface on the authored material side of that feasible tube.
// Selecting existing triangles preserves the verified collision clearance.
void extractMaterialSheet(const Points& source, Part& part, double spacing,
                          const std::vector<CryClothIPCCapsule>& capsules)
{
    const Points fitted = fitPhysicalReference(source, part, capsules, spacing);
    Points centers(part.faces.rows(), 3);
    for (int i = 0; i < part.faces.rows(); ++i)
        centers.row(i) = (part.physical.row(part.faces(i,0)) + part.physical.row(part.faces(i,1)) +
                          part.physical.row(part.faces(i,2))) / 3.;
    Eigen::VectorXd squared;
    Eigen::VectorXi nearest, components;
    Points closest;
    igl::point_mesh_squared_distance(centers, fitted, part.sourceFaces, squared, nearest, closest);
    const int count = igl::facet_components(part.faces, components);
    Eigen::VectorXd side(part.faces.rows());
    Eigen::VectorXd exterior = Eigen::VectorXd::Constant(count, -std::numeric_limits<double>::infinity());
    for (int i = 0; i < part.faces.rows(); ++i)
    {
        const int f = nearest[i];
        const Eigen::Vector3d a = fitted.row(part.sourceFaces(f,1)) - fitted.row(part.sourceFaces(f,0));
        const Eigen::Vector3d b = fitted.row(part.sourceFaces(f,2)) - fitted.row(part.sourceFaces(f,0));
        Eigen::Vector3d normal = a.cross(b);
        if (normal.squaredNorm() < 1e-24)
        {
            const Eigen::Vector3d u = source.row(part.sourceFaces(f,1)) - source.row(part.sourceFaces(f,0));
            const Eigen::Vector3d v = source.row(part.sourceFaces(f,2)) - source.row(part.sourceFaces(f,0));
            normal = u.cross(v);
        }
        side[i] = normal.squaredNorm() > 1e-24 ? (centers.row(i) - closest.row(i)).dot(normal.normalized()) : 0.;
        exterior[components[i]] = std::max(exterior[components[i]], side[i]);
    }
    Faces sheet(part.faces.rows(), 3);
    int retained = 0;
    for (int i = 0; i < part.faces.rows(); ++i)
    {
        // A small component clipped back by the body may have no positive
        // side sample. Preserve its exterior band instead of dropping the
        // source detail or retaining the entire thick closed shell.
        const double threshold = std::min(0., exterior[components[i]] - .25 * spacing);
        if (side[i] >= threshold) sheet.row(retained++) = part.faces.row(i);
    }
    if (!retained) throw std::invalid_argument("Unresolved material sheet");
    sheet.conservativeResize(retained, 3);
    part.faces = std::move(sheet);
    compactSurface(part.physical, part.faces);
}

struct Mapping
{
    Face face = {-1, -1, -1};
    Eigen::Vector3d bary = Eigen::Vector3d::Zero();
    Eigen::Vector3d offset = Eigen::Vector3d::Zero();
    Eigen::Matrix3d restFrame = Eigen::Matrix3d::Identity();
    Eigen::Matrix2d restInverse = Eigen::Matrix2d::Zero();
    double weight = 1.;

    static Eigen::Matrix3d frame(const Points& points, const Face& face, const Eigen::Matrix3d& fallback)
    {
        const Eigen::Vector3d e = points.row(face[1]) - points.row(face[0]);
        const Eigen::Vector3d f = points.row(face[2]) - points.row(face[0]);
        if (e.squaredNorm() <= 1e-20 || e.cross(f).squaredNorm() <= 1e-24) return fallback;
        const Eigen::Vector3d x = e.normalized(), z = e.cross(f).normalized();
        Eigen::Matrix3d basis;
        basis.col(0) = x; basis.col(1) = z.cross(x); basis.col(2) = z;
        return basis;
    }

    static Mapping make(const Points& support, Face face, const Eigen::Vector3d& q, const Eigen::Vector3d& point)
    {
        Mapping result;
        result.face = face;
        result.restFrame = frame(support, face, Eigen::Matrix3d::Identity());
        const Eigen::Vector3d a = support.row(face[0]), u = support.row(face[1]).transpose() - a, v = support.row(face[2]).transpose() - a;
        const Eigen::Vector3d delta = q - a;
        const double uu = u.squaredNorm(), vv = v.squaredNorm(), uv = u.dot(v), determinant = uu * vv - uv * uv;
        if (determinant > 1e-24)
        {
            const double s = (vv * delta.dot(u) - uv * delta.dot(v)) / determinant;
            const double t = (uu * delta.dot(v) - uv * delta.dot(u)) / determinant;
            result.bary = Eigen::Vector3d(1. - s - t, s, t).cwiseMax(0.);
            Eigen::Matrix2d basis;
            basis.col(0) = result.restFrame.leftCols<2>().transpose() * u;
            basis.col(1) = result.restFrame.leftCols<2>().transpose() * v;
            result.restInverse = basis.inverse();
        }
        else result.bary << 1., 0., 0.;
        result.bary /= result.bary.sum();
        result.offset = result.restFrame.transpose() * (point - result.anchor(support));
        return result;
    }

    Eigen::Vector3d anchor(const Points& points) const
    {
        Eigen::Vector3d value = Eigen::Vector3d::Zero();
        for (int k = 0; k < 3; ++k) value += bary[k] * points.row(face[k]).transpose();
        return value;
    }

    Eigen::Vector3d evaluate(const Points& points) const
    {
        const Eigen::Vector3d point = anchor(points);
        if (offset.squaredNorm() <= 1.e-24) return point;
        if (restInverse.isZero()) return point + frame(points, face, restFrame) * offset;
        Eigen::Matrix<double, 3, 2> edges;
        edges.col(0) = points.row(face[1]) - points.row(face[0]);
        edges.col(1) = points.row(face[2]) - points.row(face[0]);
        const Eigen::Matrix<double, 3, 2> deformation = edges * restInverse;
        const Eigen::JacobiSVD<Eigen::Matrix<double, 3, 2>> svd(deformation, Eigen::ComputeFullU | Eigen::ComputeFullV);
        if (svd.singularValues().minCoeff() < 1.e-5)
            return point + frame(points, face, restFrame) * offset;
        // A rigid local offset follows the polar rotation of the triangle,
        // not whichever source edge happens to have been its first edge.
        const Eigen::Matrix<double, 3, 2> rotation = svd.matrixU().leftCols<2>() * svd.matrixV().transpose();
        return point + rotation * offset.head<2>() + rotation.col(0).cross(rotation.col(1)) * offset.z();
    }
};

class Actor
{
public:
    Actor(const CryClothIPCActorMesh& mesh, const CryClothIPCParameters& settings)
        : parameters(settings)
    {
        if (!mesh.bind || !mesh.triangles || !mesh.triangleGroups || !mesh.vertexCount || !mesh.triangleCount ||
            mesh.vertexCount > static_cast<uint32_t>(std::numeric_limits<int>::max() / 3) ||
            mesh.triangleCount > static_cast<uint32_t>(std::numeric_limits<int>::max() / 3))
            throw std::invalid_argument("Invalid source cloth asset");
        source = readPoints(mesh.bind, mesh.vertexCount);
        if (!source.allFinite()) throw std::invalid_argument("Nonfinite source cloth asset");
        if (mesh.capsuleCount > 256 || (mesh.capsuleCount && !mesh.capsules))
            throw std::invalid_argument("Invalid cloth collision capsules");
        if (mesh.capsuleCount)
        {
            capsules.assign(mesh.capsules, mesh.capsules + mesh.capsuleCount);
            for (const auto& capsule : capsules)
                if (!Eigen::Map<const Eigen::Vector3f>(capsule.a).allFinite() ||
                    !Eigen::Map<const Eigen::Vector3f>(capsule.b).allFinite() ||
                    !std::isfinite(capsule.radius) || capsule.radius <= 0.)
                    throw std::invalid_argument("Invalid collision capsule geometry");
            assetStats.explicitBody = 1;
        }
        if (mesh.pinnedRenderVertices)
            sourcePinned.assign(mesh.pinnedRenderVertices, mesh.pinnedRenderVertices + mesh.vertexCount);
        if (mesh.animationWeight)
        {
            sourceAnimationWeight.assign(mesh.animationWeight, mesh.animationWeight + mesh.vertexCount);
            for (float weight : sourceAnimationWeight)
                if (!std::isfinite(weight) || weight < 0.f || weight > 1.f)
                    throw std::invalid_argument("Invalid source cloth attachment weight");
        }
        if (mesh.simulationPinned)
            sourceSimulationPins.assign(mesh.simulationPinned, mesh.simulationPinned + mesh.vertexCount);
        std::map<uint32_t, std::vector<std::pair<Face, uint32_t>>> groups;
        sourceCharts.resize(mesh.triangleCount);
        for (unsigned i = 0; i < mesh.triangleCount; ++i)
        {
            Face face;
            for (int k = 0; k < 3; ++k)
            {
                if (mesh.triangles[3 * i + k] >= mesh.vertexCount) throw std::invalid_argument("Invalid source face");
                face[k] = static_cast<int>(mesh.triangles[3 * i + k]);
            }
            const Eigen::Vector3d a = source.row(face[1]) - source.row(face[0]);
            const Eigen::Vector3d b = source.row(face[2]) - source.row(face[0]);
            sourceCharts[i] = mesh.triangleCharts ? mesh.triangleCharts[i] : mesh.triangleGroups[i];
            if (a.cross(b).squaredNorm() > 1e-24) groups[mesh.triangleGroups[i]].emplace_back(face, i);
        }
        for (auto& group : groups)
        {
            Part part; part.group = group.first; part.sourceFaces.resize(group.second.size(), 3);
            for (int i = 0; i < part.sourceFaces.rows(); ++i)
            {
                for (int k = 0; k < 3; ++k) part.sourceFaces(i, k) = group.second[i].first[k];
                part.sourceFaceIds.push_back(group.second[i].second);
            }
            parts.push_back(std::move(part));
        }
        std::stable_sort(parts.begin(), parts.end(), [](const Part& a, const Part& b)
        { return std::make_pair(a.group == 0, a.group) < std::make_pair(b.group == 0, b.group); });
        if (parts.empty() || !parts.front().group) throw std::invalid_argument("No garment panels");
        assetStats.sourceVertices = mesh.vertexCount;
        assetStats.garmentGroups = static_cast<uint32_t>(std::count_if(parts.begin(), parts.end(), [](const Part& p) { return p.group != 0; }));
        for (auto& part : parts)
        {
            if (!part.group && !capsules.empty()) copyRigidSource(source, part);
            else weldSource(source, part);
        }
        auto authored = combine(parts);
        auto test = authored.view();
        const Points posedSource=mesh.initial?readPoints(mesh.initial,mesh.vertexCount):source;
        if (!posedSource.allFinite()) throw std::invalid_argument("Invalid draped pose");
        if (CryClothIPCCheck(&test) != CryClothIPC_Ok || !outsideCapsules(parts,capsules,&posedSource))
        {
            // A tangled imported render mesh cannot be an IPC rest state.
            // The authoring workflow can provide the already dressed pose
            // as its draped reference, while retaining the original render mesh.
            if (mesh.initial)
            {
                source = posedSource;
                assetStats.initializedFromPose = 1;
            }
            const double extent = (source.colwise().maxCoeff() - source.colwise().minCoeff()).maxCoeff();
            const double spacing = mesh.spacing > 0 ? mesh.spacing : std::clamp(extent / 160., .004, .016);
            assetStats.spacing = static_cast<float>(spacing);
            assetStats.reconstructed = 1;
            reconstruct(source, parts, spacing, settings.activationDistance, capsules);
            ++assetStats.reconstructionPasses;
        }
        const auto simulationBudget = assetStats.reconstructed ?
            sampledFaceBudget(parts, mesh.faceBudget, assetStats.spacing) : mesh.faceBudget;
        simplify(parts, simulationBudget, assetStats, capsules);
        combined = combine(parts);
        // If the intersection-blocking simplifier could not reduce a very
        // dense reconstructed shell, use a coarser sampling lattice. The
        // complete physical result must still satisfy the same IPC check.
        const auto budgetFaces=[&](const std::vector<Part>& asset)
        {
            size_t count=0;for(const auto& part:asset)if(part.group || capsules.empty())count+=part.faces.rows();
            return count;
        };
        // If collision-preserving simplification cannot meet the sampling
        // preference, retain the original upper-budget policy.
        if (simulationBudget < mesh.faceBudget && budgetFaces(parts) > mesh.faceBudget)
        {
            simplify(parts, mesh.faceBudget, assetStats, capsules);
            combined = combine(parts);
        }
        if (assetStats.reconstructed && mesh.faceBudget && budgetFaces(parts) > 3u * mesh.faceBudget)
        {
            const double initialSpacing = assetStats.spacing;
            for (double factor : {1.5, 2., 2.5})
            {
                auto candidate = parts;
                const double spacing = initialSpacing * factor;
                CryClothIPCAssetStats diagnostics = assetStats;
                ++assetStats.reconstructionPasses;
                try { reconstruct(source, candidate, spacing, settings.activationDistance, capsules); }
                catch (const std::invalid_argument&) { continue; }
                simplify(candidate, sampledFaceBudget(candidate, mesh.faceBudget, spacing), diagnostics, capsules);
                auto compact = combine(candidate);
                auto check = compact.view();
                if (compact.triangles.size() < combined.triangles.size() && CryClothIPCCheck(&check) == CryClothIPC_Ok && outsideCapsules(candidate,capsules))
                {
                    parts = std::move(candidate);
                    combined = std::move(compact);
                    assetStats.spacing = static_cast<float>(spacing);
                    assetStats.decimatedFaces = diagnostics.decimatedFaces;
                    assetStats.decimationStatus = diagnostics.decimationStatus;
                    if (budgetFaces(parts) <= 3u * mesh.faceBudget) break;
                }
            }
        }
        if (assetStats.reconstructed)
        {
            for (auto& part : parts) if (part.group)
                extractMaterialSheet(source, part, assetStats.spacing, capsules);
            combined = combine(parts);
            assetStats.decimatedFaces = static_cast<uint32_t>(budgetFaces(parts));
        }
        assetStats.physicalVertices = static_cast<uint32_t>(combined.vertices.size() / 3);
        assetStats.physicalFaces = static_cast<uint32_t>(combined.triangles.size() / 3);
        assetStats.physicalDynamicVertices = combined.dynamicCount;
        auto physical = combined.view();
        if (assetStats.reconstructed && !outsideCapsules(parts,capsules))
        {
            assetStats.solver.status=CryClothIPC_InitialIntersection;
            return;
        }
        buildMappings();
        transferAttachments();
        physical = combined.view();
        std::unique_ptr<void, decltype(&CryClothIPCDestroy)> created(nullptr, CryClothIPCDestroy);
        // A clean authored asset may already have a valid drape at the
        // current pose. Keep its material reference from bind and test the
        // supplied drape independently before selecting the starting state.
        std::vector<float> posed;
        if (mesh.initial && !assetStats.reconstructed)
        {
            const Points animation = readPoints(mesh.initial, mesh.vertexCount);
            if (!animation.allFinite()) throw std::invalid_argument("Invalid initial pose");
            Points target(simulationToSource.size(), 3);
            for (int i = 0; i < target.rows(); ++i) target.row(i) = simulationToSource[i].evaluate(animation);
            posed.resize(target.size());
            writePoints(target, posed.data());
            physical.initial = posed.data();
            created.reset(CryClothIPCCreate(&physical, &parameters, &assetStats.solver));
            if (created)
            {
                assetStats.initializedFromPose = 1;
                physicalPositions = std::move(posed);
            }
        }
        if (!created)
        {
            physical.initial = nullptr;
            created.reset(CryClothIPCCreate(&physical, &parameters, &assetStats.solver));
        }
        if (created)
        {
            if (physicalPositions.empty()) physicalPositions = combined.vertices;
            physicalTarget = physicalPositions;
            committedPositions = physicalPositions;
            renderInfo.motionStatus = CryClothIPC_Ok;
            renderInfo.revision = 1;
            solver = created.release();
        }
    }

    ~Actor() { CryClothIPCDestroy(solver); }

    uint32_t reset()
    {
        auto physical = combined.view();
        void* next = CryClothIPCCreate(&physical, &parameters, &assetStats.solver);
        if (!next) return assetStats.solver.status;
        CryClothIPCDestroy(solver);
        solver = next;
#if defined(CRY_CLOTH_WITH_NVCLOTH)
        realtime.reset();
        exactPositions.clear();
#endif
        physicalPositions = combined.vertices;
        physicalTarget = physicalPositions;
        committedPositions = physicalPositions;
        renderInfo.motionStatus = CryClothIPC_Ok;
        ++renderInfo.revision;
        return CryClothIPC_Ok;
    }

    uint32_t step(const float* input, float dt, float* output, bool fast = false,
                  const CryClothIPCCapsule* currentCapsules = nullptr, uint32_t capsuleCount = 0)
    {
        if (!solver || !input || !output)
        {
            renderInfo.motionStatus = CryClothIPC_InvalidMesh;
            return CryClothIPC_InvalidMesh;
        }
        const Points animated = readPoints(input, source.rows());
        if (!animated.allFinite())
        {
            renderInfo.motionStatus = CryClothIPC_InvalidMesh;
            return CryClothIPC_InvalidMesh;
        }
        Points target(simulationToSource.size(), 3);
        for (int i = 0; i < target.rows(); ++i) target.row(i) = simulationToSource[i].evaluate(animated);
        std::vector<float> targetFloats(target.size()), solvedFloats(target.size());
        writePoints(target, targetFloats.data());
        physicalTarget = targetFloats;
        uint32_t status;
        if (fast)
        {
#if defined(CRY_CLOTH_WITH_NVCLOTH)
            if (!realtime)
            {
                if (exactPositions.empty()) exactPositions = physicalPositions;
                auto physical = combined.view();
                physical.initial = exactPositions.data();
                realtime = std::make_unique<NvClothRealtime>(physical, combined.labels.data(), parameters);
            }
            status = realtime->Step(targetFloats.data(), currentCapsules, capsuleCount, dt, solvedFloats.data(), assetStats.solver);
            if (status == CryClothIPC_Ok)
            {
                // The realtime solver uses particle contacts. Certify the
                // endpoint before transferring it to the detailed render mesh.
                physicalPositions = solvedFloats;
                auto candidate = combined.view();
                candidate.initial = solvedFloats.data();
                if (assetStats.solver.maxStretch >= parameters.maxStretch)
                    status = CryClothIPC_InfeasibleStrain;
                else if (CryClothIPCCheck(&candidate) != CryClothIPC_Ok)
                    status = CryClothIPC_RenderRejected;
            }
            else realtime.reset();
#else
            status = CryClothIPC_BackendUnavailable;
#endif
        }
        else
        {
#if defined(CRY_CLOTH_WITH_NVCLOTH)
            if (realtime) realtime.reset();
            if (!exactPositions.empty())
            {
                physicalPositions = std::move(exactPositions);
                exactPositions.clear();
            }
#endif
            status = CryClothIPCStep(solver, targetFloats.data(), dt, solvedFloats.data(), &assetStats.solver);
            // IPC returns the last committed physical state on a rejected step.
            // A previously audited NvCloth candidate must not replace it.
            if (status != CryClothIPC_InvalidMesh && status != CryClothIPC_NumericalFailure)
                physicalPositions = solvedFloats;
            renderInfo.motionStatus = status;
            if (status == CryClothIPC_Ok)
            {
                committedPositions = solvedFloats;
                ++renderInfo.revision;
            }
        }
        if (fast) renderInfo.motionStatus = CryClothIPC_BackendUnavailable;
        if (status != CryClothIPC_Ok)
        {
            writePoints(animated, output);
            return status;
        }
        const Points solved = readPoints(solvedFloats.data(), target.rows());
        Points corrected = animated;
        if (assetStats.exactRenderBinding)
        {
            // The simulation and render triangles are the same material
            // surface after welding UV copies. Publishing a scaled delta
            // would destroy that correspondence and can recreate contacts
            // already removed by the physical solver.
            for (int i = 0; i < corrected.rows(); ++i)
            {
                const auto& mapping = sourceToSimulation[i];
                if (mapping.face[0] >= 0) corrected.row(i) = mapping.anchor(solved).transpose();
            }
            assetStats.renderDisplacementScale = 1.f;
            physicalPositions = std::move(solvedFloats);
            writePoints(corrected, output);
            return CryClothIPC_Ok;
        }
        for (int i = 0; i < corrected.rows(); ++i)
        {
            const auto& mapping = sourceToSimulation[i];
            if (mapping.face[0] < 0) continue;
            // A reconstructed shell is a collision support, rather than an
            // exact material surface. Transfer its continuous displacement
            // field; rotating a centimetre-scale support offset with a tiny
            // triangle can introduce large shear between render vertices.
            corrected.row(i) += mapping.weight * (assetStats.reconstructed
                ? mapping.anchor(solved) - mapping.anchor(target)
                : mapping.evaluate(solved) - mapping.evaluate(target)).transpose();
        }
        if (!corrected.allFinite()) return CryClothIPC_NumericalFailure;
        // Preserve the animation's own render-surface metric when mapping
        // a different physical topology. The bound follows the triangle
        // inequality for each edge direction, so it also covers every
        // intermediate fraction of the transferred displacement.
        const Points displacement=corrected-animated;
        double scale=1.;
        const double stretch=std::max(1.00001,double(parameters.maxStretch)-.00025);
        for(const auto& edge:renderEdges)
        {
            const double length=(animated.row(edge[1])-animated.row(edge[0])).norm();
            if(length<.00025)continue;
            const double change=(displacement.row(edge[1])-displacement.row(edge[0])).norm();
            if(change>1.e-12)scale=std::min(scale,length*(1.-1./stretch)/change);
        }
        assetStats.renderDisplacementScale=static_cast<float>(scale);
        corrected=animated+scale*displacement;
        physicalPositions = std::move(solvedFloats);
        writePoints(corrected, output);
        return CryClothIPC_Ok;
    }

    void copyPhysical(float* bind, float* positions, uint32_t* triangles, uint32_t* groups, float* animated) const
    {
        if (bind) std::copy(combined.vertices.begin(), combined.vertices.end(), bind);
        if (positions) std::copy(physicalPositions.begin(), physicalPositions.end(), positions);
        if (triangles) std::copy(combined.triangles.begin(), combined.triangles.end(), triangles);
        if (groups) std::copy(combined.labels.begin(), combined.labels.end(), groups);
        if (animated) std::copy(physicalTarget.begin(), physicalTarget.end(), animated);
    }

    uint32_t copyRenderSurface(CryClothIPCRenderSurfaceInfo& info, CryClothIPCRenderFace* faces,
                               uint32_t faceCapacity, float* positions, uint32_t vertexCapacity)
    {
        if (renderFaces.empty()) buildRenderSurface();
        info = renderInfo;
        if ((faces && faceCapacity < info.faces) || (positions && vertexCapacity < info.vertices))
            return CryClothIPC_InvalidMesh;
        if (faces) std::copy(renderFaces.begin(), renderFaces.end(), faces);
        if (positions) std::copy_n(committedPositions.data(), size_t(info.vertices) * 3, positions);
        return CryClothIPC_Ok;
    }

    CryClothIPCAssetStats assetStats;
    void* solver = nullptr;

    void setMotionStatus(uint32_t status) { renderInfo.motionStatus = status; }

private:
    CryClothIPCParameters parameters;
    Points source;
    std::vector<Part> parts;
    std::vector<uint32_t> sourceCharts;
    std::vector<CryClothIPCCapsule> capsules;
    std::vector<uint8_t> sourcePinned;
    std::vector<float> sourceAnimationWeight;
    std::vector<uint8_t> sourceSimulationPins;
    std::vector<std::array<int,2>> renderEdges;
    CombinedMesh combined;
    std::vector<float> physicalPositions, physicalTarget;
    std::vector<float> committedPositions;
    CryClothIPCRenderSurfaceInfo renderInfo;
    std::vector<CryClothIPCRenderFace> renderFaces;
    std::vector<Mapping> simulationToSource, sourceToSimulation;
#if defined(CRY_CLOTH_WITH_NVCLOTH)
    std::unique_ptr<NvClothRealtime> realtime;
    std::vector<float> exactPositions;
#endif

    void transferAttachments()
    {
        if (!sourceAnimationWeight.empty()) combined.animationWeights.resize(combined.dynamicCount);
        if (!sourceSimulationPins.empty()) combined.pins.resize(combined.dynamicCount);
        if (combined.animationWeights.empty() && combined.pins.empty()) return;
        for (uint32_t i = 0; i < combined.dynamicCount; ++i)
        {
            const auto& mapping = simulationToSource[i];
            if (mapping.face[0] < 0) throw std::invalid_argument("Unbound physical cloth attachment");
            double weight = 0.;
            bool pinned = !sourceSimulationPins.empty();
            for (int k = 0; k < 3; ++k)
            {
                const int v = mapping.face[k];
                if (!sourceAnimationWeight.empty()) weight += mapping.bary[k] * sourceAnimationWeight[v];
                if (mapping.bary[k] > 1.e-6 && !sourceSimulationPins.empty() && !sourceSimulationPins[v]) pinned = false;
            }
            if (!combined.animationWeights.empty()) combined.animationWeights[i] = static_cast<float>(weight);
            if (!combined.pins.empty()) combined.pins[i] = pinned;
        }
        // When an authored UV seam welds to one exact physical particle,
        // all of its source copies participate in the attachment decision.
        for (size_t v = 0; v < sourceToSimulation.size(); ++v)
        {
            const auto& mapping = sourceToSimulation[v];
            const int id = mapping.face[0];
            if (id < 0 || id >= static_cast<int>(combined.dynamicCount) ||
                mapping.face[1] != id || mapping.face[2] != id) continue;
            if (!combined.animationWeights.empty()) combined.animationWeights[id] = std::max(combined.animationWeights[id], sourceAnimationWeight[v]);
            if (!combined.pins.empty()) combined.pins[id] |= sourceSimulationPins[v] != 0;
        }
    }

    void buildRenderSurface()
    {
        std::vector<CryClothIPCRenderFace> result;
        std::vector<float> distances;
        std::set<std::pair<uint32_t, uint32_t>> sourceChartSet, representedChartSet;
        for (const auto& part : parts)
        {
            if (!part.group) continue;
            for (uint32_t face : part.sourceFaceIds) sourceChartSet.emplace(part.group, sourceCharts[face]);
            const size_t begin = result.size();
            result.resize(begin + part.faces.rows());
            for (int i = 0; i < part.faces.rows(); ++i)
            {
                auto& face = result[begin + i];
                face.group = part.group;
                for (int k = 0; k < 3; ++k) face.physicalVertices[k] = part.offset + part.faces(i, k);
            }
            if (!part.physicalSourceFaces.empty())
            {
                // Welding only changes vertex identities. The original face
                // winding and exact corner attributes can be retained.
                for (int i = 0; i < part.faces.rows(); ++i)
                {
                    auto& face = result[begin + i];
                    face.chart = sourceCharts[part.physicalSourceFaces[i]];
                    representedChartSet.emplace(part.group, face.chart);
                    for (int k = 0; k < 3; ++k)
                    {
                        face.sourceFaces[k] = part.physicalSourceFaces[i];
                        face.sourceBarycentric[k][k] = 1.f;
                        distances.push_back(0.f);
                    }
                }
                continue;
            }
            Points centers(part.faces.rows(), 3);
            for (int i = 0; i < centers.rows(); ++i)
                centers.row(i) = (part.physical.row(part.faces(i, 0)) + part.physical.row(part.faces(i, 1)) +
                                  part.physical.row(part.faces(i, 2))) / 3.;
            Eigen::VectorXd squared;
            Eigen::VectorXi nearest;
            Points closest;
            igl::point_mesh_squared_distance(centers, source, part.sourceFaces, squared, nearest, closest);
            std::map<uint32_t, std::vector<int>> chartSource, chartOutput;
            for (int i = 0; i < part.sourceFaces.rows(); ++i)
                chartSource[sourceCharts[part.sourceFaceIds[i]]].push_back(i);
            for (int i = 0; i < centers.rows(); ++i)
            {
                const uint32_t chart = sourceCharts[part.sourceFaceIds[nearest[i]]];
                result[begin + i].chart = chart;
                chartOutput[chart].push_back(i);
                representedChartSet.emplace(part.group, chart);
            }
            // Query corners in their assigned source chart, rather than
            // independently choosing a material across a seam. Corners on
            // the same physical vertex and chart use the same source point.
            for (const auto& chart : chartOutput)
            {
                const auto& sourceRows = chartSource.at(chart.first);
                Faces chartFaces(sourceRows.size(), 3);
                for (int i = 0; i < chartFaces.rows(); ++i) chartFaces.row(i) = part.sourceFaces.row(sourceRows[i]);
                std::vector<int> vertices;
                for (int face : chart.second) for (int k = 0; k < 3; ++k) vertices.push_back(part.faces(face, k));
                std::sort(vertices.begin(), vertices.end());
                vertices.erase(std::unique(vertices.begin(), vertices.end()), vertices.end());
                Points queries(vertices.size(), 3);
                for (int i = 0; i < queries.rows(); ++i) queries.row(i) = part.physical.row(vertices[i]);
                igl::point_mesh_squared_distance(queries, source, chartFaces, squared, nearest, closest);
                std::vector<Mapping> bindings(vertices.size());
                std::vector<uint32_t> faceIds(vertices.size());
                for (int i = 0; i < queries.rows(); ++i)
                {
                    const int j = nearest[i];
                    bindings[i] = Mapping::make(source, {chartFaces(j, 0), chartFaces(j, 1), chartFaces(j, 2)},
                                                 closest.row(i), queries.row(i));
                    faceIds[i] = part.sourceFaceIds[sourceRows[j]];
                    distances.push_back(static_cast<float>(std::sqrt(squared[i])));
                }
                for (int i : chart.second)
                {
                    auto& face = result[begin + i];
                    for (int k = 0; k < 3; ++k)
                    {
                        const auto j = std::lower_bound(vertices.begin(), vertices.end(), part.faces(i, k)) - vertices.begin();
                        face.sourceFaces[k] = faceIds[j];
                        for (int b = 0; b < 3; ++b) face.sourceBarycentric[k][b] = static_cast<float>(bindings[j].bary[b]);
                    }
                }
            }
        }
        renderInfo.vertices = combined.dynamicCount;
        renderInfo.faces = static_cast<uint32_t>(result.size());
        renderInfo.sourceCharts = static_cast<uint32_t>(sourceChartSet.size());
        renderInfo.representedCharts = static_cast<uint32_t>(representedChartSet.size());
        if (!distances.empty())
        {
            renderInfo.maxSourceDistance = *std::max_element(distances.begin(), distances.end());
            const size_t index = (distances.size() - 1) * 95 / 100;
            std::nth_element(distances.begin(), distances.begin() + index, distances.end());
            renderInfo.sourceDistanceP95 = distances[index];
        }
        renderFaces = std::move(result);
    }

    void buildMappings()
    {
        simulationToSource.resize(assetStats.physicalVertices);
        sourceToSimulation.resize(source.rows());
        std::vector<uint8_t> pinned = sourcePinned.empty() ? std::vector<uint8_t>(source.rows(), 0) : sourcePinned;
        std::vector<uint32_t> groupOf(source.rows(), std::numeric_limits<uint32_t>::max());
        for (const auto& part : parts) if (!part.group)
            for (int i = 0; i < part.sourceFaces.rows(); ++i) for (int k = 0; k < 3; ++k) pinned[part.sourceFaces(i, k)] = 1;
        for (const auto& part : parts) if (part.group)
            for (int i = 0; i < part.sourceFaces.rows(); ++i) for (int k = 0; k < 3; ++k)
            {
                const int v = part.sourceFaces(i, k);
                if (groupOf[v] != std::numeric_limits<uint32_t>::max() && groupOf[v] != part.group) pinned[v] = 1;
                groupOf[v] = part.group;
                const int other=part.sourceFaces(i,(k+1)%3);
                renderEdges.push_back({std::min(v,other),std::max(v,other)});
            }
        std::sort(renderEdges.begin(),renderEdges.end());
        renderEdges.erase(std::unique(renderEdges.begin(),renderEdges.end()),renderEdges.end());
        const Points physical = readPoints(combined.vertices.data(), assetStats.physicalVertices);
        std::vector<float> bindingDistances;
        for (auto& part : parts)
        {
            Eigen::VectorXd squared;
            Eigen::VectorXi nearest;
            Points closest;
            if (!part.sourceVertex.empty())
            {
                for (size_t i = 0; i < part.sourceVertex.size(); ++i)
                {
                    auto& mapping = simulationToSource[part.offset + i];
                    const int v=part.sourceVertex[i];
                    mapping.face={v,v,v};mapping.bary=Eigen::Vector3d(1.,0.,0.);
                }
            }
            else
            {
                igl::point_mesh_squared_distance(part.physical, source, part.sourceFaces, squared, nearest, closest);
                for (int i = 0; i < part.physical.rows(); ++i)
                {
                    const int f = nearest[i];
                    simulationToSource[part.offset + i] = Mapping::make(source,
                        {part.sourceFaces(f, 0), part.sourceFaces(f, 1), part.sourceFaces(f, 2)}, closest.row(i), part.physical.row(i));
                    assetStats.maxAnimationBindingDistance = std::max(assetStats.maxAnimationBindingDistance, static_cast<float>(std::sqrt(squared[i])));
                }
            }
            if (!part.group) continue;
            if (!part.physicalSourceFaces.empty())
            {
                for (int i = 0; i < part.faces.rows(); ++i)
                {
                    const auto original = std::lower_bound(part.sourceFaceIds.begin(), part.sourceFaceIds.end(), part.physicalSourceFaces[i]);
                    const int row = static_cast<int>(original - part.sourceFaceIds.begin());
                    for (int k = 0; k < 3; ++k)
                    {
                        const int v = part.sourceFaces(row, k);
                        if (pinned[v] || sourceToSimulation[v].face[0] >= 0) continue;
                        const int physicalIndex = part.offset + part.faces(i, k);
                        auto& mapping = sourceToSimulation[v];
                        mapping.face = {physicalIndex, physicalIndex, physicalIndex};
                        mapping.bary = Eigen::Vector3d(1., 0., 0.);
                        ++assetStats.boundRenderVertices;
                        bindingDistances.push_back(0.f);
                    }
                }
            }
            std::vector<int> vertices;
            for (int i = 0; i < part.sourceFaces.rows(); ++i) for (int k = 0; k < 3; ++k)
                if (!pinned[part.sourceFaces(i, k)] && sourceToSimulation[part.sourceFaces(i, k)].face[0] < 0)
                    vertices.push_back(part.sourceFaces(i, k));
            std::sort(vertices.begin(), vertices.end());
            vertices.erase(std::unique(vertices.begin(), vertices.end()), vertices.end());
            if (vertices.empty()) continue;
            Points queries(vertices.size(), 3);
            for (int i = 0; i < queries.rows(); ++i) queries.row(i) = source.row(vertices[i]);
            igl::point_mesh_squared_distance(queries, part.physical, part.faces, squared, nearest, closest);
            for (int i = 0; i < queries.rows(); ++i)
            {
                const int f = nearest[i];
                const float distance=static_cast<float>(std::sqrt(squared[i]));
                assetStats.maxRenderBindingDistance = std::max(assetStats.maxRenderBindingDistance,distance);
                bindingDistances.push_back(distance);
                // A group can contain several disconnected render details.
                // Never attach one to a distant unrelated physical patch if
                // the automatic reconstruction did not recover that detail.
                const double limit=std::max(.02,4.*assetStats.spacing);
                if(assetStats.reconstructed && distance>=limit)
                {
                    ++assetStats.unboundRenderVertices;continue;
                }
                auto& mapping=sourceToSimulation[vertices[i]];
                mapping=Mapping::make(physical,
                    {part.offset+part.faces(f,0),part.offset+part.faces(f,1),part.offset+part.faces(f,2)},closest.row(i),queries.row(i));
                if(assetStats.reconstructed)
                {
                    const double t=std::clamp((limit-distance)/(.5*limit),0.,1.);
                    mapping.weight=t*t*(3.-2.*t);
                }
                ++assetStats.boundRenderVertices;
            }
        }
        if(!bindingDistances.empty())
        {
            const size_t index=(bindingDistances.size()-1)*95/100;
            std::nth_element(bindingDistances.begin(),bindingDistances.begin()+index,bindingDistances.end());
            assetStats.renderBindingP95=bindingDistances[index];
        }
        assetStats.exactRenderBinding = !assetStats.reconstructed;
        for (const auto& part : parts) if (part.group)
        {
            if (part.physicalSourceFaces.size() != size_t(part.sourceFaces.rows())) assetStats.exactRenderBinding = 0;
            for (int i = 0; i < part.sourceFaces.rows(); ++i) for (int k = 0; k < 3; ++k)
            {
                const auto& mapping = sourceToSimulation[part.sourceFaces(i, k)];
                if (mapping.face[0] < 0 || mapping.face[0] != mapping.face[1] || mapping.face[0] != mapping.face[2])
                    assetStats.exactRenderBinding = 0;
            }
        }
    }
};
}

extern "C" void* CryClothIPCActorCreate(const CryClothIPCActorMesh* mesh,
                                           const CryClothIPCParameters* parameters, CryClothIPCAssetStats* stats)
{
    CryClothIPCAssetStats scratch;
    if (!stats) stats = &scratch;
    *stats = {};
    if (!mesh || !parameters) return nullptr;
    try
    {
        auto actor = std::make_unique<Actor>(*mesh, *parameters);
        *stats = actor->assetStats;
        return actor->solver ? actor.release() : nullptr;
    }
    catch (const std::invalid_argument&) { stats->solver.status = CryClothIPC_InvalidMesh; }
    catch (...) { stats->solver.status = CryClothIPC_NumericalFailure; }
    return nullptr;
}

extern "C" void CryClothIPCActorDestroy(void* actor) { delete static_cast<Actor*>(actor); }

extern "C" uint32_t CryClothIPCActorReset(void* handle)
{
    if (!handle) return CryClothIPC_InvalidMesh;
    auto& actor = *static_cast<Actor*>(handle);
    uint32_t status = CryClothIPC_NumericalFailure;
    try { status = actor.reset(); }
    catch (...) {}
    actor.setMotionStatus(status);
    return status;
}

extern "C" uint32_t CryClothIPCActorStep(void* handle, const float* animated, float dt,
                                           float* renderPositions, CryClothIPCAssetStats* stats)
{
    if (!handle) return CryClothIPC_InvalidMesh;
    auto& actor = *static_cast<Actor*>(handle);
    uint32_t status = CryClothIPC_NumericalFailure;
    try { status = actor.step(animated, dt, renderPositions); }
    catch (...) {}
    actor.setMotionStatus(status);
    actor.assetStats.solver.status = status;
    if (stats) *stats = actor.assetStats;
    return status;
}

extern "C" uint32_t CryClothIPCActorCopyPhysicalMesh(void* handle, float* bind, float* positions,
                                                       uint32_t* triangles, uint32_t* groups, float* animated)
{
    if (!handle) return CryClothIPC_InvalidMesh;
    static_cast<Actor*>(handle)->copyPhysical(bind, positions, triangles, groups, animated);
    return CryClothIPC_Ok;
}

extern "C" uint32_t CryClothIPCActorCopyRenderSurface(void* handle, CryClothIPCRenderSurfaceInfo* info,
    CryClothIPCRenderFace* faces, uint32_t faceCapacity, float* positions, uint32_t vertexCapacity)
{
    if (!handle || !info) return CryClothIPC_InvalidMesh;
    try { return static_cast<Actor*>(handle)->copyRenderSurface(*info, faces, faceCapacity, positions, vertexCapacity); }
    catch (...) { return CryClothIPC_NumericalFailure; }
}

extern "C" uint32_t CryClothIPCActorStepRealtime(void* handle, const float* animated,
                                                  const CryClothIPCCapsule* capsules, uint32_t capsuleCount,
                                                  float dt, float* renderPositions, CryClothIPCAssetStats* stats)
{
    if (!handle) return CryClothIPC_InvalidMesh;
    auto& actor = *static_cast<Actor*>(handle);
    uint32_t status = CryClothIPC_NumericalFailure;
    try { status = actor.step(animated, dt, renderPositions, true, capsules, capsuleCount); }
    catch (...) {}
    actor.setMotionStatus(status == CryClothIPC_Ok ? CryClothIPC_BackendUnavailable : status);
    actor.assetStats.solver.status = status;
    if (stats) *stats = actor.assetStats;
    return status;
}
