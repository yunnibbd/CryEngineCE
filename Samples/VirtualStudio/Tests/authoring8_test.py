"""Drive the same viewport handlers and asynchronous intake as the Win64 panel."""
import math
import os
from pathlib import Path
import tkinter as tk
from studio import Studio
from studio_model import ROOT,Document,atomic
from viewport import Projection
from scene_packs import preflight
from contacts import segment_pair
from interaction import Interaction
from director import pose,preset
from live_pose import load_asset
from copy import deepcopy

out=Path(os.environ.get('VS8',ROOT/'solutions_cmake/virtualstudio-content8'))
report=Path(os.environ.get('VS8_REPORT',ROOT.parent/'VirtualStudio-Local/Reports/Desktop-v8'))
results={}


def functional():
    doc=Document()
    doc.load(report/'Ensemble.vstudio',check=preflight)
    a,b,c=[n for n in doc.nodes if doc.nodes[n].get('skeleton')]
    for n in (a,b,c):
        clip=doc.world['machines'][n]
        assert clip['first']=='wave'
    before=deepcopy(doc.data)
    try:doc.link_pose(a,1,b,5)
    except ValueError:pass
    else:raise AssertionError('constraint cycle accepted')
    assert doc.data==before
    clone=doc.clone([a,b,c])
    assert doc.nodes[clone[c]]['skeleton']==doc.nodes[c]['skeleton']
    assert doc.world['duets'][-1]['target']==clone[a]
    doc.validate_data(doc.data)
    doc.remove(list(clone.values()))
    doc.validate_data(doc.data)
    doc.undo()
    doc.validate_data(doc.data)
    other=Document()
    other.clone([a,b,c],doc)
    other.validate_data(other.data)
    s=doc.state
    doc.evaluate(.88)
    reference=deepcopy(s[a])
    for t in (7.9,5.2,3,0.,5.4,.88):doc.evaluate(t)
    assert s[a]==reference
    doc.layer(preset('nod'),[c],mask='upper',additive=True)
    doc.layer(preset('walk'),[c],mask='lower')
    doc.evaluate(.25)
    assert s[c]['step']>.95 and s[c]['raiseR']>.1
    old=Document()
    old.data['world']['version']=7
    for k in ('duets','machines','bakes'):del old.data['world'][k]
    old.validate_data(old.data)
    assert old.world['version']==8
    u,v=segment_pair((-1,0,0),(1,0,0),(0,0,-1),(0,0,1))
    assert math.dist(u,v)<1e-9
    phys=Document()
    phys.state['B']['visible']=0
    phys.state['A']['x']=0
    phys.add('ball',x=-.18,y=0.,z=1.14,scale=.22,dynamic=1,mass=12.)
    sim=Interaction()
    sim.play=True
    body=phys.state['A']
    ball=list(phys.nodes)[-1]
    sim.linear[ball]=(1,0,0)
    for _ in range(4):sim.advance(phys,1/60,{'A':pose(phys.world,'A',phys.state)})
    assert body['x']>0 and sim.linear[ball][0]<1
    results['bidirectional_prop_mm']=round(body['x']*1000,3)
    print('PASS graph copy, delete, undo, masks, reverse, cycle guard, V7 migration, prop reaction',flush=True)


