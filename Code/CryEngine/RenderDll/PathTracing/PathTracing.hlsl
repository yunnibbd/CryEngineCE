// DXR 1.1 and VK_KHR_ray_query share the same integrator and GpuScene.h layout.
struct Vertex { float3 position, normal; float2 uv; };
#include "CharacterMaterialTypes.hlsli"
struct Material
{
    float3 base; float roughness;
    float3 emission; float metal;
    float specular, opacity, cutoff; uint surface;
    uint offset, width, height, linearColour;
    PT_CHARACTER_MATERIAL_FIELDS
};
struct Light { float3 centre, radiance; float radius, range; };

// Match the engine light volume's squared fade over its last 20 percent.
float lightRangeWeight(Light light,float distanceSquared)
{
    if (light.range<=0) return 1;
    if (distanceSquared>=light.range*light.range) return 0;
    float fade=saturate((light.range-sqrt(distanceSquared))*5./light.range);
    return fade*fade;
}
struct ViewData
{
    float3 eye; float pixelScale;
    float3 forward; uint width;
    float3 right; uint height;
    float3 up; uint pass;
    float3 sky; uint bounces;
    uint lightCount, seed; float exposure; uint firstRow;
#ifdef PT_LIVE
    uint frame, flags, dynamicBase, dynamicCount;
    float sunGain, sunRadius, localGain, indirectGain;
#else
    uint opticalShadows, reserved0, reserved1, reserved2;
#endif
};
#if defined(__spirv__) && !defined(PT_COMPUTE_LIVE)
[[vk::push_constant]]
#endif
#ifdef PT_COMPUTE_LIVE
cbuffer SoftwareFrame : register(b0)
{
    ViewData view;
    uint traceOptions, firstNode, nodeCount, firstLine;
    uint4 dirtyMask;
};
#else
ConstantBuffer<ViewData> view : register(b0);
#endif
#ifdef PT_LIVE
// Matches LiveSession::Prepare. Specialization removes unused ray queries
// and the nested sample/light loops in the common single-sun preview.
#ifdef PT_DXR_LIVE
static const uint traceOptions = (view.flags >> 8) & 255u;
#elif !defined(PT_COMPUTE_LIVE)
[[vk::constant_id(0)]] const uint traceOptions = 0;
#endif
static const bool simpleMaps = (traceOptions & 1) != 0;
static const bool opaqueOnly = (traceOptions & 2) != 0;
static const bool singleSample = (traceOptions & 4) != 0;
static const bool singleLight = (traceOptions & 8) != 0;
static const bool opticalShadows = (traceOptions & 128) != 0;
#ifdef PT_COMPUTE_LIVE
RWStructuredBuffer<Vertex> skinVertices : register(u0);
StructuredBuffer<Vertex> vertices : register(t10);
StructuredBuffer<uint4> faces : register(t1);
StructuredBuffer<Material> materials : register(t2);
StructuredBuffer<uint> texels : register(t3);
StructuredBuffer<Light> lights : register(t4);
#elif defined(PT_DXR_LIVE)
RaytracingAccelerationStructure scene : register(t0);
RWStructuredBuffer<Vertex> vertices : register(u0);
StructuredBuffer<uint4> faces : register(t1);
StructuredBuffer<Material> materials : register(t2);
StructuredBuffer<uint> texels : register(t3);
StructuredBuffer<Light> lights : register(t4);
#else
[[vk::binding(0)]] RaytracingAccelerationStructure scene;
[[vk::binding(1)]] RWStructuredBuffer<Vertex> vertices;
[[vk::binding(2)]] StructuredBuffer<uint4> faces;
[[vk::binding(3)]] StructuredBuffer<Material> materials;
[[vk::binding(4)]] StructuredBuffer<uint> texels;
[[vk::binding(5)]] StructuredBuffer<Light> lights;
#endif
struct HitGuide
{
    float3 normal, albedo, position; float distance; uint surfaceTag;
    uint4 reservoir;
    uint material;
    float roughness, metal;
    float3 specularColor;
#ifdef PT_COMPUTE_LIVE
    uint primaryVertex;
#endif
    float3 direct, fresh;
    float reflectedDistance;
    bool glossy;
    float3 geometric, secondPoint, secondNormal;
    uint secondFace;
    bool pathValid;
};
struct CameraData
{
    float3 eye; float scale;
    float3 forward; uint width;
    float3 right; uint height;
    float3 up; uint pass;
    float4 filter; // still history, moving history, denoise blend, texture detail
};
#ifdef PT_COMPUTE_LIVE
StructuredBuffer<CameraData> previous : register(t5);
RWStructuredBuffer<uint4> liveHistory : register(u1);
#elif defined(PT_DXR_LIVE)
StructuredBuffer<CameraData> previous : register(t5);
RWStructuredBuffer<uint4> liveHistory : register(u1);
#else
[[vk::binding(8)]] StructuredBuffer<CameraData> previous;
// Vertex history followed by optional ping-pong light reservoirs. Integer
// stamps must survive denormal flushing, including very early frame IDs.
[[vk::binding(9)]] RWStructuredBuffer<uint4> liveHistory;
#endif
#else
RaytracingAccelerationStructure scene : register(t0);
StructuredBuffer<Vertex> vertices : register(t1);
StructuredBuffer<uint4> faces : register(t2);
StructuredBuffer<Material> materials : register(t3);
StructuredBuffer<uint> texels : register(t4);
StructuredBuffer<Light> lights : register(t5);
RWStructuredBuffer<float4> sum : register(u0);
RWStructuredBuffer<uint> film : register(u1);
#endif

