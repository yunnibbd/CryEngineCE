"""Direct manipulation in the game viewport. Pixel coordinates use its own client rectangle."""
import math
from manipulators import TIPS,pin,transform
from studio_model import camera_view
from world import people,resolve,position
from blend import is_locked

def shifted(p,q,k=1):
    return tuple(a+k*b for a,b in zip(p,q))

def dot(p,q):return sum(a*b for a,b in zip(p,q))
def clamp(x,l,h):return max(l,min(h,x))

class Projection:
    def __init__(self,state,width,height):
        v=camera_view(state)
        a,t=map(math.radians,(v['yaw'],v['pitch']))
        c,s=math.cos(a),math.sin(a)
        self.right=(c,s,0)
        self.forward=(-s*math.cos(t),c*math.cos(t),-math.sin(t))
        self.up=(-s*math.sin(t),c*math.sin(t),math.cos(t))
        self.eye=shifted((v['x'],v['y'],v['z']),self.forward,-clamp(v['distance'],.35,24))
        self.scale=.5*height/math.tan(math.radians(clamp(v['fov'],16,80))*.5)
        self.origin=(width*.5,height*.5)

    def screen(self,point):
        d=shifted(point,self.eye,-1)
        depth=dot(d,self.forward)
        if depth<=.025:return None
        return (self.origin[0]+dot(d,self.right)*self.scale/depth,
                self.origin[1]-dot(d,self.up)*self.scale/depth,depth)

    def displacement(self,dx,dy,depth,along):
        f=depth/self.scale
        return shifted(tuple(k*dx*f for k in self.right),self.forward if along else self.up,-dy*f)

def obstacles(state,who,joints,point,radius,root=False):
    # Capsules in world space and oriented boxes in prop space. Resolve the
    # shallowest axis of an overlap without moving the character being touched.
    p=point
    for _ in range(3):
        for name,actor in ((n,state[n]) for n in people(state) if n!=who and state[n]['visible']):
            for i,j,r in ((0,1,.176),(1,2,.112),(3,4,.054),(4,5,.05),(6,7,.054),(7,8,.05),
                          (9,10,.079),(12,13,.079),(10,11,.057),(13,14,.057)):
                a,b=joints[name][i],joints[name][j]
                axis=shifted(b,a,-1)
                u=clamp(dot(shifted(p,a,-1),axis)/max(1e-8,dot(axis,axis)),0,1)
                nearest=shifted(a,axis,u)
                v=shifted(p,nearest,-1)
                if root:v=(v[0],v[1],0)
                h=r*actor['size']+radius
                t=math.sqrt(dot(v,v))
                if t<h:p=shifted(p,v if t>.00001 else (1,0,0),(h-t)/(t if t>.00001 else 1))
        view=state['view']
        for prop,z,half in [('chair',.26,(.26,.255,.26)),('chair',.79,(.275,.048,.33)),
                           ('car',.65,(.99,2.22,.65))]:
            if not view[prop+'Visible']:continue
            obj=dict(x=view[prop+'X'],y=view[prop+'Y'],angle=view[prop+'Yaw'],size=view.get(prop+'Scale',1.))
            loc=list(transform(obj,p,False))
            c=(0,.196 if prop=='chair' and z>.7 else 0,view.get(prop+'Z',0)+z)
            h=[half[k]+radius/obj['size']-abs(loc[k]-c[k]) for k in range(3)]
            if min(h)>0:
                k=min(range(2 if root else 3),key=h.__getitem__)
                loc[k]+=math.copysign(h[k],loc[k]-c[k])
                p=transform(obj,loc,True)
    return p

