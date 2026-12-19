// Only the 8x4 ray passes use this stack. The builder bounds total depth,
// including the top-level partition tree, to 54. Refit dispatches one
// bottom-up level at a time, so a parent always observes both children.
struct SoftwareNode { float3 lo; uint link; float3 hi; uint tag; };
struct SoftwarePrimitive { float3 p, e1, e2; uint face; };
StructuredBuffer<uint> faceOrder : register(t0);
StructuredBuffer<uint2> refitOrder : register(t8);
RWStructuredBuffer<SoftwareNode> nodes : register(u7);
// The resolve pass uses the same UAV slot for the display buffer.
RWStructuredBuffer<SoftwarePrimitive> updatedTriangles : register(u6);
StructuredBuffer<SoftwarePrimitive> primitives : register(t9);
static const uint leafBit = 0x80000000u;

[numthreads(128,1,1)]
void Refit(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y*65536;
    if (i>=nodeCount) return;
    uint2 item = refitOrder[firstNode+i];
    if (item.y==129 && view.frame) return;
    if (item.y<128 && !(dirtyMask[(item.y>>5)&3] & (1u<<(item.y&31)))) return;
    SoftwareNode n = nodes[item.x];
    if (n.tag & leafBit)
    {
        n.lo = 3.4e38;
        n.hi = -3.4e38;
        [loop] for (uint j=0;j<(n.tag & ~leafBit);++j)
        {
            uint index = faceOrder[n.link+j];
            uint3 f = faces[index].xyz;
            float3 a = skinVertices[f.x].position;
            float3 b = skinVertices[f.y].position;
            float3 c = skinVertices[f.z].position;
            SoftwarePrimitive tri = { a, b-a, c-a, index };
            updatedTriangles[n.link+j] = tri;
            n.lo = min(n.lo,min(a,min(b,c)));
            n.hi = max(n.hi,max(a,max(b,c)));
        }
    }
    else
    {
        SoftwareNode a = nodes[item.x+1], b = nodes[n.link];
        n.lo = min(a.lo,b.lo);
        n.hi = max(a.hi,b.hi);
    }
    nodes[item.x] = n;
}

groupshared uint deferredNodes[54*32];
static uint traversalLane = 0;
bool softwareQuery(float3 o, float3 d, float limit, bool anyHit, uint mask, inout uint rng,
                   out uint index, out float2 bary, out float t)
{
    index = 0;
    bary = 0;
    t = limit;
    const float eps = .000065;
    float3 inv = (d<0 ? -1. : 1.)/max(abs(d),1.e-20);
    uint top = traversalLane, id = 0;
    [loop] while (true)
    {
        SoftwareNode node = nodes[id];
        float3 a = (node.lo-o)*inv, b = (node.hi-o)*inv;
        float3 lo = min(a,b), hi = max(a,b);
        if (max(eps,max(lo.x,max(lo.y,lo.z))) <= min(t,min(hi.x,min(hi.y,hi.z))))
        {
            if (!(node.tag & leafBit))
            {
                bool flip = d[node.tag]<0;
                deferredNodes[top] = flip ? id+1 : node.link;
                top += 32;
                id = flip ? node.link : id+1;
                continue;
            }
            [loop] for (uint i=0; i<(node.tag & ~leafBit); ++i)
            {
                SoftwarePrimitive tri = primitives[node.link+i];
                float3 h = cross(d,tri.e2);
                float det = dot(tri.e1,h);
                if (abs(det)<1.e-12) continue;
                float3 s = o-tri.p;
                float u = dot(s,h)/det;
                if (u<0 || u>1) continue;
                float3 q = cross(s,tri.e1);
                float v = dot(d,q)/det;
                if (v<0 || u+v>1) continue;
                float dist = dot(tri.e2,q)/det;
                if (dist<eps || dist>=t) continue;
                uint faceId = tri.face;
                uint4 f = faces[faceId];
                if (materials[f.w].surface==3)
                {
                    if (!(mask&2)) continue;
                }
                else if (!acceptCutout(faceId,float2(u,v),rng)) continue;
                index = faceId;
                bary = float2(u,v);
                t = dist;
                if (anyHit) break;
            }
            if (anyHit && t<limit) break;
        }
        if (top==traversalLane) break;
        top -= 32;
        id = deferredNodes[top];
    }
    return t<limit;
}
bool blocked(float3 o, float3 d, float limit, uint mask, inout uint rng)
{
    uint index;
    float2 bary;
    float t;
    return softwareQuery(o,d,limit,true,mask,rng,index,bary,t);
}
bool intersect(float3 o, float3 d, float limit, bool shadow, inout uint rng,
               out uint index, out float2 bary, out float t)
{
    return softwareQuery(o,d,limit,shadow,shadow?1u:3u,rng,index,bary,t);
}
