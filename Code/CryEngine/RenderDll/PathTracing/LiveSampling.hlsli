// Vulkan live path only. Primary visibility and next-event estimation keep
// all lights. At secondary hits take one visibility ray and sample the
// emitter index by importance. Reuse proposals, never old shadow results.
static const bool reuseLights = (traceOptions & 16u) != 0;

// A randomly shifted, two-dimensional low-discrepancy sequence. Keep the
// emitter independent of primary jitter and the path's direction stream.
float2 emitterSample(uint2 pixel, uint sampleIndex, uint lightIndex)
{
    uint seed = (pixel.x + view.width*pixel.y)*9781u + view.seed*13007u + lightIndex*6271u;
    float2 offset;
    offset.x = random(seed);
    offset.y = random(seed);
    uint ordinal = view.frame*view.pass + sampleIndex;
    return frac(offset+float2((ordinal*uint2(3242174889u,2447445414u))>>8)*(1./16777216.));
}

// Store a compressed normal, emitter ID and effective candidate count.
// A fresh estimate scans the finite light list. Combining it with the
// reprojected reservoir and one previous-frame neighbour has no write races.
uint packReservoir(uint id, uint M, float3 n)
{
    uint3 q = uint3(saturate(.5*n+.5)*255+.5);
    return id | (M<<4) | (q.x<<8) | (q.y<<16) | (q.z<<24);
}

void storeReservoir(uint pixel, HitGuide hit)
{
    if (reuseLights)
        liveHistory[view.dynamicCount + (view.frame&1)*view.width*view.height + pixel] = hit.reservoir;
}

struct LightReservoir
{
    float sum, selected;
    uint id, M;
};

void combineLight(inout LightReservoir r, uint id, float target, float weight, inout uint state)
{
    r.sum += weight;
    if (random(state)*r.sum < weight)
    {
        r.selected = target;
        r.id = id;
    }
}

float proposal(uint id, float3 p, float3 n, float backlighting, out bool active)
{
    Light light = lights[id];
    float3 toLight = light.centre-p;
    float d2 = max(1.e-6,dot(toLight,toLight));
    float rangeWeight = lightRangeWeight(light,d2);
    float power = dot(light.radiance,float3(.2126,.7152,.0722)) * (id ? view.localGain : view.sunGain);
    // Zero-power and out-of-range emitters keep the minimum importance
    // support, but do not take probability from the defensive uniform mix.
    active = rangeWeight>0 && power>0;
    if (!active) return 1.e-5;
    power *= rangeWeight;
    float radius = light.radius * (id ? 1. : view.sunRadius);
    // Skin transmission and hair can receive light from the back as well.
    // Include support for both lobes in the proposal, before visibility.
    float cosine = dot(n,toLight), invDistance = rsqrt(d2);
    float facing = max(saturate((cosine+radius)*invDistance),
                       backlighting*saturate((-cosine+radius)*invDistance));
    return 1.e-5 + min(.76,max(0,power)*facing/(d2+.35*radius*radius));
}

void reuseLight(inout LightReservoir r, int2 q, float z, float3 normal,
                float3 p, float3 n, float backlighting, float uniformSupport, uint activeLights, inout uint state)
{
    if (any(q<0) || any(q>=int2(view.width,view.height))) return;
    uint at = view.dynamicCount + (1-(view.frame&1))*view.width*view.height + q.y*view.width+q.x;
    uint4 old = liveHistory[at];
    uint id = old.x&15, M = (old.x>>4)&15;
    float3 oldNormal = float3((old.x >> uint3(8,16,24)) & 255)/127.5-1;
    if (!M || id>=view.lightCount || abs(asfloat(old.y)-z)>.02*z || dot(normal,oldNormal)<.9) return;
    float w = asfloat(old.z);
    if (!(w>0) || !isfinite(w)) return;
    // Bound the lifetime of correlated groups. The normalization uses the
    // same capped multiplicity as the streaming weight, never the original M.
    M = min(M,2u);
    bool active;
    float target = proposal(id,p,n,backlighting,active)+(((activeLights>>id)&1u) ? uniformSupport : 0.);
    combineLight(r,id,target,target*w*M,state);
    r.M += M;
}

float selectEmitter(float3 p, float3 n, float backlighting, float uniformMix, uint2 pixel, float2 jitter, bool reuse,
                    inout HitGuide hit, inout uint state, out uint id)
{
    LightReservoir r = (LightReservoir)0;
    r.M = 1;
    uint activeLights = 0;
    [loop] for (uint i=0; i<view.lightCount; ++i)
    {
        bool active;
        float target = proposal(i,p,n,backlighting,active);
        if (active) activeLights |= 1u<<i;
        combineLight(r,i,target,target,state);
    }
    // Defensive importance sampling: the caller increases uniform support
    // for lobes that the power/cosine proposal cannot represent accurately.
    // Sample the active emitters with the exact resulting mixture density.
    // Reweight reused candidates in the same mixture, leaving a purely
    // diffuse receiver's accurate importance distribution intact.
    uint activeCount = countbits(activeLights);
    float uniformSupport = activeCount ? (r.sum*uniformMix)/((1.-uniformMix)*float(activeCount)) : 0.;
    if (activeCount && uniformMix>0 && random(state)<uniformMix)
    {
        uint rank = min(uint(random(state)*activeCount),activeCount-1);
        uint remaining = activeLights;
        [loop] for (uint i=0; i<rank; ++i) remaining &= remaining-1;
        r.id = firstbitlow(remaining);
        bool active;
        r.selected = proposal(r.id,p,n,backlighting,active);
    }
    if ((activeLights>>r.id)&1u) r.selected += uniformSupport;
    r.sum += uniformSupport*activeCount;
    if (reuse && !(view.flags&(1u|64u)))
    {
        CameraData camera = previous[0];
        float3 eye = hit.position-camera.eye;
        float z = dot(eye,camera.forward);
        if (z>0)
        {
            float2 q = float2(dot(eye,camera.right),-dot(eye,camera.up))/(z*camera.scale);
            q += .5*float2(view.width,view.height)-jitter;
            if (all(q>=0) && all(q<float2(view.width,view.height)))
            {
                int2 xy = int2(q);
                uint side = (pixel.x+pixel.y+view.frame)&3;
                int2 offset = (side&1) ? int2(1,0) : int2(0,1);
                if (side&2) offset = -offset;
                reuseLight(r,xy,z,hit.normal,p,n,backlighting,uniformSupport,activeLights,state);
                reuseLight(r,xy+offset,z,hit.normal,p,n,backlighting,uniformSupport,activeLights,state);
            }
        }
    }
    id = r.id;
    float W = r.sum/(r.selected*r.M);
    if (reuse)
    {
        // At the first indirect hit the primary ray origin is already
        // offset. Store the actual primary guide depth computed by shade.
        hit.reservoir.x = packReservoir(id,r.M,hit.normal);
        hit.reservoir.z = asuint(W);
    }
    return W;
}
