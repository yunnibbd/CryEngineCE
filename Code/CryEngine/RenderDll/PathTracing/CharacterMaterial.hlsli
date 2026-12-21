// Shared by the SM5 software and ray-query hardware integrators.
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
    return (map.channel&8)!=0?1-value:value;
}
float3 characterUnit(float3 v,float3 fallback)
{
    return dot(v,v)>1.e-16?normalize(v):fallback;
}
void characterMaterial(inout Material m,float2 st,float3 e1,float3 e2,float2 uv1,float2 uv2,
                       float3 g,float3 incident,inout float3 n,out float3 strand,out float3 specularColor)
{
    float3 tangent=characterUnit(cross(n,abs(n.z)<.99?float3(0,0,1):float3(1,0,0)),float3(1,0,0));
    float3 bitangent=cross(n,tangent);
    float determinant=uv1.x*uv2.y-uv1.y*uv2.x;
    if (abs(determinant)>1.e-12)
    {
        float3 t=(e1*uv2.y-e2*uv1.y)/determinant;
        float3 b=(e2*uv1.x-e1*uv2.x)/determinant;
        tangent=characterUnit(t-n*dot(n,t),tangent);
        bitangent=cross(n,tangent)*(dot(cross(n,tangent),b)<0?-1.:1.);
    }
    strand=bitangent;
    specularColor=m.specular.xxx;
    if (!m.opticsEnabled) return;
    if (m.characterMaps[0].width)
    {
        float2 xy=(2*characterMap(st,m.characterMaps[0]).rg-1)*m.normalStrength;
        xy*=rsqrt(max(1.,dot(xy,xy)));
        float3 mapped=characterUnit(tangent*xy.x+bitangent*xy.y+n*sqrt(saturate(1-dot(xy,xy))),n);
        if (dot(mapped,g)>.02 && dot(mapped,incident)<-.005) n=mapped;
        strand=characterUnit(bitangent-n*dot(n,bitangent),bitangent);
    }
    if (m.characterMaps[1].width) m.roughness=clamp(characterChannel(st,m.characterMaps[1]),.035,.99);
    if (m.characterMaps[2].width)
    {
        specularColor=clamp(characterMap(st,m.characterMaps[2]).rgb,.002,.98);
        m.specular=dot(specularColor,float3(.2126,.7152,.0722));
    }
    if (m.characterMaps[3].width) m.metal=saturate(characterChannel(st,m.characterMaps[3]));
    if (m.characterMaps[4].width) m.scattering*=characterChannel(st,m.characterMaps[4]);
}
float characterFifth(float x) { float a=x*x; return a*a*x; }
float characterGGX(float a,float nl,float nv,float nh)
{
    float a2=a*a,d=nh*nh*(a2-1)+1;
    float vis=.5*nl/max(1.e-5,nl*sqrt(nv*nv*(1-a2)+a2)+nv*sqrt(nl*nl*(1-a2)+a2));
    return a2/(3.14159265*d*d)*vis;
}
float3 characterDirect(float3 n,float3 wo,float3 l,float3 base,Material m,float3 strand,float3 specularColor)
{
    float signedNL=dot(n,l),nl=saturate(signedNL),nv=max(.001,dot(n,wo));
    float3 h=characterUnit(wo+l,n);
    float nh=saturate(dot(n,h)),vh=saturate(dot(wo,h));
    float rough=clamp(m.roughness,.035,.99),a=rough*rough;
    float spec=characterGGX(a,nl,nv,nh);
    float3 irradiance=nl;
    if (m.surface==1)
    {
        spec=.72*spec+.28*characterGGX(.085,nl,nv,nh);
        float3 wrap=saturate(m.scatteringDistance/.005);
        irradiance=lerp(irradiance,saturate((signedNL+wrap)/(1+wrap)),saturate(m.scattering*.5));
        irradiance+=saturate(-signedNL)*exp(-m.thickness/max(.00005,m.scatteringDistance))*saturate(m.transmission);
    }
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
// Sample one of the three exponential diffusion profiles, then evaluate the
// RGB profile divided by the mixture PDF. Units are metres.
float characterDiffusion(Material m,float choose,float sample,out float3 weight)
{
    float3 distance=clamp(m.scatteringDistance,.00005,.025);
    float radius=min(.025,-log(max(1.e-6,1-sample))*distance[min(2u,(uint)(choose*3))]);
    float3 density=exp(-radius/distance)/distance;
    weight=density/max(1.e-6,(density.x+density.y+density.z)/3.);
    return radius;
}
