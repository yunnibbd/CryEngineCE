"""Exercise the real Windows plug-in with six performers, generated test data and local lights."""
from pathlib import Path
from types import SimpleNamespace
import json
import math
import shutil
import sys
import os
import time
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,Runtime,atomic,LIBRARY
from import_model import retarget,CACHE,ASSETS
from import_scene import import_scene
from world import people,xyz
from interaction import Interaction
from logic import Logic
from rig import BONES,DIGITS
from manipulators import pin
from viewport import Projection
from scene_packs import preflight
from PIL import Image,ImageChops,ImageStat

out=CACHE.parent
report=json.loads((out/'workshop.json').read_text())
photos=Path(os.environ.get('VS7_CHECK_DIR',LIBRARY/'Reports/Desktop-v7'))
photos.mkdir(parents=True,exist_ok=True)
doc=Document()
g=doc.add('group','Cast')
for i in range(2):doc.add('person',parent=g)
names=people(doc.state)
for i,k in enumerate(names):
    doc.state[k].update(visible=1,x=(i-2.5)*.92,hair=(1,3,4,6,12,5)[i],jumper=(0,2,1,4,5,3)[i],
                        pants=i%4,shoes=i%2,smile=.24,angle=(2.5-i)*4)
last=names[-1]
doc.state[last].update(solid=1,triangles=1,strands=1,hairLod=0)
doc.state['view'].update(distance=5.95,pitch=4,z=.9)
stage=doc.add('group','Props')
blocks=[]
for i,ext in enumerate(['.obj','.fbx','.glb','.gltf']):
    mesh=report['models'][ext]
    n=doc.model(ext,json.loads((ASSETS/'imports'/(mesh['asset']+'.json')).read_text()))
    doc.reparent(n,stage)
    doc.state[n].update(x=(i-1.5)*.92,y=-.87,z=.17,scale=.72)
    blocks.append(n)
ball=doc.add('ball','Ball',x=2.3,y=-.74,z=.46)
block=doc.add('block','Cube',x=-2.3,y=-.74,z=.16)
chair=doc.add('chair','Chair',x=-3.,y=.82)
folder=Path(os.environ.get('STUDIO_PACKAGES','D:/BaiduNetdiskDownload/1.22.0.3/AddonPackages'))
lamps=import_scene(doc,next(folder.glob('MeshedVR.3PointLightSetup.*.var')))
s=doc.state
for light in lamps['nodes'].values():
    if doc.nodes[light]['kind']=='light':s[light]['level']*=.25
s['view'].update(distance=5.95)
clip=retarget(json.loads((ASSETS/'imports'/(report['models']['.fbx']['asset']+'.json')).read_text()))
doc.layer(clip,names,weight=.75,name='Head motion')
doc.evaluate(0)
preflight(doc.data)
example=photos/'Ensemble.vstudio'
doc.save(example)
rt=Runtime(s,test=True,fixed=True)
print('engine',rt.proc.pid,rt.log,flush=True)


def send(frames=12):
    rt.send(doc.state)
    return rt.wait(frames,timeout=65)


def capture(name):
    rt.image+=1
    rt.send(doc.state)
    rt.wait(26,shot=True,timeout=65)
    dest=photos/(name+'.jpg')
    shutil.copyfile(rt.capture_file(),dest)
    with Image.open(dest) as im:
        assert im.width==1280 and im.height==720 and len(im.getcolors(maxcolors=1000000))>1000
        return im.convert('RGB')


def delta(a,b):
    return min(math.dist(a,b),math.dist(a,[-v for v in b]))


