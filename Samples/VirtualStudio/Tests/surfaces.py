"""Exercise fixed time samples on the real DX11 plugin. Distances are proxy contacts."""
import sys, time, math, collections
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import QA, Document, Runtime, atomic

out=QA/'verification'/('surfaces-'+time.strftime('%H%M%S'))
out.mkdir(parents=True)
print(out,flush=True)
d=Document()
s=d.state
p=s['A']
p.update(jumper=5,pants=3,hair=4,shoes=1)
s['B']['visible']=0
s['view'].update(x=p['x'],z=1.3,distance=1.77,pitch=0)
rt=Runtime(s,test=True,fixed=True,output_rate=60)
print(rt.log,rt.proc.pid,flush=True)
records=[]
def step(rate=60,save=None):
    rt.output_step=1./rate
    rt.image+=1
    rt.send(s)
    rt.wait(26 if save else 1,shot=bool(save))
    reading=rt.physics('A')
    assert all(math.isfinite(x) for x in reading.values())
    if save:
        result=out/(save+'.jpg')
        result.write_bytes(rt.capture_file().read_bytes())
    return reading

def compare(a,b):
    def fetch(k):
        with Image.open(out/(k+'.jpg')) as im:return np.array(im,dtype=float)
    return np.abs(fetch(a)-fetch(b)).mean()

try:
    rt.wait(175)
    p.update(windX=.9,windY=-.6,headYaw=29,lean=8,crouch=.24)
    for j in range(36):step()
    on=step(save='active')
    p.update(tissue=0.,cloth=0.,hairGain=0.)
    off=step(save='disabled')
    delta=compare('active','disabled')
    print('toggle MAE',float(delta),on,off,flush=True)
    assert delta>.02 and max(off[k]for k in ['soft_mm','cloth_mm','hair_mm'])==0
    p.update(tissue=.72,cloth=.94,hairGain=1.,headYaw=0,lean=0,crouch=0,windX=0,windY=0)
    baseline=step()
    p.update(width=.5)
    wide=step()
    assert wide['radius_mm']>baseline['radius_mm']+8
    p.update(width=0)
    for hz in (30,60,90):
        for action in ('rest','walk','raise','squat'):
            rt.reset+=1
            p.update(x=-.89,y=0,raiseR=0,raiseL=0,step=0,lift=0,crouch=0,headYaw=0)
            for frame in range(hz+1):
                t=frame/hz
                u=.5-.5*math.cos(math.tau*t)
                if action=='walk':
                    p.update(y=-.6*t,step=math.sin(t*math.tau),lift=math.cos(t*math.tau),crouch=.1+.033*math.sin(t*math.tau*2))
                elif action=='raise':p.update(raiseL=u,raiseR=.8*u,headYaw=42*u)
                elif action=='squat':p.update(crouch=u,raiseR=.32*u,raiseL=.29*u)
                m=step(hz)
                if not frame:assert m['reset']
                ankle=rt.joints('A')[11]
                records.append(dict(hz=hz,action=action,t=t,ankle=ankle,**m))
            rows=[r for r in records if r['hz']==hz and r['action']==action]
            print(hz,action,*[round(max(r[k]for r in rows),3)for k in ('soft_mm','cloth_mm','hair_mm','cloth_before_mm','cloth_after_mm','layer_before_mm','layer_after_mm','hair_before_mm','hair_after_mm')],flush=True)
    p.update(x=1.6,crouch=.6)
    assert step()['reset']
    p.update(x=-.89,crouch=0,hair=5,jumper=6)
    assert step(save='changed')['reset']
    p.update(windY=1)
    for i in range(25):step()
    held=step()
    rt.wait(25)
    assert rt.physics('A')==held
    for style in (1,2,3,4,5):
        p.update(hair=style,jumper=style,raiseL=.8,raiseR=.75,headYaw=41)
        for i in range(20):step()
        step(save='up'+str(style))
        p.update(raiseL=.24,raiseR=.2,crouch=1,headYaw=0)
        for i in range(24):step()
        step(save='down'+str(style))
        p.update(crouch=0)
    atomic(out/'motion.json',records)
    stats={}
    for key in ('soft_mm','cloth_mm','hair_mm','volume_residual_mm','cloth_before_mm','cloth_after_mm','layer_before_mm','layer_after_mm','hair_before_mm','hair_after_mm','solve_us'):
        values=[r[key]for r in records if not r['reset']]
        stats[key]=dict(zip(['median','p95','max'],np.percentile(values,[50,95,100]).tolist()))
    stats['frames']=len(records)
    stats['toggle_mae']=float(delta)
    stats['foot_drift_mm']=max(math.dist(r['ankle'],records[0]['ankle'])*1000 for r in records if r['action'] in ('rest','raise','squat'))
    atomic(out/'summary.json',stats)
    print('rows',len(records),'solver us',stats['solve_us'],'foot drift mm',stats['foot_drift_mm'])
    assert stats['soft_mm']['max']>.1 and stats['cloth_before_mm']['max']>1
    assert stats['layer_before_mm']['max']>1 and stats['hair_before_mm']['max']>.1
    assert stats['cloth_after_mm']['max']<.01 and stats['layer_after_mm']['max']<.01
    assert stats['hair_after_mm']['max']<stats['hair_before_mm']['max']
finally:
    rt.send(s,quit=True)
    print('exit',rt.proc.wait(20),flush=True)
