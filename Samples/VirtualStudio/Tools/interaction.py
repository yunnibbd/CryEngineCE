"""Fixed 120 Hz manipulation, damping and contact proxies in studio space."""
from math import copysign,dist,exp,sqrt
from world import resolve,xyz,rot,turn,factors,position,locked,people,ancestry
from manipulators import LINKS
from viewport import Projection,dot,shifted,clamp
STEP=1/120
UNIT=((1.,0.,0.),(0.,1.,0.),(0.,0.,1.))


def proxy(node,p):
    size=node.get('bounds',{'chair':(.5,.51,1.1),'sedan':(1.98,4.44,1.3)}.get(node['kind'],(1.,1.,1.)))
    center=xyz(p)
    q=rot(p)
    half=tuple(.5*v*scale for v,scale in zip(size,factors(p)))
    if node['kind'] in ('chair','sedan'):center=shifted(center,turn(q,(0,0,half[2])))
    axes=tuple(turn(q,v) for v in UNIT)
    return center,half,axes,node['kind']=='ball'


def width(box,axis):
    return box[1][0] if box[3] else sum(h*abs(dot(a,axis)) for h,a in zip(box[1],box[2]))


def cross(a,b):
    return a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]


def overlap(a,b):
    # SAT for two boxes. For sphere / OBB add the direction to the nearest feature.
    delta=shifted(a[0],b[0],-1)
    if a[3] and b[3]:axes=[delta if dot(delta,delta)>1e-10 else UNIT[2]]
    elif a[3] or b[3]:
        box,ball=(b,a) if a[3] else (a,b)
        axes=list(box[2])
        d=shifted(ball[0],box[0],-1)
        for axis,h in zip(box[2],box[1]):d=shifted(d,axis,-clamp(dot(axis,d),-h,h))
        axes.append(d)
    else:axes=[*a[2],*b[2],*(cross(u,v) for u in a[2] for v in b[2])]
    best=1e20
    normal=None
    for axis in axes:
        size=sqrt(dot(axis,axis))
        if size<1e-6:continue
        unit=tuple(v/size for v in axis)
        depth=width(a,unit)+width(b,unit)-abs(dot(unit,delta))
        if depth<=0:return
        if depth<best:
            normal=tuple(k*copysign(1.,dot(unit,delta)) for k in unit)
            best=depth
    if normal:return normal,best


def localize(p,parent):
    return position(parent,p,True) if parent else p


def root_transform(doc,s,key,pos):
    p=doc.state[key]
    parent=s.get(doc.nodes[key]['parent'])
    p.update(zip('xyz',localize(pos,parent)))
    s[key].update(zip('xyz',pos))


def sphere(point,r):return point,(r,r,r),UNIT,True


