// SM5 counterpart of PathTracer.cpp. No ray-query instructions, bindless
// descriptors or hardware acceleration structures. Positions are in metres.
struct Node { float3 lo; uint link; float3 hi; uint tag; };
struct Primitive { float3 p, e1, e2; uint face; };
struct Vertex { float3 p, normal; float2 uv; };
#include "CharacterMaterialTypes.hlsli"
struct Material
{
    float3 albedo; float roughness;
    float3 emission; float metal;
    float specular, opacity, cutoff; uint surface;
    uint offset, width, height, linearColour;
    PT_CHARACTER_MATERIAL_FIELDS
};
struct Light { float3 centre, radiance; float radius, range; };
cbuffer Params : register(b0)
{
    float3 eye; float pixelScale;
    float3 forward; uint width;
    float3 right; uint height;
    float3 up; uint sampleNumber;
    float3 sky; uint bounces;
    uint lightCount, seed; float exposure; uint firstRow;
    uint filterEnabled, stratify;
    uint2 cameraOffset;
    float filterStrength, indirectGain;
    uint opticalShadows;
};
StructuredBuffer<Node> tree : register(t0);
StructuredBuffer<Primitive> primitives : register(t1);
StructuredBuffer<Vertex> vertices : register(t2);
StructuredBuffer<uint4> faces : register(t3);
StructuredBuffer<Material> materials : register(t4);
StructuredBuffer<uint> texels : register(t5);
StructuredBuffer<Light> lights : register(t6);
struct Extra { float scattering; uint offset, width, height; };
StructuredBuffer<Extra> extras : register(t7);
RWStructuredBuffer<float4> accumulated : register(u0);
RWStructuredBuffer<float4> baseSum : register(u1);
RWStructuredBuffer<float4> guide : register(u2);
RWStructuredBuffer<uint> film : register(u3);
static const float eps = .000065;
static const float pi = 3.14159265359;

float random(inout uint state)
{
    state = state * 747796405u + 2891336453u;
    uint x = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (((x >> 22u) ^ x) >> 8) * (1.0 / 16777216.0);
}
float3 unit(float3 v, float3 fallback)
{
    float s = dot(v,v);
    return s > 1.e-19 ? v * rsqrt(s) : fallback;
}
float3 hemisphere(float3 n, inout uint state)
{
    float r = sqrt(random(state));
    float a = 2*pi*random(state);
    float3 t = normalize(cross(n, abs(n.z)<.99 ? float3(0,0,1) : float3(1,0,0)));
    return t*(r*cos(a)) + cross(n,t)*(r*sin(a)) + n*sqrt(1-r*r);
}
float4 textureUV(float2 st, Material m)
{
    if (!m.width) return 1;
    uint2 size = uint2(m.width, m.height);
    float2 p = frac(st)*size - .5;
    uint2 lo = uint2(int2(floor(p))+int2(size));
    float2 weight = frac(p);
    float4 total = 0;
    [unroll] for (uint k=0; k<4; ++k)
    {
        uint2 q = (lo + uint2(k&1,k>>1)) % size;
        uint bits = texels[m.offset + q.x + q.y*m.width];
        float4 c = float4((bits >> uint4(0,8,16,24)) & 255) / 255.;
        if (!m.linearColour) c.rgb = pow(c.rgb, 2.2);
        total += c * ((k&1) ? weight.x : 1-weight.x) * ((k&2) ? weight.y : 1-weight.y);
    }
    return total;
}
float4 textureAt(uint4 f,float2 uv,Material m)
{
    float2 a=vertices[f.x].uv;
    return textureUV(a+uv.x*(vertices[f.y].uv-a)+uv.y*(vertices[f.z].uv-a),m);
}

#include "CharacterMaterial.hlsli"

