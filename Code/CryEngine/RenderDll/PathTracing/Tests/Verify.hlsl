#include "../ComputeLive.hlsl"

// Use the actual live BVH. Remove camera jitter and shading from the oracle.
[numthreads(8,4,1)]
void Verify(uint3 p : SV_DispatchThreadID, uint lane : SV_GroupIndex)
{
    if (p.x>=view.width || p.y>=view.height) return;
    traversalLane = lane;
    uint i = p.x+p.y*view.width;
    float2 uv = (float2(p.xy)+.5-.5*float2(view.width,view.height))*view.pixelScale;
    float3 d = normalize(view.forward + view.right*uv.x - view.up*uv.y);
    uint face, rng = i*9781u+1;
    float2 bary;
    float t;
    bool hit = intersect(view.eye,d,1.e6,false,rng,face,bary,t);
    noisy[i] = hit ? float4(1.,t,float(faces[face].w),float(face)) : 0;
}