try:
    rt.wait(170,timeout=100)
    print('counts',rt.objects(),rt.counters(last),flush=True)
    assert rt.objects()==dict(people=6,lights=7,props=7,meshes=4)
    report['live']=rt.objects()
    assert all(v['backend']==1 for v in rt.counters(last).values())
    report['slot6']={k:dict(backend=v['backend'],elements=rt.mesh_stats(last)[k]['elements']) for k,v in rt.counters(last).items()}
    still=capture('ensemble')
    rested=[rt.rig(k)['bones']['head'] for k in names]
    doc.evaluate(.5)
    send()
    mid=[delta(rt.rig(k)['bones']['head'],v) for v,k in zip(rested,names)]
    print('head deltas',mid,flush=True)
    assert min(mid)>.11 and max(mid)-min(mid)<.001
    report['head_degrees']=[round(math.degrees(4*math.asin(v/2)),3) for v in mid]
    capture('ensemble-motion')
    lg=Logic(doc)
    for name in [r['name'] for r in doc.world['rules'] if r['event']=='switch']:lg.signal(name,0)
    lg.step(0,0)
    send()
    assert rt.objects()['lights']==4
    n=rt.status()['frames']
    t=time.perf_counter()
    fps=rt.wait(120)
    report['six_person_engine_fps']=round((fps['frames']-n)/(time.perf_counter()-t),2)
    print('six person engine fps',report['six_person_engine_fps'],flush=True)
    doc.remove([names[4],stage,lamps['root'],chair])
    send(30)
    assert rt.objects()==dict(people=5,lights=4,props=2,meshes=0)
    assert abs(rt.joints(last)[0][0]-s[last]['x'])<.01
    assert all(v['backend']==1 for v in rt.counters(last).values())
    report['remove_middle']=rt.objects()
    for i in range(2):
        doc.load(example,check=preflight)
        doc.evaluate(0)
        send(24)
        assert rt.objects()==report['live']
        doc.remove([g,stage,lamps['root'],chair])
        send(20)
        assert rt.objects()['people']==4
    print('PASS repeated rebuild, shrink and deletion',flush=True)
    doc=Document()
    s=doc.state
    s['B']['visible']=0
    p=s['A']
    p.update(x=0,jumper=5,pants=3,hair=12)
    s['view'].update(distance=3.35,pitch=2,z=.97)
    send(35)
    before=rt.rig('A')
    for bone in BONES:
        axis='X'
        p['fk/'+bone+axis]=11.
    for digit in DIGITS:p['curl/'+digit]=.52
    for name in ('rHand','lHand','rFoot','lFoot'):p['mix/'+name]=0.
    send(22)
    after=rt.rig('A')
    for k,ids in [('bones',BONES),('digits',DIGITS)]:
        movements={i:round(delta(before[k][i],after[k][i]),5) for i in ids}
        print(k,movements,flush=True)
        assert min(movements.values())>.025
        report[k+'_changed']=len(movements)
    doc.lock_bone('A','head')
    send(10)
    anchor=rt.rig('A')['bones']['head']
    p['fk/headX']=-28.
    send(12)
    residual=delta(anchor,rt.rig('A')['bones']['head'])
    doc.lock_bone('A','head')
    send(16)
    unlocked=delta(anchor,rt.rig('A')['bones']['head'])
    print('lock, unlocked',residual,unlocked,flush=True)
    assert residual<.001 and unlocked>.15
    p['rotSpring/head']=100.
    p['fk/headX']=11.
    send(1)
    lag=delta(anchor,rt.rig('A')['bones']['head'])
    send(112)
    settled=delta(anchor,rt.rig('A')['bones']['head'])
    assert lag>settled and settled<.015
    report['rotation_lock_spring']=dict(locked=residual,free=unlocked,lag=lag,settled=settled)
    p.update(Document().state['A'])
    p.update(x=0,jumper=5,pants=3,hair=12,bodyIK=1)
    send()
    planted=[rt.joints('A')[i] for i in (11,14)]
    for i,point in enumerate(planted):pin(p,i+2,point,True)
    marker=doc.add('group','Wrist target',x=-.33,y=-.34,z=1.18)
    doc.bind('A',0,marker)
    p['spring/rHand']=210
    s[marker]['z']=1.24
    send(75)
    wrist=rt.joints('A')[5]
    before=math.dist(wrist,xyz(s[marker]))
    s[marker]['z']=1.40
    send(1)
    start=math.dist(rt.joints('A')[5],xyz(s[marker]))
    send(86)
    stop=math.dist(rt.joints('A')[5],xyz(s[marker]))
    foot=max(math.dist(v,rt.joints('A')[i]) for v,i in zip(planted,(11,14)))
    print('reach',before,start,stop,foot,flush=True)
    assert start>stop and stop<.01 and foot<.01
    report['reach_mm']=[round(k*1000,2) for k in (before,start,stop,foot)]
    s[marker]['x']=-.85
    send(60)
    assert abs(rt.joints('A')[0][0])>.035
    doc.bind('A',0)
    p.update(bodyIK=0)
    p['spring/rHand']=0
    n=doc.add('ball',x=.64,y=-.5,z=.84)
    send(28)
    app=SimpleNamespace(doc=doc,s=s,active='A',message=SimpleNamespace(set=lambda *v:None),selection={n},
                        tab='抓取',pause=lambda:None,send=lambda *args:rt.send(s),recording=False,snap=False)
    sim=Interaction()
    cam=Projection(s,1280,720)
    x,y=cam.screen(xyz(s[n]))[:2]
    sim.begin(app,x,y,1280,720)
    assert sim.drag and sim.drag[0]==n
    for i in range(25):
        sim.move(app,x+6*i,y-i)
        sim.advance(doc,1/60,{'A':rt.joints('A')})
        if not i%4:send(2)
    sim.release(app)
    release=xyz(s[n])
    for _ in range(90):sim.advance(doc,1/60,{})
    send()
    print('grab and release',release,xyz(s[n]),flush=True)
    assert release[0]>.8 and abs(s[n]['z']-.16)<.002
    report['release_xyz_m']=[list(release),list(xyz(s[n]))]
    app.tab='层级'
    s.handles=(n,)
    x,y=cam.screen(xyz(s[n]))[:2]
    sim.begin(app,x,y,1280,720)
    sim.move(app,x-65,y)
    sim.release(app)
    send()
    assert s[n]['x']<report['release_xyz_m'][1][0]-.10
    capture('interaction')
    report['scene_transform']=True
    doc=Document()
    doc.state['A']['visible']=doc.state['B']['visible']=0
    for i,ext in enumerate(['.fbx','.gltf','.glb']):
        model=json.loads((ASSETS/'imports'/(report['models'][ext]['asset']+'.json')).read_text())
        n=doc.model(ext,model)
        doc.state[n].update(x=(i-1)*.6,z=.6)
    doc.state['view'].update(distance=2.1,z=.58)
    frames=[]
    for i,t in enumerate([0,.5,1]):
        doc.evaluate(t)
        send(15)
        frames.append(capture('mesh'+str(i)))
    for ext,x in zip(['.fbx','.gltf','.glb'],[100,485,822]):
        diff=[round(ImageStat.Stat(ImageChops.difference(frames[0],other).crop((x,130,x+312,560))).mean[0],4)
              for other in frames[1:]]
        print('mesh motion and return',ext,diff)
        assert diff[0]>5 and diff[1]<.5
        report['models'][ext]['motion_and_return_red_mae']=diff
    print('PASS six-person viewport and motion tests')
finally:
    rt.send(doc.state,quit=True)
    report['exit']=rt.proc.wait(25)
    print('exit',report['exit'],flush=True)
assert report['exit']==0
atomic(out/'ensemble.json',report)
