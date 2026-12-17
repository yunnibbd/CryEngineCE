// Vulkan-only live pipeline. All passes share one descriptor set.
#define PT_LIVE 1
#include "PathTracing.hlsl"
struct BindVertex
{
    float3 position, normal;
    uint weights, joints01, joints23, palette;
};
struct History
{
    float4 rgbCount;
    float4 normalDistance;
    uint albedo;
};
struct CameraData
{
    float3 eye; float scale;
    float3 forward; uint width;
    float3 right; uint height;
    float3 up; uint pass;
};
[[vk::binding(6)]] StructuredBuffer<BindVertex> bindPose;
[[vk::binding(7)]] StructuredBuffer<float4> poses;
[[vk::binding(8)]] StructuredBuffer<CameraData> previous;
[[vk::binding(10)]] RWStructuredBuffer<float4> noisy;
[[vk::binding(11)]] RWStructuredBuffer<float4> guide;
[[vk::binding(12)]] RWStructuredBuffer<float4> motion;
[[vk::binding(13)]] RWStructuredBuffer<History> history;
[[vk::binding(14)]] RWStructuredBuffer<uint> display;

float3 rotateQ(float4 q, float3 v)
{
    return v + 2 * cross(q.xyz, cross(q.xyz,v) + q.w*v);
}

[numthreads(128,1,1)]
void Skin(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * 65536;
    if (i >= view.dynamicCount) return;
    BindVertex src = bindPose[i];
    uint base = src.palette;
    float3 p = src.position, n = src.normal;
    if (src.weights != 0)
    {
        float4 realQ = 0, dualQ = 0;
        uint4 joint = uint4(src.joints01 & 65535, src.joints01 >> 16, src.joints23 & 65535, src.joints23 >> 16);
        [unroll] for (uint j = 0; j < 4; ++j)
        {
            float w = float((src.weights >> (8*j)) & 255);
            if (w == 0) continue;
            uint at = base + 4 + joint[j] * 2;
            float4 q = poses[at];
            w = dot(q, realQ) < 0 ? -w : w;
            realQ += q*w;
            dualQ += poses[at+1]*w;
        }
        float norm = dot(realQ,realQ);
        if (norm > 1.e-8)
        {
            realQ *= rsqrt(norm);
            dualQ *= rsqrt(norm);
            p = rotateQ(realQ, p + poses[base+3].xyz)
                + 2 * (realQ.w*dualQ.xyz - dualQ.w*realQ.xyz + cross(realQ.xyz,dualQ.xyz));
            n = rotateQ(realQ,n);
        }
    }
    uint dst = view.dynamicBase + i;
    Vertex v = vertices[dst];
    previousPositions[i] = float4(v.position,1);
    float4 m0 = poses[base], m1 = poses[base+1], m2 = poses[base+2];
    v.position = float3(dot(m0,float4(p,1)),dot(m1,float4(p,1)),dot(m2,float4(p,1)));
    float3 normal = float3(dot(m0.xyz,n),dot(m1.xyz,n),dot(m2.xyz,n));
    v.normal = normal * rsqrt(max(1.e-12,dot(normal,normal)));
    vertices[dst] = v;
}

uint encodeBase(float3 c)
{
    uint3 x = uint3(saturate(c)*255 + .5);
    return x.x | (x.y<<8) | (x.z<<16);
}
float3 decodeBase(uint c) { return ((c >> uint3(0,8,16)) & 255)/255.; }

[numthreads(8,8,1)]
void LiveTrace(uint3 tid : SV_DispatchThreadID)
{
    if (tid.x>=view.width || tid.y>=view.height) return;
    uint pixel = tid.x + view.width*tid.y;
    float3 radiance = 0;
    float2 firstJitter = 0;
    HitGuide first = (HitGuide)0;
    uint rng = pixel*9781u + view.frame*6271u + view.seed*13007u;
    for (uint s = 0; s < view.pass; ++s)
    {
        float2 jitter;
        jitter.x = random(rng);
        jitter.y = random(rng);
        float2 delta = (float2(tid.xy)+jitter - .5*float2(view.width,view.height))*view.pixelScale;
        float3 d = normalize(view.forward + view.right*delta.x - view.up*delta.y);
        HitGuide hit;
        float3 sampleL = shade(view.eye,d,rng,hit);
        if (!s) { first = hit; firstJitter = jitter-.5; }
        radiance += all(isfinite(sampleL)) ? max(0,sampleL) : 0;
    }
    noisy[pixel] = float4(radiance/view.pass,1);
    guide[pixel] = float4(first.normal, first.distance);
    CameraData old = previous[0];
    float3 v = first.distance > 0 ? first.position-old.eye : first.position;
    float z = dot(v,old.forward);
    float2 reproject = float2(dot(v,old.right),-dot(v,old.up)) / max(1.e-8,z*old.scale);
    reproject += .5*float2(view.width,view.height) - .5;
    // Reproject pixel centres. Feeding the random ray offset back into
    // history causes a static texture to diffuse a little more every frame.
    reproject -= firstJitter;
    motion[pixel] = float4(z>0 ? reproject : float2(-2,-2), first.distance>0 ? length(v) : 0, asfloat(encodeBase(first.albedo)));
}

