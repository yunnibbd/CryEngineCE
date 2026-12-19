#pragma once
// Frame and telemetry data for the application's surface solver.
namespace StudioMesh
{
struct Frame
{
    unsigned seq=0,epoch=0;
    float dt=0, strength=0, bounce=0, damping=0, preserve=0, separation=0, friction=0;
    Vec3 root=ZERO,head=ZERO,wind=ZERO;
    Vec3 arms[6];
    unsigned collision=0,material=0,preview=0,gpu=0,layered=0;
    unsigned simulate=1, sources=0, auditOnly=0; // Ordered surface sources for this part.
    unsigned poseRequest=0;
};
struct Stats
{
    float seq=0, kind=0, vertices=0, triangles=0, elements=0, contacts=0, pairs=0;
    float before=0, after=0, peak=0, us=0, inverted=0, finite=1, written=0, steps=0, epoch=0;
};
static_assert(sizeof(Stats)==64,"Desktop statistics");
struct Telemetry {float backend=0,readBytes=0,contacts=0,swept=0;};
// Kept beside, rather than inside, the original V9 per-actor result.
struct ContactTelemetry
{
    unsigned version=2,seq=0,expected=0,resolved=0;
    unsigned crossingsBefore=0,crossingsAfter=0,points=0,swept=0;
    unsigned selfBefore=0,selfAfter=0;
    float beforeMM=0,afterMM=0,correctionMM=0;
};
static_assert(sizeof(ContactTelemetry)==52,"Contact telemetry layout");
struct JointContactTelemetry
{
    unsigned version=1,seq=0,proxies=0,pairs=0,before=0,after=0;
    float beforeMM=0,afterMM=0,rotationDeg=0,errorBefore=0,errorAfter=0;
};
static_assert(sizeof(JointContactTelemetry)==44,"Articulated contact feedback layout");
struct NativePoseTelemetry
{
    unsigned version=1,requested=0,completed=0,surfaceSeq=0,meshRequest=0,bodySamples=0,refinements=0,missed=0;
    float jointDeltaMM=0,jointDeltaDeg=0;
};
static_assert(sizeof(NativePoseTelemetry)==40,"Native pose synchronization feedback layout");
}
