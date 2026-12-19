// Spatiotemporal resampling of the *indirect path*, after primary NEE.
// A receiver x samples a secondary hit y (or the environment) and the
// complete radiance suffix starting there. All densities here are in solid
// angle at x, conditional on the selected BSDF lobe. This also lets NRD
// retain separate diffuse/specular signals. Visibility is never cached.
static const bool useGI = (traceOptions & 32u) != 0;
static const uint GI_ENV = 0xffffffffu;

struct GIReceiver
{
    float3 p, n, g, base;
    uint material;
    bool glossy;
};

struct GIPath
{
    float3 y, ny, radiance;
    uint face;
    float W;
    uint M, age;
};

uint giAddress(uint pixel, uint parity)
{
    uint size = view.width*view.height;
    return view.dynamicCount + (reuseLights ? 2*size : 0) + 4*(parity*size+pixel);
}

#ifdef PT_COMPUTE_LIVE
// Disabled during normal tracing. The test harness reserves one extra
// uint4 immediately after the active reservoirs and reads only that record.
#define COUNT_GI(component) if (traceOptions & 64u) { InterlockedAdd(liveHistory[giAddress(0,2)].component,1u); }
#else
#define COUNT_GI(component)
#endif

uint giPack(float3 n)
{
    float2 p = n.xy / max(1.e-10, dot(abs(n),float3(1,1,1)));
    if (n.z<0) p = (1-abs(p.yx))*float2(p.x<0 ? -1. : 1.,p.y<0 ? -1. : 1.);
    uint2 b = uint2(saturate(.5*p+.5)*65535+.5);
    return b.x | (b.y<<16);
}

float3 giUnpack(uint v)
{
    float2 p = float2(v & 65535,v>>16)*(2./65535.)-1;
    float3 n = float3(p,1-abs(p.x)-abs(p.y));
    n.xy -= float2(p.x<0 ? -1. : 1.,p.y<0 ? -1. : 1.)*saturate(-n.z);
    return normalize(n);
}

void giWrite(uint at, GIReceiver x, GIPath r)
{
    liveHistory[at] = uint4(asuint(x.p),giPack(x.n));
    liveHistory[at+1] = uint4(asuint(r.y),giPack(r.ny));
    uint3 c = f32tof16(r.radiance);
    liveHistory[at+2] = uint4(c.r | (c.g<<16),c.b | (r.M<<16) | (r.age<<24) |
                               (x.glossy ? 0x80000000u : 0),asuint(r.W),r.face);
    uint3 b = f32tof16(x.base);
    liveHistory[at+3] = uint4(b.r | (b.g<<16),b.b,x.material,giPack(x.g));
}

bool giRead(uint at, out GIReceiver x, out GIPath r)
{
    x = (GIReceiver)0;
    r = (GIPath)0;
    uint4 c = liveHistory[at+2];
    r.M = (c.y>>16)&255;
    if (!r.M) return false;
    r.age = (c.y>>24)&127;
    r.W = asfloat(c.z);
    r.face = c.w;
    r.radiance = f16tof32(uint3(c.x&65535,c.x>>16,c.y&65535));
    uint4 a = liveHistory[at], b = liveHistory[at+1], d = liveHistory[at+3];
    x.p = asfloat(a.xyz);
    x.n = giUnpack(a.w);
    x.g = giUnpack(d.w);
    x.material = d.z;
    x.base = f16tof32(uint3(d.x&65535,d.x>>16,d.y));
    x.glossy = (c.y>>31)!=0;
    r.y = asfloat(b.xyz);
    r.ny = giUnpack(b.w);
    return r.W>0 && isfinite(r.W);
}

