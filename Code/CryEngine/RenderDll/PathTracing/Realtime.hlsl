// Shared live shading. The D3D11 variant replaces only traversal and bindings.
#define PT_LIVE 1
#include "PathTracing.hlsl"
struct BindVertex
{
    float3 position, normal;
    uint weights, joints01, joints23, palette;
    uint deformed, linearSkin, extraWeights, extraJoints01, extraJoints23;
};
struct History
{
    float4 rgbCount;
    float depth;
    uint normal, albedo, coverage; // High albedo byte holds this frame's pre-sharpen luma.
#ifdef PT_COMPUTE_LIVE
    uint2 surface;
#endif
};
#if defined(PT_COMPUTE_LIVE) || defined(PT_DXR_LIVE)
StructuredBuffer<BindVertex> bindPose : register(t6);
StructuredBuffer<float4> poses : register(t7);
RWStructuredBuffer<float4> noisy : register(u2);
RWStructuredBuffer<float4> guide : register(u3);
RWStructuredBuffer<float4> motion : register(u4);
RWStructuredBuffer<History> history : register(u5);
RWStructuredBuffer<uint> display : register(u6);
#else
[[vk::binding(6)]] StructuredBuffer<BindVertex> bindPose;
[[vk::binding(7)]] StructuredBuffer<float4> poses;
[[vk::binding(10)]] RWStructuredBuffer<float4> noisy;
[[vk::binding(11)]] RWStructuredBuffer<float4> guide;
[[vk::binding(12)]] RWStructuredBuffer<float4> motion;
[[vk::binding(13)]] RWStructuredBuffer<History> history;
[[vk::binding(14)]] RWStructuredBuffer<uint> display;
#endif

float3 rotateQ(float4 q, float3 v)
{
    return v + 2 * cross(q.xyz, cross(q.xyz,v) + q.w*v);
}

[numthreads(128,1,1)]
void Skin(uint3 tid : SV_DispatchThreadID)
{
    uint i = tid.x + tid.y * 65536;
    if (i >= view.dynamicCount) return;
    i += view.firstRow; // first dynamic vertex in the current partition
    BindVertex src = bindPose[i];
    uint base = src.palette;
    float3 p = src.position, n = src.normal;
    if (src.deformed != 0)
    {
        p = poses[base+src.deformed].xyz;
        n = poses[base+src.deformed+1].xyz;
    }
    else if (src.weights != 0 || src.extraWeights != 0)
    {
        float4 realQ = 0, dualQ = 0;
        float3 linearP = 0, linearN = 0;
        float sum = 0;
        [loop] for (uint j = 0; j < (src.extraWeights ? 8 : 4); ++j)
        {
            uint weights = j < 4 ? src.weights : src.extraWeights;
            float w = float((weights >> (8*(j&3))) & 255);
            if (w == 0) continue;
            uint pair = j < 4 ? ((j&2) ? src.joints23 : src.joints01) :
                                ((j&2) ? src.extraJoints23 : src.extraJoints01);
            uint at = base + 4 + 2*((pair >> (16*(j&1))) & 65535);
            float4 q = poses[at], d = poses[at+1];
            if (src.linearSkin != 0)
            {
                float3 translation = 2 * (q.w*d.xyz - d.w*q.xyz + cross(q.xyz,d.xyz));
                linearP += w * (rotateQ(q,p + poses[base+3].xyz) + translation);
                linearN += w * rotateQ(q,n);
                sum += w;
            }
            else
            {
                w = dot(q, realQ) < 0 ? -w : w;
                realQ += q*w;
                dualQ += d*w;
            }
        }
        if (src.linearSkin != 0 && sum > 0)
        {
            p = linearP / 255.;
            n = linearN / 255.;
        }
        else if (dot(realQ,realQ) > 1.e-8)
        {
            float scale = rsqrt(dot(realQ,realQ));
            realQ *= scale;
            dualQ *= scale;
            p = rotateQ(realQ, p + poses[base+3].xyz)
                + 2 * (realQ.w*dualQ.xyz - dualQ.w*realQ.xyz + cross(realQ.xyz,dualQ.xyz));
            n = rotateQ(realQ,n);
        }
    }
    uint dst = view.dynamicBase + i;
#ifdef PT_COMPUTE_LIVE
    Vertex v = skinVertices[dst];
#else
    Vertex v = vertices[dst];
#endif
    if (src.deformed != 0)
    {
        v.uv.x = poses[base+src.deformed].w;
        v.uv.y = poses[base+src.deformed+1].w;
    }
    liveHistory[i] = uint4(asuint(v.position),view.frame);
    float4 m0 = poses[base], m1 = poses[base+1], m2 = poses[base+2];
    v.position = float3(dot(m0,float4(p,1)),dot(m1,float4(p,1)),dot(m2,float4(p,1)));
    // The fourth row's w component is a visibility bit. Degenerate
    // triangles are ignored by both ray traversal backends.
    if (poses[base+3].w > .5) v.position = float3(m0.w,m1.w,m2.w);
    float3 normal = float3(dot(m0.xyz,n),dot(m1.xyz,n),dot(m2.xyz,n));
    v.normal = normal * rsqrt(max(1.e-12,dot(normal,normal)));
#ifdef PT_COMPUTE_LIVE
    skinVertices[dst] = v;
#else
    vertices[dst] = v;
#endif
}

