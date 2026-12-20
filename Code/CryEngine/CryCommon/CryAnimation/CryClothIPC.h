#pragma once

#include <stdint.h>

constexpr uint32_t CRY_CLOTH_IPC_VERSION = 11;

// Plain data across the DLL boundary. Positions are metres, in the actor's
// local coordinate system. Dynamic vertices precede kinematic colliders.
#if defined(_WIN32) && defined(CRY_CLOTH_IPC_EXPORTS)
#   define CRY_CLOTH_IPC_API __declspec(dllexport)
#else
#   define CRY_CLOTH_IPC_API
#endif

enum CryClothIPCStatus : uint32_t
{
    CryClothIPC_Ok = 0,
    CryClothIPC_InvalidMesh = 1,
    CryClothIPC_InitialIntersection = 2,
    CryClothIPC_InfeasibleStrain = 3,
    CryClothIPC_MotionBlocked = 4,
    CryClothIPC_NumericalFailure = 5,
    CryClothIPC_RenderRejected = 6,
    CryClothIPC_BackendUnavailable = 7
};

struct CryClothIPCParameters
{
    float activationDistance = 0.002f;
    float maxStretch = 1.10f;
    float membraneStiffness = 4.f;
    float strainStiffness = 1.f;
    float bendingStiffness = 0.025f;
    float animationStiffness = 12.f;
    float contactStiffness = 500000.f;
    float maxKinematicStep = 0.025f;
    float tolerance = 0.00005f;
    float gravity = 0.f;
    float damping = 0.9f;
    uint32_t iterations = 12;
    uint32_t substeps = 32;
    float minimumDistance = 0.f; // hard contact offset in metres (requires a feasible initial gap)
    float friction = .3f;
    float frictionVelocity = .01f; // smooth static/sliding transition, m/s
    // Imported skinning can prescribe a target shape that exceeds the
    // material strain limits. Project only the soft animation target onto
    // the material edge and principal-strain envelope before contact solve.
    uint32_t projectAnimationTargets = 0;
};

struct CryClothIPCMesh
{
    uint32_t vertexCount = 0;
    uint32_t dynamicVertexCount = 0;
    uint32_t triangleCount = 0;
    const float* bind = nullptr;             // vertexCount * 3
    const float* initial = nullptr;          // defaults to bind
    const uint32_t* triangles = nullptr;     // triangleCount * 3
    const float* animationWeight = nullptr;  // dynamicVertexCount; defaults to one
    const uint8_t* pinned = nullptr;         // dynamicVertexCount; optional
};

struct CryClothIPCStats
{
    uint32_t status = CryClothIPC_InvalidMesh;
    uint32_t vertices = 0;
    uint32_t triangles = 0;
    uint32_t contacts = 0;
    uint32_t iterations = 0;
    uint32_t substeps = 0;
    uint32_t ccdLimits = 0;
    uint32_t strainLimits = 0;
    uint32_t xpbdSteps = 0; // accepted position-based constraint predictions (legacy field name)
    float maxStretch = 0.f;
    float maxKinematicError = 0.f;
    float maxTargetError = 0.f;
    float minDistance = 0.f;
};

// A render mesh can contain UV splits, overlapping linings, and independently
// authored panels. Build a separate, feasible simulation asset from this data.
// Group zero is the animated body; positive groups are individual garments.
struct CryClothIPCCapsule
{
    float a[3], b[3], radius;
};

struct CryClothIPCActorMesh
{
    uint32_t vertexCount = 0;
    uint32_t triangleCount = 0;
    const float* bind = nullptr;
    const float* initial = nullptr; // optional already draped authoring pose
    const uint32_t* triangles = nullptr;
    const uint32_t* triangleGroups = nullptr;
    float spacing = 0.f;      // zero selects scale-dependent sampling
    uint32_t faceBudget = 16000;
    // Optional rigid joint collision proxies. Their triangulated surfaces
    // are supplied as group zero, their posed analytic volumes define the
    // interior to exclude when rebuilding an initially tangled garment.
    const CryClothIPCCapsule* capsules = nullptr;
    uint32_t capsuleCount = 0;
    const uint8_t* pinnedRenderVertices = nullptr;
    // Optional material/UV chart identities in source triangle order. These
    // are independent of garment collision groups and may be split at seams.
    const uint32_t* triangleCharts = nullptr;
    // Optional author-painted animation attachments on source vertices.
    // The physical topology transfers these through its source binding.
    const float* animationWeight = nullptr;
    const uint8_t* simulationPinned = nullptr;
};