// Stride by lane to keep independently traversed stacks in group memory.
groupshared uint stack[54][64];
struct Hit { uint face; float2 uv; float distance; float3 tex; };
bool intersect(float3 o, float3 d, float limit, bool shadow, uint lane, inout uint rng, out Hit hit)
{
    hit = (Hit)0;
    hit.distance = limit;
    float3 inv = (d<0 ? -1. : 1.) / max(abs(d),1.e-20);
    // Depth-first SAH layout. Only the deferred child occupies a stack
    // slot. The builder caps the depth at 54, including degenerate splits.
    uint size = 0, id = 0;
    [loop] while (true)
    {
        Node node = tree[id];
        float3 a = (node.lo-o)*inv, b = (node.hi-o)*inv;
        float3 lo = min(a,b), hi = max(a,b);
        if (max(eps,max(lo.x,max(lo.y,lo.z))) <= min(hit.distance,min(hi.x,min(hi.y,hi.z))))
        {
            if ((node.tag & 0x80000000u)==0)
            {
                bool flip = d[node.tag]<0;
                stack[size++][lane] = flip ? id+1 : node.link;
                id = flip ? node.link : id+1;
                continue;
            }
            uint end = node.link + (node.tag & 0x7fffffffu);
            [loop] for (uint j=node.link; j<end; ++j)
            {
                Primitive tri = primitives[j];
                float3 h = cross(d,tri.e2);
                float det = dot(tri.e1,h);
                if (abs(det)<1.e-12) continue;
                float3 s = o-tri.p;
                float r = 1/det;
                float u = dot(s,h)*r;
                if (u<0 || u>1) continue;
                float3 q = cross(s,tri.e1);
                float v = dot(d,q)*r;
                if (v<0 || u+v>1) continue;
                float dist = dot(tri.e2,q)*r;
                if (dist<eps || dist>=hit.distance) continue;
                uint4 f = faces[tri.face];
                Material m = materials[f.w];
                if (shadow && m.surface==3) continue;
                float alpha = m.surface==3 ? 1. : m.opacity;
                float4 tex = 1;
                bool testAlpha = m.cutoff>0 || m.surface==4 || m.opacity<.999;
                if (!shadow || testAlpha) tex = textureAt(f,float2(u,v),m);
                if (testAlpha) alpha *= tex.a;
                if (alpha<m.cutoff*.5) continue;
                if (alpha<.998)
                    if (random(rng)>alpha) continue;
                if (shadow) return true;
                hit.face = tri.face;
                hit.uv = float2(u,v);
                hit.distance = dist;
                hit.tex = tex.rgb;
            }
        }
        if (!size) break;
        id = stack[--size][lane];
    }
    return hit.distance < limit;
}

float3 characterPosition(Vertex vertex) { return vertex.p; }
bool characterSurfaceHit(float3 origin,float3 direction,float limit,uint lane,inout uint state,out SkinHit hit)
{
    Hit h=(Hit)0;
    bool found=intersect(origin,direction,limit,false,lane,state,h);
    hit.face=h.face;hit.uv=h.uv;hit.distance=h.distance;
    return found;
}
float3 characterVisibility(float3 origin,float3 direction,float limit,uint lane,inout uint state)
{
    Hit h;
    float3 visibility=1.;
    if (!opticalShadows) visibility=intersect(origin,direction,limit,true,lane,state,h)?0.:1.;
    else
    {
        bool finished=false;
        [loop] for (uint layer=0;layer<24;++layer)
        {
            if (limit<=eps) { finished=true;break; }
            if (!intersect(origin,direction,limit,false,lane,state,h)) { finished=true;break; }
            uint4 f=faces[h.face];
            Material m=materials[f.w];
            if (m.surface!=3 || m.opticsEnabled)
            {
                if (!m.opticsEnabled || !(ctIsInterface(m.model)||ctIsTextile(m.model))) { visibility=0.;finished=true;break; }
                Vertex a=vertices[f.x],b=vertices[f.y],c=vertices[f.z];
                float3 g=unit(cross(b.p-a.p,c.p-a.p),float3(0,0,1));
                float2 st=a.uv+h.uv.x*(b.uv-a.uv)+h.uv.y*(c.uv-a.uv);
                if (m.characterMaps[7].width) m.transmission*=characterChannel(st,m.characterMaps[7]);
                visibility*=ctShadowTransmission(characterTransport(m,min(.98,m.albedo*h.tex),m.specular.xxx,0.),dot(g,direction));
                if (ctPeak(visibility)<1.e-5) { visibility=0.;finished=true;break; }
            }
            float advance=h.distance+2*eps;
            origin+=direction*advance;limit-=advance;
        }
        if (!finished) visibility=0.;
    }
    return visibility;
}
#include "SkinLighting.hlsli"