float historyDepthTolerance()
{
    uint units = view.flags>>16;
    return units ? float(units)*.0001 : .035;
}

uint encodeBase(float3 c)
{
    uint3 x = uint3(saturate(c)*255 + .5);
    return x.x | (x.y<<8) | (x.z<<16);
}
float3 decodeBase(uint c) { return ((c >> uint3(0,8,16)) & 255)/255.; }

// Keep a compact footprint for neighbouring primary and shadow rays.
// Resolve still uses an 8x8 cooperative tile and its own dispatch shape.
[numthreads(8,4,1)]
void LiveTrace(uint3 tid : SV_DispatchThreadID)
{
#ifdef PT_COMPUTE_LIVE
    tid.y += firstLine;
    traversalLane = (tid.y&3)*8 + (tid.x&7);
#endif
    if (tid.x>=view.width || tid.y>=view.height) return;
    uint pixel = tid.x + view.width*tid.y;
    float3 radiance = 0;
    float2 firstJitter = 0;
    HitGuide first = (HitGuide)0;
    uint rng = pixel*9781u + view.frame*6271u + view.seed*13007u;
    const uint samples = singleSample ? 1 : view.pass;
    for (uint s = 0; s < samples; ++s)
    {
        float2 jitter;
        jitter.x = random(rng);
        jitter.y = random(rng);
        if (view.flags & 4)
        {
            // A per-pixel rotation of a stratified sequence keeps neighbouring
            // silhouettes decorrelated without perturbing the bounce RNG.
            // The first ray keeps its phase across all sample counts. Stride
            // seven permutes the 16 strata for the other rays in this pixel.
            uint phase = pixel*0x9e3779b9u;
            uint t = (view.frame + (phase >> 28) + s*7u) & 15;
            jitter = (float2(t,reversebits(t)>>28) + .5) / 16.;
            jitter = frac(jitter + float2((phase>>8)&255,(phase>>16)&255)/256.);
        }
        float2 delta = (float2(tid.xy)+jitter - .5*float2(view.width,view.height))*view.pixelScale;
        float3 d = normalize(view.forward + view.right*delta.x - view.up*delta.y);
        HitGuide hit;
        float3 sampleL = shade(view.eye,d,rng,hit,tid.xy,s,jitter-.5);
        if (!s) { first = hit; firstJitter = jitter-.5; }
        radiance += all(isfinite(sampleL)) ? max(0,sampleL) : 0;
    }
    storeReservoir(pixel,first);
#ifdef PT_COMPUTE_LIVE
    // A palette offset identifies a draw for this entire topology revision.
    // Distinct moving objects may share material, depth and normal.
    uint owner = 0;
    if (first.distance>0 && first.primaryVertex>=view.dynamicBase)
        owner = 1 + bindPose[first.primaryVertex-view.dynamicBase].palette;
    history[(view.frame&1)*view.width*view.height+pixel].surface =
        uint2(first.distance>0 ? first.material+1 : 0,owner);
#endif
    uint2 offset = uint2(saturate(firstJitter+.5)*255+.5);
    noisy[pixel] = float4(radiance/samples,float(offset.x | (offset.y<<8)));
    guide[pixel] = float4(first.normal, first.distance);
    CameraData old = previous[0];
    float3 v = first.distance > 0 ? first.position-old.eye : first.position;
    float z = dot(v,old.forward);
    float2 reproject = float2(dot(v,old.right),-dot(v,old.up)) / max(1.e-8,z*old.scale);
    reproject += .5*float2(view.width,view.height) - .5;
    // Reproject pixel centres. Feeding the random ray offset back into
    // history causes a static texture to diffuse a little more every frame.
    reproject -= firstJitter;
    motion[pixel] = float4(z>0 ? reproject : float2(-2,-2), first.distance>0 ? length(v) : 0, asfloat(encodeBase(first.albedo) | (first.surfaceTag<<24)));
}