struct CryClothIPCAssetStats
{
    CryClothIPCStats solver;
    uint32_t sourceVertices = 0;
    uint32_t physicalVertices = 0;
    uint32_t physicalFaces = 0;
    uint32_t physicalDynamicVertices = 0;
    uint32_t garmentGroups = 0;
    uint32_t reconstructed = 0;
    uint32_t initializedFromPose = 0;
    uint32_t decimatedFaces = 0;
    uint32_t decimationStatus = 0;
    uint32_t reconstructionPasses = 0;
    uint32_t explicitBody = 0;
    uint32_t boundRenderVertices = 0;
    uint32_t unboundRenderVertices = 0;
    float spacing = 0.f;
    float maxRenderBindingDistance = 0.f;
    float maxAnimationBindingDistance = 0.f;
    float renderBindingP95 = 0.f;
    float renderDisplacementScale = 1.f;
    uint32_t exactRenderBinding = 0;
};

// Render vertices refer directly to the committed simulated cloth surface.
// Each corner also identifies a source triangle and barycentric coordinates
// within the selected source chart for transferring UVs and other attributes.
// Sharing physical vertices does not require sharing material or UV corners.
struct CryClothIPCRenderFace
{
    uint32_t group;
    uint32_t chart;
    uint32_t physicalVertices[3];
    uint32_t sourceFaces[3];
    float sourceBarycentric[3][3];
};

struct CryClothIPCRenderSurfaceInfo
{
    uint32_t vertices = 0;
    uint32_t faces = 0;
    uint32_t sourceCharts = 0;
    uint32_t representedCharts = 0;
    uint32_t motionStatus = CryClothIPC_InvalidMesh;
    uint64_t revision = 0; // advances only when the exact solver commits
    float maxSourceDistance = 0.f;
    float sourceDistanceP95 = 0.f;
};

extern "C"
{
    CRY_CLOTH_IPC_API uint32_t CryClothIPCVersion();
    CRY_CLOTH_IPC_API void* CryClothIPCCreate(const CryClothIPCMesh* mesh,
                                                   const CryClothIPCParameters* parameters,
                                                   CryClothIPCStats* stats);
    CRY_CLOTH_IPC_API void CryClothIPCDestroy(void* solver);
    CRY_CLOTH_IPC_API uint32_t CryClothIPCStep(void* solver, const float* animated,
                                                    float dt, float* positions,
                                                    CryClothIPCStats* stats);
    // The collision check uses the same full triangle topology as the solver.
    // This also lets asset preparation distinguish infeasible initial inputs.
    CRY_CLOTH_IPC_API uint32_t CryClothIPCCheck(const CryClothIPCMesh* mesh);

    CRY_CLOTH_IPC_API void* CryClothIPCActorCreate(const CryClothIPCActorMesh* mesh,
                                                        const CryClothIPCParameters* parameters,
                                                        CryClothIPCAssetStats* stats);
    CRY_CLOTH_IPC_API void CryClothIPCActorDestroy(void* actor);
    CRY_CLOTH_IPC_API uint32_t CryClothIPCActorReset(void* actor);
    CRY_CLOTH_IPC_API uint32_t CryClothIPCActorStep(void* actor, const float* animated,
                                                         float dt, float* renderPositions,
                                                         CryClothIPCAssetStats* stats);
    CRY_CLOTH_IPC_API uint32_t CryClothIPCActorCopyPhysicalMesh(void* actor,
                                                                    float* bind, float* positions,
                                                                    uint32_t* triangles, uint32_t* groups,
                                                                    float* animated);

    // Query sizes with null buffers, then copy the topology and/or positions.
    // Positions always represent the last committed exact solve (including the
    // initial feasible state). A blocked motion is reported in motionStatus;
    // callers must not treat the retained geometry as the new animation pose.
    CRY_CLOTH_IPC_API uint32_t CryClothIPCActorCopyRenderSurface(void* actor,
        CryClothIPCRenderSurfaceInfo* info, CryClothIPCRenderFace* faces, uint32_t faceCapacity,
        float* positions, uint32_t vertexCapacity);

    // Optional NvCloth CPU evaluation on the same prepared simulation mesh.
    // A rejected candidate remains available for independent physical auditing.
    CRY_CLOTH_IPC_API uint32_t CryClothIPCActorStepRealtime(void* actor, const float* animated,
                                                                const CryClothIPCCapsule* capsules,
                                                                uint32_t capsuleCount, float dt,
                                                                float* renderPositions,
                                                                CryClothIPCAssetStats* stats);
}