float random(inout uint state)
{
    state = state * 747796405u + 2891336453u;
    uint value = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (((value >> 22u) ^ value) >> 8) * (1.0 / 16777216.0);
}

float3 hemisphere(float3 n, inout uint state)
{
    float r = sqrt(random(state));
    float phi = random(state) * 6.2831853;
    float3 t = normalize(cross(n, abs(n.z) < .99 ? float3(0,0,1) : float3(1,0,0)));
    return t * (r * cos(phi)) + cross(n,t) * (r * sin(phi)) + n * sqrt(1 - r*r);
}

float4 sampleMapUV(float2 st, Material m)
{
    if (m.width == 0)
        return 1;
    // Match the CPU's wrapped bilinear filter in linear space, including
    // opacity. Point sampling here changes the visibility of cutout hits.
    uint2 size = uint2(m.width, m.height);
    float2 p = frac(st)*size - .5;
    uint2 base = uint2(int2(floor(p)) + int2(size));
    float2 f = frac(p);
    float4 result = 0;
    [unroll] for (uint k = 0; k < 4; ++k)
    {
        uint2 q = base + uint2(k & 1, k >> 1);
#ifdef PT_LIVE
        uint2 xy = simpleMaps ? (q & (size-1)) : q % size;
#else
        uint2 xy = q % size;
#endif
        uint bits = texels[m.offset + xy.x + xy.y * m.width];
        float4 c = float4((bits >> uint4(0,8,16,24)) & 255) / 255.0;
#ifdef PT_LIVE
        if (!simpleMaps && m.linearColour == 0)
#else
        if (m.linearColour == 0)
#endif
            c.rgb = pow(c.rgb, 2.2);
        result += c * ((k & 1) ? f.x : 1-f.x) * ((k & 2) ? f.y : 1-f.y);
    }
    return result;
}
float4 sampleMap(uint4 face,float2 uv,Material m)
{
    float2 a=vertices[face.x].uv;
    return sampleMapUV(a+uv.x*(vertices[face.y].uv-a)+uv.y*(vertices[face.z].uv-a),m);
}

#include "CharacterMaterial.hlsli"