[numthreads(8,4,1)]
void LiveSpatial(uint3 tid : SV_DispatchThreadID, uint lane : SV_GroupIndex)
{
#ifdef PT_COMPUTE_LIVE
    tid.y += firstLine;
    traversalLane = lane;
#endif
    uint2 xy = giPixel(tid.xy);
    bool valid = all(xy<uint2(view.width,view.height));
    bool glossy, active;
    float hitDist;
    float3 delta = giSpatial(tid.xy,lane,valid,true,glossy,active,hitDist);
    if (!valid || !active) return;
    uint index = xy.x + view.width*xy.y;
    float4 raw = noisy[index];
    raw.xyz = max(0,raw.xyz+delta);
    noisy[index] = raw;
}

// Cooperative tile including a two-pixel border. Share the demodulated
// illumination, not the final colour, so the wood grain survives filtering.
groupshared float4 tileGuide[144];
groupshared float3 tileLight[144];
groupshared float3 tileSignal[144];
groupshared float3 tileAlbedo[144];
groupshared uint tileBase[144];
groupshared float2 tileOffset[144];

uint packUnit(float3 value)
{
    uint3 q = uint3(saturate(value)*1023+.5);
    return q.x | (q.y<<10) | (q.z<<20);
}

float3 unpackUnit(uint bits) { return ((bits >> uint3(0,10,20)) & 1023)/1023.; }

float3 toScreen(float3 colour)
{
    float3 x = max(0,colour*view.exposure);
    return pow(saturate((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14)),1/2.2);
}

// The engine HDR pipeline applies its own tone map, eye adaptation and bloom.
// Offline callers still receive the original display-referred RGBA8 film.
void WriteFilm(uint pixel,float3 radiance)
{
    if (view.flags & 32u)
    {
        uint3 halfRgb=f32tof16(clamp(radiance*view.exposure,0.,65504.));
        uint offset=view.firstRow+2*pixel;
        display[offset]=halfRgb.x | (halfRgb.y<<16);
        display[offset+1]=halfRgb.z | (0x3c00u<<16);
    }
    else display[view.firstRow+pixel]=encodeBase(toScreen(radiance)) | 0xff000000;
}
float luma(float3 rgb) { return dot(rgb, float3(.2126,.7152,.0722)); }

float3 modulation(float3 base)
{
    // Bound the gain for dark, glossy materials.
    return .085 + min(base,.35);
}

float similarity(float4 a, float4 b, float3 base, float3 other, float tolerance, float colourScale)
{
    if (a.w == 0 || b.w == 0) return (a.w==b.w) ? 1 : 0;
    float dz = abs(a.w-b.w)/max(.003,a.w*tolerance);
    float dn = saturate((dot(a.xyz,b.xyz)-.77)*4.35);
    float3 delta = base-other;
    return dn*saturate(1.-dz)/(1.+colourScale*dot(delta,delta));
}

// Repeated jitter samples cover different surfaces at a silhouette. At rest,
// integrate their linear radiance at the same pixel, without sharpening the
// result or spreading its coverage back into neighbouring pixels.
groupshared float tileSpeed2[144];
static const uint mixedHistory = 0x80000000u;

