// Only the two NRD variants include the SDK. The built-in live and still
// pipelines retain their original integrator, descriptor set and sampling.
#define PT_NRD 1
#include "Realtime.hlsl"
#include "NRD.hlsli"

[[vk::binding(0,1)]] [[vk::image_format("rgba16f")]] RWTexture2D<float4> nrdVelocity;
[[vk::binding(1,1)]] [[vk::image_format("rgba16f")]] RWTexture2D<float4> nrdNormal;
[[vk::binding(2,1)]] RWTexture2D<float> nrdDepth;
[[vk::binding(3,1)]] [[vk::image_format("rgba16f")]] RWTexture2D<float4> nrdDiffuse;
[[vk::binding(4,1)]] [[vk::image_format("rgba16f")]] RWTexture2D<float4> nrdSpecular;
[[vk::binding(5,1)]] Texture2D<float4> filteredDiffuse;
[[vk::binding(6,1)]] Texture2D<float4> filteredSpecular;

static const uint relaxFlag = 16;
static const float skyZ = 60000.;
float2 jitterFor(uint frame)
{
    uint t = (frame*7)&15;
    return (float2(t,reversebits(t)>>28)+.5)/16.-.5;
}

// Keep the first hit, material and motion from the same primary sample.
// One of each lobe per 4x4 tile even at the ends of the probability range.
[numthreads(8,4,1)]
void NrdTrace(uint3 tid : SV_DispatchThreadID)
{
    uint2 xy = tid.xy;
    if (any(xy>=uint2(view.width,view.height))) return;
    uint pixel = xy.x + view.width * xy.y;
    uint rng = pixel*9781u + view.frame*6271u + view.seed*13007u;
    static const uint bayer[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};
    uint cell = bayer[(xy.x&3)+4*(xy.y&3)];
    const uint count = singleSample ? 1 : view.pass;
    float3 sum = 0, primary = 0, diffuse = 0, specular = 0;
    float diffDist = 0, diffCount = 0, specDist = NRD_FrontEnd_SpecHitDistAveraging_Begin();
    HitGuide first = (HitGuide)0;
    float3 ray = 0;
    bool mixed = false;
    for (uint s=0; s<count; ++s)
    {
        // Preserve the existing random stream for the path after jitter.
        random(rng);
        random(rng);
        float2 delta = (float2(xy)+.5+jitterFor(view.frame+s*5)-.5*float2(view.width,view.height))*view.pixelScale;
        float3 d = normalize(view.forward + view.right*delta.x - view.up*delta.y);
        HitGuide hit;
        float selector = (((cell+view.frame*5+s*7)&15)+.5)/16.;
        float3 L = shade(view.eye,d,rng,hit,selector);
        if (!s) { first = hit; ray = d; }
        mixed = mixed || first.material!=hit.material || abs(first.distance-hit.distance)>.015*first.distance;
        if (!all(isfinite(L))) continue;
        sum += max(L,0);
        if (!hit.distance) continue;
        // Primary next-event estimation already resolves light visibility.
        // Preserve contact shadows and emission outside the indirect prepass.
        primary += hit.direct;
        float3 indirect = max(0,L-hit.direct);
        if (hit.glossy) specular += indirect;
        else diffuse += indirect;
        if (hit.glossy)
            NRD_FrontEnd_SpecHitDistAveraging_Add(specDist,hit.reflectedDistance);
        else if (hit.reflectedDistance>0)
        {
            diffDist += hit.reflectedDistance;
            diffCount++;
        }
    }
    NRD_FrontEnd_SpecHitDistAveraging_End(specDist);
    diffDist /= max(1.,diffCount);
    bool sky = first.distance == 0;
    Material mat = materials[first.material];
    bool bypass = sky || mixed || mat.surface==3;
    float z = sky ? skyZ : first.distance*dot(ray,view.forward);
    float3 normal = sky ? -ray : first.normal;
    float rough = saturate(mat.roughness);
    float3 f0 = lerp(mat.specular.xxx,first.albedo,mat.metal);
    float3 dc, sc;
    NRD_MaterialFactors(normal,-ray,first.albedo*(1.-mat.metal),f0,rough,dc,sc);
    // The default demodulation floor can exceed the reflectance of very
    // dark texels. Retain a small positive floor for almost-black samples.
    if (!(view.flags & relaxFlag))
        dc = max(.005, dc-.015);
    diffuse /= count*dc;
    specular /= count*sc;
    CameraData old = previous[0];
    float3 prev = sky ? ray : first.position-old.eye;
    float oldZ = dot(prev,old.forward);
    float2 oldPixel = float2(dot(prev,old.right),-dot(prev,old.up))/max(1.e-8,oldZ*old.scale);
    oldPixel += .5*float2(view.width,view.height)-.5-jitterFor(view.frame);
    float2 mv = oldZ>0 ? clamp(oldPixel-float2(xy),-16000.,16000.) : -16000.;
    nrdVelocity[xy] = float4(mv,sky ? 0 : clamp(oldZ-z,-60000.,60000.),0);
    nrdNormal[xy] = NRD_FrontEnd_PackNormalAndRoughness(normal,rough,0);
    nrdDepth[xy] = bypass ? skyZ : z;
    if (view.flags & relaxFlag)
    {
        nrdDiffuse[xy] = RELAX_FrontEnd_PackRadianceAndHitDist(diffuse,diffDist,true);
        nrdSpecular[xy] = RELAX_FrontEnd_PackRadianceAndHitDist(specular,specDist,true);
    }
    else
    {
        const float3 params = float3(3,.1,20); // ReblurHitDistanceParameters defaults
        float dd = REBLUR_FrontEnd_GetNormHitDist(diffDist,z,params,1.);
        float ds = REBLUR_FrontEnd_GetNormHitDist(specDist,z,params,rough);
        nrdDiffuse[xy] = REBLUR_FrontEnd_PackRadianceAndNormHitDist(diffuse,dd,true);
        nrdSpecular[xy] = REBLUR_FrontEnd_PackRadianceAndNormHitDist(specular,ds,true);
    }
    noisy[pixel] = float4(sum/count,bypass ? -1. : 1.);
    // Two FP16 factors per channel leave space for full-precision direct light.
    guide[pixel] = asfloat(f32tof16(float4(dc,mv.x)) | (f32tof16(float4(sc,mv.y))<<16));
    motion[pixel] = float4(primary/count,z);
}