#ifdef PT_LIVE
// Bilinear alpha at a candidate hit without fetching or decoding RGB.
float opacityAt(uint4 face, float2 uv, Material m)
{
    if (!m.width) return 1;
    float2 a = vertices[face.x].uv;
    float2 st = a + uv.x*(vertices[face.y].uv-a) + uv.y*(vertices[face.z].uv-a);
    uint2 size = uint2(m.width,m.height);
    float2 p = frac(st)*size - .5;
    uint2 lo = uint2(int2(floor(p))+int2(size));
    lo = simpleMaps ? lo & (size-1) : lo-uint2(lo>=size)*size;
    uint2 hi = lo+1;
    hi = simpleMaps ? hi & (size-1) : hi-uint2(hi==size)*size;
    float2 f = frac(p);
    uint2 row = m.offset + uint2(lo.y,hi.y)*m.width;
    float2 top = uint2(texels[row.x+lo.x],texels[row.x+hi.x]) >> 24;
    float2 bottom = uint2(texels[row.y+lo.x],texels[row.y+hi.x]) >> 24;
    float2 alpha = lerp(top,bottom,f.y);
    return lerp(alpha.x,alpha.y,f.x)/255.;
}

// All live BLAS are triangles. Visibility rays do not need the closest
// primitive, interpolated UVs or committed hit distance. Keep the radiance
// mask for GI connections (including transmissive interfaces).
bool acceptCutout(uint faceId, float2 bary, inout uint state)
{
    uint4 f = faces[faceId];
    Material m = materials[f.w];
    float alpha = m.opacity;
    if (m.cutoff>0 || m.surface==4 || alpha<.999)
        alpha *= opacityAt(f,bary,m);
    if (alpha < m.cutoff*.5) return false;
    if (alpha < .998) return random(state)<=alpha;
    return true;
}

#ifdef PT_COMPUTE_LIVE
#include "SoftwareTraversal.hlsli"
#else
bool blocked(float3 origin, float3 direction, float limit, uint mask, inout uint state)
{
    if (limit<=.000065) return false;
    RayDesc ray = {origin,.000065,direction,limit};
    if (opaqueOnly)
    {
        RayQuery<RAY_FLAG_FORCE_OPAQUE | RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> solid;
        solid.TraceRayInline(scene,RAY_FLAG_NONE,mask,ray);
        solid.Proceed();
        return solid.CommittedStatus()==COMMITTED_TRIANGLE_HIT;
    }
    RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH> q;
    q.TraceRayInline(scene,RAY_FLAG_NONE,mask,ray);
    while (q.Proceed())
    {
        if (acceptCutout(q.CandidateInstanceID()+q.CandidatePrimitiveIndex(),
                         q.CandidateTriangleBarycentrics(),state))
        {
            q.CommitNonOpaqueTriangleHit();
            return true;
        }
    }
    return q.CommittedStatus()==COMMITTED_TRIANGLE_HIT;
}
#endif
#endif

#ifndef PT_COMPUTE_LIVE
bool intersect(float3 origin, float3 dir, float limit, bool shadow, inout uint state,
               out uint index, out float2 bary, out float t)
{
    RayDesc ray = {origin, .000065, dir, limit};
#ifdef PT_LIVE
    // A transmissive instance is visible to radiance rays, but never shadows.
    // When there are no cutouts the hardware completes the whole traversal.
    const uint mask = 3u;
    if (opaqueOnly)
    {
        RayQuery<RAY_FLAG_FORCE_OPAQUE> opaque;
        opaque.TraceRayInline(scene,RAY_FLAG_NONE,mask,ray);
        opaque.Proceed();
        index = 0; bary = 0; t = 0;
        if (opaque.CommittedStatus()!=COMMITTED_TRIANGLE_HIT) return false;
        index = opaque.CommittedPrimitiveIndex()+opaque.CommittedInstanceID();
        bary = opaque.CommittedTriangleBarycentrics();
        t = opaque.CommittedRayT();
        return true;
    }
    RayQuery<RAY_FLAG_NONE> query;
    query.TraceRayInline(scene,RAY_FLAG_NONE,mask,ray);
#else
    const uint mask = 255;
    RayQuery<RAY_FLAG_NONE> query;
    query.TraceRayInline(scene, shadow ? RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH : RAY_FLAG_NONE, mask, ray);
#endif
    while (query.Proceed())
    {
        if (query.CandidateType() == CANDIDATE_NON_OPAQUE_TRIANGLE)
        {
            uint candidate = query.CandidatePrimitiveIndex();
#ifdef PT_LIVE
            candidate += query.CandidateInstanceID();
            if (!acceptCutout(candidate,query.CandidateTriangleBarycentrics(),state)) continue;
#else
            uint4 f = faces[candidate];
            Material m = materials[f.w];
            if (shadow && m.surface == 3)
                continue;
            float alpha = m.opacity;
            if (m.cutoff > 0 || m.surface == 4 || alpha < .999)
                alpha *= sampleMap(f, query.CandidateTriangleBarycentrics(), m).a;
            if (m.surface != 3)
            {
                if (alpha < m.cutoff * .5) continue;
                if (alpha < .998)
                    if (random(state) > alpha) continue;
            }
#endif
            query.CommitNonOpaqueTriangleHit();
        }
    }
    index = 0; bary = 0; t = 0;
    if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
        return false;
    index = query.CommittedPrimitiveIndex();
#ifdef PT_LIVE
    index += query.CommittedInstanceID();
#endif
    bary = query.CommittedTriangleBarycentrics();
    t = query.CommittedRayT();
    return true;
}
#endif

