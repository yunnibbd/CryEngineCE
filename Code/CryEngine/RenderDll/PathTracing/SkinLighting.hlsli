// Shared skin surface sampling and direct lighting. The caller supplies
// characterSurfaceHit, characterVisibility and characterPosition for its traversal.
static const float skinRayOffset=.00013;

SkinSurfaceSample sampleSkinSurface(Material m,uint materialId,float3 p,float3 g,float3 n,float3 smoothNormal,
                                    bool front,uint lane,inout uint state)
{
    SkinSurfaceSample s;
    s.position=p;s.geometric=g;s.normal=n;s.weight=1.;s.displaced=false;
    if (!front || m.scattering<=0 || random(state)>=saturate(m.scattering*.5)) return s;

    float choose=random(state),u=random(state);
    float radius=characterDiffusion(m,choose,u,s.weight);
    // Preserve the spectral PDF correction even when a nearby surface cannot
    // be reached. The out-of-patch energy falls back to the local diffuse lobe.
    s.normal=smoothNormal;
    float angle=6.2831853*random(state);
    if (radius<skinRayOffset || radius>skinMaximumDiffusionRadius) return s;

    float span=clamp(.0015+.5*radius,.0015,.012);
    float3 tangent=characterUnit(cross(g,abs(g.z)<.99?float3(0,0,1):float3(1,0,0)),float3(1,0,0));
    float3 probe=p+(tangent*cos(angle)+cross(g,tangent)*sin(angle))*radius+g*span;
    SkinHit hit;
    if (!characterSurfaceHit(probe,-g,2*span,lane,state,hit) || faces[hit.face].w!=materialId) return s;
    uint4 face=faces[hit.face];
    Vertex a=vertices[face.x],b=vertices[face.y],c=vertices[face.z];
    float3 geometry=characterUnit(cross(characterPosition(b)-characterPosition(a),characterPosition(c)-characterPosition(a)),g);
    // Avoid transferring energy through opposing surfaces and folded skin.
    if (dot(geometry,g)<.5) return s;
    s.position=probe-g*hit.distance;
    s.geometric=geometry;
    s.normal=characterUnit(a.normal*(1-hit.uv.x-hit.uv.y)+b.normal*hit.uv.x+c.normal*hit.uv.y,geometry);
    if (dot(s.normal,geometry)<0) s.normal=-s.normal;
    s.displaced=true;
    return s;
}

float3 skinLightTerm(float3 p,float3 g,float3 lightPosition,Light light,float3 response,uint lane,inout uint state)
{
    if (max(response.x,max(response.y,response.z))<1.e-6) return 0;
    float3 delta=lightPosition-p;
    float distanceSquared=dot(delta,delta),dist=sqrt(distanceSquared);
    if (dist<.001) return 0;
    float fade=light.range>0?saturate((light.range-length(light.centre-p))*5/light.range):1.;
    if (fade==0) return 0;
    float3 visibility=characterVisibility(p+g*skinRayOffset,delta/dist,dist-skinRayOffset,lane,state);
    return response*light.radiance*visibility*(fade*fade/(distanceSquared+.35*light.radius*light.radius));
}

float3 skinLighting(Material m,uint materialId,float3 base,float3 f0,float3 p,float3 g,float3 n,float3 wo,
                    float viewCos,bool front,SkinSurfaceSample s,Light light,float3 lightPosition,uint lane,inout uint state)
{
    float3 delta=lightPosition-p;
    float distance=length(delta);
    if (distance<.001) return 0;
    float3 l=delta/distance;
    float3 response=skinSpecularResponse(n,wo,l,m,f0);
    float3 scatteredDirection=characterUnit(lightPosition-s.position,l);
    float3 diffuse=skinDiffuseResponse(s.normal,scatteredDirection,base,m,f0,viewCos,s.weight);
    if (!s.displaced) response+=diffuse;
    float3 result=skinLightTerm(p,g,lightPosition,light,response,lane,state);
    if (s.displaced) result+=skinLightTerm(s.position,s.geometric,lightPosition,light,diffuse,lane,state);

    // Thin backlighting is allowed only after a ray exits the same skin
    // material. Use its measured thickness and the authored optical minimum.
    if (front && m.transmission>0 && dot(g,l)<-.005)
    {
        float3 scales=clamp(m.scatteringDistance,.00005,.025);
        float limit=min(distance-skinRayOffset,min(skinMaximumDiffusionRadius,max(.002,m.thickness+12*max(scales.x,max(scales.y,scales.z)))));
        float3 inside=p-g*skinRayOffset;
        SkinHit exitHit;
        if (limit>2*skinRayOffset && characterSurfaceHit(inside,l,limit,lane,state,exitHit) && faces[exitHit.face].w==materialId)
        {
            uint4 f=faces[exitHit.face];
            float3 exitP=inside+l*exitHit.distance;
            float3 outward=characterUnit(cross(characterPosition(vertices[f.y])-characterPosition(vertices[f.x]),
                                                characterPosition(vertices[f.z])-characterPosition(vertices[f.x])),-g);
            float3 exitDirection=characterUnit(lightPosition-exitP,l);
            float exitCos=saturate(dot(outward,exitDirection));
            if (exitCos>0)
            {
                float thickness=max(m.thickness,length(exitP-p));
                float3 transmission=skinDiffuseTransport(base,m,f0,viewCos,exitCos)*exp(-thickness/scales)*(m.transmission*exitCos/3.14159265);
                result+=skinLightTerm(exitP,outward,lightPosition,light,transmission,lane,state);
            }
        }
    }
    return result;
}
