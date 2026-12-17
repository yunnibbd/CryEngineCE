"""Swept limb volumes in metres. Use finite segments, including their end caps."""
from math import sqrt,exp
from manipulators import LINKS
from world import xyz,locked
from viewport import shifted,dot,clamp


def delta(a,b):return shifted(a,b,-1)


def segment_pair(a,b,c,d):
    u,v,w=delta(b,a),delta(d,c),delta(a,c)
    aa,ab,bb,ac,bc=dot(u,u),dot(u,v),dot(v,v),dot(u,w),dot(v,w)
    det=aa*bb-ab*ab
    x=clamp((ab*bc-bb*ac)/det,0,1) if det>1e-12 else 0.
    y=clamp((bc+ab*x)/max(bb,1e-12),0,1)
    x=clamp((ab*y-ac)/max(aa,1e-12),0,1)
    return shifted(a,u,x),shifted(c,v,y)


def closest_box(a,b,box):
    # The squared distance to an OBB is quadratic between slab crossings.
    if box[3]:return segment_pair(a,b,box[0],box[0])[0]
    u=delta(b,a)
    w=delta(a,box[0])
    axes=[(dot(w,v),dot(u,v),h) for v,h in zip(box[2],box[1])]
    knots=sorted([0.,1.]+[t for x,d,h in axes if abs(d)>1e-9 for t in ((-h-x)/d,(h-x)/d) if 0<t<1])
    best=1e20
    time=0.
    for l,r in zip(knots,knots[1:]):
        active=[(x-clamp(x+d*(l+r)*.5,-h,h),d) for x,d,h in axes if abs(x+d*(l+r)*.5)>h]
        t=clamp(-sum(x*d for x,d in active)/max(1e-12,sum(d*d for x,d in active)),l,r)
        dist=sum(max(0.,abs(x+d*t)-h)**2 for x,d,h in axes)
        if dist<best:best,time=dist,t
    return shifted(a,u,time)


def shell(p,points):
    scale=p['size']
    hip=clamp(1+p['build']*.13+p['width']*.1,.75,1.3)
    for (i,j),r in zip(LINKS,(.135*hip,.085,.085,.058,.049,.085,.058,.049,.087,.094,.064,.087,.094,.064)):
        yield points[i],points[j],r*scale,j
    for i,r in ((0,.156*hip),(2,.11),(5,.059),(8,.059),(11,.076),(14,.076)):
        yield points[i],points[i],r*scale,i


def bounds(links):
    ranges=[]
    for a,b,r,j in links:
        ranges.append(tuple((min(x,y)-r,max(x,y)+r) for x,y in zip(a,b)))
    return ranges


def apart(a,b):return any(hi<u or lo>v for (lo,hi),(u,v) in zip(a,b))


def deepest(left,right):
    ext=bounds(right)
    hit=None
    best=0.
    for (a,b,r,i),box in zip(left,bounds(left)):
        for (c,d,s,j),other in zip(right,ext):
            if apart(box,other):continue
            p,q=segment_pair(a,b,c,d)
            diff=delta(p,q)
            distance=sqrt(dot(diff,diff))
            depth=r+s-distance
            if depth>best:
                best=depth
                hit=(diff,depth,i,j)
    return hit


def step(sim,doc,s,points,boxes,moving,dt):
    from interaction import root_transform,proxy,overlap,sphere
    actors=list(points)
    inverse={n:0 if locked(doc.nodes,n) or n in (doc.state.baked or {}) else 1/(58*s[n]['size']**3) for n in actors}
    def offset(n,amount):
        if not inverse[n]:return
        root_transform(doc,s,n,shifted(xyz(s[n]),amount))
        points[n]=[shifted(q,amount) for q in points[n]]
    def normal(d,a,b):
        length=sqrt(dot(d,d))
        if length<1e-7:return (1.,0.,0.) if a<b else (-1.,0.,0.)
        return tuple(x/length for x in d)
    for n in actors:
        v=sim.momentum.get(n,(0.,0.,0.))
        if inverse[n] and dot(v,v)>1e-9:
            v=tuple(x*exp(-8*dt) for x in v)
            offset(n,tuple(dt*x for x in v))
        sim.momentum[n]=v
    for k,a in enumerate(actors):
        for b in actors[k+1:]:
            if not inverse[a]+inverse[b]:continue
            if abs(points[a][0][0]-points[b][0][0])>1.35*(s[a]['size']+s[b]['size']):continue
            hit=deepest(list(shell(s[a],points[a])),list(shell(s[b],points[b])))
            if not hit:continue
            d,depth,i,j=hit
            sim.contacts.add(frozenset((a,b)))
            sim.last_contact=(a,i,b,j,depth)
            # Keep feet grounded. Resolve vertical coincidences along the line between roots.
            gap=delta(points[a][0],points[b][0])
            if d[0]**2+d[1]**2<1.e-9 or dot(d[:2],gap[:2])<=0:d=gap
            axis=normal((d[0],d[1],0),a,b)
            share=inverse[a]/(inverse[a]+inverse[b])
            correction=min(.028,max(0.,depth-.0001)*.72)
            offset(a,tuple(x*share*correction for x in axis))
            offset(b,tuple(-x*(1-share)*correction for x in axis))
            vn=dot(delta(sim.momentum[a],sim.momentum[b]),axis)
            impulse=max(0.,min(.38,correction*12)-vn)
            sim.momentum[a]=shifted(sim.momentum[a],axis,impulse*share)
            sim.momentum[b]=shifted(sim.momentum[b],axis,-impulse*(1-share))
        for k,box in boxes.items():
            if not s[k]['collision'] or not (moving.get(k) or inverse[a]):continue
            if any(abs(x-y)>1.4*s[a]['size']+sum(box[1]) for x,y in zip(points[a][0],box[0])):continue
            best=None
            for left,right,r,j in shell(s[a],points[a]):
                center=closest_box(left,right,box)
                hit=overlap(box,sphere(center,r))
                if hit and (not best or best[1]<hit[1]):best=(*hit,j)
            if not best:continue
            axis,depth,j=best
            sim.last_contact=(a,j,k,-1,depth)
            sim.contacts.add(frozenset((a,k)))
            # The actor controller is planar. Use its projected inverse mass.
            inv=moving.get(k,0)
            denom=inv+inverse[a]*(1.-axis[2]**2)
            if denom<1.e-9:continue
            planar=(axis[0],axis[1],0.)
            # A dynamic prop must be able to leave a deep overlap in one
            # substep. Cap only the displacement assigned to the controller.
            actor_step=min(.045,depth*inverse[a]/denom)
            prop_step=max(0.,depth-actor_step*dot(planar,planar))
            offset(a,tuple(-x*actor_step for x in planar))
            v=dot(delta(sim.linear[k],sim.momentum[a]),axis)
            impulse=max(0,min(.48,depth*8)-v)/denom
            sim.momentum[a]=shifted(sim.momentum[a],planar,-inverse[a]*impulse)
            if inv:
                root_transform(doc,s,k,shifted(xyz(s[k]),axis,prop_step))
                boxes[k]=proxy(doc.nodes[k],s[k])
                sim.linear[k]=shifted(sim.linear[k],axis,impulse*inv)