float fifth(float x) { float a=x*x; return a*a*x; }
float ggx(float a, float nl, float nv, float nh)
{
    float a2=a*a, v=nh*nh*(a2-1)+1;
    float g=nl*sqrt(nv*nv*(1-a2)+a2)+nv*sqrt(nl*nl*(1-a2)+a2);
    return a2/(pi*v*v)*.5*nl/max(1.e-5,g);
}
float3 brdf(float3 n,float3 wo,float3 l,float3 base,Material m,float3 tangent,float scatter)
{
    float nl=dot(n,l), nv=max(.001,dot(n,wo));
    if (nl<=0 && m.surface!=4 && m.surface!=1) return 0;
    float3 h=unit(wo+l,float3(0,0,1));
    float nh=saturate(dot(n,h)), vh=saturate(dot(wo,h));
    float rough=clamp(m.roughness,.06,.97);
    float spec=ggx(rough*rough,saturate(nl),nv,nh);
    float3 irradiance=saturate(nl);
    if (m.surface==1)
    {
        spec=spec*.72+ggx(.085,saturate(nl),nv,nh)*.28;
        float3 wrap=float3(.32,.14,.08);
        irradiance=lerp(irradiance,saturate((nl+wrap)/(1+wrap)),saturate(.43*scatter));
    }
    if (m.surface==4)
    {
        float t=dot(tangent,h);
        spec=saturate(nl)*(.48*exp(-95*t*t)+.22*exp(-38*(t-.17)*(t-.17)));
        irradiance=.74*saturate(nl)+.25*saturate(-nl)+.06;
    }
    if (m.surface==5) spec+=fifth(1-vh)*.35*saturate(nl);
    float3 fresnel=lerp(lerp(m.specular.xxx,base,m.metal),1.,fifth(1-vh));
    float3 diffuse=m.surface==3 ? 0 : base*((1-m.metal)/pi);
    return diffuse*irradiance*(1-fresnel)+fresnel*spec;
}
float3 radiance(float3 o,float3 d,uint lane,inout uint rng,out float4 first,out float3 baseGuide)
{
    float3 L=0, weight=1;
    float mediumIor=1.;
    first=float4(0,0,0,1.e7);
    baseGuide=0;
    [loop] for (uint bounce=0; bounce<bounces; ++bounce)
    {
        Hit hit;
        if (!intersect(o,d,1.e8,false,lane,rng,hit))
        {
            L+=weight*sky*(.8+.2*d.z);
            break;
        }
        uint4 f=faces[hit.face];
        Material m=materials[f.w];
        Vertex a=vertices[f.x], b=vertices[f.y], c=vertices[f.z];
        float3 p=o+d*hit.distance, u=b.p-a.p, v=c.p-a.p;
        float3 g=unit(cross(u,v),float3(0,0,1));
        bool front=dot(g,d)<0;
        if (!front) g=-g;
        float3 n=unit(a.normal*(1-hit.uv.x-hit.uv.y)+b.normal*hit.uv.x+c.normal*hit.uv.y,g);
        if (dot(n,g)<0) n=-n;
        if (dot(n,d)>-.005) n=g;
        float3 smoothNormal=n;
        float3 tangent=unit(v*(b.uv.x-a.uv.x)-u*(c.uv.x-a.uv.x),unit(u,float3(0,0,1)));
        float3 specularColor=m.specular.xxx,coatNormal=n;
        float3 base=min(.98,m.albedo*hit.tex);
        float2 st=a.uv+hit.uv.x*(b.uv-a.uv)+hit.uv.y*(c.uv-a.uv),originalST=st;
        if (m.opticsEnabled)
        {
            characterMaterial(m,st,u,v,b.uv-a.uv,c.uv-a.uv,g,d,n,tangent,specularColor,coatNormal);
            if (any(st!=originalST)) base=min(.98,m.albedo*textureUV(st,m).rgb);
        }
        bool advanced=m.opticsEnabled && ctUsesBsdf(m.model);
        bool opticalInterface=m.opticsEnabled && ctIsInterface(m.model);
        float fiberOffset=0.;
        if (advanced && ctIsHair(m.model)) fiberOffset=2*(m.strandRibbon?frac(st.x):random(rng))-1.;
        CTMaterial optics=characterTransport(m,base,specularColor,fiberOffset);
        if (advanced && ctIsEye(m.model) && mediumIor>1.01) optics.coatWeight=0.;
        CTFrame opticalFrame=ctFrame(n,tangent,coatNormal,-d);
        bool backlit=advanced && ctBacklights(optics);
        bool skin=m.opticsEnabled && m.surface==1;
        float3 f0=lerp(specularColor,base,m.metal);
        float skinViewCos=max(.0001,-dot(smoothNormal,d));
        SkinSurfaceSample skinSample=(SkinSurfaceSample)0;
        if (skin) skinSample=sampleSkinSurface(m,f.w,p,g,n,smoothNormal,front,lane,rng);
        if (!bounce) { first=float4(n,hit.distance); baseGuide=base; }
        Extra extra=extras[f.w];
        float3 emission=m.emission;
        if (extra.width)
        {
            Material map=m;
            map.offset=extra.offset;
            map.width=extra.width;
            map.height=extra.height;
            map.linearColour=1;
            float4 glow=textureAt(f,hit.uv,map);
            emission*=glow.rgb*glow.a;
        }
        L+=weight*emission;
        uint trials=bounce ? min(lightCount,1u) : lightCount;
        [loop] for (uint i=0; i<trials; ++i)
        {
            uint lightIndex=i;
            if (bounce) lightIndex=min(lightCount-1,(uint)(random(rng)*lightCount));
            Light light=lights[lightIndex];
            float3 centre=light.centre-p;
            if (light.range>0 && !skin)
            {
                float fade=saturate((light.range-length(centre))*5./light.range);
                if (fade==0) continue;
                light.radiance*=fade*fade;
            }
            float3 axis=unit(centre,float3(0,0,1));
            float3 disk=hemisphere(axis,rng);
            float3 delta=centre+(disk-axis*dot(axis,disk))*light.radius;
            float ds=dot(delta,delta), dist=sqrt(ds);
            if (dist<.001) continue;
            float3 l=delta/dist;
            if (skin)
            {
                float3 value=skinLighting(m,f.w,base,f0,p,g,n,-d,skinViewCos,front,skinSample,light,p+delta,lane,rng);
                L+=min(weight*value*(bounce?float(lightCount):1.),bounce?.76:3.5);
                continue;
            }
            float3 value;
            if (advanced) value=ctEvaluate(optics,opticalFrame,l).value;
            else if (opticalInterface)
                value=ctInterfaceReflection(optics,ctFrame(coatNormal,tangent,coatNormal,-d),l,front,mediumIor);
            else value=m.opticsEnabled?characterDirect(n,-d,l,base,m,tangent,specularColor):brdf(n,-d,l,base,m,tangent,extra.scattering);
            if (max(value.x,max(value.y,value.z))<.00001) continue;
            float side=backlit && dot(g,l)<0.?-1.:1.;
            float3 visibility=characterVisibility(p+g*(2*eps*side),l,dist-2*eps,lane,rng);
            L+=min(weight*light.radiance*value*visibility*((bounce ? float(lightCount) : 1.)/(ds+.35*light.radius*light.radius)),
                   bounce ? .76 : 3.5);
        }
        if (opticalInterface)
        {
            float pick=random(rng),u=random(rng),v=random(rng);
            CTInterface ray=ctSampleInterface(optics,ctFrame(coatNormal,tangent,coatNormal,-d),front,mediumIor,pick,u,v);
            d=ray.direction;weight*=ray.weight;mediumIor=ray.ior;
            if (!any(ray.weight)) break;
        }
        else if (advanced)
        {
            float pick=random(rng),q=random(rng),r=random(rng),z=random(rng);
            CTSample ray=ctSample(optics,opticalFrame,pick,q,r,z);
            d=ray.direction;weight*=ray.weight;
            if (ray.pdf<=0. || (!backlit && dot(g,d)<=0.)) break;
        }
        else if (m.surface==3)
        {
            float ior=m.opticsEnabled?m.ior:1.376;
            float eta=front ? 1/ior : ior;
            float cosI=saturate(-dot(d,n)), k=1-eta*eta*(1-cosI*cosI);
            bool reflectRay=k<=0;
            if (m.opticsEnabled && !reflectRay) reflectRay=random(rng)<characterFresnel(ior,cosI);
            d=reflectRay?d+n*(2*cosI):d*eta+n*(eta*cosI-sqrt(max(0.,k)));
            weight*=m.opticsEnabled?(reflectRay?1.:.99):.975;
        }
        else
        {
            float chance=skin?skinSpecularProbability(m,f0,skinViewCos):clamp(m.specular+.77*m.metal,.035,.90);
            if (random(rng)<chance)
            {
                float a2=pow(max(.07,m.roughness),4.);
                float sampleA2=a2;
                if (skin)
                {
                    float alpha=skinAlpha(m.roughness);
                    if (random(rng)<skinOilLobeWeight) alpha=skinOilAlpha(alpha);
                    sampleA2=alpha*alpha;
                }
                float3 h=hemisphere(n,rng);
                h=unit((h-n*dot(h,n))*sqrt(sampleA2)+n*dot(h,n),float3(0,0,1));
                float vh=-dot(d,h), nv=max(.0001,-dot(d,n));
                d+=h*(2*vh);
                if (dot(g,d)<=0 || vh<=0) break;
                float nl=max(.0001,dot(n,d));
                if (skin)
                {
                    float alpha=skinAlpha(m.roughness),nh=saturate(dot(n,h));
                    float response=skinLayeredGGX(alpha,nl,max(.001,nv),nh);
                    weight*=skinFresnel(f0,vh)*(response/max(1.e-8,chance*skinLayeredPdf(alpha,nh,vh)));
                }
                else
                {
                    float vis=4*nl*vh/max(1.e-5,dot(n,h)*(nv+sqrt(nv*nv*(1-a2)+a2))*(nl+sqrt(nl*nl*(1-a2)+a2)));
                    weight*=lerp(f0,1.,fifth(1-saturate(vh)))*(vis/chance);
                }
            }
            else
            {
                if (skin)
                {
                    p=skinSample.position;g=skinSample.geometric;n=skinSample.normal;
                }
                d=hemisphere(n,rng);
                if (dot(g,d)<0) d-=g*(2*dot(g,d));
                if (skin)
                    weight*=skinDiffuseTransport(base,m,f0,skinViewCos,saturate(dot(n,d)))*skinSample.weight*((1-m.transmission)/(1-chance));
                else
                    weight*=base*((1-m.metal)*(1-m.specular)/(1-chance));
            }
        }
        weight=min(weight,(skin||advanced||opticalInterface)?3.:1.35);
        if (!bounce) weight*=indirectGain;
        if (bounce>=2)
        {
            float survive=clamp(max(weight.x,max(weight.y,weight.z)),.1,.95);
            if (random(rng)>survive) break;
            weight/=survive;
        }
        o=p+g*(dot(d,g)>0 ? 2*eps : -2*eps);
        d=unit(d,float3(0,0,1));
    }
    return all(isfinite(L)) ? min(L,16.) : 0;
}

