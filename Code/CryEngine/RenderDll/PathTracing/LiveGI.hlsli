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
    if (path.face!=GI_ENV)
    {
        float3 a = from.p-path.y, b = x.p-path.y;
        float d0 = dot(a,a), d1 = dot(b,b);
        if (min(d0,d1)<1.e-6) return false;
        float oldCos = dot(path.ny,a)*rsqrt(d0);
        float newCos = dot(path.ny,b)*rsqrt(d1);
        if (min(oldCos,newCos)<.015) return false;
        jacobian = (newCos*d0)/(oldCos*d1);
        if (jacobian<.1 || jacobian>10) return false;
        distance = sqrt(d1);
        wi = -b/distance;
    }
    if (dot(wi,x.g)<=0 || dot(wi,x.n)<=0) return false;
    float pdf;
    value = path.radiance * giResponse(x,wi,pdf);
    if (pdf<1.e-6 || !all(isfinite(value))) return false;
    if (path.face==GI_ENV) return !blocked(x.p+wi*.00013,wi,distance,3u,rng);
    // A current-frame endpoint already exists. For rigid or static
    // endpoints too, any blocker before the endpoint is sufficient.
    float epsilon = max(.0004,distance*2.e-5);
    if (path.age==0 || !(view.flags&2) || faces[path.face].x<view.dynamicBase)
        return !blocked(x.p+wi*.00013,wi,distance-.00013-epsilon,3u,rng);
    uint face; float2 bary; float t;
    bool hit = intersect(x.p+wi*.00013,wi,distance+epsilon,false,rng,face,bary,t);
    return hit && face==path.face && abs(t+.00013-distance)<=epsilon;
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
    float left = result.M*giTarget(chosen);
    float right = count*giTarget(giValue(from,candidate));
    float a = giTarget(chosen)*result.W * left /
              (left + count*giTarget(reverse)*Jr);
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

// Retain only temporal reservoirs across frames. Spatial reuse below reads
// this immutable image, avoiding cycles and dependence on workgroup order.
float3 giTemporal(uint2 xy, float2 jitter, HitGuide hit, float3 cameraRay, float3 L)
{
    const uint pixel = xy.x+view.width*xy.y;
    uint at = giAddress(pixel,view.frame&1);
    if (!hit.pathValid || !all(isfinite(L)))
    {
        liveHistory[at+2] = 0;
        return L;
    }
    GIReceiver x;
    x.p = view.eye+cameraRay*hit.distance;
    x.n = hit.normal;
    x.g = hit.geometric;
    x.base = hit.albedo;
    x.material = hit.material;
    x.glossy = hit.glossy;
    GIPath r;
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
    if (!(pdf>1.e-6) || any(r.radiance>65000) || !all(isfinite(r.radiance)) ||
        dot(wi,x.g)<=0 || dot(wi,x.n)<=0)
    {
        liveHistory[at+2] = 0;
        return L;
    }
    r.W = rcp(pdf);
    float3 chosen = f*r.radiance;
    if (!(view.flags&1))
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
    giWrite(at,x,r);
    return r.M==1 ? L : hit.direct+chosen*r.W;
}

// Current-frame spatial pass. Update only the selected primary lobe of the
// first sample. Other spp, direct lighting and coverage remain untouched.
float3 giSpatial(uint2 xy, out bool glossy, out bool active, out float hitDist)
{
    hitDist = 0;
    active = false;
    glossy = false;
    uint pixel = xy.x + xy.y*view.width;
    GIReceiver x; GIPath r;
    if (!giRead(giAddress(pixel,view.frame&1),x,r)) return 0;
    active = true;
    glossy = x.glossy;
    float3 chosen = giValue(x,r);
    float3 before = chosen*r.W;
    float depth = dot(x.p-view.eye,view.forward);
    uint rng = pixel*9781u+view.frame*13007u+view.seed*6271u;
    float angle = 6.2831853*random(rng);
    float2 step = float2(cos(angle),sin(angle));
    // A mature temporal reservoir already contains many path proposals.
    // Spend a second spatial reconnection on new or disoccluded surfaces.
    uint neighbours = r.M>1 ? 1u : 2u;
    [loop] for (uint i=0;i<neighbours;++i)
    {
        int2 q = int2(xy)+int2(round(step*(1.5+5.5*random(rng))));
        step = float2(-.8*step.x-.6*step.y,.6*step.x-.8*step.y);
        if (any(q<0) || any(q>=int2(view.width,view.height))) continue;
        uint source = giAddress(q.x+view.width*q.y,view.frame&1);
        GIReceiver from; GIPath neighbour;
        if (!giRead(source,from,neighbour) || from.material!=x.material || from.glossy!=glossy ||
            dot(from.n,x.n)<.93 || abs(dot(from.p-x.p,x.g))>max(.0005,depth*view.pixelScale*1.5)) continue;
        giMerge(x,r,chosen,from,neighbour,4,rng);
    }
    hitDist = r.face==GI_ENV ? 60000. : length(r.y-x.p);
    float3 correction = chosen*r.W-before;
    return all(isfinite(correction)) ? correction/float(view.pass) : 0;
}