#ifdef PT_LIVE
#include "LiveSampling.hlsli"
#include "LiveGI.hlsli"

float3 previousDelta(uint vertex, float3 current)
{
    uint4 old = liveHistory[vertex-view.dynamicBase];
    return old.w==view.frame ? asfloat(old.xyz)-current : 0;
}
#endif

float3 characterPosition(Vertex vertex) { return vertex.position; }
bool characterSurfaceHit(float3 origin,float3 direction,float limit,uint lane,inout uint state,out SkinHit hit)
{
    return intersect(origin,direction,limit,false,state,hit.face,hit.uv,hit.distance);
}
float3 characterVisibility(float3 origin,float3 direction,float limit,uint lane,inout uint state)
{
    // Ordered intersections accumulate thin-walled extinction. Ordinary
    // scenes retain the inexpensive legacy any-hit visibility traversal.
    float3 visibility=1.;
#ifdef PT_LIVE
    if (!opticalShadows) visibility=blocked(origin,direction,limit,1u,state)?0.:1.;
#else
    if (!view.opticalShadows)
    {
        uint ignored;float2 uv;float distance;
        visibility=intersect(origin,direction,limit,true,state,ignored,uv,distance)?0.:1.;
    }
#endif
    else
    {
        bool finished=false;
        [loop] for (uint layer=0;layer<24;++layer)
        {
            uint id;float2 bary;float distance;
            if (limit<=.000065) { finished=true;break; }
            if (!intersect(origin,direction,limit,false,state,id,bary,distance)) { finished=true;break; }
            uint4 f=faces[id];
            Material m=materials[f.w];
            if (m.surface!=3 || m.opticsEnabled)
            {
                if (!m.opticsEnabled || !(ctIsInterface(m.model) || ctIsTextile(m.model))) { visibility=0.;finished=true;break; }
                Vertex a=vertices[f.x],b=vertices[f.y],c=vertices[f.z];
                float3 geom=characterUnit(cross(b.position-a.position,c.position-a.position),float3(0,0,1));
                float2 st=a.uv+bary.x*(b.uv-a.uv)+bary.y*(c.uv-a.uv);
                if (m.characterMaps[7].width) m.transmission*=characterChannel(st,m.characterMaps[7]);
                float3 tint=min(.98,m.base*sampleMapUV(st,m).rgb);
                visibility*=ctShadowTransmission(characterTransport(m,tint,m.specular.xxx,0.),dot(geom,direction));
                if (ctPeak(visibility)<1.e-5) { visibility=0.;finished=true;break; }
            }
            float advance=distance+.00013;
            origin+=direction*advance;limit-=advance;
        }
        if (!finished) visibility=0.;
    }
    return visibility;
}
#include "SkinLighting.hlsli"

