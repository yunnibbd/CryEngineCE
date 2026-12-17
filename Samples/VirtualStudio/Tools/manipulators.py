"""Editable scene plan and two-view IK projection backed by live skeleton telemetry."""
import math
import tkinter as tk

TIPS = (5,8,11,14)
LIMBS = (('hand','follow'),('left','leftPin'),('foot','footPin'),('leftFoot','leftFootPin'))
WORLD = (3,2,2,2)
LINKS = ((0,1),(1,2),(1,3),(3,4),(4,5),(1,6),(6,7),(7,8),
         (0,9),(9,10),(10,11),(0,12),(12,13),(13,14))
GOLD = '#fac26b'
MINT = '#68dbc1'
INK = '#d8e4ed'


def transform(actor, point, world):
    x,y,z=point
    scale=actor['size']
    a=math.radians(actor['angle']*(1 if world else -1))
    c,s=math.cos(a),math.sin(a)
    if not world:x,y,z=x-actor['x'],y-actor['y'],z-actor.get('z',0)
    dx,dy=c*x-s*y,s*x+c*y
    if world:return dx*scale+actor['x'],dy*scale+actor['y'],z*scale+actor.get('z',0)
    return dx/scale,dy/scale,z/scale


def pin(actor,index,point,world):
    prefix,flag=LIMBS[index]
    coords=point if world else transform(actor,point,False)
    actor[flag]=WORLD[index] if world else 1
    for suffix,value in zip('XYZ',coords):
        actor[prefix+suffix]=round(value,5)


def target(actor,index):
    prefix,flag=LIMBS[index]
    coords=[actor[prefix+c] for c in 'XYZ']
    return coords if actor[flag]==WORLD[index] else transform(actor,coords,True)


def mirror_pose(actor):
    """Reflect world anchors around this actor's sagittal plane, never around the scene origin."""
    from clips import mirror, MOTION
    result=mirror({k:v for k,v in actor.items() if k in MOTION and k not in ('angle','x','y')})
    for i,(prefix,flag) in enumerate(LIMBS):
        other=i^1
        dest,key=LIMBS[other]
        if actor[flag]==WORLD[i]:
            x,y,z=transform(actor,target(actor,i),False)
            coords=transform(actor,(-x,y,z),True)
            result[key]=WORLD[other]
            for axis,v in zip('XYZ',coords):result[dest+axis]=v
        elif actor[flag]>1:
            # Only the right hand supports the chair socket.
            result[key]=0
    from rig import mirror as mirror_rig
    result.update(mirror_rig(actor))
    return result


def grid(parent,h):
    canvas=tk.Canvas(parent,height=h,bg='#12191f',highlightthickness=0,cursor='crosshair')
    canvas.pack(fill='x',pady=4)
    return canvas


class PosePad:
    def __init__(self,app,parent):
        self.app=app
        self.canvas=grid(parent,228)
        self.grab=None
        self.canvas.bind('<ButtonPress-1>',self.start)
        self.canvas.bind('<B1-Motion>',self.move)
        self.canvas.bind('<ButtonRelease-1>',self.release)

    def project(self,p,view):
        return self.width*(.25+.5*view)+p[view]*self.unit,218-p[2]*self.unit

    def update(self):
        app=self.app
        c=self.canvas
        self.width=c.winfo_width()
        self.unit=min(self.width*.22,96.)
        points=app.runtime.joints(app.active)
        self.local=[transform(app.actor,x,False) for x in points]
        c.delete('all')
        c.create_line(self.width*.5,0,self.width*.5,228,fill='#2e414d')
        c.create_line(8,218,self.width-8,218,fill='#405363')
        if not app.actor['visible']:
            c.create_text(self.width/2,90,text='当前角色已隐藏',fill=INK)
            return
        for vi,view in enumerate(['正面  X / Z','侧面  Y / Z']):
            c.create_text(9+vi*self.width*.5,10,text=view,anchor='w',fill='#8fabbc')
            pts=[self.project(p,vi) for p in self.local]
            for a,b in LINKS:c.create_line(*pts[a],*pts[b],fill='#8398a6',width=3,capstyle='round')
            x,y=pts[2]
            c.create_oval(x-8,y-11,x+8,y+4,fill='#8398a6',outline='')
            for i,idx in enumerate(TIPS):
                k=LIMBS[i][1]
                if app.actor[k] and not (i==0 and app.actor[k]==2):
                    dest=transform(app.actor,target(app.actor,i),False)
                    u,v=self.project(dest,vi)
                    c.create_line(*pts[idx],u,v,dash=(3,3),fill=GOLD)
                    c.create_oval(u-8,v-8,u+8,v+8,outline=GOLD)
                x,y=pts[idx]
                c.create_oval(x-5,y-5,x+5,y+5,fill=GOLD if i==app.limb else MINT,outline='')

    def start(self,e):
        a=self.app
        if not a.editable(a.active) or not a.actor['visible']:return
        self.update()
        view=int(e.x>self.width*.5)
        dist,i=min((math.dist(self.project(self.local[j],view),(e.x,e.y)),i) for i,j in enumerate(TIPS))
        if dist>18:return
        a.pause()
        a.doc.checkpoint()
        self.grab=(view,list(self.local[TIPS[i]]))
        a.limb=i
        self.move(e)

    def move(self,e):
        if self.grab is None:return
        view,p=self.grab
        a=self.app
        p[view]=max(-.91,min(.91,(e.x-self.width*(.25+.5*view))/self.unit))
        p[2]=max(.065 if a.limb>=2 else .78,min(.92 if a.limb>=2 else 1.99,(218-e.y)/self.unit))
        pin(a.actor,a.limb,transform(a.actor,p,True),a.actor[LIMBS[a.limb][1]]==WORLD[a.limb])
        a.send()
        self.update()

    def release(self,e):
        if self.grab is not None:
            self.grab=None
            self.app.refresh()