float similarity(float4 a, float4 b, float3 base, uint other, float tolerance)
{
    if (a.w == 0 || b.w == 0) return (a.w==b.w) ? 1 : 0;
    float dz = abs(a.w-b.w)/max(.003,a.w*tolerance);
    float dn = saturate((dot(a.xyz,b.xyz)-.77)*4.35);
    float3 delta = base-decodeBase(other);
    return dn*saturate(1.-dz)/(1.+65.*dot(delta,delta));
}

[numthreads(8,8,1)]
void Resolve(uint3 tid : SV_DispatchThreadID)
{
    if (tid.x>=view.width || tid.y>=view.height) return;
    int2 xy = int2(tid.xy), shape = int2(view.width,view.height);
    uint pixel = tid.x + view.width*tid.y;
    float4 g = guide[pixel], mv = motion[pixel];
    uint code = asuint(mv.w);
    float3 base = decodeBase(code);
    float3 colour = noisy[pixel].rgb;
    if (view.flags & 4)
    {
        // Bilateral spatial estimate and local variance for history clipping.
        float3 avg = 0, m2 = 0;
        float total = 0;
        [loop] for (int y=-2; y<=2; ++y)
        [loop] for (int x=-2; x<=2; ++x)
        {
            int2 q = clamp(xy+int2(x,y),0,shape-1);
            uint id = q.x + q.y*view.width;
            float w = similarity(g,guide[id],base,asuint(motion[id].w),.012) / (1.+.45*(x*x+y*y));
            float3 s = noisy[id].rgb;
            avg += w*s;
            m2 += w*s*s;
            total += w;
        }
        avg /= max(total,.001);
        float3 sigma = sqrt(max(0,m2/max(total,.001)-avg*avg));
        if (total < .5) avg = colour;
        float3 clean = min(colour,avg+1.8*sigma+.015);
        uint stride = view.width*view.height;
        uint cur = (view.frame&1)*stride;
        float4 old = 0;
        float weight = 0;
        if (!(view.flags & 1) && all(mv.xy>=-0.5) && all(mv.xy<float2(shape)-.5))
        {
            // Gather only matching surfaces. New silhouettes get no history.
            int2 p = int2(floor(mv.xy));
            float2 f = frac(mv.xy);
            [unroll] for (int j=0; j<4; ++j)
            {
                int2 offset = int2(j&1,j>>1), q = p+offset;
                if (any(q<0) || any(q>=shape)) continue;
                History h = history[stride-cur + q.x + q.y*view.width];
                float w = similarity(float4(g.xyz,mv.z),h.normalDistance,base,h.albedo,.006);
                w *= (offset.x ? f.x : 1-f.x) * (offset.y ? f.y : 1-f.y);
                old += h.rgbCount * w;
                weight += w;
            }
        }
        float age = 0;
        if (weight > .12)
        {
            old /= weight;
            float3 band = 1.65*sigma + .025 + .08*avg;
            old.rgb = clamp(old.rgb,avg-band,avg+band);
            age = min(old.w, length(mv.xy-float2(xy)) > 1.5 ? 7. : 23.);
        }
        float3 result = lerp(lerp(avg,clean, .22 + .52*saturate(age/9.)),old.rgb,age/(1+age));
        History h;
        h.rgbCount = float4(result,age+1);
        h.normalDistance = g;
        h.albedo = code;
        history[cur+pixel] = h;
        colour = result;
    }
    float3 x = max(0,colour*view.exposure);
    display[pixel] = encodeBase(pow(saturate((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14)),1/2.2)) | 0xff000000;
}
