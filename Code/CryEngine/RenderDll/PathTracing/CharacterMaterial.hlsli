// Shared by the SM5 software and ray-query hardware integrators.
#include "CharacterTransport.hlsli"

float4 characterMap(float2 st, CharacterMapDesc map)
{
    if (!map.width) return 1.;
    uint2 size = uint2(map.width,map.height);
    float2 p = frac(st)*size-.5;
    uint2 lo = uint2(int2(floor(p))+int2(size));
    float2 f = frac(p);
    float4 result = 0.;
    [unroll] for (uint k=0;k<4;++k)
    {
        uint2 xy = (lo+uint2(k&1,k>>1))%size;
        uint bits = texels[map.offset+xy.x+xy.y*map.width];
        float4 color = float4((bits>>uint4(0,8,16,24))&255)/255.;
        result += color*((k&1)?f.x:1-f.x)*((k&2)?f.y:1-f.y);
    }
    return result;
}
float characterChannel(float2 st, CharacterMapDesc map)
{
    float4 c=characterMap(st,map);
    uint channel=map.channel&7;
    float value=channel==4?dot(c.rgb,float3(.2126,.7152,.0722)):c[min(channel,3u)];
    return (map.channel&CharacterMapInvert)!=0?1-value:value;
}
float3 characterUnit(float3 v,float3 fallback)
{
    return dot(v,v)>1.e-16?normalize(v):fallback;
}
float3 characterNormal(float3 n,float3 t,float3 b,float2 xy,float strength,float3 g,float3 incident)
{
    xy=(2*xy-1)*strength;
    xy*=rsqrt(max(1.,dot(xy,xy)));
    float3 mapped=characterUnit(t*xy.x+b*xy.y+n*sqrt(saturate(1-dot(xy,xy))),n);
    return dot(mapped,g)>.02 && dot(mapped,incident)<-.005 ? mapped : n;
}

CTMaterial characterTransport(Material m,float3 base,float3 specularColor,float fiberOffset)
{
    CTMaterial p;
    p.model=m.model; p.base=base; p.f0=lerp(specularColor,base,m.metal); p.absorption=m.absorption;
    p.roughness=m.roughness; p.metal=m.metal; p.anisotropy=m.anisotropy;
    p.azimuthRoughness=m.azimuthRoughness; p.cuticleTilt=m.cuticleTilt;
    p.ior=m.ior; p.innerIor=m.innerIor; p.outerIor=m.outerIor; p.diameter=m.fiberDiameter; p.fiberScatter=m.fiberScatter;
    p.sheen=m.sheen; p.sheenRoughness=m.sheenRoughness; p.transmission=m.transmission; p.thickness=m.thickness;
    p.coatWeight=m.coatWeight; p.coatRoughness=m.coatRoughness; p.fiberOffset=fiberOffset; p.scatter=m.scattering;
    return p;
}

