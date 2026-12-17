"""Direct shape control in the game viewport and reversible joint manipulation."""
from math import exp,dist
from rig_asset import load_asset,EDIT
from viewport import Projection,clamp
from world import resolve
from tracks import DISCRETE


class Brush:
    def __init__(self):
        self.drag=None
        self.returning={}
        self.restore=True
        self.region='auto'

    def begin(self,app,x,y,w,h):
        n=app.active
        p=resolve(app.s)[n]
        key=app.doc.nodes[n].get('skeleton')
        if not key or not p['visible'] or n in app.locked:return False
        cam=Projection(app.s,w,h)
        pts=app.runtime.joints(n)
        anchor={'waist':(0,1,.46),'hip':(0,0,0),'shoulder':(3,3,0),'arm':(3,4,.48),
                'thigh':(9,10,.5),'calf':(10,11,.45),'ankle':(11,11,0),'neck':(1,2,.76),'head':(2,2,0)}
        regions=[]
        for name,(a,b,t) in anchor.items():
            for off in ([0,3] if a>=3 else [0]):
                pt=[v+(z-v)*t for v,z in zip(pts[a+off],pts[b+off])]
                screen=cam.screen(pt)
                if not screen:continue
                if name=='head':
                    face={'brow':.069,'eyes':.045,'nose':.023,'lip':-.006,'chin':-.045,'cheek':.01,'jaw':-.024}
                    for label,height in face.items():
                        pt2=cam.screen((pt[0],pt[1]-.065*p['size'],pt[2]+height*p['size']))
                        if pt2:regions.append((dist((x,y),pt2[:2]),label,pt2[2]))
                regions.append((dist((x,y),screen[:2]),name,screen[2]))
        if not regions:return False
        distance,name,z=min(regions)
        if distance>max(22,cam.scale*.23*p['size']/z):return False
        if self.region!='auto':name=self.region
        info=load_asset(key)
        for i,m in enumerate(info['morphs']):
            if m['name']!='edit/'+name:continue
            if not app.recording:app.pause()
            app.doc.checkpoint()
            field='morph/'+str(i)
            self.drag=(n,field,x,y,p[field],m['min'],m['max'],name)
            app.message.set(EDIT[name]+'  ·  向右或向上增加，反向减小')
            return True
        return False

    def move(self,app,x,y,along=False):
        n,field,x0,y0,v,lo,hi,name=self.drag
        if n not in app.s or n in app.locked:return
        amount=(y0-y if name in ('brow','chin','nose') else x-x0)
        app.s[n][field]=clamp(v+amount/(500. if along else 120.),lo,hi)
        app.send()
        app.update_bars()

    def end(self,app):
        if self.drag and app.recording:app.doc.key(app.t,app.record_key,app.locked)
        self.drag=None

    def release(self,app,who,base,points):
        if not self.restore:return
        fields={k:(v,base[k]) for k,v in app.s[who].items() if k in base and v!=base[k]}
        from manipulators import LIMBS,WORLD,TIPS,transform
        for i,(prefix,flag) in enumerate(LIMBS):
            if flag not in fields or base[flag]:continue
            rest=points[TIPS[i]]
            if app.s[who][flag]!=WORLD[i]:rest=transform(resolve(app.s)[who],rest,False)
            for key,val in zip('XYZ',rest):
                k=prefix+key
                fields[k]=(app.s[who][k],base[k],val)
        self.returning[who]=(0.,fields)

    def advance(self,app,dt):
        changed=False
        for n,(elapsed,fields) in list(self.returning.items()):
            if n not in app.s or n in app.locked or app.playing:
                del self.returning[n]
                continue
            elapsed+=dt
            u=elapsed*17.
            w=(1+u)*exp(-u) if elapsed<.54 else 0.
            for k,item in fields.items():
                v,rest=item[:2]
                target=item[-1]
                if not w:app.s[n][k]=rest
                elif k not in DISCRETE:app.s[n][k]=target+(v-target)*w
            if w:self.returning[n]=(elapsed,fields)
            else:del self.returning[n]
            changed=True
        return changed
