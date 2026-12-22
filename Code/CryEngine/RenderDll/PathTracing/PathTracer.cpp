// Portable CPU implementation. No D3D device, renderer globals or engine allocations.
#include <CryRenderer/IPathTracer.h>
#include <CryRenderer/IRealtimePathTracer.h>
#include "ComputeBackend.h"
#include "SkinOptics.h"
#include "CharacterTransport.h"
#include "GpuScene.h"
#include <chrono>
#ifdef CRY_PATH_TRACING_DXR
#include "DxrBackend.h"
#endif
#ifdef CRY_PATH_TRACING_VULKAN
#include "VulkanBackend.h"
#endif
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <future>
#include <mutex>
#include <numeric>
#include <thread>
#include <utility>

namespace CryPathTracing
{
namespace
{
using V = Float3;
using U = uint32_t;
constexpr float Pi = 3.14159265358979323846f;
constexpr float Eps = .000065f;
V operator+(V a, V b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
V operator-(V a, V b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
V operator-(V a)
{
    return {-a.x, -a.y, -a.z};
}
V operator*(V a, V b)
{
    return {a.x * b.x, a.y * b.y, a.z * b.z};
}
V operator*(V a, float f)
{
    return {a.x * f, a.y * f, a.z * f};
}
float dot(V a, V b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
V cross(V a, V b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
V min3(V a, V b)
{
    return {std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)};
}
V max3(V a, V b)
{
    return {std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)};
}
float peak(V a)
{
    return std::max(a.x, std::max(a.y, a.z));
}
V splat(float x)
{
    return {x, x, x};
}
V normal(V v, V fallback = {0, 0, 1})
{
    float s = dot(v, v);
    return s > 1.e-19f ? v * (1.f / std::sqrt(s)) : fallback;
}
bool valid(V v)
{
    return std::isfinite(dot(v, v)) && dot(v, v) < 1.e16f;
}
float sat(float x)
{
    return std::clamp(x, 0.f, 1.f);
}
float fifth(float x)
{
    float s = x * x;
    return s * s * x;
}
V mix(V a, V b, float f)
{
    return a + (b - a) * f;
}
struct Random
{
    U state;
    float next()
    {
        state = state * 747796405u + 2891336453u;
        U x = ((state >> ((state >> 28) + 4u)) ^ state) * 277803737u;
        return float(((x >> 22u) ^ x) >> 8) * (1.f / 16777216.f);
    }
    V hemisphere(V n)
    {
        float r = std::sqrt(next()), a = 2 * Pi * next();
        V t = normal(cross(n, std::abs(n.z) < .99f ? V{0, 0, 1} : V{1, 0, 0}));
        return t * (r * std::cos(a)) + cross(n, t) * (r * std::sin(a)) + n * std::sqrt(1.f - r * r);
    }
};
struct Ray
{
    V o, d, inv;
    Ray(V p, V v) : o(p), d(v)
    {
        auto reciprocal = [](float x) { return std::abs(x) < 1.e-20f ? std::copysign(1.e20f, x) : 1.f / x; };
        inv = {reciprocal(d.x), reciprocal(d.y), reciprocal(d.z)};
    }
};
struct Box
{
    V lo = splat(1.e30f), hi = splat(-1.e30f);
    void add(V p)
    {
        lo = min3(lo, p);
        hi = max3(hi, p);
    }
    void add(const Box &b)
    {
        lo = min3(lo, b.lo);
        hi = max3(hi, b.hi);
    }
    float area() const
    {
        V e = hi - lo;
        return e.x * e.y + e.y * e.z + e.x * e.z;
    }
    bool hit(const Ray &ray, float far) const
    {
        V a = (lo - ray.o) * ray.inv, b = (hi - ray.o) * ray.inv;
        return std::max(Eps, peak(min3(a, b))) <= std::min(far, -peak(-max3(a, b)));
    }
};
struct Node
{
    Box box;
    U begin = 0, count = 0, right = 0, axis = 0;
};
using Face = SoftwareFace;
struct Hit
{
    U id = 0;
    float distance = 1.e8f, u = 0, v = 0, opacity = 1.f;
    V tex = {1, 1, 1};
};

struct World
{
    Scene scene;
    std::vector<Node> tree;
    std::vector<Face> faces;
    std::vector<V> centres;
    std::vector<Box> boxes;
    std::vector<U> order;
    float linear[256] = {};
    std::atomic<bool> *stop = nullptr;
    bool opticalShadows=false;

    void build(U start, U count, U depth, U workers, std::vector<Node>& nodes)
    {
        if (stop->load(std::memory_order_relaxed)) return;
        U root = U(nodes.size());
        nodes.emplace_back();
        Box bound, centroid;
        for (U i = start; i < start + count; i++)
        {
            bound.add(boxes[order[i]]);
            centroid.add(centres[order[i]]);
        }
        nodes[root].box = bound;
        float best = bound.area() * count;
        int axis = -1;
        float plane = 0;
        if (count > 5 && depth < 54 && !stop->load())
        {
            constexpr int N = 12;
            for (int a = 0; a < 3; a++)
            {
                float x = centroid.lo[a], length = centroid.hi[a] - x;
                if (length < 1.e-7f)
                    continue;
                float scale = N / length;
                Box bins[N];
                U weight[N] = {};
                for (U i = start; i < start + count; i++)
                {
                    U id = order[i];
                    int b = std::clamp(int((centres[id][a] - x) * scale), 0, N - 1);
                    bins[b].add(boxes[id]);
                    ++weight[b];
                }
                Box left, right;
                U n = 0;
                float cost[N] = {};
                for (int k = 0; k < N - 1; k++)
                {
                    if (weight[k])
                        left.add(bins[k]);
                    n += weight[k];
                    cost[k] = n ? left.area() * n : 1.e30f;
                }
                n = 0;
                for (int k = N - 1; k > 0; k--)
                {
                    if (weight[k])
                        right.add(bins[k]);
                    n += weight[k];
                    if (!n)
                        continue;
                    float split = cost[k - 1] + right.area() * n + bound.area() * .6f;
                    if (split < best)
                    {
                        best = split;
                        axis = a;
                        plane = x + k / scale;
                    }
                }
            }
        }
        if (axis >= 0)
        {
            auto it = std::partition(order.begin() + start, order.begin() + start + count,
                                     [&](U i) { return centres[i][axis] < plane; });
            U left = U(it - (order.begin() + start));
            if (left && left < count)
            {
                nodes[root].axis = axis;
                // Partitions own disjoint index ranges. Only the right task
                // needs scratch nodes. Append in fixed DFS order so ties and
                // stochastic alpha tests agree with the serial traversal.
                if (workers > 1 && left >= 16384 && count-left >= 16384)
                {
                    const U l = std::clamp(U((uint64_t(left)*workers+count/2)/count),1u,workers-1);
                    std::future<std::vector<Node>> pending;
                    try
                    {
                        pending = std::async(std::launch::async, [=]()
                        {
                            std::vector<Node> branch;
                            branch.reserve(count-left);
                            build(start+left,count-left,depth+1,workers-l,branch);
                            return branch;
                        });
                    }
                    catch (const std::system_error&) {} // No thread available. Build serially.
                    if (pending.valid())
                    {
                        build(start,left,depth+1,l,nodes);
                        auto branch = pending.get();
                        if (stop->load()) return;
                        const U base = U(nodes.size());
                        nodes[root].right = base;
                        for (auto& node : branch)
                        {
                            if (!node.count) node.right += base;
                            nodes.push_back(node);
                        }
                        return;
                    }
                }
                build(start,left,depth+1,workers,nodes);
                nodes[root].right = U(nodes.size());
                build(start+left,count-left,depth+1,workers,nodes);
                return;
            }
        }
        nodes[root].begin = start;
        nodes[root].count = count;
    }

    bool prepare(U workers)
    {
        opticalShadows=GpuData::HasOpticalShadows(scene);
        for (unsigned i = 0; i < 256; i++)
            linear[i] = std::pow(i / 255.f, 2.2f);
        U n = U(scene.triangles.size());
        order.resize(n);
        centres.resize(n);
        boxes.resize(n);
        std::iota(order.begin(), order.end(), 0);
        tree.reserve(n);
        for (U i = 0; i < n; ++i)
        {
            if ((i & 4095) == 0 && stop->load())
                return false;
            const auto &t = scene.triangles[i];
            if (t.material >= scene.materials.size())
                return false;
            for (U idx : t.i)
            {
                if (idx >= scene.vertices.size())
                    return false;
                const auto &v = scene.vertices[idx];
                if (!valid(v.position) || !valid(v.normal) || !std::isfinite(v.u) || !std::isfinite(v.v))
                    return false;
                boxes[i].add(v.position);
            }
            centres[i] = (boxes[i].lo + boxes[i].hi) * .5f;
        }
        build(0,n,0,workers,tree);
        std::vector<Box>().swap(boxes);
        std::vector<V>().swap(centres);
        if (stop->load()) return false;
        faces.reserve(n);
        for (U t : order)
        {
            const auto& tri = scene.triangles[t];
            const auto& vs = scene.vertices;
            V p = vs[tri.i[0]].position;
            faces.push_back({p, vs[tri.i[1]].position - p, vs[tri.i[2]].position - p, t});
        }
        std::vector<U>().swap(order);
        return !stop->load();
    }

    template<class Map>
    V texture(const Triangle &tri, const Map &mat, float u, float v, bool linearColour, float* alpha) const
    {
        auto &a = scene.vertices[tri.i[0]];
        auto &b = scene.vertices[tri.i[1]];
        auto &c = scene.vertices[tri.i[2]];
        return textureUV(mat,a.u+u*(b.u-a.u)+v*(c.u-a.u),a.v+u*(b.v-a.v)+v*(c.v-a.v),linearColour,alpha);
    }
    template<class Map>
    V textureUV(const Map& mat,float s,float t,bool linearColour,float* alpha) const
    {
        if (!mat.width) return {1,1,1};
        float x = (s - std::floor(s)) * mat.width - .5f, y = (t - std::floor(t)) * mat.height - .5f;
        int ix = int(std::floor(x)), iy = int(std::floor(y));
        float dx = x - ix, dy = y - iy;
        V result = {};
        float opacity = 0;
        for (int k = 0; k < 4; k++)
        {
            U row = U(iy + (k >> 1) + int(mat.height)) % mat.height,
              col = U(ix + (k & 1) + int(mat.width)) % mat.width;
            const uint8_t *p = &mat.rgba[4 * (row * mat.width + col)];
            float w = (k & 1 ? dx : 1.f - dx) * (k & 2 ? dy : 1.f - dy);
            const V sample = linearColour ? V{float(p[0]), float(p[1]), float(p[2])} * (1.f / 255.f)
                                              : V{linear[p[0]], linear[p[1]], linear[p[2]]};
            result = result + sample * w;
            opacity += p[3] * w;
        }
        if (alpha) *alpha *= opacity / 255.f;
        return result;
    }

    bool trace(const Ray &r, Hit &hit, Random &rng, bool shadow = false) const
    {
        U stack[64] = {}, size = 1;
        bool found = false;
        while (size)
        {
            U index = stack[--size];
            const Node &node = tree[index];
            if (!node.box.hit(r, hit.distance))
                continue;
            if (!node.count)
            {
                bool flip = r.d[node.axis] < 0;
                stack[size++] = flip ? index + 1 : node.right;
                stack[size++] = flip ? node.right : index + 1;
                continue;
            }
            for (U j = node.begin; j < node.begin + node.count; j++)
            {
                const auto &f = faces[j];
                V h = cross(r.d, f.d2), s = r.o - f.p;
                float det = dot(f.d1, h);
                if (std::abs(det) < 1.e-12f)
                    continue;
                float inv = 1.f / det;
                float u = dot(s, h) * inv;
                if (u < 0 || u > 1)
                    continue;
                V q = cross(s, f.d1);
                float v = dot(r.d, q) * inv;
                if (v < 0 || u + v > 1)
                    continue;
                float d = dot(f.d2, q) * inv;
                if (d < Eps || d >= hit.distance)
                    continue;
                auto &tri = scene.triangles[f.source];
                const auto &m = scene.materials[tri.material];
                if (shadow && m.surface == Surface::Cornea)
                    continue;
                float alpha = m.surface == Surface::Cornea ? 1.f : m.opacity;
                V colour = {1, 1, 1};
                const bool useAlpha = m.cutoff > 0 || m.surface == Surface::Hair || m.opacity < .999f;
                if (!shadow || useAlpha)
                    colour = texture(tri, m, u, v, m.linearColour, useAlpha ? &alpha : nullptr);
                if (alpha < m.cutoff * .5f || (alpha < .998f && rng.next() > alpha))
                    continue;
                if (shadow)
                    return true;
                hit = {f.source, d, u, v, alpha, colour};
                found = true;
            }
        }
        return found;
    }
    struct SurfaceSample
    {
        Surface surface;
        float roughness,specular,metal,scattering;
        CharacterOptics optics;
        V specularColor;
    };
    struct SkinPoint
    {
        V position,normal,geometric,weight;
        bool displaced=false;
    };

    float channel(const Triangle& f,const CharacterMap& map,float u,float v) const
    {
        float a=1.f;
        const V color=texture(f,map,u,v,true,&a);
        const float values[]={color.x,color.y,color.z,a,dot(color,{.2126f,.7152f,.0722f})};
        const float value=values[std::min(4u,map.channel&7u)];
        return (map.channel&CharacterMapInvert)?1.f-value:value;
    }

    float channelUV(const CharacterMap& map,float s,float t) const
    {
        float a=1.f;
        const V color=textureUV(map,s,t,true,&a);
        const float values[]={color.x,color.y,color.z,a,dot(color,{.2126f,.7152f,.0722f})};
        float value=values[std::min(4u,map.channel&7u)];
        return (map.channel&CharacterMapInvert)?1.f-value:value;
    }

    static V mappedNormal(V n,V t,V b,V color,float strength,V g,V incident)
    {
        V xy={(2*color.x-1)*strength,(2*color.y-1)*strength,0};
        xy=xy*(1.f/std::sqrt(std::max(1.f,dot(xy,xy))));
        V mapped=normal(t*xy.x+b*xy.y+n*std::sqrt(sat(1-dot(xy,xy))),n);
        return dot(mapped,g)>.02f && dot(mapped,incident)<-.005f?mapped:n;
    }

    SurfaceSample shading(const Triangle& f,const Material& source,float& s,float& texT,V g,V incident,
                          V& n,V& tangent,V& coatNormal) const
    {
        SurfaceSample m{source.surface,source.roughness,source.specular,source.metal,source.scattering,source.optics,splat(source.specular)};
        coatNormal=n;
        if (!m.optics.enabled) return m;
        m.optics.model=ResolveCharacterModel(m.surface,m.optics.model);
        const auto& a=scene.vertices[f.i[0]]; const auto& b=scene.vertices[f.i[1]]; const auto& c=scene.vertices[f.i[2]];
        const V e1=b.position-a.position,e2=c.position-a.position;
        const float du1=b.u-a.u,dv1=b.v-a.v,du2=c.u-a.u,dv2=c.v-a.v;
        const float determinant=du1*dv2-dv1*du2;
        V t=normal(cross(n,std::abs(n.z)<.99f?V{0,0,1}:V{1,0,0}),{1,0,0});
        V bitangent=cross(n,t);
        V dpdu={},dpdv={};
        if (std::abs(determinant)>1.e-12f)
        {
            dpdu=(e1*dv2-e2*dv1)*(1.f/determinant);
            dpdv=(e2*du1-e1*du2)*(1.f/determinant);
            t=normal(dpdu-n*dot(n,dpdu),t);
            bitangent=cross(n,t)*(dot(cross(n,t),dpdv)<0?-1.f:1.f);
        }
        const auto& coat=source.Map(CharacterMapSlot::CorneaNormal);
        if (coat.width) coatNormal=mappedNormal(n,t,bitangent,textureUV(coat,s,texT,true,nullptr),1.f,g,incident);
        const auto& height=source.Map(CharacterMapSlot::Height);
        const auto& eyeMask=source.Map(CharacterMapSlot::EyeMask);
        if (m.optics.model==CharacterModel::Eye && (height.width || eyeMask.width) && dot(dpdu,dpdu)>1.e-10f && dot(dpdv,dpdv)>1.e-10f)
        {
            float h=height.width?channelUV(height,s,texT):1.f;
            float iris=eyeMask.width?textureUV(eyeMask,s,texT,true,nullptr).x:sat(2*(1-h));
            float eta=1.f/m.optics.ior,c=-dot(incident,coatNormal);
            V refracted=incident*eta+coatNormal*(eta*c-std::sqrt(std::max(0.f,1-eta*eta*(1-c*c))));
            float distance=m.optics.irisDepth*iris*h/std::max(.15f,-dot(refracted,coatNormal));
            s+=std::clamp(dot(refracted,t)*distance/std::sqrt(dot(dpdu,dpdu)),-.05f,.05f);
            texT+=std::clamp(dot(refracted,bitangent)*distance/std::sqrt(dot(dpdv,dpdv)),-.05f,.05f);
        }
        if (m.optics.model==CharacterModel::Eye && eyeMask.width)
        {
            float wetness=1.f;
            V eye=textureUV(eyeMask,s,texT,true,&wetness);
            if (eye.x>.5f)
            {
                const float radius=std::clamp(.28f*m.optics.pupilScale,.025f,.92f);
                float a=sat((eye.z-(radius-.02f))/.04f);
                float pupil=1-a*a*(3-2*a);
                if (std::abs(m.optics.pupilScale-1)<.0001f) pupil=std::max(eye.y,pupil);
                else if (eye.z>radius && eye.z<.999f)
                {
                    const float dx=1.f/eyeMask.width,dy=1.f/eyeMask.height;
                    const float gx=(textureUV(eyeMask,s+dx,texT,true,nullptr).z-
                                    textureUV(eyeMask,s-dx,texT,true,nullptr).z)/(2*dx);
                    const float gy=(textureUV(eyeMask,s,texT+dy,true,nullptr).z-
                                    textureUV(eyeMask,s,texT-dy,true,nullptr).z)/(2*dy);
                    const float sourceRadius=.28f+(eye.z-radius)*(.72f/(1-radius));
                    const float scale=(sourceRadius-eye.z)/std::max(1.e-6f,gx*gx+gy*gy);
                    const float u=s+gx*scale,v=texT+gy*scale;
                    if (textureUV(eyeMask,u,v,true,nullptr).x>.5f) { s=u;texT=v; }
                }
                m.optics.model=pupil>.5f?CharacterModel::Pupil:CharacterModel::Iris;
            }
            else m.optics.model=CharacterModel::Sclera;
            m.optics.coatWeight*=wetness;
        }
        const auto& normalMap=source.Map(CharacterMapSlot::Normal);
        if (normalMap.width)
            n=mappedNormal(n,t,bitangent,textureUV(normalMap,s,texT,true,nullptr),m.optics.normalStrength,g,incident);
        t=normal(t-n*dot(n,t),t); bitangent=normal(bitangent-n*dot(n,bitangent),bitangent);
        const auto& detail=source.Map(CharacterMapSlot::DetailNormal);
        if (detail.width)
            n=mappedNormal(n,t,bitangent,textureUV(detail,s,texT,true,nullptr),m.optics.detailStrength,g,incident);
        tangent=IsCharacterHair(m.optics.model)?bitangent:t;
        const auto& flow=source.Map(CharacterMapSlot::Flow);
        if (flow.width)
        {
            V c=textureUV(flow,s,texT,true,nullptr);
            float x=2*c.x-1,y=2*c.y-1;
            if (x*x+y*y>.001f) tangent=normal(t*x+bitangent*y,tangent);
        }
        tangent=normal(tangent-n*dot(n,tangent),tangent);
        const auto& rough=source.Map(CharacterMapSlot::Roughness);
        if (rough.width) m.roughness=std::clamp(channelUV(rough,s,texT),.035f,.99f);
        const auto& spec=source.Map(CharacterMapSlot::Specular);
        if (spec.width)
        {
            V value=textureUV(spec,s,texT,true,nullptr);
            if (spec.channel&CharacterMapSpecularMultiplier) value=value*std::clamp(source.specular,0.f,1.f);
            m.specularColor=min3(splat(.98f),max3(splat(.002f),value));
            m.specular=dot(m.specularColor,{.2126f,.7152f,.0722f});
        }
        const auto& metal=source.Map(CharacterMapSlot::Metalness);
        if (metal.width) m.metal=sat(channelUV(metal,s,texT));
        const auto& scatter=source.Map(CharacterMapSlot::Scattering);
        if (scatter.width) m.scattering*=sat(channelUV(scatter,s,texT));
        const auto& transmission=source.Map(CharacterMapSlot::Transmission);
        if (transmission.width) m.optics.transmission*=channelUV(transmission,s,texT);
        if (IsCharacterTextile(m.optics.model)) coatNormal=n;
        return m;
    }

    V visibility(V origin,V direction,float limit,Random& random) const
    {
        if (!opticalShadows)
        {
            Hit h; h.distance=limit;
            return trace(Ray(origin,direction),h,random,true)?V{}:splat(1);
        }
        V result=splat(1);
        for (U layer=0;layer<24;++layer)
        {
            Hit h; h.distance=limit;
            if (limit<=Eps || !trace(Ray(origin,direction),h,random)) return result;
            const auto& f=scene.triangles[h.id];
            const auto& m=scene.materials[f.material];
            if (m.surface!=Surface::Cornea || m.optics.enabled)
            {
                if (!GpuData::OpticalShadows(m)) return {};
                const auto& a=scene.vertices[f.i[0]];const auto& b=scene.vertices[f.i[1]];const auto& c=scene.vertices[f.i[2]];
                V g=normal(cross(b.position-a.position,c.position-a.position));
                auto optics=m.optics;
                const auto& map=m.Map(CharacterMapSlot::Transmission);
                if (map.width) optics.transmission*=channel(f,map,h.u,h.v);
                const auto values=CharacterTransport::Make(m.surface,optics,min3(m.albedo*h.tex,splat(.98f)),
                                                           splat(m.specular),m.roughness,m.metal);
                result=result*CharacterTransport::ctShadowTransmission(values,dot(g,direction));
                if (peak(result)<1.e-5f) return {};
            }
            float advance=h.distance+2*Eps;
            origin=origin+direction*advance;limit-=advance;
        }
        return {};
    }

    static V skinFresnel(V f0,float cosine)
    {
        return mix(f0,splat(1),fifth(1-sat(cosine)));
    }

    static V skinSpecular(V n,V eye,V l,const SurfaceSample& m,V f0)
    {
        const float nl=sat(dot(n,l)),nv=std::max(.001f,dot(n,eye));
        if (nl<=0) return {};
        const V h=normal(eye+l,n);
        const float nh=sat(dot(n,h)),vh=sat(dot(eye,h));
        return skinFresnel(f0,vh)*SkinOptics::LayeredResponse(SkinOptics::Alpha(m.roughness),nl,nv,nh);
    }

    static V skinDiffuseTransport(V base,const SurfaceSample& m,V f0,float nv,float nl)
    {
        return base*(1.f-m.metal)*(splat(1)-skinFresnel(f0,nv))*(splat(1)-skinFresnel(f0,nl));
    }

    static V skinDiffuse(V n,V l,V base,const SurfaceSample& m,V f0,float nv,V profileWeight)
    {
        const float nl=sat(dot(n,l));
        return skinDiffuseTransport(base,m,f0,nv,nl)*profileWeight*((1.f-m.optics.transmission)*nl/Pi);
    }

    SkinPoint sampleSkinPoint(const SurfaceSample& m,U material,V p,V g,V n,V smoothNormal,bool front,Random& random) const
    {
        SkinPoint s{p,n,g,splat(1),false};
        if (!front || m.scattering<=0 || random.next()>=sat(m.scattering*.5f)) return s;

        const float choose=random.next(),u=random.next();
        const auto sample=SkinOptics::SampleDiffusion(m.optics.scatteringDistance,choose,u);
        s.weight=sample.weight;
        s.normal=smoothNormal;
        const float angle=2*Pi*random.next(),radius=sample.radius;
        if (radius<2*Eps || radius>SkinOptics::MaximumDiffusionRadius) return s;

        const float span=std::clamp(.0015f+.5f*radius,.0015f,.012f);
        const V tangent=normal(cross(g,std::abs(g.z)<.99f?V{0,0,1}:V{1,0,0}),{1,0,0});
        const V probe=p+(tangent*std::cos(angle)+cross(g,tangent)*std::sin(angle))*radius+g*span;
        Hit hit;hit.distance=2*span;
        if (!trace(Ray(probe,-g),hit,random) || scene.triangles[hit.id].material!=material) return s;
        const auto& face=scene.triangles[hit.id];
        const auto& a=scene.vertices[face.i[0]];const auto& b=scene.vertices[face.i[1]];const auto& c=scene.vertices[face.i[2]];
        const V geometry=normal(cross(b.position-a.position,c.position-a.position),g);
        if (dot(geometry,g)<.5f) return s;
        s.position=probe-g*hit.distance;
        s.geometric=geometry;
        s.normal=normal(a.normal*(1-hit.u-hit.v)+b.normal*hit.u+c.normal*hit.v,geometry);
        if (dot(s.normal,geometry)<0) s.normal=-s.normal;
        s.displaced=true;
        return s;
    }

    V skinLightTerm(V p,V g,V lightPosition,const AreaLight& light,V response,Random& random) const
    {
        if (peak(response)<1.e-6f) return {};
        const V delta=lightPosition-p,centre=light.centre-p;
        const float ds=dot(delta,delta),distance=std::sqrt(ds);
        if (distance<.001f) return {};
        const float fade=light.range>0.f?sat((light.range-std::sqrt(dot(centre,centre)))*5.f/light.range):1.f;
        if (fade==0.f) return {};
        const V visible=visibility(p+g*(2*Eps),delta*(1.f/distance),distance-2*Eps,random);
        return response*light.radiance*visible*(fade*fade/(ds+.35f*light.radius*light.radius));
    }

    V skinLighting(const SurfaceSample& m,U material,V base,V f0,V p,V g,V n,V eye,float viewCos,bool front,
                   const SkinPoint& s,const AreaLight& light,V lightPosition,Random& random) const
    {
        const V delta=lightPosition-p;
        const float distance=std::sqrt(dot(delta,delta));
        if (distance<.001f) return {};
        const V l=delta*(1.f/distance);
        V response=skinSpecular(n,eye,l,m,f0);
        const V scatteredDirection=normal(lightPosition-s.position,l);
        const V diffuse=skinDiffuse(s.normal,scatteredDirection,base,m,f0,viewCos,s.weight);
        if (!s.displaced) response=response+diffuse;
        V result=skinLightTerm(p,g,lightPosition,light,response,random);
        if (s.displaced) result=result+skinLightTerm(s.position,s.geometric,lightPosition,light,diffuse,random);

        // Backlighting must reach the opposite face of the same skin material.
        // The measured distance and the authored optical minimum determine the attenuation.
        if (front && m.optics.transmission>0 && dot(g,l)<-.005f)
        {
            const V scales=SkinOptics::Distances(m.optics.scatteringDistance);
            const float limit=std::min(distance-2*Eps,std::min(SkinOptics::MaximumDiffusionRadius,std::max(.002f,m.optics.thickness+12.f*peak(scales))));
            const V inside=p-g*(2*Eps);
            Hit hit;hit.distance=limit;
            if (limit>4*Eps && trace(Ray(inside,l),hit,random) && scene.triangles[hit.id].material==material)
            {
                const auto& f=scene.triangles[hit.id];
                const V exitP=inside+l*hit.distance;
                const V outward=normal(cross(scene.vertices[f.i[1]].position-scene.vertices[f.i[0]].position,
                                             scene.vertices[f.i[2]].position-scene.vertices[f.i[0]].position),-g);
                const V exitDirection=normal(lightPosition-exitP,l);
                const float exitCos=sat(dot(outward,exitDirection));
                if (exitCos>0)
                {
                    const V offset=exitP-p;
                    const float thickness=std::max(m.optics.thickness,std::sqrt(dot(offset,offset)));
                    const V attenuation{std::exp(-thickness/scales.x),std::exp(-thickness/scales.y),std::exp(-thickness/scales.z)};
                    const V transmission=skinDiffuseTransport(base,m,f0,viewCos,exitCos)*attenuation*(m.optics.transmission*exitCos/Pi);
                    result=result+skinLightTerm(exitP,outward,lightPosition,light,transmission,random);
                }
            }
        }
        return result;
    }

    static V brdf(V n, V eye, V l, V base, const SurfaceSample &m, V tangent)
    {
        float nl = dot(n, l), nv = std::max(.001f, dot(n, eye));
        bool hair = m.surface == Surface::Hair, skin = m.surface == Surface::Skin;
        if (nl <= 0 && !hair && !skin)
            return {};
        V h = normal(eye + l, n);
        float nh = sat(dot(n, h)), vh = sat(dot(eye, h));
        float rough = m.optics.enabled?std::clamp(m.roughness,.035f,.99f):std::clamp(m.roughness, .06f, .97f);
        float alpha = rough * rough;
        auto ggx = [&](float a)
        {
            float a2 = a * a, d = nh * nh * (a2 - 1) + 1;
            float nl1 = sat(nl);
            float g = nl1 * std::sqrt(nv * nv * (1 - a2) + a2) + nv * std::sqrt(nl1 * nl1 * (1 - a2) + a2);
            return a2 / (Pi * d * d) * .5f * nl1 / std::max(1.e-5f, g);
        };
        float reflectance = ggx(alpha);
        if (skin)
            reflectance = reflectance * .72f + ggx(.085f) * .28f;
        if (hair)
        {
            float th = dot(tangent, h);
            if (m.optics.enabled)
            {
                const float width=std::max(.035f,rough*(1-.8f*sat(m.optics.anisotropy)));
                const float shifted=(th-.16f)/(width*1.8f);
                reflectance=sat(nl)*(.62f*std::exp(-.5f*th*th/(width*width))+.26f*std::exp(-.5f*shifted*shifted));
            }
            else reflectance=sat(nl)*(.48f*std::exp(-95.f*th*th)+.22f*std::exp(-38.f*(th-.17f)*(th-.17f)));
        }
        V spec = mix(m.specularColor, base, m.metal);
        V fresnel = mix(spec, splat(1), fifth(1 - vh));
        V diffuse = base * ((1.f - m.metal) / Pi);
        if (m.surface == Surface::Cornea)
            diffuse = {};
        V irradiance = splat(sat(nl));
        if (skin)
        {
            irradiance=mix(irradiance,V{sat((nl+.32f)/1.32f),sat((nl+.14f)/1.14f),sat((nl+.08f)/1.08f)},sat(.43f*m.scattering));
        }
        if (hair)
            irradiance = m.optics.enabled?splat(.74f*sat(nl))+V{std::sqrt(base.x),std::sqrt(base.y),std::sqrt(base.z)}*(sat(-nl)*sat(m.optics.transmission)):
                splat(.74f*sat(nl)+.25f*sat(-nl)+.06f);
        if (m.surface == Surface::Textile)
        {
            if (m.optics.enabled)
            {
                const float inverse=1/std::max(.05f,rough),sine=std::sqrt(sat(1-nh*nh)),nL=sat(nl);
                reflectance+=sat(m.optics.sheen)*(2+inverse)*std::pow(sine,inverse)*nL/(2*Pi*std::max(1.f,4*(nL+nv-nL*nv)));
            }
            else reflectance+=fifth(1-vh)*.35f*sat(nl);
        }
        return diffuse * irradiance * (splat(1) - fresnel) + fresnel * reflectance;
    }

    V radiance(Ray r, Random &random, U limit, V &firstNormal, float &depth, V &albedo, float indirectGain) const
    {
        V result = {}, weight = splat(1);
        float mediumIor=1.f;
        for (U bounce = 0; bounce < limit; ++bounce)
        {
            Hit hit;
            if (!trace(r, hit, random))
            {
                result = result + weight * scene.sky * (.8f + .2f * r.d.z);
                break;
            }
            auto &f = scene.triangles[hit.id];
            const auto &source = scene.materials[f.material];
            auto &a = scene.vertices[f.i[0]];
            auto &b = scene.vertices[f.i[1]];
            auto &c = scene.vertices[f.i[2]];
            V p = r.o + r.d * hit.distance;
            V u = b.position - a.position, v = c.position - a.position;
            V geom = normal(cross(u, v));
            bool front = dot(geom, r.d) < 0;
            if (!front)
                geom = -geom;
            V n = normal(a.normal * (1 - hit.u - hit.v) + b.normal * hit.u + c.normal * hit.v, geom);
            if (dot(n, geom) < 0)
                n = -n;
            if (dot(n, r.d) > -.005f)
                n = geom;
            const V smoothNormal=n;
            V tangent = normal(v * (b.u - a.u) - u * (c.u - a.u), normal(u)),coatNormal=n;
            const float originalU=a.u+hit.u*(b.u-a.u)+hit.v*(c.u-a.u);
            const float originalV=a.v+hit.u*(b.v-a.v)+hit.v*(c.v-a.v);
            float texU=originalU,texV=originalV;
            const auto m=shading(f,source,texU,texV,geom,r.d,n,tangent,coatNormal);
            if (!bounce)
            {
                firstNormal = n;
                depth = hit.distance;
            }
            V base = min3(source.albedo*(texU!=originalU || texV!=originalV?
                textureUV(source,texU,texV,source.linearColour,nullptr):hit.tex),splat(.98f));
            const bool advanced=m.optics.enabled && CharacterTransport::ctUsesBsdf(U(m.optics.model));
            const bool opticalInterface=m.optics.enabled && IsCharacterInterface(m.optics.model);
            float fiberOffset=0.f;
            if (advanced && IsCharacterHair(m.optics.model))
                fiberOffset=2.f*(m.optics.strandRibbon?texU-std::floor(texU):random.next())-1.f;
            auto optics=CharacterTransport::Make(m.surface,m.optics,base,m.specularColor,m.roughness,m.metal,fiberOffset,m.scattering);
            if (advanced && CharacterTransport::ctIsEye(optics.model) && mediumIor>1.01f) optics.coatWeight=0.f;
            const auto opticalFrame=CharacterTransport::ctFrame(n,tangent,coatNormal,-r.d);
            const bool backlit=advanced && CharacterTransport::ctBacklights(optics);
            const bool skin=m.optics.enabled && m.surface==Surface::Skin;
            const V f0=mix(m.specularColor,base,m.metal);
            const float skinViewCos=std::max(.0001f,-dot(smoothNormal,r.d));
            SkinPoint skinPoint{p,n,geom,splat(1),false};
            if (skin) skinPoint=sampleSkinPoint(m,f.material,p,geom,n,smoothNormal,front,random);
            if (!bounce)
                albedo = base;
            V emission = source.emission;
            const auto& glow = source.softwareEmittance;
            if (glow.width)
            {
                float mask = 1.f;
                V colour = texture(f, glow, hit.u, hit.v, true, &mask);
                emission = emission * colour * mask;
            }
            result = result + weight * emission;
            // Next-event estimation. Sample each softbox at the first surface.
            U count = U(scene.lights.size());
            U trials = bounce ? std::min(1u, count) : count;
            for (U i = 0; i < trials; i++)
            {
                auto &light = scene.lights[bounce ? std::min(count - 1, U(random.next() * count)) : i];
                V centre = light.centre - p;
                float fade = 1.f;
                if (light.range > 0.f)
                {
                    fade = std::clamp((light.range-std::sqrt(dot(centre,centre)))*5.f/light.range,0.f,1.f);
                    if (fade == 0.f && !skin) continue;
                }
                V axis = normal(centre);
                V disk = random.hemisphere(axis);
                V delta = centre + (disk - axis * dot(axis, disk)) * light.radius;
                float ds = dot(delta, delta), distance = std::sqrt(ds);
                if (distance < .001f)
                    continue;
                V l = delta * (1.f / distance);
                if (skin)
                {
                    const V value=skinLighting(m,f.material,base,f0,p,geom,n,-r.d,skinViewCos,front,skinPoint,light,p+delta,random);
                    result=result+min3(weight*value*(bounce?float(count):1.f),splat(bounce?.76f:3.5f));
                    continue;
                }
                V value;
                if (advanced) value=CharacterTransport::ctEvaluate(optics,opticalFrame,l).value;
                else if (opticalInterface)
                    value=CharacterTransport::ctInterfaceReflection(optics,CharacterTransport::ctFrame(coatNormal,tangent,coatNormal,-r.d),
                                                                    l,front,mediumIor);
                else value=brdf(n,-r.d,l,base,m,tangent);
                if (peak(value) < .00001f)
                    continue;
                const float side=backlit && dot(geom,l)<0.f?-1.f:1.f;
                const V visible=visibility(p+geom*(2*Eps*side),l,distance-2*Eps,random);
                V contribution = weight * light.radiance * value * visible * (fade*fade) *
                                 ((bounce ? float(count) : 1.f) / (ds + .35f * light.radius * light.radius));
                // Keep the established radiance cap after the light proposal weight.
                result = result + min3(contribution, splat(bounce ? .76f : 3.5f));
            }
            V next;
            if (opticalInterface)
            {
                const float pick=random.next(),q=random.next(),v=random.next();
                const auto ray=CharacterTransport::ctSampleInterface(optics,CharacterTransport::ctFrame(coatNormal,tangent,coatNormal,-r.d),
                                                                    front,mediumIor,pick,q,v);
                next=ray.direction;weight=weight*ray.weight;mediumIor=ray.ior;
                if (peak(ray.weight)<=0.f) break;
            }
            else if (advanced)
            {
                const float selector=random.next(),q=random.next(),v=random.next(),extra=random.next();
                const auto ray=CharacterTransport::ctSample(optics,opticalFrame,selector,q,v,extra);
                next=ray.direction;weight=weight*ray.weight;
                if (ray.pdf<=0.f || (!backlit && dot(geom,next)<=0.f)) break;
            }
            else if (m.surface == Surface::Cornea)
            {
                const float ior=m.optics.enabled?m.optics.ior:1.376f;
                float eta = front ? 1.f / ior : ior;
                float cosI = sat(-dot(n, r.d)), k = 1.f - eta * eta * (1 - cosI * cosI);
                const float f0=(ior-1)/(ior+1),fresnel=f0*f0+(1-f0*f0)*fifth(1-cosI);
                const bool reflect=k<=0 || (m.optics.enabled&&random.next()<fresnel);
                next = reflect?r.d+n*(2*cosI):r.d*eta+n*(eta*cosI-std::sqrt(std::max(0.f,k)));
                weight = weight * (m.optics.enabled?(reflect?1.f:.99f):.975f);
            }
            else
            {
                float chance = skin?std::clamp(dot(skinFresnel(f0,skinViewCos),{.2126f,.7152f,.0722f})+.77f*m.metal,.035f,.90f):
                    std::clamp(m.specular + .77f * m.metal, .035f, .90f);
                if (random.next() < chance)
                {
                    // Trowbridge-Reitz distributed microfacet half-vector.
                    float a2 = std::pow(std::max(.07f, m.roughness), 4.f);
                    float sampleA2=a2;
                    if (skin)
                    {
                        float alpha=SkinOptics::Alpha(m.roughness);
                        if (random.next()<SkinOptics::OilLobeWeight) alpha=SkinOptics::OilAlpha(alpha);
                        sampleA2=alpha*alpha;
                    }
                    V d = random.hemisphere(n);
                    float z = dot(d, n), slope = std::sqrt(sampleA2);
                    V h = normal((d - n * z) * slope + n * z);
                    float vh = -dot(r.d, h);
                    next = r.d + h * (2 * vh);
                    if (dot(geom, next) <= 0 || vh <= 0)
                        break;
                    float nv = std::max(.0001f, -dot(r.d, n)), nl = std::max(.0001f, dot(n, next));
                    if (skin)
                    {
                        const float alpha=SkinOptics::Alpha(m.roughness),nh=sat(dot(n,h));
                        const float response=SkinOptics::LayeredResponse(alpha,nl,std::max(.001f,nv),nh);
                        weight=weight*skinFresnel(f0,vh)*(response/std::max(1.e-8f,chance*SkinOptics::LayeredPdf(alpha,nh,vh)));
                    }
                    else
                    {
                        float g = 4 * nl * vh /
                                  std::max(1.e-5f, dot(n, h) * (nv + std::sqrt(nv * nv * (1 - a2) + a2)) *
                                                       (nl + std::sqrt(nl * nl * (1 - a2) + a2)));
                        weight = weight * mix(f0, splat(1), fifth(1 - sat(vh))) * (g / chance);
                    }
                }
                else
                {
                    if (skin)
                    {
                        p=skinPoint.position;geom=skinPoint.geometric;n=skinPoint.normal;
                    }
                    next = random.hemisphere(n);
                    if (dot(geom, next) < 0)
                        next = next - geom * (2 * dot(geom, next));
                    if (skin)
                        weight=weight*skinDiffuseTransport(base,m,f0,skinViewCos,sat(dot(n,next)))*skinPoint.weight*((1.f-m.optics.transmission)/(1.f-chance));
                    else
                        weight = weight * base * ((1.f - m.metal) * (1.f - m.specular) / (1.f - chance));
                }
            }
            // Bound pathological glossy paths before sampling the next emitter.
            weight = min3(weight, splat((skin||advanced||opticalInterface)?3.f:1.35f));
            if (!bounce) weight = weight * indirectGain;
            if (bounce >= 2)
            {
                float survive = std::clamp(peak(weight), .1f, .95f);
                if (random.next() > survive)
                    break;
                weight = weight * (1.f / survive);
            }
            r = Ray(p + geom * (dot(next, geom) > 0 ? 2 * Eps : -2 * Eps), normal(next));
        }
        return valid(result) ? min3(result, splat(16)) : V{};
    }
};

struct Renderer final : IPathTracer
{
    Renderer(Backend choice, const uint8_t* uuid) : backend(choice), pinned(uuid != nullptr)
    {
        if (uuid) std::copy_n(uuid, adapterId.size(), adapterId.begin());
    }
    const Backend backend;
    const bool pinned;
    std::array<uint8_t, 16> adapterId{};
    VulkanStats stats;
    ComputeStats computeStats;
    std::atomic<U> completed{0};
    U GetCompletedSamples() const override { return completed.load(std::memory_order_relaxed); }
    ComputeStats GetComputeStats() const override
    {
        std::lock_guard<std::mutex> guard(mutex);
        return computeStats;
    }
    VulkanStats GetVulkanStats() const override
    {
        std::lock_guard<std::mutex> guard(mutex);
        return stats;
    }
    std::atomic<Device> device{Device::Pending};
    std::atomic<bool> running{false};
    std::thread worker;
    mutable std::mutex mutex;
    std::atomic<bool> stop{false}, failed{false};
    Image ready;
    Device GetDevice() const override { return device.load(); }
    void RequestCancel() override { stop = true; }
    bool IsRunning() const override { return running.load(); }
    ~Renderer() override
    {
        Cancel();
    }
    void Cancel() override
    {
        stop = true;
        if (worker.joinable())
            worker.join();
        std::lock_guard<std::mutex> guard(mutex);
        ready = {};
    }
    bool Poll(Image &out) override
    {
        std::lock_guard<std::mutex> guard(mutex);
        if (ready.samples && ready.samples != out.samples)
            out = ready;
        return !failed && !stop;
    }
    bool Start(Scene &&scene, const Settings &cfg) override
    {
        Cancel();
        completed = 0;
        if (cfg.filterRadius > 2 || !(cfg.filterStrength >= 0 && cfg.filterStrength <= 1) ||
            !(cfg.indirectGain >= 0 && cfg.indirectGain <= 2)) return false;
        if (!cfg.width || !cfg.height || cfg.width > 4096 || cfg.height > 4096 || !cfg.samples ||
            cfg.samples > 4096 || !cfg.bounces || cfg.bounces > 24 || scene.triangles.empty() ||
            scene.triangles.size() > 12000000 || !std::isfinite(cfg.exposure) || std::abs(cfg.exposure) > 16 ||
            !(scene.camera.verticalFov > 0 && scene.camera.verticalFov < 170))
            return false;
        if (!valid(scene.sky) || !valid(scene.camera.eye) || !valid(scene.camera.forward) ||
            !valid(scene.camera.right) || !valid(scene.camera.up))
            return false;
        for (const auto &light : scene.lights)
            if (!valid(light.centre) || !std::isfinite(dot(light.radiance, light.radiance)) ||
                !std::isfinite(light.radius) || light.radius < 0 || !std::isfinite(light.range) || light.range < 0)
                return false;
        auto validMap = [](const auto& map)
        {
            return (!map.width)==(!map.height) && map.width<=8192 && map.height<=8192 &&
                   map.rgba.size()==size_t(map.width)*map.height*4;
        };
        for (const auto &m : scene.materials)
        {
            if (!validMap(m) || !validMap(m.softwareEmittance) || !valid(m.softwareEmittance.radiance) ||
                (!m.softwareEmittance.enabled && m.softwareEmittance.width) || !valid(m.albedo) || !valid(m.emission) ||
                !(m.opacity >= 0 && m.opacity <= 1) || !std::isfinite(m.roughness) || !std::isfinite(m.specular) ||
                !std::isfinite(m.metal) || !std::isfinite(m.cutoff) || !std::isfinite(m.scattering))
                return false;
            if (!GpuData::ValidOptics(m)) return false;
            for (size_t slot=0;slot<m.characterMaps.size();++slot)
            {
                const auto& map=m.characterMaps[slot];
                if (!validMap(map)||!ValidCharacterMapChannel(static_cast<CharacterMapSlot>(slot),map.channel)) return false;
            }
        }
        {
            std::lock_guard<std::mutex> guard(mutex);
            stats = {};
            computeStats = {};
        }
        stop = false;
        failed = false;
        device = Device::Pending;
        running = true;
        try
        {
            worker = std::thread(
                [this, cfg, input = std::move(scene)]() mutable
                {
                    try
                    {
                        Render(std::move(input), cfg);
                    }
                    catch (...)
                    {
                        failed = true;
                    }
                    running = false;
                });
        }
        catch (...)
        {
            running = false;
            failed = true;
            return false;
        }
        return true;
    }

    void Render(Scene &&scene, const Settings &s)
    {
        const bool automatic = backend == Backend::Auto || backend == Backend::VulkanAuto;
        const auto publish = [&](Image&& image)
        {
            // Progress-only notifications have no pixels. A zero count is
            // the reset between an unsuccessful device and its fallback.
            completed.store(image.samples, std::memory_order_relaxed);
            if (image.samples && image.rgba.empty()) return;
            std::lock_guard<std::mutex> guard(mutex);
            ready = std::move(image);
        };
        if (backend != Backend::CPU && backend != Backend::Compute)
        {
            // The CPU builder validates vertices as it constructs the BVH.
            // Inline queries bypass it, so reject invalid streams before upload.
            for (const auto& v : scene.vertices)
                if (!valid(v.position) || !valid(v.normal) || !std::isfinite(v.u) || !std::isfinite(v.v))
                {
                    failed = true;
                    return;
                }
            bool useVulkan = backend == Backend::Vulkan || backend == Backend::VulkanAuto;
#ifndef _WIN32
            useVulkan |= backend == Backend::Auto;
#endif
            // The viewport's native backend gets first choice. Never replace
            // an explicitly pinned Vulkan device with a different adapter.
            const auto hardware = [&](bool vulkan)
            {
                if (vulkan)
                {
#ifdef CRY_PATH_TRACING_VULKAN
                    VulkanStats result;
                    const bool completed = RenderVulkan(scene,s,stop,device,publish,
                                                        pinned ? adapterId.data() : nullptr,result);
                    std::lock_guard<std::mutex> guard(mutex);
                    stats = result;
                    return completed;
#else
                    device = Device::NoVulkan;
                    return false;
#endif
                }
#ifdef CRY_PATH_TRACING_DXR
                return RenderDXR(scene,s,stop,device,publish);
#else
                device = Device::NoDXR;
                return false;
#endif
            };
            if (hardware(useVulkan) || stop) return;
            if (!automatic)
            {
                failed = true;
                return;
            }
            publish({});
#if defined(_WIN32) && (defined(CRY_PATH_TRACING_DXR) || defined(CRY_PATH_TRACING_VULKAN))
            if (!pinned)
            {
                if (hardware(!useVulkan) || stop) return;
                publish({});
            }
#endif
        }
#ifndef CRY_PATH_TRACING_COMPUTE
        if (backend == Backend::Compute)
        {
            device = Device::NoCompute;
            failed = true;
            return;
        }
#endif
        using Clock = std::chrono::steady_clock;
        [[maybe_unused]] const auto start = Clock::now();
        device = Device::Pending;
        // Apply renderer-unit conversion only after hardware has declined.
        // Standalone scenes already specify emission in linear radiance.
        for (auto& m : scene.materials)
            if (m.softwareEmittance.enabled) m.emission = m.softwareEmittance.radiance;
        World world;
        world.scene = std::move(scene);
        world.stop = &stop;
        U workers = 1;
#ifdef CRY_PATH_TRACING_COMPUTE
        const bool tryCompute = backend == Backend::Compute || (automatic && !pinned);
        if (tryCompute)
            workers = std::clamp(s.threads ? s.threads : std::thread::hardware_concurrency()/2,1u,8u);
#endif
        if (!world.prepare(workers))
        {
            failed = true;
            return;
        }
#ifdef CRY_PATH_TRACING_COMPUTE
        if (tryCompute)
        {
            ComputeStats result;
            bool complete = false;
            try
            {
                std::vector<ComputeNode> nodes;
                nodes.reserve(world.tree.size());
                for (const auto& n : world.tree)
                {
                    if (stop) return;
                    nodes.push_back({n.box.lo, n.count ? n.begin : n.right,
                                     n.box.hi, n.count ? (0x80000000u | n.count) : n.axis});
                }
                result.bvhMs = std::chrono::duration<double,std::milli>(Clock::now()-start).count();
                complete = RenderCompute(world.scene,s,nodes,world.faces,stop,device,publish,result);
            }
            catch (...) { device = Device::ComputeError; }
            {
                std::lock_guard<std::mutex> guard(mutex);
                computeStats = result;
            }
            if (complete || stop) return;
            if (!automatic)
            {
                failed = true;
                return;
            }
            // A device may fail after publishing a pass. Never mix samples.
            publish({});
        }
#endif
        device = Device::CPU;
        const Camera &c = world.scene.camera;
        float scale = 2.f * std::tan(c.verticalFov * Pi / 360.f) / s.height;
        const U width = s.width, height = s.height, pixels = width * height;
        std::vector<V> sum(pixels), guide(pixels), albedo(pixels);
        std::vector<float> depth(pixels);
        const U threads =
            std::clamp(s.threads ? s.threads : std::max(1u, std::thread::hardware_concurrency() * 3 / 4), 1u, 32u);
        const float gain = std::exp2(s.exposure);
        for (U sample = 1; sample <= s.samples && !stop; sample++)
        {
            const CameraOffset offset = CameraPoint(sample-1);
            std::atomic<U> top{0};
            auto tile = [&]()
            {
                while (!stop)
                {
                    const U y = top++;
                    if (y >= height)
                        break;
                    for (U x = 0; x < width; ++x)
                    {
                        U id = x + y * width;
                        U seed = id * 9781u + s.seed * 13007u;
                        Random rng{seed + sample * 6271u};
                        float jx = rng.next(), jy = rng.next();
                        if (s.stratifySoftwareCamera)
                        {
                            Random shift{seed + 6271u};
                            jx = float(U(shift.next()*16777216.f) ^ offset.x) / 16777216.f;
                            jy = float(U(shift.next()*16777216.f) ^ offset.y) / 16777216.f;
                        }
                        float dx = (float(x) + jx - .5f * width) * scale;
                        float dy = (.5f * height - float(y) - jy) * scale;
                        Ray camera(c.eye, normal(c.forward + c.right * dx + c.up * dy));
                        V n = {}, base = {};
                        float z = 1.e7f;
                        sum[id] = sum[id] + world.radiance(camera, rng, s.bounces, n, z, base, s.indirectGain);
                        albedo[id] = albedo[id] + base;
                        if (sample == 1)
                        {
                            guide[id] = n;
                            depth[id] = z;
                        }
                    }
                }
            };
            std::vector<std::thread> team;
            try
            {
                for (U i = 1; i < threads; ++i)
                    team.emplace_back(tile);
            }
            catch (...)
            {
            }
            tile();
            for (auto &t : team)
                t.join();
            if (stop)
                return;
            completed.store(sample, std::memory_order_relaxed);
            if (sample != s.samples && (sample & (sample - 1)))
                continue;
            Image film;
            film.samples = sample;
            film.rgba.resize(pixels * 4);
            auto encode = [](float x)
            {
                x = std::max(0.f, x);
                float mapped = sat((x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f));
                return uint8_t(255.f * std::pow(mapped, 1.f / 2.2f) + .5f);
            };
            // Edge-aware display filter. Never feed filtered pixels back into accumulation.
            for (U y = 0; y < height; ++y)
                for (U x = 0; x < width; ++x)
                {
                    U id = y * width + x;
                    V color = sum[id];
                    float total = 1;
                    const int radius = int(s.filterRadius);
                    if (s.filterCPU && s.filterStrength > 0 && x > 1 && y > 1 && x + 2 < width && y + 2 < height)
                    {
                        for (int j = -radius; j <= radius; j++)
                            for (int i = -radius; i <= radius; i++)
                            {
                                if (!(i || j))
                                    continue;
                                U other = id + j * width + i;
                                float w =
                                    sat((dot(guide[other], guide[id]) - .66f) * 3.f) *
                                    sat(1.f - std::abs(depth[id] - depth[other]) / (.024f * depth[id] + .001f));
                                if (w <= 0)
                                    continue;
                                V delta = (albedo[other] - albedo[id]) * (1.f / sample);
                                V diff = (sum[other] - sum[id]) * (1.f / sample);
                                w /= (1.f + .32f * (i * i + j * j)) *
                                     (1.f + 155.f * dot(delta, delta) + .09f * sample * dot(diff, diff));
                                total += w;
                                color = color + sum[other] * w;
                            }
                    }
                    if (s.filterStrength < 1.f) color = mix(sum[id]*total, color, s.filterStrength);
                    color = color * (gain / (total * sample));
                    auto *p = film.rgba.data() + 4 * id;
                    p[0] = encode(color.x);
                    p[1] = encode(color.y);
                    p[2] = encode(color.z);
                    p[3] = 255;
                }
            std::lock_guard<std::mutex> guard(mutex);
            ready = std::move(film);
        }
    }
};
} // namespace

#if defined(CRY_PATH_TRACING_COMPUTE) || defined(CRY_PATH_TRACING_VULKAN_COMPUTE)
// Partition SAH in the initial world pose. Multiple identical meshes in a
// rigid batch overlap exactly in bind space even when placed metres apart.
// Using bind coordinates would produce leaves spanning the entire scene
// after refit. These points select the splits only. The GPU writes all
// dynamic bounds, including the very first frame, from the actual skin.
static V InitialPosition(const LiveVertex& vertex, const std::vector<Float4>& palette)
{
    const Float4* base = palette.data()+vertex.palette;
    auto xyz = [](const Float4& v) -> V { return {v.x,v.y,v.z}; };
    V p = vertex.position;
    if (vertex.deformed)
        p = xyz(base[vertex.deformed]);
    else if (vertex.weights || vertex.extraWeights)
    {
        V a{}, b{}, linear{};
        float aw = 0, bw = 0, sum = 0;
        for (U j=0;j<8;++j)
        {
            float weight = float(vertex.Weight(j));
            if (!weight) continue;
            U joint = vertex.Joint(j);
            const auto& q = base[4+joint*2];
            const auto& d = base[5+joint*2];
            if (vertex.linear)
            {
                V local = p+xyz(base[3]), axis = xyz(q), dual = xyz(d);
                linear = linear + (local + (cross(axis,cross(axis,local)+local*q.w) +
                    dual*q.w-axis*d.w+cross(axis,dual))*2.f)*weight;
                sum += weight;
                continue;
            }
            if (dot(xyz(q),a)+q.w*aw<0) weight = -weight;
            a = a + xyz(q)*weight;
            b = b + xyz(d)*weight;
            aw += q.w*weight;
            bw += d.w*weight;
        }
        const float norm = dot(a,a)+aw*aw;
        if (vertex.linear && sum>0)
            p = linear*(1.f/255.f);
        else if (norm>1.e-8f)
        {
            p = p+xyz(base[3]);
            p = p+(cross(a,cross(a,p)+p*aw)+b*aw-a*bw+cross(a,b))*(2.f/norm);
        }
    }
    if (base[3].w>.5f) p={};
    return {dot(xyz(base[0]),p)+base[0].w,dot(xyz(base[1]),p)+base[1].w,dot(xyz(base[2]),p)+base[2].w};
}

bool BuildLiveTree(const Scene& scene, const LiveGeometry& geometry, LiveTree& out)
{
    // Build independent SAH subtrees in the initial pose. After skinning, only
    // nodes in modified partitions and their common ancestors need a refit.
    // A single DFS address space avoids nested per-ray traversal stacks.
    struct Range { U begin, count, owner; V centre{}; };
    std::vector<Range> ranges;
    const U n = U(scene.triangles.size());
    U start = geometry.staticTriangles;
    if (!n || start>n || geometry.parts.size()>128) return false;
    if (start) ranges.push_back({0,start,129});
    if (geometry.parts.empty() && start<n) ranges.push_back({start,n-start,0});
    else
    {
        for (U i=0;i<geometry.parts.size();++i)
        {
            const U size = geometry.parts[i].triangles;
            if (!size || size>n-start) return false;
            ranges.push_back({start,size,i});
            start += size;
        }
        if (start!=n) return false;
    }
    std::atomic<bool> cancel{false};
    World world;
    world.stop = &cancel;
    world.boxes.resize(n);
    world.centres.resize(n);
    world.order.resize(n);
    std::iota(world.order.begin(),world.order.end(),0u);
    const size_t dynamic = scene.vertices.size()-geometry.bind.size();
    std::vector<V> posed;
    posed.reserve(geometry.bind.size());
    for (const auto& v : geometry.bind)
        posed.push_back(InitialPosition(v,geometry.palette));
    for (U i=0;i<n;++i)
    {
        auto& box = world.boxes[i];
        for (U index : scene.triangles[i].i)
        {
            if (index>=scene.vertices.size()) return false;
            V point = index<dynamic ? scene.vertices[index].position : posed[index-dynamic];
            if (!valid(point)) return false;
            box.add(point);
        }
        world.centres[i] = (box.lo+box.hi)*.5f;
    }
    std::vector<V>().swap(posed);
    // Keep each draw's original palette and face IDs. Group nearby partitions
    // in traversal order instead of grouping by the raster material order.
    for (auto& range : ranges)
    {
        Box bounds;
        for (U i=0;i<range.count;++i) bounds.add(world.boxes[range.begin+i]);
        range.centre=(bounds.lo+bounds.hi)*.5f;
    }
    std::array<std::vector<LiveTree::Job>,55> levels;
    auto& nodes = world.tree;
    nodes.reserve(n);
    const U workers = std::clamp(std::thread::hardware_concurrency()/2,1u,8u);
    auto schedule = [&](auto&& self, U id, U part) -> U
    {
        const auto& node = nodes[id];
        const U level = node.count ? 0 : 1+std::max(self(self,id+1,part),self(self,node.right,part));
        levels[level].push_back({id,part});
        return level;
    };
    auto build = [&](auto&& self, U first, U count, U depth) -> U
    {
        const U root = U(nodes.size());
        if (count==1)
        {
            const auto& r = ranges[first];
            world.build(r.begin,r.count,depth,workers,nodes);
            return schedule(schedule,root,r.owner);
        }
        Box centres;
        for (U i=0;i<count;++i) centres.add(ranges[first+i].centre);
        const V span=centres.hi-centres.lo;
        U axis=span.x>span.y ? 0 : 1;
        if (span.z>span[axis]) axis=2;
        std::stable_sort(ranges.begin()+first,ranges.begin()+first+count,
            [axis](const Range& a,const Range& b){return a.centre[axis]<b.centre[axis];});
        nodes.emplace_back();
        nodes[root].axis=axis;
        const U left = count/2;
        const U a = self(self,first,left,depth+1);
        nodes[root].right = U(nodes.size());
        const U b = self(self,first+left,count-left,depth+1);
        const U level = std::max(a,b)+1;
        levels[level].push_back({root,128});
        return level;
    };
    build(build,0,U(ranges.size()),0);
    out.order = std::move(world.order);
    out.nodes.reserve(nodes.size());
    for (const auto& node : nodes)
        out.nodes.push_back({node.box.lo,node.count ? node.begin : node.right,
                             node.box.hi,node.count ? 0x80000000u|node.count : node.axis});
    for (const auto& level : levels)
    {
        if (level.empty()) continue;
        out.schedule.insert(out.schedule.end(),level.begin(),level.end());
        out.levelEnds.push_back(U(out.schedule.size()));
    }
    return true;
}
#endif
#ifndef CRY_PATH_TRACING_COMPUTE
std::unique_ptr<IRealtimePathTracer> CreateComputeRealtimePathTracer() { return {}; }
#endif

#ifndef CRY_PATH_TRACING_VULKAN
#if defined(_WIN64) || (defined(__linux__) && !defined(__ANDROID__))
void* LivePathFactory::TryCreateDevice(void*, void*, const void*, const void*, uint32_t&) { return nullptr; }
#endif
std::unique_ptr<IRealtimePathTracer> LivePathFactory::Create() { return {}; }
std::unique_ptr<IRealtimePathTracer> CreateRealtimePathTracer() { return {}; }
#endif
#ifndef CRY_PATH_TRACING_VULKAN_COMPUTE
std::unique_ptr<IRealtimePathTracer> LivePathFactory::CreateSoftware() { return {}; }
std::unique_ptr<IRealtimePathTracer> CreateVulkanComputeRealtimePathTracer() { return {}; }
#endif
#ifndef CRY_PATH_TRACING_DXR
std::unique_ptr<IRealtimePathTracer> CreateDxrRealtimePathTracer() { return {}; }
#endif
#ifndef CRY_PATH_TRACING_D3D12_COMPUTE
std::unique_ptr<IRealtimePathTracer> CreateD3D12ComputeRealtimePathTracer() { return {}; }
#endif
DeviceSupport ProbePathTracingDevices()
{
    DeviceSupport devices;
#ifdef CRY_PATH_TRACING_COMPUTE
    try { devices.compute = SupportsCompute(); } catch (...) {}
#endif
#ifdef CRY_PATH_TRACING_DXR
    try { devices.dxr = SupportsDXR(); } catch (...) {}
#endif
#ifdef CRY_PATH_TRACING_D3D12_COMPUTE
    try { devices.d3d12Compute = SupportsD3D12Compute(); } catch (...) {}
#endif
#ifdef CRY_PATH_TRACING_VULKAN
    try { devices.vulkan = SupportsRayQuery(devices.nrd); } catch (...) {}
#endif
#ifdef CRY_PATH_TRACING_VULKAN_COMPUTE
    try { devices.vulkanCompute = SupportsVulkanCompute(); } catch (...) {}
#endif
    return devices;
}

std::unique_ptr<IPathTracer> CreatePathTracer(Backend backend, const uint8_t* vulkanUuid)
{
    return std::make_unique<Renderer>(backend, vulkanUuid);
}
} // namespace CryPathTracing