// Evaluate f*cos and the *conditional* sampling density at the destination.
// Match shade's GGX half-vector sampling, mixture probability and throughput
// cap, including when the first lobe was selected by NRD's stratified mask.
float3 giResponse(GIReceiver x, float3 wi, out float pdf)
{
    Material m = materials[x.material];
    float chance = clamp(m.specular+.77*m.metal,.035,.90);
#ifdef PT_NRD
    chance = clamp(chance,1./16.,15./16.);
#endif
    float nl = saturate(dot(x.n,wi));
    float3 weight;
    if (!x.glossy)
    {
        pdf = nl/3.14159265;
        weight = x.base*((1-m.metal)*(1-m.specular)/(1-chance));
    }
    else
    {
        float3 wo = normalize(view.eye-x.p);
        float3 h = normalize(wi+wo);
        float nh = saturate(dot(x.n,h)), vh = saturate(dot(wo,h));
        float nv = max(.0001,dot(x.n,wo));
        float a2 = pow(max(.07,m.roughness),4);
        float denom = nh*nh*(a2-1)+1;
        pdf = nh*a2 / max(1.e-10,12.5663706*vh*denom*denom);
        float vis = 4*nl*vh/max(1.e-5,nh*(nv+sqrt(nv*nv*(1-a2)+a2))*(nl+sqrt(nl*nl*(1-a2)+a2)));
        float3 f0 = lerp(m.specular.xxx,x.base,m.metal);
        weight = lerp(f0,1,pow(1-vh,5))*(vis/chance);
    }
    return min(1.35,weight) * (view.indirectGain*pdf);
}

float giTarget(float3 value)
{
    // Dark paths have support too. Discarding them from M brightens shadows.
    return max(1.e-8,dot(value,float3(.2126,.7152,.0722)));
}

float3 giDirection(GIReceiver x, GIPath r)
{
    return r.face==GI_ENV ? r.y : normalize(r.y-x.p);
}

float3 giValue(GIReceiver x, GIPath r)
{
    float pdf;
    return r.radiance * giResponse(x,giDirection(x,r),pdf);
}

// Reconnect the path, converting the source's solid angle to that of x.
// Reject back faces and ill-conditioned shifts instead of clamping their
// weights. A moved endpoint must still be hit at the stored location.
bool giConnect(GIReceiver x, GIReceiver from, GIPath path, inout uint rng,
               out float jacobian, out float3 value)
{
    jacobian = 1;
    value = 0;
    float3 wi = path.y;
    float distance = 1.e6;
    bool valid = true;
    if (path.face!=GI_ENV)
    {
        float3 a = from.p-path.y, b = x.p-path.y;
        float d0 = dot(a,a), d1 = dot(b,b);
        valid = min(d0,d1)>=1.e-6;
        // FXC needs a single exit for the inout RNG. Invalid paths never
        // reach the visibility query. Keep the rejected arithmetic finite.
        d0 = max(d0,1.e-6);
        d1 = max(d1,1.e-6);
        float oldCos = dot(path.ny,a)*rsqrt(d0);
        float newCos = dot(path.ny,b)*rsqrt(d1);
        valid = valid && min(oldCos,newCos)>=.015;
        jacobian = (newCos*d0)/(max(.015,oldCos)*d1);
        valid = valid && jacobian>=.1 && jacobian<=10;
        distance = sqrt(d1);
        wi = -b/distance;
    }
    bool result = false;
    if (valid && dot(wi,x.g)>0 && dot(wi,x.n)>0)
    {
        float pdf;
        value = path.radiance * giResponse(x,wi,pdf);
        if (pdf>=1.e-6 && all(isfinite(value)))
        {
            float epsilon = max(.0004,distance*2.e-5);
            COUNT_GI(w)
            // Recheck a moving endpoint at the stored distance, including its face ID.
            if (path.face==GI_ENV)
                result = !blocked(x.p+wi*.00013,wi,distance,3u,rng);
            else if (path.age==0 || !(view.flags&2) || faces[path.face].x<view.dynamicBase)
                result = !blocked(x.p+wi*.00013,wi,distance-.00013-epsilon,3u,rng);
            else
            {
                uint face; float2 bary; float t;
                bool hit = intersect(x.p+wi*.00013,wi,distance+epsilon,false,rng,face,bary,t);
                result = hit && face==path.face && abs(t+.00013-distance)<=epsilon;
            }
        }
    }
    return result;
}