def trial(app):
    rt=app.runtime
    rt.wait(145,timeout=65)
    app.load(report/'Ensemble.vstudio')
    d=app.doc
    rt.wait(24)
    import json
    saved=json.loads((report/'results.json').read_text())['shots']['saved']['detail']
    errors=[]
    for n,node in d.nodes.items():
        if node.get('skeleton'):
            expected=saved[node['name']]['joints']
            errors.extend(math.dist(x,y)*1000 for x,y in zip(expected,rt.joints(n)))
    assert len(errors)==45 and max(errors)<.1
    results['new_process_max_error_mm']=max(errors)
    a,b,c=[n for n in d.nodes if d.nodes[n].get('skeleton')]
    app.select(b)
    app.seek(0.)
    d.link_pose(b,0)
    s=app.s
    app.switch('塑形')
    app.send()
    rt.wait(4)
    stats={}
    for n in (a,b,c):
        app.select(n)
        app.single()
        rt.wait(4)
        camera=Projection(app.s,1280,720)
        joints=rt.joints(n)
        x,y,_=camera.screen([low+(up-low)*.46 for low,up in zip(joints[0],joints[1])])
        assert app.brush.begin(app,x,y,1280,720)
        field=app.brush.drag[1]
        assert app.brush.drag[-1]=='waist',app.brush.drag[-1]
        v=s[n][field]
        others={k:s[k].copy() for k in (a,b,c) if k!=n}
        app.brush.move(app,x-59,y)
        app.brush.end(app)
        rt.wait(3)
        assert s[n][field]<v and all(s[k]==p for k,p in others.items())
        name=d.nodes[n]['name']
        stats[name]=dict(sculpt_change=round(s[n][field]-v,4))
        app.switch('互动')
        base=s[n].copy()
        x,y,_=camera.screen(rt.joints(n)[5])
        assert app.viewport.begin(app,x,y,1280,720)
        assert app.viewport.drag[5]==5
        app.viewport.move(app,x+10,y-95)
        rt.wait(4)
        moved=math.dist(rt.joints(n)[5],joints[5])
        app.viewport.end(app)
        assert moved>.09
        for i in range(33):
            if app.brush.advance(app,1/60) and i%3==0:
                app.send()
                rt.wait(0)
        app.send()
        rt.wait(4)
        restored=math.dist(rt.joints(n)[5],joints[5])
        assert s[n]==base and restored<.0001,(restored,base['follow'],s[n]['follow'])
        stats[name].update(grab_mm=round(moved*1000,3),restore_mm=round(restored*1000,4))
        app.switch('塑形')
    results['direct']=stats
    app.switch('互动')
    # Two reachable targets in world space. Align elbows and verify the follower
    # in the native pose readback, then test constraint restoration after reload.
    app.select(b)
    s[a].update(x=-.43,y=0.,angle=0.)
    s[b].update(x=.43,y=0.)
    s[c].update(visible=0)
    d.link_pose(b,0,a,8)
    app.send()
    rt.wait(3)
    distances=[]
    for x in (-.39,-.37,-.36):
        s[a]['x']=x
        app.send()
        rt.wait(3)
        distances.append(1000*math.dist(rt.joints(a)[8],rt.joints(b)[5]))
    results['follow_mm']=distances
    print('follow',distances,flush=True)
    assert max(distances)<.1
    app.switch('导演')
    d.set_interval(0,.2)
    app.start_bake(24)
    assert app.bake_job[0].result(timeout=30)==24
    app.finish_bake()
    assert len(d.world['bakes'][a]['samples'])==6 and d.world['bakes'][b]['targets']['rHand']
    d.clear_bakes()
    results['background_bake_steps']=24
    app.switch('装配')
    source=ROOT.parent/'SandboxMCP/artifacts/portrait/testlevel-dec15/Portrait_A01_Motion.fbx'
    app.stage_import(source,'person',{})
    app.task[0].result(timeout=70)
    app.stage_tick()
    rt.wait(6)
    assert app.active not in (a,b,c) and app.doc.nodes[app.active]['skeleton']==d.nodes[b]['skeleton']
    info=load_asset(app.doc.nodes[app.active]['skeleton'])
    results['gui_import_bones']=len(info['bones'])
    assert rt.objects()['people']==3
    print('PASS direct manipulation, spring release, IK, independent panel import',results,flush=True)


if __name__=='__main__':
    functional()
    win=tk.Tk()
    win.withdraw()
    app=Studio(win,True)
    print(app.runtime.log,app.runtime.proc.pid,flush=True)
    try:
        trial(app)
        atomic(report/'controls.json',results)
    finally:
        app.close()
        print('exit',app.runtime.proc.wait(20))
