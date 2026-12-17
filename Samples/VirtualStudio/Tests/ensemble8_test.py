"""Renderer-backed acceptance of the editable Win64 cast. Run import8_test first."""
import json
import math
import os
from pathlib import Path
import shutil
import tempfile
import time
import numpy as np
from PIL import Image
from studio_model import ROOT,LIBRARY,Document,Runtime,atomic
from director import pose,preset,sample
from world import resolve
from live_pose import load_asset,install
from scene_packs import preflight
from interaction import Interaction
from contacts import deepest,shell

OUT=Path(os.environ.get('VS8',ROOT/'solutions_cmake/virtualstudio-content8'))
REPORT=Path(os.environ.get('VS8_REPORT',LIBRARY/'Reports/Desktop-v8'))
REPORT.mkdir(parents=True,exist_ok=True)
inputs=json.loads((OUT/'imports.json').read_text())
names=('Joy','A01','Studio')
result=dict(imports=inputs,shots={},measurements={})
samples=[]
d=Document()
s=d.state
s['A']['visible']=s['B']['visible']=0
cast=[]
for i,label in enumerate(names):
    k=install(d,load_asset(inputs[label]['id']),label)
    s[k].update(x=(i-1)*1.13)
    cast.append(k)
s['view'].update(distance=3.87,pitch=1,z=.96)
def morph(n,label):
    info=load_asset(d.nodes[n]['skeleton'])
    return 'morph/'+str([a['name'] for a in info['morphs']].index(label))

def shot(tag,keep=True):
    rt.image+=1
    rt.send(d.state)
    st=rt.wait(25,True,timeout=55)
    assert st['ack']==rt.counter and st['error']==0
    scene=resolve(d.state)
    detail={}
    for label,n in zip(names,cast):
        idx=rt.actors.index(n)
        path=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{idx}.bin'
        if not scene[n]['visible']:continue
        asset=d.nodes[n]['skeleton']
        assert path.is_file(),path
        raw=np.fromfile(path,'<f4').reshape(-1,6)
        assert len(raw)==load_asset(asset)['vertices'] and np.isfinite(raw).all()
        joints=np.array(rt.joints(n))
        err=np.abs(joints-np.array(pose(d.world,n,scene))).max()
        assert err<.0001,err
        stats=rt.mesh_stats(n)['body']
        detail[label]=dict(joints=joints.round(6).tolist(),max_error_mm=round(float(err)*1000,4),
                           triangles=int(stats['triangles']),batches=int(stats['written']))
        if keep:
            fn=f'{tag}-{label}.npy'
            np.save(OUT/fn,raw[:,:3])
            samples.append(dict(sample=tag,actor=label,key=asset,path=fn))
        path.unlink()
    result['shots'][tag]=dict(fps=st['fps'],objects=rt.objects(),detail=detail)
    shutil.copyfile(rt.capture_file(),REPORT/(tag+'.jpg'))
    print(tag,rt.objects(),round(st['fps'],1),flush=True)
    atomic(OUT/'samples.json',samples)
    return np.asarray(Image.open(rt.capture_file()),dtype='f')

def bench(label,count=110):
    dt=[]
    skin=[]
    st=rt.status()
    start=time.perf_counter()
    last=start
    for i in range(count):
        d.evaluate(i*.065)
        rt.send(d.state)
        current=rt.counter
        while rt.status()['ack']!=current:
            time.sleep(.0008)
            if time.perf_counter()-last>6:raise RuntimeError(rt.status())
        now=time.perf_counter()
        assert not rt.status()['error']
        dt.append(1000*(now-last))
        last=now
        skin.append(sum(rt.mesh_stats(n)['body']['us'] for n in cast)/1000.)
    elapsed=last-start
    tick=rt.status()['frames']-st['frames']
    row=dict(ticks=tick,seconds=round(elapsed,4),updates=count,engine_hz=round(tick/elapsed,2),
             pose_hz=round(count/elapsed,2),p95_submit_ack_ms=round(float(np.percentile(dt,95)),2),
             skin_ms=round(float(np.mean(skin)),3))
    print(label,row,flush=True)
    result['measurements'][label]=row