float3 shade(float3 origin, float3 d, inout uint state
#ifdef PT_LIVE
    , out HitGuide guide, uint2 pixel, uint sampleIndex, float2 jitter
#ifdef PT_NRD
    , float primarySelector = 0
#endif
#endif
)
{
#ifdef PT_LIVE
    float3 cameraRay = d;
    guide = (HitGuide)0;
    guide.position = d;
#endif
    float3 L = 0, throughput = 1;
    float mediumIor=1.;
    for (uint bounce = 0; bounce < view.bounces; ++bounce)
    {
        uint id; float2 uv; float t;
        if (!intersect(origin, d, 1.e6, false, state, id, uv, t))
        {
#ifdef PT_LIVE
            if (bounce == 1)
            {
                guide.reflectedDistance = 60000.;
                guide.secondPoint = d;
                guide.secondNormal = -d;
                guide.secondFace = GI_ENV;
                guide.pathValid = true;
            }
#endif
            L += throughput * view.sky * (.8 + .2 * d.z);
            break;
        }
        uint4 f = faces[id];
        Material m = materials[f.w];
        float3 base = min(.98, m.base * sampleMap(f, uv, m).rgb);
        Vertex a = vertices[f.x], b = vertices[f.y], c = vertices[f.z];
        float3 g = normalize(cross(b.position-a.position, c.position-a.position));
        bool front = dot(g,d) < 0;
        g = front ? g : -g;
        float3 n = a.normal * (1-uv.x-uv.y) + b.normal * uv.x + c.normal * uv.y;
        n = dot(n,n) > 1.e-8 ? normalize(n) : g;
        if (dot(n,g) < 0) n = -n;
        if (dot(n,d) > -.005) n = g;
        float3 smoothNormal=n;
        float3 specularColor=m.specular.xxx,strand=float3(0,0,1),coatNormal=n;
        float2 st=a.uv+uv.x*(b.uv-a.uv)+uv.y*(c.uv-a.uv);
        float2 originalST=st;
        if (m.opticsEnabled)
        {
            characterMaterial(m,st,b.position-a.position,c.position-a.position,b.uv-a.uv,c.uv-a.uv,g,d,n,strand,specularColor,coatNormal);
            if (any(st!=originalST)) base=min(.98,m.base*sampleMapUV(st,m).rgb);
        }
        bool advanced=m.opticsEnabled && ctUsesBsdf(m.model);
        bool opticalInterface=m.opticsEnabled && ctIsInterface(m.model);
        float fiberOffset=0.;
        if (advanced && ctIsHair(m.model)) fiberOffset=2*(m.strandRibbon?frac(st.x):random(state))-1.;
        CTMaterial optics=characterTransport(m,base,specularColor,fiberOffset);
        if (advanced && ctIsEye(m.model) && mediumIor>1.01) optics.coatWeight=0.;
        CTFrame opticalFrame=ctFrame(n,strand,coatNormal,-d);
        bool backlit=advanced && ctBacklights(optics);
        float3 p = origin + d * t;
#ifdef PT_LIVE
        if (bounce == 1)
        {
            guide.reflectedDistance = t;
            guide.secondPoint = p;
            guide.secondNormal = g;
            guide.secondFace = id;
            // Rough surfaces can reconnect a radiance suffix. Leave sharp
            // mirrors and transmission on their directly sampled path.
            guide.pathValid = !m.opticsEnabled && m.surface!=3 && (m.metal<.5 || m.roughness>=.3);
        }
        if (bounce == 0)
        {
            guide.material = f.w;
            guide.roughness = opticalInterface?m.coatRoughness:
                (advanced && ctIsHair(m.model)?sqrt(max(.001,m.roughness*m.azimuthRoughness)):m.roughness);
            guide.metal = m.metal;
            guide.specularColor = specularColor;
#ifdef PT_COMPUTE_LIVE
            guide.primaryVertex = f.x;
#endif
            guide.geometric = g;
            guide.surfaceTag = 1+(f.w&63);
            guide.normal = n;
            guide.albedo = base;
            guide.distance = t;
            guide.position = p;
            if (reuseLights) guide.reservoir.y = asuint(t*dot(d,view.forward));
            if ((view.flags & 2) && f.x >= view.dynamicBase)
            {
                // All three corners need independent stamps when only part
                // of the bind stream was posed. Add displacement to the hit
                // to avoid false motion on stationary triangles.
                guide.position += previousDelta(f.x,a.position)*(1-uv.x-uv.y)
                                + previousDelta(f.y,b.position)*uv.x
                                + previousDelta(f.z,c.position)*uv.y;
            }
        }
#endif
        L += throughput * m.emission;
        float3 f0 = lerp(specularColor, base, m.metal);
        float a2 = pow(max(.07, m.roughness), 4);
        float nv = max(.0001, -dot(n,d));
        bool skin=m.opticsEnabled && m.surface==1;
        float skinViewCos=max(.0001,-dot(smoothNormal,d));
        SkinSurfaceSample skinSample=(SkinSurfaceSample)0;
        if (skin) skinSample=sampleSkinSurface(m,f.w,p,g,n,smoothNormal,front,0,state);
        uint trials = bounce == 0 ? view.lightCount : min(view.lightCount, 1u);
#ifdef PT_LIVE
        if (singleLight) trials = 1;
#endif
        for (uint i = 0; i < trials; ++i)
        {
            uint lightIndex = i;
            if (bounce != 0) lightIndex = min(uint(random(state)*view.lightCount), view.lightCount-1);
#ifdef PT_LIVE
            float inversePdf = bounce ? float(view.lightCount) : 1.;
            if (reuseLights && view.lightCount>1 && bounce!=0)
            {
                float backlighting = backlit ? (ctIsHair(m.model)?1.:saturate(m.transmission)) :
                    (m.opticsEnabled && m.surface==1 ? saturate(m.transmission) : 0.);
                // Power/cosine importance works well for diffuse illumination.
                // A narrow reflective lobe or transmission needs additional
                // proposal support for emitters in directions it can miss.
                float glossy = saturate((1-m.roughness)*max(m.metal,m.specular));
                float uniformMix = .5*max(glossy,backlighting);
                inversePdf = selectEmitter(p,n,backlighting,uniformMix,pixel,jitter,bounce==1 && sampleIndex==0,guide,state,lightIndex);
            }
            // Preserve the RNG advance for indirect paths.
            if (singleLight) lightIndex = 0;
#endif
            Light light = lights[lightIndex];
#ifdef PT_LIVE
            light.radiance *= lightIndex==0 ? view.sunGain : view.localGain;
            if (!lightIndex) light.radius *= view.sunRadius;
            if (!any(light.radiance)) continue;
#endif
            float3 delta = light.centre - p;
            float centreDistanceSquared=dot(delta,delta);
            if (centreDistanceSquared < .00001) continue;
            float rangeWeight=lightRangeWeight(light,centreDistanceSquared);
            if (rangeWeight==0 && !skin) continue;
            if (!skin) light.radiance*=rangeWeight;
#ifdef PT_LIVE
            float2 diskUV;
            diskUV.x = random(state);
            diskUV.y = random(state);
            // Every point of the emitter disk lies below the surface in
            // this case. Preserve the two RNG advances even when no sample
            // can contribute. Allow a margin for normalized-vector precision.
            if (!(skin || backlit) && dot(n,delta) < -abs(light.radius)*1.001-.0001*max(1.,sqrt(centreDistanceSquared))) continue;
            if (!bounce) diskUV = emitterSample(pixel,sampleIndex,lightIndex);
            float3 axis = normalize(delta);
            float3 tangent = normalize(cross(axis,abs(axis.z)<.99 ? float3(0,0,1) : float3(1,0,0)));
            float phi = diskUV.y*6.2831853;
            float3 disk = sqrt(diskUV.x)*(tangent*cos(phi)+cross(axis,tangent)*sin(phi));
#else
            float3 axis = normalize(delta);
            float3 disk = hemisphere(axis,state);
#endif
            delta += (disk - axis * dot(axis,disk)) * light.radius;
            float dist = length(delta);
            if (dist < .001) continue;
            float3 l = delta / dist;
            if (skin)
            {
                float3 value=skinLighting(m,f.w,base,f0,p,g,n,-d,skinViewCos,front,skinSample,light,p+delta,0,state);
                float3 contribution=throughput*value*(bounce?float(view.lightCount):1.);
#ifdef PT_LIVE
                if (reuseLights && view.lightCount>1 && bounce!=0) contribution*=inversePdf/view.lightCount;
#endif
                L+=min(contribution,bounce==0?3.5:.76);
                continue;
            }
            float nl = saturate(dot(n,l));
            if (nl == 0 && !backlit) continue;
            float side=backlit && dot(g,l)<0.?-1.:1.;
            float3 visibility=characterVisibility(p+g*(.00013*side),l,dist-.00013,0,state);
            if (!any(visibility)) continue;
            float3 h = normalize(l-d);
            float nh = saturate(dot(n,h));
            float denom = nh*nh*(a2-1)+1;
            float D = a2 / (3.14159265*denom*denom);
            float V = .5 / max(.00001, nl*sqrt(nv*nv*(1-a2)+a2) + nv*sqrt(nl*nl*(1-a2)+a2));
            float3 F = lerp(f0, 1, pow(1-saturate(dot(l,h)),5));
            float3 diffuse = m.surface == 3 ? 0 : (1-F)*(1-m.metal)*base/3.14159265;
            float3 brdf = diffuse + F*D*V;
            float gain = (bounce == 0 ? 1.0 : float(view.lightCount))/(dist*dist + .35*light.radius*light.radius);
            float3 response=brdf*nl;
            if (advanced) response=ctEvaluate(optics,opticalFrame,l).value;
            else if (opticalInterface)
                response=ctInterfaceReflection(optics,ctFrame(coatNormal,strand,coatNormal,-d),l,front,mediumIor);
            else if (m.opticsEnabled) response=characterDirect(n,-d,l,base,m,strand,specularColor);
            float3 contribution = throughput * response * light.radiance * gain * visibility;
#ifdef PT_LIVE
            // W substitutes for the uniform inverse PDF. Apply the existing
            // sample radiance limit after that substitution; an emitter with
            // low proposal probability must not bypass the indirect limit.
            if (reuseLights && view.lightCount>1 && bounce!=0) contribution *= inversePdf/view.lightCount;
#endif
            L += min(contribution,bounce==0 ? 3.5 : .76);
        }
#ifdef PT_LIVE
        if (!bounce) guide.direct = L;
        // No path can consume a new direction after the last bounce. With
        // several samples the next sample still depends on the RNG state.
        if (singleSample && bounce+1 == view.bounces) break;
#endif
        if (opticalInterface)
        {
            float pick=random(state),u=random(state),v=random(state);
            CTInterface ray=ctSampleInterface(optics,ctFrame(coatNormal,strand,coatNormal,-d),front,mediumIor,pick,u,v);
            d=ray.direction;throughput*=ray.weight;mediumIor=ray.ior;
            if (!any(ray.weight)) break;
#ifdef PT_LIVE
            if (!bounce) guide.glossy=true;
#endif
        }
        else if (advanced)
        {
            float pick=random(state);
#ifdef PT_NRD
            if (!bounce) pick=primarySelector;
#endif
            float u=random(state),v=random(state),extra=random(state);
            CTSample ray=ctSample(optics,opticalFrame,pick,u,v,extra);
            d=ray.direction;throughput*=ray.weight;
#ifdef PT_LIVE
            if (!bounce) guide.glossy=ray.glossy;
#endif
            if (ray.pdf<=0. || (!backlit && dot(g,d)<=0.)) break;
        }
        else if (m.surface == 3)
        {
            float ior=m.opticsEnabled?m.ior:1.376;
            float3 transmitted = refract(d,n,front ? 1/ior : ior);
            bool reflectRay=dot(transmitted,transmitted)<=.01;
            if (m.opticsEnabled && !reflectRay) reflectRay=random(state)<characterFresnel(ior,-dot(d,n));
            d=reflectRay?reflect(d,n):transmitted;
            throughput*=m.opticsEnabled?(reflectRay?1.:.99):.975;
        }
        else
        {
            float chance = skin?skinSpecularProbability(m,f0,skinViewCos):clamp(m.specular + .77*m.metal,.035,.90);
#ifdef PT_NRD
            // NRD reconstructs the missing lobe from a 5x5 footprint.
            float pick = random(state);
            if (!bounce)
            {
                chance = clamp(chance,1./16.,15./16.);
                pick = primarySelector;
                guide.glossy = pick < chance;
            }
            if (pick < chance)
#elif defined(PT_LIVE)
            bool reflectRay = random(state) < chance;
            if (!bounce) guide.glossy = reflectRay;
            if (reflectRay)
#else
            if (random(state) < chance)
#endif
            {
                float sampleA2=a2;
                if (skin)
                {
                    float alpha=skinAlpha(m.roughness);
                    if (random(state)<skinOilLobeWeight) alpha=skinOilAlpha(alpha);
                    sampleA2=alpha*alpha;
                }
                float3 h = hemisphere(n,state);
                h = normalize((h-n*dot(n,h))*sqrt(sampleA2) + n*dot(n,h));
                float vh = -dot(d,h);
                d = reflect(d,h);
                if (dot(d,g) <= 0 || vh <= 0) break;
                float nl = max(.0001,dot(n,d));
                if (skin)
                {
                    float alpha=skinAlpha(m.roughness),nh=saturate(dot(n,h));
                    float response=skinLayeredGGX(alpha,nl,max(.001,nv),nh);
                    throughput*=skinFresnel(f0,vh)*(response/max(1.e-8,chance*skinLayeredPdf(alpha,nh,vh)));
                }
                else
                {
                    float vis = 4*nl*vh/max(1.e-5, dot(n,h)*(nv+sqrt(nv*nv*(1-a2)+a2))*(nl+sqrt(nl*nl*(1-a2)+a2)));
                    throughput *= lerp(f0, 1, pow(1-saturate(vh),5)) * (vis/chance);
                }
            }
            else
            {
                if (skin)
                {
                    p=skinSample.position;g=skinSample.geometric;n=skinSample.normal;
                }
                d = hemisphere(n,state);
                if (dot(d,g) < 0) d = reflect(d,g);
                if (skin)
                    throughput*=skinDiffuseTransport(base,m,f0,skinViewCos,saturate(dot(n,d)))*skinSample.weight*((1-m.transmission)/(1-chance));
                else
                    throughput *= base * ((1-m.metal)*(1-m.specular)/(1-chance));
            }
        }
        d = normalize(d);
        origin = p + g * (dot(g,d) > 0 ? .00013 : -.00013);
        // A normalized RGB diffusion mixture can produce a channel weight up to three.
        throughput = min(throughput,(skin||advanced||opticalInterface)?3.:1.35);
#ifdef PT_LIVE
        // Indirect radiance includes every bounce after the primary one.
        if (!bounce) throughput *= view.indirectGain;
        if (!any(throughput)) break;
#endif
        if (bounce >= 2)
        {
            float survival = clamp(max(throughput.x,max(throughput.y,throughput.z)),.1,.95);
            if (random(state) > survival) break;
            throughput /= survival;
        }
    }
#ifdef PT_LIVE
    if (useGI && sampleIndex==0)
    {
        if (guide.distance>0)
        {
            Material primary = materials[guide.material];
            if (primary.opticsEnabled || primary.surface==3 || (guide.glossy && primary.roughness<.3)) guide.pathValid = false;
        }
        guide.fresh = L;
        L = giTemporal(pixel,jitter,guide,cameraRay,L);
    }
#endif
    return L;
}

#ifndef PT_LIVE
[numthreads(8,8,1)]
void Trace(uint3 tid : SV_DispatchThreadID)
{
    uint2 pixel = tid.xy + uint2(0,view.firstRow);
    if (pixel.x >= view.width || pixel.y >= view.height) return;
    uint index = pixel.x + view.width * pixel.y;
    uint state = index * 9781u + view.pass * 6271u + view.seed * 13007u;
    float2 jitter;
    jitter.x = random(state);
    jitter.y = random(state);
    float2 offset = (float2(pixel)+jitter-.5*float2(view.width,view.height))*view.pixelScale;
    float3 d = normalize(view.forward + offset.x*view.right - offset.y*view.up);
    float3 colour = shade(view.eye,d,state);
    if (view.pass > 1) colour += sum[index].rgb;
    sum[index] = float4(colour,1);
    float3 x = max(0,colour*(view.exposure/view.pass));
    uint3 rgb = uint3(.5 + 255*pow(saturate((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14)),1/2.2));
    film[index] = rgb.x | (rgb.y << 8) | (rgb.z << 16) | 0xff000000;
}
#endif