class Interaction:
    def __init__(self):
        self.play=False
        self.local=False
        self.mode='移动'
        self.drag=None
        self.linear={}
        self.angular={}
        self.follow={}
        self.accum=0.
        self.contacts=set()
        self.steps=0

    def begin(self,app,x,y,w,h):
        s=resolve(app.s)
        doc=app.doc
        cam=Projection(s,w,h)
        picks=[]
        for n,node in doc.nodes.items():
            p=s[n]
            if not p['visible'] or locked(doc.nodes,n):continue
            if app.tab=='抓取' and node['kind'] in ('group','person','light'):continue
            axes=(None,)
            if n in app.selection and app.tab=='层级':axes=tuple(turn(rot(p),v) if self.local else v for v in UNIT)+(None,)
            for axis in axes:
                origin=xyz(p)
                if axis:origin=shifted(origin,axis,.36)
                elif node['kind']=='person':origin=shifted(origin,UNIT[2],p['size'])
                elif node['kind'] in ('chair','sedan'):origin=proxy(node,p)[0]
                q=cam.screen(origin)
                if not q:continue
                d=dist(q[:2],(x,y))
                size=16 if axis else clamp(.24*cam.scale/q[2],17,80)
                if d<size:picks.append((int(not axis),d/size,q[2],n,axis))
        if not picks:return
        _,_,depth,n,axis=min(picks,key=lambda t:t[:3])
        if n not in app.selection:app.selection={n}
        if n in people(s):app.active=n
        if not app.recording:app.pause()
        doc.checkpoint()
        is_grab=app.tab=='抓取'
        roots={i for i in app.selection if i in doc.nodes and not locked(doc.nodes,i)
               and not app.selection.intersection(list(ancestry(doc.nodes,i))[1:])}
        if not roots:roots={n}
        self.drag=(n,cam,x,y,depth,axis,s,roots,is_grab)
        if is_grab:
            app.s[n]['dynamic']=1
            self.play=True
            self.follow[n]=(xyz(s[n]),s[n]['angle'])
        app.message.set('拖动调整，Shift 沿镜头深度移动')

    def move(self,app,x,y,along=False):
        n,cam,x0,y0,depth,axis,initial,roots,grab=self.drag
        delta=cam.displacement(x-x0,y-y0,depth,along)
        if axis:
            start=cam.screen(xyz(initial[n]))
            end=cam.screen(shifted(xyz(initial[n]),axis,.36))
            if start and end:
                d=shifted(end[:2],start[:2],-1)
                amount=dot((x-x0,y-y0),d)*.36/max(25,dot(d,d))
                delta=tuple(v*amount for v in axis)
        if grab:
            if self.mode=='旋转':self.follow[n]=(xyz(initial[n]),initial[n]['angle']+(x-x0)*.7)
            else:self.follow[n]=(shifted(xyz(initial[n]),delta),initial[n]['angle'])
            return
        if app.snap:delta=tuple(round(v,1) for v in delta)
        for k in roots:
            base=initial[k]
            p=app.s[k]
            if self.mode=='移动':
                pos=shifted(xyz(base),delta)
                parent=initial.get(app.doc.nodes[k]['parent'])
                p.update(zip('xyz',localize(pos,parent)))
            elif self.mode=='旋转':
                key='angle'
                if axis and app.doc.nodes[k]['kind'] not in ('person','group'):
                    axes=[turn(rot(initial[n]),v) if self.local else v for v in UNIT]
                    key=('pitch','roll','angle')[axes.index(axis)]
                p[key]=(base[key]+(x-x0-y+y0)*.55+180)%360-180
                if key=='angle':
                    center=xyz(initial[n])
                    delta_q=rot(dict(angle=p[key]-base[key]))
                    pos=shifted(center,turn(delta_q,shifted(xyz(base),center,-1)))
                    p.update(zip('xyz',localize(pos,initial.get(app.doc.nodes[k]['parent']))))
            else:
                key='size' if 'size' in p else 'scale'
                factor=exp(clamp((x-x0-y+y0)*.006,-3,3))
                p[key]=clamp(base[key]*factor,.5,1.6) if key=='size' else clamp(base[key]*factor,.01,80)
        app.send()

    def release(self,app):
        if self.drag:
            n=self.drag[0]
            self.follow.pop(n,None)
            self.drag=None
            app.send(True)

    def advance(self,doc,dt,joints):
        if not self.play:return False
        self.accum+=clamp(dt,0,.125)
        count=int((self.accum+1e-10)/STEP)
        self.accum-=count*STEP
        if not count:return False
        s=resolve(doc.state)
        bodies=[k for k,n in doc.nodes.items() if n['kind'] not in ('person','group','light') and s[k]['visible']]
        moving={k:1/s[k]['mass'] for k in bodies if s[k]['dynamic'] and not locked(doc.nodes,k)}
        self.contacts.clear()
        self.linear={k:v for k,v in self.linear.items() if k in bodies}
        self.angular={k:v for k,v in self.angular.items() if k in moving}
        for k in bodies:
            if k not in moving:self.linear[k]=(0,0,0)
            else:self.linear.setdefault(k,(0,0,0))
        for _ in range(count):
            self.steps+=1
            for k in moving:
                p=s[k]
                v=self.linear[k]
                spin=self.angular.get(k,0)
                if k in self.follow:
                    goal,angle=self.follow[k]
                    v=shifted(v,shifted(goal,xyz(p),-1),STEP*p['stiffness'])
                    v=tuple(x*exp(-STEP*p['drag']) for x in v)
                    spin+=((angle-p['angle']+180)%360-180)*STEP*p['spin']
                else:v=shifted(v,UNIT[2],-9.81*STEP)
                spin*=exp(-STEP*p['angularDrag'])
                self.angular[k]=spin
                doc.state[k]['angle']+=spin*STEP
                p['angle']+=spin*STEP
                v=tuple(clamp(x,-12,12) for x in v)
                root_transform(doc,s,k,shifted(xyz(p),v,STEP))
                self.linear[k]=v
            boxes={k:proxy(doc.nodes[k],s[k]) for k in bodies}
            def push(k,delta):
                root_transform(doc,s,k,shifted(xyz(s[k]),delta))
                boxes[k]=proxy(doc.nodes[k],s[k])
            for _iteration in range(3):
                for k,inv in moving.items():
                    p=s[k]
                    v=self.linear[k]
                    clearance=boxes[k][0][2]-width(boxes[k],UNIT[2])
                    if clearance<0:
                        push(k,(0,0,-clearance))
                        drag=exp(-STEP*10*p['friction'])
                        v=(v[0]*drag,v[1]*drag,-p['bounce']*v[2] if v[2]<-.16 else max(0,v[2]))
                    if p['collision']:
                        for other in bodies:
                            if other==k or not s[other]['collision'] or (other in moving and other<k):continue
                            hit=overlap(boxes[k],boxes[other])
                            if not hit:continue
                            self.contacts.add(frozenset((k,other)))
                            normal,depth=hit
                            inv2=moving.get(other,0)
                            share=inv/(inv+inv2)
                            push(k,tuple(a*depth*share for a in normal))
                            v2=self.linear[other]
                            impulse=max(0,-dot(shifted(v,v2,-1),normal))*(1+min(p['bounce'],s[other]['bounce']))
                            v=shifted(v,normal,impulse*share)
                            if inv2:
                                push(other,tuple(-a*depth*(1-share) for a in normal))
                                self.linear[other]=shifted(v2,normal,-impulse*(1-share))
                        for actor,points in joints.items():
                            if actor not in s or not s[actor]['visible'] or not s[actor]['interaction']:continue
                            for i,j in LINKS:
                                a,b=points[i],points[j]
                                edge=shifted(b,a,-1)
                                ratio=dot(shifted(boxes[k][0],a,-1),edge)/max(1e-7,dot(edge,edge))
                                center=shifted(a,edge,clamp(ratio,0,1))
                                r=(.157 if j==1 else .107 if j==2 else .07 if j>8 else .05)*s[actor]['size']
                                hit=overlap(boxes[k],sphere(center,r))
                                if not hit:continue
                                normal,depth=hit
                                self.contacts.add(frozenset((k,actor)))
                                push(k,tuple(a*depth for a in normal))
                                v=shifted(v,normal,max(0,-dot(normal,v)))
                    self.linear[k]=v
        return bool(moving)
