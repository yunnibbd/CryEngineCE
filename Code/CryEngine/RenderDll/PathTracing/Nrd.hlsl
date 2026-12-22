// Only NRD bridge kernels include the SDK. The built-in live and still
// pipelines have no dependency on NRD.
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
        float3 L = shade(view.eye,d,rng,hit,xy,s,jitterFor(view.frame+s*5),selector);
        if (!s) { first = hit; ray = d; }
        mixed = mixed || first.material!=hit.material || abs(first.distance-hit.distance)>.015*first.distance;
        if (!all(isfinite(L))) continue;
        // Keep the independent path as an error signal for reconstruction.
        sum += max(useGI && !s ? hit.fresh : L,0);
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
    storeReservoir(pixel,first);
    bool sky = first.distance == 0;
    Material mat = materials[first.material];
    bool bypass = sky || mixed || mat.surface==3;
    float z = sky ? skyZ : first.distance*dot(ray,view.forward);
    float3 normal = sky ? -ray : first.normal;
    float rough = saturate(first.roughness);
    float3 f0 = lerp(first.specularColor,first.albedo,first.metal);
    float3 dc, sc;
    NRD_MaterialFactors(normal,-ray,first.albedo*(1.-first.metal),f0,rough,dc,sc);
    // The default demodulation floor can exceed the reflectance of very
    // dark texels. Retain a small positive floor for almost-black samples.
    if (!(view.flags & relaxFlag))
        dc = max(.004, dc-.017);
    // NRD's Lambert + isotropic GGX demodulation does not describe the
    // spectral fiber lobes or the layered eye/textile mixture. Preserve
    // their radiance without a mismatched material-factor division.
    if (mat.opticsEnabled && ctUsesBsdf(mat.model)) { dc=1.;sc=1.; }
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
    if (useGI)
    {
        // Spatial correction precedes NRD radiance encoding. Preserve
        // hit-distance guides from the original lobe samples.
        nrdDiffuse[xy] = min(65504.,float4(diffuse,diffDist));
        nrdSpecular[xy] = min(65504.,float4(specular,specDist));
    }
    else if (view.flags & relaxFlag)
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
    // Store expected previous view depth, not current depth, for history
    // rejection after NRD. Invalid samples still bypass remodulation.
    noisy[pixel] = float4(sum/count,bypass ? -1. : max(0,oldZ));
    // Two FP16 factors per channel leave space for full-precision direct light.
    guide[pixel] = asfloat(f32tof16(float4(dc,mv.x)) | (f32tof16(float4(sc,mv.y))<<16));
    motion[pixel] = float4(primary/count,z);
}

[numthreads(8,4,1)]
void NrdSpatial(uint3 tid : SV_DispatchThreadID, uint lane : SV_GroupIndex)
{
    uint2 extent = uint2(view.width,view.height);
    uint2 at = giPixel(tid.xy);
    bool valid = all(at<extent);
    uint2 xy = min(at,extent-1);
    const uint pixel = xy.x+xy.y*view.width;
    float4 raw = noisy[pixel];
    // Depth discontinuities change the subpixel visibility distribution.
    // At this boundary the current path is a more reliable proposal.
    float depth = nrdDepth[xy];
    float plane = 0;
    const int2 offsets[4] = {int2(1,0),int2(-1,0),int2(0,1),int2(0,-1)};
    [unroll] for (int i=0;i<4;++i)
    {
        uint2 q = clamp(int2(xy)+offsets[i],0,int2(view.width,view.height)-1);
        plane = max(plane,abs(depth-nrdDepth[q]));
    }
    float trust = .5*(1.-smoothstep(2.,6.,plane/max(1.e-6,depth*view.pixelScale)));
    bool glossy, active;
    float hitDist;
    bool needed = valid && raw.w>=0;
    float3 correction = giSpatial(tid.xy,lane,needed,!singleSample || trust>0,glossy,active,hitDist);
    if (!valid) return;
    uint4 factors = asuint(guide[pixel]);
    float4 diff = nrdDiffuse[xy], spec = nrdSpecular[xy];
    float3 diffuse = max(0,diff.xyz+(glossy ? 0 : correction)/max(.0001,f16tof32(factors.xyz&65535)));
    float3 specular = max(0,spec.xyz+(glossy ? correction : 0)/max(.0001,f16tof32(factors.xyz>>16)));
    float diffDist = diff.w, specDist = spec.w;
    float z = motion[pixel].w;
    float rough = NRD_FrontEnd_UnpackNormalAndRoughness(nrdNormal[xy]).w;
    if (active && singleSample && raw.w>=0)
    {
        float3 original = max(0,raw.rgb-motion[pixel].rgb);
        // Treat the independent path and the shifted path as correlated
        // estimates. Prefer the fresh one at discontinuities and for
        // sub-pixel glossy features. The signal includes direct emission
        // already, so only the indirect terms participate in the mix.
        // A zero-confidence pixel skipped traversal.
        // A shifted path has a different distance guide. Keep both in
        // the same lobe and blend distances in reciprocal depth so a
        // transition to the environment cannot dominate a short hit.
        if (glossy)
        {
            trust *= rough*rough;
            specular = lerp(original/max(.0001,f16tof32(factors.xyz>>16)),specular,trust);
            specDist = rcp(lerp(rcp(max(.0001,specDist)),rcp(hitDist),trust));
        }
        else
        {
            diffuse = lerp(original/max(.0001,f16tof32(factors.xyz&65535)),diffuse,trust);
            diffDist = rcp(lerp(rcp(max(.0001,diffDist)),rcp(hitDist),trust));
        }
    }
    if (view.flags & relaxFlag)
    {
        nrdDiffuse[xy] = RELAX_FrontEnd_PackRadianceAndHitDist(diffuse,diffDist,true);
        nrdSpecular[xy] = RELAX_FrontEnd_PackRadianceAndHitDist(specular,specDist,true);
    }
    else
    {
        const float3 params = float3(3,.1,20);
        float dd = REBLUR_FrontEnd_GetNormHitDist(diffDist,z,params,1.);
        float ds = REBLUR_FrontEnd_GetNormHitDist(specDist,z,params,rough);
        nrdDiffuse[xy] = REBLUR_FrontEnd_PackRadianceAndNormHitDist(diffuse,dd,true);
        nrdSpecular[xy] = REBLUR_FrontEnd_PackRadianceAndNormHitDist(specular,ds,true);
    }
}