[numthreads(8,8,1)]
void Trace(uint3 tid : SV_DispatchThreadID, uint lane : SV_GroupIndex)
{
    uint2 pixel=tid.xy+uint2(0,firstRow);
    if (pixel.x>=width || pixel.y>=height) return;
    uint id=pixel.x+pixel.y*width;
    uint pixelSeed=id*9781u+seed*13007u;
    uint rng=pixelSeed+sampleNumber*6271u;
    float jx=random(rng), jy=random(rng);
    if (stratify)
    {
        uint shift=pixelSeed+6271u;
        jx=float(uint(random(shift)*16777216.)^cameraOffset.x)/16777216.;
        jy=float(uint(random(shift)*16777216.)^cameraOffset.y)/16777216.;
    }
    float x=(float(pixel.x)+jx-.5*width)*pixelScale;
    float y=(.5*height-float(pixel.y)-jy)*pixelScale;
    float4 first;
    float3 base;
    float3 L=radiance(eye,normalize(forward+right*x+up*y),lane,rng,first,base);
    if (sampleNumber==1) guide[id]=first;
    else { L+=accumulated[id].rgb; base+=baseSum[id].rgb; }
    accumulated[id]=float4(L,0);
    baseSum[id]=float4(base,0);
}

// Same edge-aware display filter as the CPU. Only resolve completed passes.
[numthreads(8,8,1)]
void Resolve(uint3 tid : SV_DispatchThreadID)
{
    uint2 p=tid.xy;
    if (p.x>=width || p.y>=height) return;
    uint id=p.x+p.y*width;
    float3 centre=accumulated[id].rgb, colour=centre;
    float total=1;
    int radius=int(filterEnabled);
    if (radius && filterStrength>0 && p.x>1 && p.y>1 && p.x+2<width && p.y+2<height)
    {
        float4 axis=guide[id];
        float3 base=baseSum[id].rgb;
        [loop] for (int j=-radius;j<=radius;++j)
        [loop] for (int i=-radius;i<=radius;++i)
        {
            if (!i && !j) continue;
            uint other=id+j*width+i;
            float4 g=guide[other];
            float w=saturate((dot(g.xyz,axis.xyz)-.66)*3)*saturate(1-abs(axis.w-g.w)/(.024*axis.w+.001));
            if (w<=0) continue;
            float3 light=accumulated[other].rgb;
            float3 delta=(baseSum[other].rgb-base)/sampleNumber, diff=(light-centre)/sampleNumber;
            w/=(1+.32*(i*i+j*j))*(1+155*dot(delta,delta)+.09*sampleNumber*dot(diff,diff));
            colour+=light*w;
            total+=w;
        }
    }
    if (filterStrength<1) colour=lerp(centre*total,colour,filterStrength);
    float3 v=max(0,colour*(exposure/(total*sampleNumber)));
    uint3 rgb=uint3(.5+255*pow(saturate((v*(2.51*v+.03))/(v*(2.43*v+.59)+.14)),1/2.2));
    film[id]=rgb.x|(rgb.y<<8)|(rgb.z<<16)|0xff000000;
}