bool resolveAtRest(uint pixel, uint centre, float3 raw)
{
    float4 g = tileGuide[centre];
    float3 base = tileAlbedo[centre];
    float3 mean = 0, peak = 0, localMax = raw;
    float weight = 0, speed2 = 0;
    float2 depths = float2(g.w,-g.w);
    static const int neighbours[8] = {-13,-12,-11,-1,1,11,12,13};
    [unroll] for (uint tap=0; tap<8; ++tap)
    {
        uint i = centre+neighbours[tap];
        float4 other = tileGuide[i];
        float3 colour = tileAlbedo[i];
        float w = similarity(g,other,base,colour,.012,40.);
        float3 signal = tileSignal[i];
        localMax = max(localMax,signal);
        weight += w;
        mean += w*signal;
        peak = max(peak,w*signal);
        depths = min(depths,float2(other.w,-other.w));
        speed2 = max(speed2,tileSpeed2[i]);
    }
    // Animated foregrounds can move even under a fixed camera.
    if (max(speed2,tileSpeed2[centre])>.0025) return false;

    // Limit the strongest neighbour *before* using the mean. Suppressing
    // just the centre splats the same bright path onto the other eight pixels.
    float3 rest = max(mean-peak,0);
    peak = min(peak,1.75*rest+.32);
    mean = (rest+peak)/max(.001,weight);
    float3 limited = min(raw,max(1.5*peak,4.25*mean)+.21);
    float support = saturate((weight-.3)*.6);
    float blend = .57;
    if (view.pass>1)
    {
        // Only the first ray has a surface guide. Preserve mixed pixels
        // near a depth break and reject a neighbour that brings a channel
        // absent at the centre. Coherent interiors still need filtering.
        float3 gap = localMax-raw;
        float agreement = 1.-smoothstep(.08,.23,max(gap.x,max(gap.y,gap.z)));
        blend = .78*agreement*saturate(weight-5.);
        float span = -depths.y-depths.x;
        if (span>.015*g.w) support = 0;
        else limited = min(raw,max(1.2*peak,2.25*mean)+.065);
    }
    float3 sampleValue = lerp(raw,lerp(limited,mean,blend),support);
    uint stride = view.width*view.height;
    uint cur = (view.frame&1)*stride;
    float age = 0;
    if (!(view.flags & 1))
    {
        History old = history[stride-cur+pixel];
        // Reject newly visible surfaces while permitting a jittered sample
        // to alternate between layers still present in this pixel's footprint.
        if (old.depth>=depths.x*.985 && old.depth<=-depths.y*1.015
#ifdef PT_COMPUTE_LIVE
            && all(old.surface==history[cur+pixel].surface)
#endif
            )
        {
            age = min(old.rgbCount.w,previous[0].filter.x);
            // A rare bright path must not linger after its entire local
            // footprint has gone dark. Retain both layers on true edges.
            float3 historyValue = min(old.rgbCount.rgb,1.65*localMax+.12);
            if (age>=4 && abs(g.w-old.depth)<=.005*g.w && weight<2.)
                sampleValue = min(sampleValue,historyValue*6.+.14);
            sampleValue = lerp(sampleValue,historyValue,age/(age+1.));
        }
    }
    History h;
#ifdef PT_COMPUTE_LIVE
    h.surface = history[cur+pixel].surface;
#endif
    h.rgbCount = float4(sampleValue,age+1.);
    h.depth = g.w;
    h.normal = packUnit(.5+.5*g.xyz) | (weight<6. ? mixedHistory : 0u);
    h.coverage = packUnit(sampleValue/(1.+sampleValue));
    h.albedo = tileBase[centre] & 0xffffff;
    history[cur+pixel] = h;
    WriteFilm(pixel,lerp(raw,sampleValue,previous[0].filter.z));
    return true;
}