// No traversal here. Reciprocal spatial neighbours evaluate one direction
// each and share the reverse density, including its shift Jacobian.
void giCombine(inout GIPath result, inout float3 chosen, GIPath candidate, uint count,
               inout uint rng, float J, float3 value, float sourceTarget, float reverseMass)
{
    float left = result.M*giTarget(chosen);
    float right = count*sourceTarget;
    float a = giTarget(chosen)*result.W * left /
              (left + count*reverseMass);
    float b = giTarget(value)*candidate.W * J * right /
              (right + result.M*giTarget(value)*J);
    uint total = result.M+count;
    if (!(b>0) || !isfinite(a+b)) return;
    if (random(rng)*(a+b)<b)
    {
        result = candidate;
        chosen = value;
    }
    result.M = total;
    result.W = (a+b)/giTarget(chosen);
}

// Streaming RIS. The previous weight includes its own normalization.
// Apply the shift Jacobian once to the incoming weight only.
void giMerge(GIReceiver x, inout GIPath result, inout float3 chosen, GIReceiver from,
             GIPath candidate, uint cap, inout uint rng)
{
    float J; float3 value;
    if (!giConnect(x,from,candidate,rng,J,value)) return;
    uint count = min(candidate.M,cap);
    // Pairwise balance in a common measure. For the reverse shift include
    // the destination sample in the neighbour's normalization only where
    // its segment also has support there.
    float Jr; float3 reverse;
    // A one-way connection leaves a hole in the reverse proposal.
    // Preserve the independent estimate across that visibility break.
    if (!giConnect(from,x,result,rng,Jr,reverse)) return;
    giCombine(result,chosen,candidate,count,rng,J,value,giTarget(giValue(from,candidate)),giTarget(reverse)*Jr);
}

// Retain only temporal reservoirs across frames. Spatial reuse below reads
// this immutable image, avoiding cycles and dependence on workgroup order.
float3 giTemporal(uint2 xy, float2 jitter, HitGuide hit, float3 cameraRay, float3 L)
{
    const uint pixel = xy.x+view.width*xy.y;
    uint at = giAddress(pixel,view.frame&1);
    if (hit.pathValid && all(isfinite(L)))
    {
        GIReceiver x;
        x.p = view.eye+cameraRay*hit.distance;
        x.n = hit.normal;
        x.g = hit.geometric;
        x.base = hit.albedo;
        x.material = hit.material;
        x.glossy = hit.glossy;
        GIPath r = (GIPath)0;
        r.face = hit.secondFace;
        r.y = hit.secondPoint;
        r.ny = hit.secondNormal;
        r.M = 1; r.age = 0;
        float3 wi = giDirection(x,r);
        float pdf;
        float3 f = giResponse(x,wi,pdf);
        float3 indirect = max(0,L-hit.direct);
        // Strip off the primary response. Keep the full multi-bounce suffix,
        // including secondary emission, next-event lighting and the sky.
        r.radiance = indirect*pdf/max(f,1.e-12);
        if (pdf>1.e-6 && all(r.radiance<=65000) && all(isfinite(r.radiance)) &&
            dot(wi,x.g)>0 && dot(wi,x.n)>0)
        {
            r.W = rcp(pdf);
            float3 chosen = f*r.radiance;
            if (!(view.flags&(1u|64u)))
            {
                CameraData old = previous[0];
                float3 delta = hit.position-old.eye;
                float z = dot(delta,old.forward);
                float2 p = .5*float2(view.width,view.height)-jitter+
                           float2(dot(delta,old.right),-dot(delta,old.up))/max(1.e-8,z*old.scale);
                if (z>0 && all(p>=0) && all(p<float2(view.width,view.height)))
                {
                    uint q = uint(p.x)+uint(p.y)*view.width;
                    GIReceiver from; GIPath candidate;
                    if (giRead(giAddress(q,1-(view.frame&1)),from,candidate) &&
                        candidate.age<12 && x.material==from.material && x.glossy==from.glossy &&
                        dot(x.n,from.n)>.94 && length(from.p-hit.position)<max(.001,z*old.scale*2.5))
                    {
                        ++candidate.age;
                        uint rng = pixel*54767u+view.frame*72551u+view.seed;
                        giMerge(x,r,chosen,from,candidate,8,rng);
                    }
                }
            }
            COUNT_GI(x)
            if (r.M>1) { COUNT_GI(y) }
            giWrite(at,x,r);
            L = r.M==1 ? L : hit.direct+chosen*r.W;
        }
        else liveHistory[at+2] = 0;
    }
    else liveHistory[at+2] = 0;
    return L;
}