// NRD estimates radiance per surface. Resolve subpixel silhouette coverage
// after remodulation. Do not filter the same lighting again with Resolve.
groupshared float4 nrdTile[100];
// RGB stores the diffuse material factor. A stationary background pixel
// next to a moving silhouette must use the moving reconstruction too.
groupshared float4 nrdSurface[100];
groupshared float3 nrdSample[100];
[numthreads(8,8,1)]
void NrdCompose(uint3 tid:SV_DispatchThreadID, uint3 group:SV_GroupID, uint lane:SV_GroupIndex)
{
    uint2 extent = uint2(view.width,view.height);
    for (uint i=lane; i<100; i+=64)
    {
        uint2 q = clamp(int2(group.xy)*8+int2(i%10,i/10)-1,0,int2(extent)-1);
        uint id = q.y*view.width+q.x;
        float4 raw = noisy[id], direct = motion[id];
        float3 colour = raw.rgb;
        if (raw.w>=0)
        {
            float4 diff = filteredDiffuse[q], spec = filteredSpecular[q];
            if (view.flags & relaxFlag)
            {
                diff = RELAX_BackEnd_UnpackRadiance(diff);
                spec = RELAX_BackEnd_UnpackRadiance(spec);
            }
            else
            {
                diff = REBLUR_BackEnd_UnpackRadianceAndNormHitDist(diff);
                spec = REBLUR_BackEnd_UnpackRadianceAndNormHitDist(spec);
            }
            uint3 factors = asuint(guide[id].rgb);
            float3 c = diff.rgb*f16tof32(factors&65535) + spec.rgb*f16tof32(factors>>16) + direct.rgb;
            if (all(isfinite(c))) colour = max(c,0);
        }
        nrdTile[i] = float4(colour,direct.w);
        if (!(view.flags & relaxFlag))
        {
            uint4 factors = asuint(guide[id]);
            float2 v = f16tof32(uint2(factors.w & 65535, factors.w >> 16));
            nrdSurface[i] = float4(f16tof32(factors.rgb & 65535), dot(v,v));
            nrdSample[i] = raw.rgb;
        }
    }
    GroupMemoryBarrierWithGroupSync();
    if (any(tid.xy>=extent)) return;
    uint pixel = tid.y*view.width+tid.x, stride = view.width*view.height;
    uint cur = (view.frame&1)*stride, centre = 11+(lane&7)+10*(lane>>3);
    uint packed = asuint(guide[pixel].w);
    float2 mv = f16tof32(uint2(packed&65535,packed>>16));
    float4 signal = nrdTile[centre];
    float4 lo = signal, hi = signal;
    bool still = (view.flags&8) && dot(mv,mv)<.0025;
    bool reblur = !(view.flags & relaxFlag);
    if (reblur && still)
    {
        float speed = 0;
        [unroll] for (int y=-1; y<=1; ++y)
            [unroll] for (int x=-1; x<=1; ++x)
                speed = max(speed,nrdSurface[centre+x+10*y].w);
        still = speed < .0025;
    }
    float3 base = 0;
    if (reblur) base = nrdSurface[centre].rgb;
    float3 illumination = 0, strongest = 0;
    float support = 0;
    float2 phase = jitterFor(view.frame);
    bool rawValid = noisy[pixel].w>=0;
    float3 reconstruction = 0;
    float mass = 0;
    [unroll] for (int dy=-1; dy<=1; ++dy)
        [unroll] for (int dx=-1; dx<=1; ++dx)
        {
            float4 tap = nrdTile[centre+dx+10*dy];
            // Reconstruct at the pixel centre when the camera is in motion.
            // At rest use a narrower, depth-aware footprint. The 16-frame
            // sequence then integrates silhouette coverage without a halo.
            float2 delta = float2(dx,dy)+(still ? 0 : phase);
            float weight = exp2(-(still ? (reblur ? 5.5 : 3.8) : 2.9)*dot(delta,delta));
            if (still && abs(tap.w-signal.w)>.015*signal.w) weight = 0;
            weight /= 1.+.5*luma(tap.rgb)*view.exposure;
            reconstruction += weight*tap.rgb;
            mass += weight;
            // Estimate local irradiance from the original samples. Respect
            // depth and material boundaries, then reapply the centre texture.
            if (reblur && signal.w<skyZ && rawValid)
            {
                uint t = centre+dx+10*dy;
                float3 other = nrdSurface[t].rgb;
                float3 dv = base-other;
                float w = saturate(1.-abs(tap.w-signal.w)/max(.001,.012*signal.w))/(1.+32.*dot(dv,dv));
                float3 incident = nrdSample[t]*clamp((.028+base)/(.028+other),.55,1.85)*w;
                illumination += incident;
                strongest = max(strongest,incident);
                support += w;
            }
            lo = min(lo,tap);
            hi = max(hi,tap);
        }
    float3 rgb = reconstruction/max(mass,1.e-8);
    if (reblur && support>3.)
    {
        float3 rest = max(illumination-strongest,0);
        float3 estimate = (rest+min(strongest,1.15*rest+.065))/support;
        float3 bound = .055+rgb*.65;
        float directFraction = saturate(luma(motion[pixel].rgb)/max(.001,luma(signal.rgb)));
        float confidence = smoothstep(4.,8.,support)*previous[0].filter.w*(1.-directFraction);
        confidence *= 1.-smoothstep(.01,.03,(hi.w-lo.w)/max(signal.w,.001));
        rgb = lerp(rgb,clamp(estimate,rgb-bound,rgb+bound),confidence*(still ? .72 : .29));
    }
    float age = 0;
    if (reblur && still && !(view.flags & 1))
    {
        // Reuse the exact same pixel, never a fractional reprojected tap.
        // Retain both sides of an edge across primary-ray jitter. Moving
        // neighbours, a camera cut or a newly visible layer break the chain.
        History h = history[stride-cur+pixel];
        if (h.depth>=lo.w*.985 && h.depth<=hi.w*1.015)
        {
            age = min(h.rgbCount.w,previous[0].filter.x);
            float3 interval = .012+.12*(hi.rgb-lo.rgb);
            float3 last = clamp(h.rgbCount.rgb,lo.rgb-interval,hi.rgb+interval);
            // The subpixel sequence covers the pixel uniformly. Weight by a
            // shallow tent to keep the centre from blurring at depth breaks.
            float footprint = 1.-.75*dot(phase,phase);
            rgb = lerp(last,rgb,footprint/(footprint+.875*age));
        }
    }
    else if (!(view.flags & 1))
    {
        float2 p = float2(tid.xy)+mv;
        int2 at = int2(floor(p));
        float2 f = frac(p);
        float4 old = 0;
        float total = 0;
        [unroll] for (uint j=0; j<4; ++j)
        {
            int2 off = int2(j&1,j>>1), q = at+off;
            if (any(q<0) || any(q>=int2(extent))) continue;
            History h = history[stride-cur+q.y*view.width+q.x];
            float w = (off.x ? f.x : 1.-f.x)*(off.y ? f.y : 1.-f.y);
            if (still ? (h.depth>=lo.w*.985 && h.depth<=hi.w*1.015) : abs(h.depth-signal.w)<.035*signal.w)
            {
                total += w;
                old += h.rgbCount*w;
            }
        }
        if (total>.15)
        {
            old /= total;
            float3 bound = .01+.12*(hi.rgb-lo.rgb);
            float3 prev = clamp(old.rgb,lo.rgb-bound,hi.rgb+bound);
            age = min(old.w,still ? min(15.,previous[0].filter.x) : min(3.,previous[0].filter.y));
            rgb = lerp(rgb,prev,age/(1+age));
        }
    }
    History h = (History)0;
    h.rgbCount = float4(rgb,age+1);
    h.depth = signal.w;
    history[cur+pixel] = h;
    float3 blended = lerp(noisy[pixel].rgb,rgb,previous[0].filter.z);
    display[view.firstRow+pixel] = encodeBase(toScreen(blended)) | 0xff000000;
}