// NRD estimates radiance per surface. Resolve subpixel silhouette coverage
// after remodulation. Do not filter the same lighting again with Resolve.
groupshared float4 nrdTile[100];
// RGB stores the diffuse material factor. A stationary background pixel
// next to a moving silhouette must use the moving reconstruction too.
groupshared float4 nrdSurface[100];
groupshared float3 nrdResidual[100];
[numthreads(8,8,1)]
void NrdCompose(uint3 tid:SV_DispatchThreadID, uint3 group:SV_GroupID, uint lane:SV_GroupIndex)
{
    uint2 extent = uint2(view.width,view.height);
    for (uint i=lane; i<100; i+=64)
    {
        uint2 q = clamp(int2(group.xy)*8+int2(i%10,i/10)-1,0,int2(extent)-1);
        uint id = q.y*view.width+q.x;
        float4 raw = noisy[id], direct = motion[id];
        uint4 factors = asuint(guide[id]);
        float3 albedo = f16tof32(factors.rgb & 65535);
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
            float3 c = diff.rgb*albedo + spec.rgb*f16tof32(factors.rgb>>16) + direct.rgb;
            if (all(isfinite(c))) colour = max(c,0);
        }
        nrdTile[i] = float4(colour,direct.w);
        if (!(view.flags & relaxFlag))
        {
            float2 v = f16tof32(uint2(factors.w & 65535, factors.w >> 16));
            float dz = raw.w<0 ? 0 : (raw.w-direct.w)/max(.001,direct.w*view.pixelScale);
            nrdSurface[i] = float4(albedo, dot(v,v)+dz*dz);
            // Low-frequency lighting error only. Bound contributions in the
            // local colour range before a bright path can affect its neighbours.
            nrdResidual[i] = min(raw.rgb-colour,.24+2.5*colour);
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
    // An isolated sky sample has no path noise. Keep the reconstruction
    // at geometry boundaries and when multiple jittered rays may disagree.
    if (reblur && signal.w==skyZ && view.pass==1)
    {
        bool skyOnly = true;
        [unroll] for (int j=-1; j<=1; ++j)
            [unroll] for (int i=-1; i<=1; ++i)
                skyOnly = skyOnly && nrdTile[centre+i+10*j].w==skyZ;
        if (skyOnly)
        {
            History clean = (History)0;
            clean.rgbCount = float4(signal.rgb,1);
            clean.depth = skyZ;
            history[cur+pixel] = clean;
            WriteFilm(pixel,signal.rgb);
            return;
        }
    }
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
    float3 residual = 0, neighbourhood = 0;
    float support = 0, spread = 0;
    float2 phase = jitterFor(view.frame);
    float4 centreSample = noisy[pixel];
    bool useDetail = reblur && centreSample.w>=0 && previous[0].filter.w>0;
    float3 reconstruction = 0;
    float3 footprintSum = 0;
    float footprintMass = 0;
    float mass = 0;
    [unroll] for (int dy=-1; dy<=1; ++dy)
        [unroll] for (int dx=-1; dx<=1; ++dx)
        {
            float4 tap = nrdTile[centre+dx+10*dy];
            // Reconstruct at the pixel centre when the camera is in motion.
            // At rest use a narrower, depth-aware footprint. The 16-frame
            // sequence then integrates silhouette coverage without a halo.
            float2 delta = float2(dx,dy)+(still ? 0 : phase);
            float weight = exp2(-(still ? (reblur ? 5.5 : 3.8) : (reblur ? 3.45 : 2.9))*dot(delta,delta));
            if (still && abs(tap.w-signal.w)>.015*signal.w) weight = 0;
            weight /= 1.+.5*luma(tap.rgb)*view.exposure;
            // Compact cubic footprint for moving occlusion boundaries.
            // No Gaussian tail from a different layer a whole pixel away.
            float2 t = saturate(abs(delta));
            float2 cubic = (1.-t)*(1.-t)*(1.+2.*t);
            float wEdge = cubic.x*cubic.y/(1.+luma(tap.rgb)*view.exposure);
            footprintSum += wEdge*tap.rgb;
            footprintMass += wEdge;
            reconstruction += weight*tap.rgb;
            mass += weight;
            // Keep the lighting correction spatially smooth. Only material
            // contrast can contribute additional high frequencies.
            if (useDetail)
            {
                uint t = centre+dx+10*dy;
                float3 other = nrdSurface[t].rgb;
                float3 dv = base-other;
                float w = saturate(1.-abs(tap.w-signal.w)/max(.001,.012*signal.w))/(1.+32.*dot(dv,dv));
                residual += nrdResidual[t]*w;
                spread += w*luma(abs(dv));
                neighbourhood += other*w;
                support += w;
            }
            lo = min(lo,tap);
            hi = max(hi,tap);
        }
    float3 rgb = reconstruction/max(mass,1.e-8);
    if (support>3.)
    {
        float3 mean = neighbourhood/support;
        float3 contrast = clamp((base-mean)/(.014+mean),-.36,.36);
        float detail = smoothstep(3.,7.,support)*previous[0].filter.w;
        float directFraction = saturate(luma(motion[pixel].rgb)/max(.001,luma(signal.rgb)));
        // Reintroduce less of the single-sample residual on smooth fabric
        // and near depth breaks. The contrast term uses reflectance alone.
        float confidence = (1.-directFraction)*(1.-smoothstep(.01,.03,(hi.w-lo.w)/max(signal.w,.001)));
        confidence *= lerp(.1,1.,smoothstep(.012,.077,spread/(support*(luma(base)+.014))));
        float3 limit = .05+.63*rgb;
        float3 correction = clamp(residual/support, -limit, limit);
        rgb = max(0,rgb+correction*confidence*detail*(still ? .62 : .32));
        rgb *= 1.+(still ? .36 : .64)*detail*contrast;
    }
    bool boundary = hi.w>lo.w*1.025;
    if (boundary && !still)
    {
        // A narrower footprint protects a step edge. Retain some of the
        // neighbouring support for diagonal contours and fine wires.
        float3 local = footprintSum/max(footprintMass,1.e-8);
        rgb = lerp(rgb,local,.65);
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
            // Keep previously integrated subpixel coverage while both
            // surfaces remain present. A one-frame bright sample must
            // not determine the lower or upper bound of that integral.
            if (boundary && h.coverage!=0) interval += .15*(hi.rgb-lo.rgb);
            float3 last = clamp(h.rgbCount.rgb,lo.rgb-interval,hi.rgb+interval);
            // The subpixel sequence covers the pixel uniformly. Weight by a
            // shallow tent to keep the centre from blurring at depth breaks.
            float footprint = 1.-.84*dot(phase,phase);
            rgb = lerp(last,rgb,footprint/(footprint+.98*age));
        }
    }
    else if (!(view.flags & 1))
    {
        float2 p = float2(tid.xy)+mv;
        int2 at = int2(floor(p));
        float2 f = frac(p);
        float prevDepth = centreSample.w<0 ? signal.w : centreSample.w;
        float4 old = 0;
        float total = 0;
        [unroll] for (uint j=0; j<4; ++j)
        {
            int2 off = int2(j&1,j>>1), q = at+off;
            if (any(q<0) || any(q>=int2(extent))) continue;
            History h = history[stride-cur+q.y*view.width+q.x];
            float w = (off.x ? f.x : 1.-f.x)*(off.y ? f.y : 1.-f.y);
            bool accept = still ? (h.depth>=lo.w*.985 && h.depth<=hi.w*1.015) : abs(h.depth-prevDepth)<historyDepthTolerance()*prevDepth;
            if (!still && h.coverage!=0)
            {
                // Suppress stale mixed coverage on disocclusion, and require
                // agreement of both layers before reusing a mixed footprint.
                if (!boundary) accept = false;
                else if (abs(asfloat(h.coverage)-lo.w)>historyDepthTolerance()*lo.w) accept = false;
            }
            if (accept)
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
            if (boundary && !still)
            {
                // A small fraction of a reprojected footprint must not
                // acquire full history weight after renormalization.
                age *= saturate(total);
                float a = 1.+luma(rgb)*view.exposure;
                float b = 1.+luma(prev)*view.exposure;
                rgb = lerp(rgb,prev,age*a/(b+age*a));
            }
            else rgb = lerp(rgb,prev,age/(1+age));
        }
    }
    History h = (History)0;
    h.rgbCount = float4(rgb,age+1);
    h.depth = signal.w;
    h.coverage = boundary ? asuint(lo.w) : 0;
    history[cur+pixel] = h;
    float3 blended = lerp(centreSample.rgb,rgb,previous[0].filter.z);
    WriteFilm(pixel,blended);
}