[numthreads(8,8,1)]
void Resolve(uint3 tid : SV_DispatchThreadID, uint3 group : SV_GroupID, uint lane : SV_GroupIndex)
{
    int2 xy = int2(tid.xy), shape = int2(view.width,view.height);
    if (view.flags & 4)
    {
        for (uint i=lane; i<144; i+=64)
        {
            int2 q = clamp(int2(group.xy)*8 + int2(i%12,i/12)-2,0,shape-1);
            uint id = q.x + q.y*view.width;
            float4 velocity = motion[id];
            if (view.flags & 8)
            {
                float2 v = velocity.xy-float2(q);
                // Axial motion can have zero screen velocity at the centre.
                float distance = guide[id].w;
                float depthMotion = (velocity.z-distance)/max(.001,distance*view.pixelScale);
                tileSpeed2[i] = dot(v,v)+depthMotion*depthMotion;
            }
            uint base = asuint(velocity.w);
            tileGuide[i] = guide[id];
            tileBase[i] = base;
            float4 src = noisy[id];
            float3 albedo = decodeBase(base);
            tileAlbedo[i] = albedo;
            tileSignal[i] = src.rgb;
            tileLight[i] = src.rgb / modulation(albedo);
            tileOffset[i] = float2(uint(src.w) & 255, uint(src.w) >> 8)/255. - .5;
        }
        // Includes inactive lanes in partially covered groups.
        GroupMemoryBarrierWithGroupSync();
    }
    if (tid.x>=view.width || tid.y>=view.height) return;
    uint pixel = tid.x + view.width*tid.y;
    float3 colour = noisy[pixel].rgb;
    if (view.flags & 4)
    {
        uint centre = 26 + (lane & 7) + 12*(lane >> 3);
        if (view.flags & 8)
        {
            if (resolveAtRest(pixel,centre,colour)) return;
        }
        float4 g = tileGuide[centre], mv = motion[pixel];
        uint code = tileBase[centre];
        float3 base = tileAlbedo[centre], factor = modulation(base);
        float velocity = length(mv.xy-float2(xy));
        float moving = saturate(velocity*.75);
        float contrast = moving*(1.-smoothstep(.17,.35,max(base.x,max(base.y,base.z))));
        // At grazing angles adjacent primary rays can hit the same plane
        // several percent apart in depth. Limit the expansion near silhouettes.
        float2 uv = (float2(xy)+.5-.5*float2(shape))*view.pixelScale;
        float3 dir = normalize(view.forward + view.right*uv.x - view.up*uv.y);
        float slope = min(.048,view.pixelScale/max(.01,abs(dot(g.xyz,dir))));
        float3 avg = 0, mean = 0, m2 = 0;
        float total = 0;
        float3 peak = 0;
        float4 coverage = 0;
        float3 nearMax = 0;
        float mass = 0;
        bool mixed = false;
        float2 layers = float2(g.w,-g.w);
        float nearest = g.w>0 ? g.w : 1.e20;
        int2 foreground = 0;
        [unroll] for (int y=-2; y<=2; ++y)
        [unroll] for (int x=-2; x<=2; ++x)
        {
            uint id = centre + x + 12*y;
            float3 other = tileAlbedo[id];
            float w = similarity(g,tileGuide[id],base,other,.012+3*slope,28.) / (1.+.48*(x*x+y*y));
            float3 s = tileLight[id];
            avg += w*s;
            // Clip history using the distribution of the original signal.
            // Measuring only illumination would reject thin texture details.
            float3 signal = tileSignal[id];
            mean += w*signal;
            peak = max(peak,w*signal);
            // Keep subpixel coverage out of the radiance history. Only
            // adjacent samples from another depth layer can cross a silhouette.
            if (abs(x)<=1 && abs(y)<=1)
            {
                nearMax = max(nearMax,signal);
                float2 d = float2(x,y)+tileOffset[id];
                float c = exp2(-5.8*dot(d,d));
                // Thin cutouts and adjacent materials often share depth.
                // Their coverage changes with primary jitter even if depth
                // is stable. A small tag is only a hint for the AA filter.
                mixed = mixed || ((code^tileBase[id])>>24)!=0 ||
                        (g.w>0 && dot(g.xyz,tileGuide[id].xyz)<.72);
                float depth = tileGuide[id].w;
                if (depth>0 && depth<nearest)
                {
                    nearest = depth;
                    foreground = int2(x,y);
                }
                layers = min(layers,float2(depth,-depth));
                float gap = abs(tileGuide[id].w-g.w);
                float layer = saturate((gap/max(.01,g.w)-.014-2*slope)*42);
                coverage += float4(signal,1)*(c*layer);
                mass += c;
            }
            m2 += w*signal*signal;
            total += w;
        }
        // A bright neighbour should not turn into a five-pixel blotch.
        // Bound the most influential tap against the remaining support,
        // separately per channel. Preserve isolated geometry and highlights
        // supported by several paths. No second gather of the tile.
        if (total>3.)
        {
            float3 rest = max(mean-peak,0);
            float3 excess = max(0,peak-lerp(.62,.52,contrast)*rest-.018);
            float3 scale = 1.-excess/max(.0001,mean);
            avg *= scale;
            mean -= excess;
            // w <= 1, so removing the squared weighted peak is conservative.
            // Leaving a large second moment would re-admit the rejected tap.
            m2 = min(m2*scale*scale,max(0,m2-excess*(2.*peak-excess)));
        }
        avg /= max(total,.001);
        mean /= max(total,.001);
        float3 sigma = sqrt(max(0,m2/max(total,.001)-mean*mean));
        avg = total < .5 ? colour : lerp(avg*factor,mean,.16);
        float3 clean = min(colour,avg+1.65*sigma+.01);
        uint stride = view.width*view.height;
        uint cur = (view.frame&1)*stride;
        float4 old = 0;
        float weight = 0;
        float4 edgeHistory = 0;
        const bool edge = mixed || coverage.w>.001;
        // At a silhouette the foreground carries the boundary. A background
        // sample reprojected at the sky velocity would leave a trailing halo.
        float2 reprojection = mv.xy;
        if (edge && (g.w==0 || nearest<g.w*.975))
        {
            int2 p = clamp(xy+foreground,0,shape-1);
            reprojection = motion[p.x+p.y*view.width].xy+float2(xy-p);
        }
        float motionWeight = saturate(length(reprojection-float2(xy))*1.5);
        // A short highlight shoulder applies to moving coverage only. Keep
        // the static average and the independent surface lighting linear.
        float shoulder = .18*motionWeight;
        if (!(view.flags & 1) && all(reprojection>=-0.5) && all(reprojection<float2(shape)-.5))
        {
            int2 p = int2(floor(reprojection));
            float2 f = frac(reprojection);
            [unroll] for (uint j=0; j<4; ++j)
            {
                int2 offset = int2(j&1,j>>1), q = p+offset;
                if (any(q<0) || any(q>=shape)) continue;
                History h = history[stride-cur + q.x + q.y*view.width];
#ifdef PT_COMPUTE_LIVE
                if (any(h.surface!=history[cur+pixel].surface)) continue;
#endif
                float3 oldBase = decodeBase(h.albedo);
                float4 oldGuide = float4(unpackUnit(h.normal)*2-1,h.depth);
                float tap = (offset.x ? f.x : 1-f.x) * (offset.y ? f.y : 1-f.y);
                float w = similarity(float4(g.xyz,mv.z),oldGuide,base,oldBase,(.006+1.65*slope)*(historyDepthTolerance()/.035),32.) * tap;
                if (edge && h.depth>=layers.x*.985 && h.depth<=-layers.y*1.015)
                {
                    float3 c = unpackUnit(h.coverage);
                    edgeHistory += float4(c/max(1.-(1.-shoulder)*c,.001),1.)*tap;
                }
                float3 ratio = clamp(factor/modulation(oldBase),.65,1.6);
                float dark = 1.-smoothstep(.18,.35,max(oldBase.x,max(oldBase.y,oldBase.z)));
                h.rgbCount.rgb *= lerp(1.,ratio,previous[0].filter.w*contrast*dark);
                // A stationary pixel may include background coverage. Keep
                // that estimate in the edge channel when motion resumes.
                if (h.normal & mixedHistory) w = 0;
                old += h.rgbCount * w;
                weight += w;
            }
        }
        float age = 0;
        if (weight > .014 && all(abs(reprojection-mv.xy)<.5))
        {
            old /= weight;
            float3 band = 1.9*sigma + .025 + .08*avg;
            old.rgb = clamp(old.rgb,avg-band,avg+band);
            age = min(old.w,lerp(previous[0].filter.x,previous[0].filter.y,saturate(velocity*.7)));
        }
        float3 result = lerp(lerp(avg,clean,.12+.32*saturate(age/14.)),old.rgb,age/(1+age));
        History h;
#ifdef PT_COMPUTE_LIVE
        h.surface = history[cur+pixel].surface;
#endif
        h.rgbCount = float4(result,age+1);
        h.normal = packUnit(.5+.5*g.xyz);
        h.depth = g.w;
        if (edge)
        {
            // Only integrate coverage along a visible boundary. Never feed a
            // mixed foreground/background colour back into the lighting fit.
            // Multiple rays already integrate some subpixel coverage. Keep
            // their temporal history but reduce cross-boundary colour mixing.
            float blend = min(.36,coverage.w/max(.01,mass)) * lerp(.7,1.,motionWeight) / view.pass;
            float3 bounded = result/(1.+shoulder*result);
            float3 other = coverage.rgb/max(coverage.w+shoulder*coverage.rgb,.0001);
            bounded = lerp(bounded,other,blend);
            // A tap can carry a bright background sample even when its
            // depth now matches the foreground. Only keep historical energy
            // supported by the current 3x3 footprint as the boundary moves.
            float trust = lerp(.94,.64,motionWeight);
            trust *= saturate(lerp(previous[0].filter.x,previous[0].filter.y,saturate(velocity*.7))*.2);
            float3 limit = max(nearMax/(1.+shoulder*nearMax),bounded)+.02;
            float3 excess = max(0.,edgeHistory.rgb-limit*edgeHistory.w);
            bounded += (edgeHistory.rgb-excess*motionWeight-bounded*edgeHistory.w)*trust;
            result = bounded/max(1.-shoulder*bounded,.001);
        }
        h.coverage = packUnit(result/(1.+max(result,0)));
        colour = lerp(colour,result,previous[0].filter.z);
        h.albedo = (code & 0xffffff) | (uint(luma(toScreen(colour))*255.+.5)<<24);
        history[cur+pixel] = h;
    }
    WriteFilm(pixel,colour);
}