class Viewport:
    labels={0:'骨盆',1:'躯干',2:'头部',5:'右手',8:'左手',11:'右脚',14:'左脚'}
    def __init__(self):
        self.drag=None
        self.pressed=False
        self.enabled=True

    def begin(self,app,x,y,w,h):
        camera=Projection(app.s,w,h)
        joints={n:app.runtime.joints(n) for n in people(app.s)}
        state=resolve(app.s)
        candidates=[]
        grabbing=getattr(app,'tab','')=='互动'
        labels=self.labels if not grabbing else {**self.labels,3:'右肩',4:'右肘',6:'左肩',7:'左肘',9:'右髋',10:'右膝',12:'左髋',13:'左膝'}
        for who in people(state):
            if not state[who]['visible'] or who in app.locked:continue
            for k in labels:
                field={0:'crouch',1:'turn',2:'headYaw',5:'follow',8:'leftPin',11:'footPin',14:'leftFootPin'}.get(k,'turn')
                if is_locked(app.doc.world,who,field):continue
                pt=joints[who][k]
                q=camera.screen(pt)
                if not q:continue
                dist=math.hypot(x-q[0],y-q[1])
                radius=clamp(camera.scale*app.s[who]['size']*(.12 if k<3 else .077)/q[2],13,72)
                if dist<radius:candidates.append((dist/radius,q[2],who,k))
        if not candidates:return False
        _,depth,who,k=min(candidates)
        if not app.recording:app.pause()
        app.doc.checkpoint()
        if app.active!=who:app.select(who)
        if grabbing:
            app.brush.returning.pop(who,None)
        if k in TIPS and not grabbing:
            from rig import TIP
            app.doc.world['bindings'].get(who,{}).pop(TIP[TIPS.index(k)],None)
        self.drag=(camera,x,y,depth,who,k,dict(app.s[who]),joints)
        app.message.set(labels[k]+'   拖动调整   Shift 沿镜头深度移动')
        return True

    def move(self,app,x,y,along=False):
        if not self.drag:return
        cam,xx,yy,depth,who,k,base,joints=self.drag
        p=app.s[who]
        if who in app.locked or not p['visible']:
            self.drag=None
            return
        # Each sample uses the pose at mouse down. Returning the mouse to
        # its origin must also remove the automatic reach compensation.
        if k in TIPS:
            for key in ('balance','turn','crouch','footPin','leftFootPin','footX','footY','footZ','leftFootX','leftFootY','leftFootZ'):
                p[key]=base[key]
        pts=joints[who]
        delta=cam.displacement(x-xx,y-yy,depth,along)
        point=shifted(pts[k],delta)
        if p.get('interaction',1) and (k in TIPS or k==0) and getattr(app,'tab','')!='互动':
            point=obstacles(resolve(app.s),who,joints,point,(.165 if k==0 else .046)*p['size'],k==0)
        if k in TIPS:
            limb=TIPS.index(k)
            z=max(.064*p['size'] if limb>1 else .045,point[2])
            point=point[:2]+(z,)
            root=pts[k-2]
            reach=math.dist(root,pts[k-1])+math.dist(pts[k-1],pts[k])
            excess=math.dist(point,root)-reach
            if limb<2 and excess>0:
                # Keep both planted feet in world space while the torso follows a long reach.
                local=transform(resolve(app.s)[who],point,False)
                shift=min(.20,excess/max(.5,p['size']))
                p['balance']=clamp(base['balance']+math.copysign(shift,local[1]),-.20,.20)
                p['turn']=clamp(base['turn']+(-1 if limb else 1)*min(23,shift*110),-60,60)
                if point[2]<root[2]:p['crouch']=clamp(base['crouch']+shift*2,0,1)
                for foot in (2,3):pin(p,foot,pts[TIPS[foot]],True)
            pin(p,limb,point,True)
            from rig import TIP
            p['mix/'+TIP[limb]]=1.
            app.limb=limb
        elif k in (4,7,10,13):
            from rig import TIP
            i=TIPS.index(k+1)
            local=transform(resolve(app.s)[who],point,False)
            start=transform(resolve(app.s)[who],pts[k],False)
            for axis,v,init in zip('XYZ',local,start):
                name='pole/'+TIP[i]+axis
                p[name]=clamp(base[name]+(v-init)*9,-2.,2.)
            pin(p,i,pts[k+1],True)
        elif k==0:
            d=shifted(point,pts[0],-1)
            parent=app.doc.nodes[who]['parent']
            if parent:
                group=resolve(app.s)[parent]
                a=position(group,pts[0],True)
                b=position(group,point,True)
                d=shifted(b,a,-1)
            p.update(x=clamp(base['x']+d[0],-4,4),y=clamp(base['y']+d[1],-3,3),crouch=clamp(base['crouch']-d[2]/(.31*p['size']),0,1))
            for foot in (2,3):pin(p,foot,pts[TIPS[foot]],True)
        else:
            dx=(x-xx)*140/max(200,cam.origin[1])
            dy=(y-yy)*115/max(200,cam.origin[1])
            if k==2:p.update(headYaw=clamp(base['headYaw']+dx,-62,62),headTilt=clamp(base['headTilt']+dy,-30,30),lookAt=0)
            elif k in (3,6,9,12):
                bone={3:'rCollar',6:'lCollar',9:'rThigh',12:'lThigh'}[k]
                field='fk/'+bone+'Y'
                p[field]=clamp(base[field]+dy,-40,40)
                if k in (9,12):p['mix/'+('rFoot' if k==9 else 'lFoot')]=0.
            else:p.update(lean=clamp(base['lean']+dy,-45,45),turn=clamp(base['turn']+dx,-60,60))
        app.runtime.send(app.s)
        app.update_bars()

    def end(self,app):
        if not self.drag:return
        if app.recording:app.doc.key(app.t,app.record_key,app.locked)
        if getattr(app,'tab','')=='互动' and not app.recording:
            app.brush.release(app,self.drag[4],self.drag[6],self.drag[7][self.drag[4]])
        self.drag=None
        app.message.set('姿态已调整   F9 记录关键帧   Ctrl+Z 撤销')
        app.refresh()

    def poll(self,app):
        if app.testing:return
        import ctypes as ct
        from ctypes import wintypes as wt
        u=ct.windll.user32
        u.GetForegroundWindow.restype=wt.HWND
        hwnd=wt.HWND(u.GetForegroundWindow())
        pid=wt.DWORD()
        u.GetWindowThreadProcessId(hwnd,ct.byref(pid))
        edit=app.tab in ('层级','抓取')
        focus=pid.value==app.runtime.proc.pid and (edit or app.tab in ('塑形','互动') or self.enabled and app.tab=='姿态')
        down=bool(focus and u.GetAsyncKeyState(1)&0x8000)
        if down:
            pos,rect=wt.POINT(),wt.RECT()
            if u.GetCursorPos(ct.byref(pos)) and u.ScreenToClient(hwnd,ct.byref(pos)) and u.GetClientRect(hwnd,ct.byref(rect)):
                if not self.pressed and 0<=pos.x<rect.right and 0<=pos.y<rect.bottom:
                    if edit:app.interaction.begin(app,pos.x,pos.y,rect.right,rect.bottom)
                    elif app.tab=='塑形':app.brush.begin(app,pos.x,pos.y,rect.right,rect.bottom)
                    else:self.begin(app,pos.x,pos.y,rect.right,rect.bottom)
                elif app.interaction.drag:app.interaction.move(app,pos.x,pos.y,bool(u.GetAsyncKeyState(16)&0x8000))
                elif app.brush.drag:app.brush.move(app,pos.x,pos.y,bool(u.GetAsyncKeyState(16)&0x8000))
                elif self.drag:self.move(app,pos.x,pos.y,bool(u.GetAsyncKeyState(16)&0x8000))
        elif app.interaction.drag:app.interaction.release(app)
        elif app.brush.drag:app.brush.end(app)
        elif self.drag:self.end(app)
        self.pressed=down