def probe():
    global d,s
    start=shot('neutral')
    for n in cast:
        s[n][morph(n,'edit/waist')]=.72
        s[n][morph(n,'edit/cheek')]=.65
    a,b,c=cast
    s[c][morph(c,'PBMWaistWidth')]=.46
    shaped=shot('shaped')
    assert np.abs(start-shaped).mean()>.02
    old=install(d,load_asset(inputs['hair']['id']),'Studio',c)
    assert old==c
    info=load_asset(inputs['hair']['id'])
    for i in [j for j,p in enumerate(info['parts'][:-2]) if p['name'] in ('shirt','hair')]:
        for j in info['parts'][i]['slots']:s[c][f'mat/{j}/visible']=0
    for i in info['parts'][-2]['slots']:
        for field,v in zip(('red','green','blue','roughness'),(.75,.23,.08,.72)):s[c][f'mat/{i}/'+field]=v
    for n in cast:s[n]['collisions']=0
    shot('unfitted')
    for n in cast:s[n]['collisions']=1
    coat=shot('changed')
    assert np.abs(shaped[:,820:]-coat[:,820:]).mean()>1
    for n in cast:
        states={k:k for k in ['wave','squat','turn','walk']}
        edges=[dict(source=x,dest=y,after=2.,fade=.18) for x,y in zip(states,list(states)[1:])]
        d.machine(n,states,edges)
    for t,tag in [(1.,'raised'),(3.,'squat'),(5.,'turn'),(6.75,'walk')]:
        d.evaluate(t)
        shot(tag)
    for label in names:
        pts=lambda name:np.array(result['shots'][name]['detail'][label]['joints'])
        z=pts('changed')
        checks=dict(raise_m=pts('raised')[5,2]-z[5,2],drop_m=z[0,2]-pts('squat')[0,2],
                    turn_m=abs(pts('turn')[3,1]-z[3,1]),walk_m=abs(pts('walk')[0,1]-z[0,1]),
                    stride_m=abs(pts('walk')[11,1]-pts('walk')[14,1]))
        print(label,checks,flush=True)
        assert all(x>y for x,y in zip(checks.values(),[.6,.24,.085,.35,.24]))
        result['measurements'][label]={k:round(float(v),4) for k,v in checks.items()}
    for i in range(1,32):
        if i in (4,12,20,27):continue
        d.evaluate(i/4.)
        shot(f'frame_{i:02}')
    bench('three')
    d.evaluate(0.)
    original=shot('normal',False)
    s['view'].update(grading=1,saturation=0.,contrast=1.17,exposure=-.6,reflections=0,shadows=0,vignette=1)
    mono=shot('grading',False)
    s['view']['grading']=0
    back=shot('restore',False)
    diffs=[round(float(abs(i-original).mean()),4)for i in (mono,back)]
    result['measurements']['grading_mae']=diffs
    print('grading',diffs,flush=True)
    assert diffs[0]>1 and diffs[1]<diffs[0]*.3
    block=d.add('block','样片',x=-.545,z=.98,scale=.29,collision=0)
    twin=d.add('block','对照',x=.545,z=.98,scale=.29,collision=0)
    default=shot('props',False)
    s[block].update(baseR=.85,baseG=.018,baseB=.01,rough=.32,metal=.2)
    recolored=shot('paint',False)
    diff=abs(default-recolored)
    result['measurements']['prop_mae']=[round(float(x.mean()),4) for x in (diff[:,:640],diff[:,640:])]
    print('paint',result['measurements']['prop_mae'],flush=True)
    assert diff[:,:640].mean()>.08 and diff[:,:640].mean()>diff[:,640:].mean()*2
    d.add('light','柔光',z=1.8,y=-.75,level=1.25,red=.7,green=.88,blue=1.,radius=3.)
    shot('lamp',False)
    d.remove([twin,block])
    d.layer(preset('nod'),[a,b,c],start=0.,mask='upper',weight=.45,fade=.1,additive=True)
    d.evaluate(.6)
    d.link_pose(b,0,a,8,(-.005,0,0))
    d.world['variables']['advance']=1.
    d.world['machines'][b]['edges'][0]['when']=['advance','==',1.]
    s['view'].update(grading=0,saturation=.93,exposure=-.1,shadows=1,contrast=1.02)
    s[a]['x']=-.87
    s[a]['joint/0/Z']=6.
    preflight(d.data)
    d.save(REPORT/'Ensemble.vstudio')
    first=shot('saved',False)
    other=Document()
    other.load(REPORT/'Ensemble.vstudio',check=preflight)
    assert other.data==d.data
    d=other
    s=d.state
    second=shot('reopened',False)
    result['measurements']['reopen_mae']=round(float(abs(first-second).mean()),5)
    assert abs(first-second).mean()<.35
    d.evaluate(.6)
    assert sample(d.world['machines'][a],3.,d.world['variables'])[0]=='squat'
    d.world['variables']['advance']=0.
    assert sample(d.world['machines'][b],3.,d.world['variables'])[0]=='wave'
    d.evaluate(0)
    baked=Document()
    baked.load(REPORT/'Ensemble.vstudio',check=preflight)
    steps=baked.bake(30,0.,.4)
    assert steps==48 and len(baked.world['bakes'][b]['targets']['rHand'])==13
    baked.save(REPORT/'BakedLinks.vstudio')
    baked.load(REPORT/'BakedLinks.vstudio',check=preflight)
    baked.evaluate(.3)
    points=pose(baked.world,b,resolve(baked.state))
    baked.link_pose(b,0)
    baked.evaluate(.3)
    rt.send(baked.state)
    rt.wait(4)
    hand_error=math.dist(points[5],rt.joints(b)[5])
    assert hand_error<.0001
    result['measurements']['baked_target_error_mm']=round(hand_error*1000,4)
    d.link_pose(b,0)
    d.evaluate(0)
    s[c]['visible']=0
    s[a].update(x=-.28,y=0)
    s[b].update(x=.28,y=0)
    shot('contact_start',False)
    pts=lambda:{n:rt.joints(n) for n in [a,b]}
    def penetration():
        poses=pts()
        hit=deepest(*[list(shell(s[n],poses[n])) for n in (a,b)])
        return hit[1] if hit else 0.
    depth=penetration()
    sim=Interaction()
    sim.play=True
    hits=0
    for _ in range(30):
        sim.advance(d,1/60,pts())
        hits+=int(frozenset((a,b)) in sim.contacts)
        rt.send(s)
        rt.wait(0)
    shot('contact_end',False)
    residual=penetration()
    print('touch',depth,residual,hits,s[a]['x'],s[b]['x'],flush=True)
    assert hits and depth>.001 and residual<.002 and s[a]['x']<-.28 and s[b]['x']>.28
    result['measurements']['contact']=dict(frames=hits,initial_mm=round(depth*1000,3),end_mm=round(residual*1000,3),
        displacement_mm=[round(abs(s[a]['x']+.28)*1000,2),round(abs(s[b]['x']-.28)*1000,2)])
    ball=d.add('ball','物理烘焙',x=0,y=-.86,z=1.6,dynamic=1,scale=.19)
    steps=d.bake(30,0.,1.)
    d.save(REPORT/'Baked.vstudio')
    reopened=Document()
    reopened.load(REPORT/'Baked.vstudio',check=preflight)
    assert reopened.data==d.data and steps==120
    for t in [.5,1.,.2,.5]:
        d.evaluate(t)
        reopened.evaluate(t)
        assert s[ball]['z']==reopened.state[ball]['z']
    assert s[ball]['z']<.5
    shot('baked',False)
    result['measurements']['bake']=dict(steps=steps,samples=len(d.world['bakes'][ball]['samples']),height_at_half=s[ball]['z'])

if __name__=='__main__':
    preflight(d.data)
    rt=Runtime(s,test=True,fixed=True,skin_capture=True)
    print(rt.log,rt.proc.pid,flush=True)
    try:
        rt.wait(165,timeout=65)
        probe()
        result['status']='pass'
    finally:
        atomic(REPORT/'results.json',result)
        if rt.proc.poll() is None:rt.send(d.state,quit=True)
        print('exit',rt.proc.wait(20))
    print('PASS external characters, materials, motion, contact, replay')