// Read neighbours from the immutable luminance plane, never another lane's
// output. The correction stays out of both histories. No extra image or copy.
groupshared float tileLuma[144];

[numthreads(8,8,1)]
void Detail(uint3 tid:SV_DispatchThreadID, uint3 group:SV_GroupID, uint lane:SV_GroupIndex)
{
    int2 shape = int2(view.width,view.height);
    uint cur = (view.frame&1)*view.width*view.height;
    for (uint i=lane;i<144;i+=64)
    {
        int2 q = clamp(int2(group.xy)*8+int2(i%12,i/12)-2,0,shape-1);
        tileLuma[i] = (history[cur+q.x+q.y*view.width].albedo>>24)/255.;
    }
    GroupMemoryBarrierWithGroupSync();
    if (any(tid.xy>=uint2(shape))) return;
    uint centre = 26+(lane&7)+12*(lane>>3);
    float y = tileLuma[centre];
    // Estimate the edge normal from the inner ring. Smooth local extrema
    // along the tangent only, and sharpen across a wider, coherent step.
    float4 a = float4(tileLuma[centre-12],tileLuma[centre-1],tileLuma[centre+1],tileLuma[centre+12]);
    float4 b = float4(tileLuma[centre-13],tileLuma[centre-11],tileLuma[centre+11],tileLuma[centre+13]);
    float4 outer = float4(tileLuma[centre-24],tileLuma[centre-2],tileLuma[centre+2],tileLuma[centre+24]);
    float4 lo = min(a,b), hi = max(a,b);
    float lower = min(min(lo.x,lo.y),min(lo.z,lo.w));
    float upper = max(max(hi.x,hi.y),max(hi.z,hi.w));
    float2 grad = abs(2.*(a.zw-a.yx) + b.yz + b.ww - b.xx - b.zy);
    float edge = smoothstep(.12,.93,max(grad.x,grad.y));
    float2 axis = grad.x>grad.y ? a.xw : a.yz;
    float spike = clamp(y,min(axis.x,axis.y),max(axis.x,axis.y))-y;
    float avg = dot(outer+a,.125);
    float strength = saturate(previous[0].filter.w)*previous[0].filter.z;
    float change = clamp(1.12*(y-avg),max(-.125,min(0.,lower-y)),min(.085,max(0.,upper-y)));
    change = edge*(change+.58*clamp(spike,-.16,.16));
    uint pixel=tid.x+tid.y*view.width;
    float gain=1.+strength*clamp(change/max(.06,y),-.6,.6);
    if (view.flags & 32u)
    {
        uint id=view.firstRow+2*pixel;
        uint a=display[id], b=display[id+1];
        float3 rgb=f16tof32(uint3(a&65535,a>>16,b&65535));
        uint3 halfRgb=f32tof16(clamp(rgb*gain,0.,65504.));
        display[id]=halfRgb.x | (halfRgb.y<<16);
        display[id+1]=halfRgb.z | (0x3c00u<<16);
    }
    else
    {
        uint id=view.firstRow+pixel;
        float3 rgb=decodeBase(display[id]);
        display[id]=encodeBase(rgb*gain) | 0xff000000;
    }
}
