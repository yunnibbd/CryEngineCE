// DXR 1.1 inline queries. Keep StructuredBuffer layouts in sync with DxrBackend.cpp.
struct Vertex { float3 position, normal; float2 uv; };
struct Material
{
    float3 base; float roughness;
    float3 emission; float metal;
    float specular, opacity, cutoff; uint surface;
    uint offset, width, height, linearColour;
};
struct Light { float3 centre, radiance; float radius; };
cbuffer View : register(b0)
{
    float3 eye; float pixelScale;
    float3 forward; uint width;
    float3 right; uint height;
    float3 up; uint pass;
    float3 sky; uint bounces;
    uint lightCount, seed; float exposure; uint firstRow;
};
RaytracingAccelerationStructure scene : register(t0);
StructuredBuffer<Vertex> vertices : register(t1);
StructuredBuffer<uint4> faces : register(t2);
StructuredBuffer<Material> materials : register(t3);
StructuredBuffer<uint> texels : register(t4);
StructuredBuffer<Light> lights : register(t5);
RWStructuredBuffer<float4> sum : register(u0);
RWStructuredBuffer<uint> film : register(u1);

float random(inout uint state)
{
    state = state * 747796405u + 2891336453u;
    uint value = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (((value >> 22u) ^ value) >> 8) * (1.0 / 16777216.0);
}

float3 hemisphere(float3 n, inout uint state)
{
    float r = random(state), phi = random(state) * 6.2831853;
    float3 t = normalize(cross(abs(n.z) < .99 ? float3(0,0,1) : float3(0,1,0), n));
    return sqrt(r) * (t * cos(phi) + cross(n, t) * sin(phi)) + n * sqrt(1 - r);
}

float4 sampleMap(uint4 face, float2 uv, Material m)
{
    if (m.width == 0)
        return 1;
    float3 w = float3(1 - uv.x - uv.y, uv);
    float2 st = vertices[face.x].uv*w.x + vertices[face.y].uv*w.y + vertices[face.z].uv*w.z;
    uint2 size = uint2(m.width, m.height);
    uint2 xy = min(uint2(frac(st) * size), size - 1);
    uint bits = texels[m.offset + xy.x + xy.y * m.width];
    float4 c = float4((bits >> uint4(0,8,16,24)) & 255) / 255.0;
    if (m.linearColour == 0)
        c.rgb = pow(c.rgb, 2.2);
    return c;
}

bool intersect(float3 origin, float3 dir, float limit, bool shadow, inout uint state,
               out uint index, out float2 bary, out float t)
{
    RayDesc ray = {origin, .0002, dir, limit};
    // Geometry is non-opaque so alpha cutouts affect both camera and shadow rays.
    RayQuery<RAY_FLAG_SKIP_PROCEDURAL_PRIMITIVES> query;
    query.TraceRayInline(scene, shadow ? RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH : RAY_FLAG_NONE, 255, ray);
    while (query.Proceed())
    {
        if (query.CandidateType() == CANDIDATE_NON_OPAQUE_TRIANGLE)
        {
            uint4 f = faces[query.CandidatePrimitiveIndex()];
            Material m = materials[f.w];
            if (shadow && m.surface == 3)
                continue;
            float alpha = m.opacity;
            if (m.cutoff > 0 || m.surface == 4 || alpha < .999)
                alpha *= sampleMap(f, query.CandidateTriangleBarycentrics(), m).a;
            if (m.surface == 3 || (alpha >= m.cutoff * .5 && (alpha >= .998 || random(state) <= alpha)))
                query.CommitNonOpaqueTriangleHit();
        }
    }
    index = 0; bary = 0; t = 0;
    if (query.CommittedStatus() != COMMITTED_TRIANGLE_HIT)
        return false;
    index = query.CommittedPrimitiveIndex();
    bary = query.CommittedTriangleBarycentrics();
    t = query.CommittedRayT();
    return true;
}