// Pair lanes with an involution inside the 8x4 tile. Translate the padded
// grid each frame so neighbourhoods can cross the previous tile boundaries.
// Off-image lanes participate in the barrier but never access a reservoir.
uint2 giPixel(uint2 dispatch)
{
    uint2 size = (uint2(view.width,view.height)+uint2(7,3)) & ~uint2(7,3);
    uint2 q = dispatch+((view.frame*uint2(3,1)) & uint2(7,3));
    return q-uint2(q.x>=size.x ? size.x : 0,q.y>=size.y ? size.y : 0);
}

groupshared float2 giPair[32];

bool giCompatible(GIReceiver x, GIReceiver y, float depth)
{
    return y.material==x.material && y.glossy==x.glossy && dot(y.n,x.n)>.93 &&
           abs(dot(y.p-x.p,x.g))<=max(.0005,depth*view.pixelScale*1.5);
}

// Each thread owns its result, even though the forward and reverse
// connections are shared. Temporal history remains immutable in this pass.
float3 giSpatial(uint2 dispatch, uint lane, bool needed, bool connect, out bool glossy, out bool active, out float hitDist)
{
    uint2 xy = giPixel(dispatch);
    uint pixel = xy.x+xy.y*view.width;
    uint rng = pixel*9781u+view.frame*13007u+view.seed*6271u;
    // One common permutation per tile. XOR is its own inverse.
    uint tile = (dispatch.x>>3)+(dispatch.y>>2)*((view.width+7)>>3);
    uint seed = tile*11717u+view.frame*78193u+view.seed;
    uint flip = 1u+min(30u,uint(31.*random(seed)));
    uint peer = lane^flip;
    uint2 q = giPixel(dispatch^uint2(flip&7,flip>>3));
    GIReceiver x = (GIReceiver)0, from = (GIReceiver)0;
    GIPath r = (GIPath)0, source = (GIPath)0;
    active = false;
    if (needed) active = giRead(giAddress(pixel,view.frame&1),x,r);
    glossy = x.glossy;
    hitDist = 0;
    float3 chosen = 0, value = 0;
    float J = 1, mass = 0, depth = 0;
    if (active)
    {
        chosen = giValue(x,r);
        depth = dot(x.p-view.eye,view.forward);
        if (connect && all(q<uint2(view.width,view.height)) && all(abs(int2(q)-int2(xy))<int2(8,4)))
        {
            if (giRead(giAddress(q.x+q.y*view.width,view.frame&1),from,source) &&
                giCompatible(x,from,depth))
            {
                if (giConnect(x,from,source,rng,J,value)) mass = J*giTarget(value);
            }
        }
    }
    giPair[lane] = float2(mass,giTarget(chosen));
    GroupMemoryBarrierWithGroupSync();
    if (!active) return 0;
    float2 reverse = giPair[peer];
    float3 before = chosen*r.W;
    uint originalM = r.M;
    bool fresh = r.M==1;
    if (mass>0 && reverse.x>0)
        giCombine(r,chosen,source,min(source.M,4u),rng,J,value,reverse.y,reverse.x);

    // Disoccluded pixels may need an independent second proposal. Here the
    // receiver already changed, so the reverse connection must be traced anew.
    if (connect && fresh)
    {
        float angle = 6.2831853*random(rng);
        int2 p = int2(xy)+int2(round(float2(cos(angle),sin(angle))*(1.5+5.5*random(rng))));
        if (all(p>=0) && all(p<int2(view.width,view.height)) && any(p!=int2(q)))
        {
            if (giRead(giAddress(p.x+view.width*p.y,view.frame&1),from,source) && giCompatible(x,from,depth))
                giMerge(x,r,chosen,from,source,4,rng);
        }
    }
    if (r.M>originalM) { COUNT_GI(z) }
    hitDist = r.face==GI_ENV ? 60000. : length(r.y-x.p);
    float3 correction = chosen*r.W-before;
    return all(isfinite(correction)) ? correction/float(view.pass) : 0;
}
#undef COUNT_GI