void characterMaterial(inout Material m,inout float2 st,float3 e1,float3 e2,float2 uv1,float2 uv2,
                       float3 g,float3 incident,inout float3 n,out float3 strand,out float3 specularColor,
                       out float3 coatNormal)
{
    float3 tangent=characterUnit(cross(n,abs(n.z)<.99?float3(0,0,1):float3(1,0,0)),float3(1,0,0));
    float3 bitangent=cross(n,tangent);
    float determinant=uv1.x*uv2.y-uv1.y*uv2.x;
    float3 dpdu=0,dpdv=0;
    if (abs(determinant)>1.e-12)
    {
        dpdu=(e1*uv2.y-e2*uv1.y)/determinant;
        dpdv=(e2*uv1.x-e1*uv2.x)/determinant;
        tangent=characterUnit(dpdu-n*dot(n,dpdu),tangent);
        bitangent=cross(n,tangent)*(dot(cross(n,tangent),dpdv)<0?-1.:1.);
    }
    strand=bitangent;
    coatNormal=n;
    specularColor=m.specular.xxx;
    if (!m.opticsEnabled) return;
    if (m.characterMaps[9].width)
        coatNormal=characterNormal(n,tangent,bitangent,characterMap(st,m.characterMaps[9]).rg,1.,g,incident);
    if (m.model==ctEye && (m.characterMaps[10].width || m.characterMaps[8].width) &&
        dot(dpdu,dpdu)>1.e-10 && dot(dpdv,dpdv)>1.e-10)
    {
        float height=m.characterMaps[10].width?characterChannel(st,m.characterMaps[10]):1.;
        float iris=m.characterMaps[8].width?characterMap(st,m.characterMaps[8]).r:
            saturate(2*(1-height));
        float3 refracted=refract(incident,coatNormal,1/m.ior);
        float depth=m.irisDepth*iris*height;
        float2 slope=float2(dot(refracted,tangent)/length(dpdu),dot(refracted,bitangent)/length(dpdv));
        st+=clamp(slope*(depth/max(.15,-dot(refracted,coatNormal))),-.05,.05);
    }
    if (m.model==ctEye && m.characterMaps[8].width)
    {
        // R: iris coverage; G: authored pupil; B: radial coordinate in
        // the iris; A: tear-film coverage. A missing mask retains the eye atlas.
        float4 eye=characterMap(st,m.characterMaps[8]);
        if (eye.r>.5)
        {
            float radius=clamp(.28*m.pupilScale,.025,.92);
            float pupil=1-smoothstep(radius-.02,radius+.02,eye.b);
            if (abs(m.pupilScale-1)<.0001) pupil=max(eye.g,pupil);
            else if (eye.b>radius && eye.b<.999)
            {
                // Rescale the iris annulus into its source UVs. In particular
                // a contracting pupil must reveal iris texture, not baked
                // black pupil pixels. B supplies the normalized radius.
                CharacterMapDesc mask=m.characterMaps[8];
                float2 delta=1./float2(mask.width,mask.height);
                float2 gradient=float2(
                    (characterMap(st+float2(delta.x,0),mask).b-characterMap(st-float2(delta.x,0),mask).b)/(2*delta.x),
                    (characterMap(st+float2(0,delta.y),mask).b-characterMap(st-float2(0,delta.y),mask).b)/(2*delta.y));
                float sourceRadius=.28+(eye.b-radius)*(.72/(1-radius));
                float2 remapped=st+gradient*((sourceRadius-eye.b)/max(1.e-6,dot(gradient,gradient)));
                if (characterMap(remapped,mask).r>.5) st=remapped;
            }
            m.model=pupil>.5?ctPupil:ctIris;
        }
        else m.model=ctSclera;
        m.coatWeight*=eye.a;
    }
    if (m.characterMaps[0].width)
        n=characterNormal(n,tangent,bitangent,characterMap(st,m.characterMaps[0]).rg,m.normalStrength,g,incident);
    tangent=characterUnit(tangent-n*dot(n,tangent),tangent);
    bitangent=characterUnit(bitangent-n*dot(n,bitangent),bitangent);
    if (m.characterMaps[6].width)
        n=characterNormal(n,tangent,bitangent,characterMap(st,m.characterMaps[6]).rg,m.detailStrength,g,incident);
    strand=ctIsHair(m.model)?bitangent:tangent;
    if (m.characterMaps[5].width)
    {
        float2 direction=2*characterMap(st,m.characterMaps[5]).rg-1;
        if (dot(direction,direction)>.001) strand=characterUnit(tangent*direction.x+bitangent*direction.y,strand);
    }
    strand=characterUnit(strand-n*dot(n,strand),strand);
    if (m.characterMaps[1].width) m.roughness=clamp(characterChannel(st,m.characterMaps[1]),.035,.99);
    if (m.characterMaps[2].width)
    {
        float3 value=characterMap(st,m.characterMaps[2]).rgb;
        if (m.characterMaps[2].channel&CharacterMapSpecularMultiplier) value*=saturate(m.specular);
        specularColor=clamp(value,.002,.98);
        m.specular=dot(specularColor,float3(.2126,.7152,.0722));
    }
    if (m.characterMaps[3].width) m.metal=saturate(characterChannel(st,m.characterMaps[3]));
    if (m.characterMaps[4].width) m.scattering*=characterChannel(st,m.characterMaps[4]);
    if (m.characterMaps[7].width) m.transmission*=characterChannel(st,m.characterMaps[7]);
    if (ctIsTextile(m.model)) coatNormal=n;
}
float characterFifth(float x) { float a=x*x; return a*a*x; }
float characterGGXDistribution(float a,float nh)
{
    float a2=a*a,d=nh*nh*(a2-1)+1;
    return a2/(3.14159265*d*d);
}
float characterGGX(float a,float nl,float nv,float nh)
{
    float a2=a*a;
    float vis=.5*nl/max(1.e-5,nl*sqrt(nv*nv*(1-a2)+a2)+nv*sqrt(nl*nl*(1-a2)+a2));
    return characterGGXDistribution(a,nh)*vis;
}
static const float skinOilLobeWeight=.28;
static const float skinMaximumDiffusionRadius=.05;
float skinAlpha(float roughness)
{
    float r=clamp(roughness,.035,.99);
    return r*r;
}
float skinOilAlpha(float alpha)
{
    return max(.035*.035,.5*alpha);
}
float skinLayeredGGX(float alpha,float nl,float nv,float nh)
{
    return (1-skinOilLobeWeight)*characterGGX(alpha,nl,nv,nh)+skinOilLobeWeight*characterGGX(skinOilAlpha(alpha),nl,nv,nh);
}
float skinLayeredPdf(float alpha,float nh,float vh)
{
    float d=(1-skinOilLobeWeight)*characterGGXDistribution(alpha,nh)+skinOilLobeWeight*characterGGXDistribution(skinOilAlpha(alpha),nh);
    return d*nh/max(4*vh,1.e-5);
}
float3 skinFresnel(float3 f0,float cosine)
{
    return lerp(f0,1.,characterFifth(1-saturate(cosine)));
}
float skinSpecularProbability(Material m,float3 f0,float nv)
{
    return clamp(dot(skinFresnel(f0,nv),float3(.2126,.7152,.0722))+.77*m.metal,.035,.90);
}
float3 skinSpecularResponse(float3 n,float3 wo,float3 l,Material m,float3 f0)
{
    float nl=saturate(dot(n,l)),nv=max(.001,dot(n,wo));
    if (nl<=0) return 0;
    float3 h=characterUnit(wo+l,n);
    float nh=saturate(dot(n,h)),vh=saturate(dot(wo,h));
    return skinFresnel(f0,vh)*skinLayeredGGX(skinAlpha(m.roughness),nl,nv,nh);
}
// The diffuse path transmits through the dielectric boundary at entry and exit.
float3 skinDiffuseTransport(float3 base,Material m,float3 f0,float nv,float nl)
{
    return base*(1-m.metal)*(1-skinFresnel(f0,nv))*(1-skinFresnel(f0,nl));
}
float3 skinDiffuseResponse(float3 n,float3 l,float3 base,Material m,float3 f0,float nv,float3 profileWeight)
{
    float nl=saturate(dot(n,l));
    return skinDiffuseTransport(base,m,f0,nv,nl)*profileWeight*((1-m.transmission)*nl/3.14159265);
}
float3 characterDirect(float3 n,float3 wo,float3 l,float3 base,Material m,float3 strand,float3 specularColor)
{
    float signedNL=dot(n,l),nl=saturate(signedNL),nv=max(.001,dot(n,wo));
    float3 h=characterUnit(wo+l,n);
    float nh=saturate(dot(n,h)),vh=saturate(dot(wo,h));
    float rough=clamp(m.roughness,.035,.99),a=rough*rough;
    float spec=characterGGX(a,nl,nv,nh);
    float3 irradiance=nl;
    if (m.surface==4)
    {
        // Longitudinal fiber highlights and a broadened secondary lobe. The
        // transmitted lobe absorbs light according to the fiber's color.
        float t=dot(strand,h),width=max(.035,rough*(1-.8*saturate(m.anisotropy)));
        float longitudinal=exp(-.5*t*t/(width*width));
        float shifted=(t-.16)/(width*1.8);
        spec=nl*(.62*longitudinal+.26*exp(-.5*shifted*shifted));
        irradiance=.74*nl+saturate(-signedNL)*saturate(m.transmission)*sqrt(base);
    }
    if (m.surface==5)
    {
        // Charlie microfacet distribution for grazing textile fibers.
        float inverse=1/max(.05,rough),sinTheta=sqrt(saturate(1-nh*nh));
        spec+=saturate(m.sheen)*(2+inverse)*pow(sinTheta,inverse)*nl/(6.2831853*max(1.,4*(nl+nv-nl*nv)));
    }
    float3 f0=lerp(specularColor,base,m.metal);
    float3 fresnel=lerp(f0,1.,characterFifth(1-vh));
    float3 diffuse=m.surface==3?0:base*((1-m.metal)/3.14159265);
    return diffuse*irradiance*(1-fresnel)+fresnel*spec;
}
float characterFresnel(float eta,float cosine)
{
    float f=(eta-1)/(eta+1);return f*f+(1-f*f)*characterFifth(1-saturate(cosine));
}
// Christensen-Burley normalized diffusion: uniformly select one of the color
// bands, then sample its 1/4 short and 3/4 long exponential lobes. The radial
// density already includes the polar Jacobian. Do not clamp the sampled tail.
float characterDiffusion(Material m,float choose,float sample,out float3 weight)
{
    float3 distance=clamp(m.scatteringDistance,.00005,.025);
    float bandAndLobe=3*clamp(choose,0.,.999999);
    uint band=(uint)bandAndLobe;
    float scale=distance[band]*(bandAndLobe-band<.25?1.:3.);
    float radius=-log(max(1.e-6,1-sample))*scale;
    float3 density=.25/distance*(exp(-radius/distance)+exp(-radius/(3*distance)));
    weight=density/max(1.e-12,(density.x+density.y+density.z)/3.);
    return radius;
}
struct SkinSurfaceSample
{
    float3 position, normal, geometric, weight;
    bool displaced;
};
struct SkinHit
{
    uint face;
    float2 uv;
    float distance;
};