def map_fields(name):
    if name=='chair':return 'view','chairX','chairY','chairYaw'
    if name=='car':return 'view','carX','carY','carYaw'
    return name,'x','y','angle' if name in 'ABCD' or name.startswith(('o','p')) else None


def move_objects(state,initial,names,dx,dy,yaw=0.):
    if not names:return
    coords=[]
    for name in names:
        obj,x,y,angle=map_fields(name)
        coords.append((obj,x,y,angle,initial[obj][x],initial[obj][y]))
    cx=sum(c[-2] for c in coords)/len(coords)
    cy=sum(c[-1] for c in coords)/len(coords)
    co,si=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    for obj,x,y,angle,a,b in coords:
        state[obj][x]=round(cx+(a-cx)*co-(b-cy)*si+dx,5)
        state[obj][y]=round(cy+(a-cx)*si+(b-cy)*co+dy,5)
        if angle:state[obj][angle]=(initial[obj][angle]+yaw+180)%360-180


class SceneMap:
    def __init__(self,app,parent):
        self.app=app
        self.canvas=grid(parent,236)
        self.drag=None
        self.canvas.bind('<Button-1>',self.start)
        self.canvas.bind('<B1-Motion>',self.motion)
        self.canvas.bind('<ButtonRelease-1>',self.release)

    def update(self):
        a,c=self.app,self.canvas
        unit=min(37.,c.winfo_width()/10.)
        self.scale=unit
        ox,oy=c.winfo_width()/2,118
        c.delete('all')
        for i in range(-5,6):
            color='#354855' if not i else '#212f39'
            c.create_line(ox+i*unit,0,ox+i*unit,236,fill=color)
            c.create_line(0,oy+i*unit,ox*2,oy+i*unit,fill=color)
        self.points={}
        for key in ['car','chair','0','1','2','3',*a.doc.nodes]:
            g,x,y,rot=map_fields(key)
            p=a.s[g]
            if not (p.get('visible',1) and p.get('enabled',1) and p.get(key+'Visible',1)):continue
            cx=ox+p[x]*unit
            cy=oy-p[y]*unit
            self.points[key]=(cx,cy)
            name={'car':'车','chair':'椅'}.get(key,key[-2:] if rot else 'L'+key)
            edge=GOLD if key in a.selection else '#4a6675'
            bg='#1b4948' if rot else '#493f34'
            if key in a.locked:bg='#4a3a3f'
            if rot:
                angle=math.radians(p[rot])
                c.create_line(cx,cy,cx+math.sin(angle)*21,cy+math.cos(angle)*21,fill=edge,width=3)
            c.create_oval(cx-11,cy-11,cx+11,cy+11,outline=edge,width=2,fill=bg)
            c.create_text(cx,cy,text=name,fill=INK)
        c.create_text(8,10,anchor='w',text='俯视   /   每格 1 米',fill='#9bb5bc')

    def start(self,event):
        self.update()
        a=self.app
        if not self.points:return
        distance,key=min((math.dist(p,(event.x,event.y)),k) for k,p in self.points.items())
        if distance>18:
            a.selection.clear()
            return
        if key in a.locked:
            a.message.set('该角色已锁定')
            return
        if event.state & 4:
            a.selection.symmetric_difference_update({key})
            self.update()
            return
        if key not in a.selection:a.selection={key}
        if key in 'ABCD' or key.startswith('p'):a.active=key
        a.pause()
        self.drag=(event.x,event.y,copy_state(a.s),False)

    def motion(self,event):
        if self.drag is None:return
        x,y,initial,started=self.drag
        a=self.app
        dx,dy=(event.x-x)/self.scale,(y-event.y)/self.scale
        if not started:
            if abs(dx)+abs(dy)<.024:return
            a.doc.checkpoint()
            self.drag=(x,y,initial,True)
        if a.snap:
            dx,dy=round(dx*10)*.1,round(dy*10)*.1
        move_objects(a.s,initial,a.selection-a.locked,dx,dy)
        a.update_bars()
        a.send()
        self.update()

    def release(self,_):
        self.drag=None
        self.app.refresh()


def copy_state(state):
    return {k:dict(v) for k,v in state.items()}