float3 shade(float3 origin, float3 d, inout uint state)
{
    float3 L = 0, throughput = 1;
    for (uint bounce = 0; bounce < bounces; ++bounce)
    {
        uint id; float2 uv; float t;
        if (!intersect(origin, d, 1.e6, false, state, id, uv, t))
        {
            L += throughput * sky * (.8 + .2 * d.z);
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
        float3 p = origin + d * t;
        L += throughput * m.emission;
        float3 f0 = lerp(m.specular.xxx, base, m.metal);
        float a2 = pow(max(.07, m.roughness), 4);
        float nv = max(.0001, -dot(n,d));
        uint trials = bounce == 0 ? lightCount : min(lightCount, 1u);
        for (uint i = 0; i < trials; ++i)
        {
            Light light = lights[bounce == 0 ? i : min(uint(random(state)*lightCount), lightCount-1)];
            float3 delta = light.centre - p;
            if (dot(delta,delta) < .00001) continue;
            float3 axis = normalize(delta);
            float3 disk = hemisphere(axis,state);
            delta += (disk - axis * dot(axis,disk)) * light.radius;
            float dist = length(delta);
            if (dist < .001) continue;
            float3 l = delta / dist;
            float nl = saturate(dot(n,l));
            if (nl == 0) continue;
            uint unused; float2 coords; float z;
            if (intersect(p+g*.0004, l, dist-.0004, true, state, unused, coords, z)) continue;
            float3 h = normalize(l-d);
            float nh = saturate(dot(n,h));
            float denom = nh*nh*(a2-1)+1;
            float D = a2 / (3.14159265*denom*denom);
            float V = rcp(max(.00001, (nv+sqrt(nv*nv*(1-a2)+a2))*(nl+sqrt(nl*nl*(1-a2)+a2))));
            float3 F = lerp(f0, 1, pow(1-saturate(dot(l,h)),5));
            float3 brdf = (1-F)*(1-m.metal)*base/3.14159265 + F*D*V;
            float gain = (bounce == 0 ? 1.0 : float(lightCount))/(dist*dist + .35*light.radius*light.radius);
            L += min(throughput * brdf * nl * light.radiance * gain, bounce == 0 ? 3.5 : .76);
        }
        if (m.surface == 3)
        {
            float3 transmitted = refract(d,n,front ? 1/1.376 : 1.376);
            d = dot(transmitted,transmitted) > .01 ? transmitted : reflect(d,n);
            throughput *= .975;
        }
        else
        {
            float chance = clamp(m.specular + .77*m.metal,.035,.90);
            if (random(state) < chance)
            {
                float3 h = hemisphere(n,state);
                h = normalize((h-n*dot(n,h))*sqrt(a2) + n*dot(n,h));
                float vh = -dot(d,h);
                d = reflect(d,h);
                if (dot(d,g) <= 0 || vh <= 0) break;
                float nl = max(.0001,dot(n,d));
                float vis = 4*nl*vh/max(1.e-5, dot(n,h)*(nv+sqrt(nv*nv*(1-a2)+a2))*(nl+sqrt(nl*nl*(1-a2)+a2)));
                throughput *= lerp(f0, 1, pow(1-saturate(vh),5)) * (vis/chance);
            }
            else
            {
                d = hemisphere(n,state);
                if (dot(d,g) < 0) d = reflect(d,g);
                throughput *= base * ((1-m.metal)*(1-m.specular)/(1-chance));
            }
        }
        origin = p + g * (dot(g,d) > 0 ? .0004 : -.0004);
        throughput = min(throughput,1.35);
        if (bounce >= 2)
        {
            float survival = clamp(max(throughput.x,max(throughput.y,throughput.z)),.1,.95);
            if (random(state) > survival) break;
            throughput /= survival;
        }
    }
    return L;
}

[numthreads(8,8,1)]
void Trace(uint3 tid : SV_DispatchThreadID)
{
    uint2 pixel = tid.xy + uint2(0,firstRow);
    if (pixel.x >= width || pixel.y >= height) return;
    uint index = pixel.x + width * pixel.y;
    uint state = index * 9781u + pass * 6271u + seed * 13007u;
    float2 jitter;
    jitter.x = random(state);
    jitter.y = random(state);
    float2 offset = (float2(pixel)+jitter-.5*float2(width,height))*pixelScale;
    float3 d = normalize(forward + offset.x*right - offset.y*up);
    float3 colour = shade(eye,d,state);
    if (pass > 1) colour += sum[index].rgb;
    sum[index] = float4(colour,1);
    float3 x = max(0,colour*(exposure/pass));
    uint3 rgb = uint3(.5 + 255*pow(saturate((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14)),1/2.2));
    film[index] = rgb.x | (rgb.y << 8) | (rgb.z << 16) | 0xff000000;
}
