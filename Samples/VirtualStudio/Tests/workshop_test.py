"""End-to-end V7 data tests with local assets. No installed package or user file is edited."""
from pathlib import Path
import json
import math
import os
import sys
import tempfile
import zipfile

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools'))
from studio_model import Document,atomic,scene
from world import resolve,xyz,position
from logic import Logic,install
from import_scene import package_versions,import_scene
from import_model import CACHE,FORMATS,convert,retarget,run,BLENDER,TOOLS
from interaction import Interaction
from manipulators import mirror_pose
from scene_packs import preflight
from rig import RIG
import clips

out=CACHE.parent
out.mkdir(parents=True,exist_ok=True)
report={}


def fails(f):
    try:f()
    except ValueError:return
    raise AssertionError('Invalid operation succeeded')


def hierarchy():
    doc=Document()
    s=doc.state
    g=doc.add('group',x=1.,angle=42.,scale=1.13)
    inner=doc.add('group',parent=g,y=.55,angle=-22.)
    actor=doc.add('person',x=.4)
    n=doc.add('block',parent=inner,y=1)
    old=xyz(resolve(s)[actor])
    doc.reparent(actor,inner)
    assert math.dist(old,xyz(resolve(s)[actor]))<1e-6
    fails(lambda:doc.reparent(g,inner))
    doc.bind(actor,0,n,offset=[0.,0.,.18])
    target=position(resolve(s)[n],(0.,0.,.18))
    arm=resolve(s)[actor]
    assert math.dist(target,[arm['hand'+k] for k in 'XYZ'])<1e-5
    doc.key(0,n+'.object')
    s[n]['z']=1.6
    doc.key(2,n+'.object')
    cp=doc.clone([g])
    assert doc.world['bindings'][cp[actor]]['rHand']['target']==cp[n]
    assert len(doc.selected_keys(cp[n]+'.object'))==2
    s[g]['visible']=0
    assert resolve(s)[actor]['visible']==0 and resolve(s)[cp[actor]]['visible']==1
    doc.nodes[g]['locked']=True
    fails(lambda:doc.remove([inner]))
    doc.nodes[g]['locked']=False
    doc.remove([g])
    assert actor not in doc.nodes and cp[actor] in doc.nodes
    doc.undo()
    assert n in doc.nodes
    doc.undo(True)
    assert n not in doc.nodes
    preflight(doc.data)
    follow=Document()
    previous=follow.add('person',x=1.9)
    focus=follow.add('person',x=2.7)
    follow.state['view']['focus']=6
    follow.state['A']['lookAt']=6
    follow.key(0)
    follow.remove([previous])
    follow.evaluate(0)
    from studio_model import camera_view
    assert follow.state['view']['focus']==follow.state['A']['lookAt']==5
    assert abs(camera_view(follow.state)['x']-2.7)<1e-6
    follow.remove([focus])
    assert follow.state['view']['focus']==follow.state['A']['lookAt']==0
    follow.validate_data(follow.data)
    report['target_remap']=True
    with tempfile.TemporaryDirectory() as folder:
        file=Path(folder)/'nested.vstudio'
        doc.save(file)
        d=Document()
        d.load(file,check=preflight)
        assert d.data==doc.data
        sub=import_scene(d,file)
        assert cp[n] in sub['nodes']
        d.validate_data(d.data)
    s=scene()
    for k in RIG:s['A'].pop(k,None)
    legacy=dict(schema=2,scene=s,keys={},events=[],duration=3.)
    doc.validate_data(legacy)
    assert legacy['scene']['A']['mix/rFoot']==1.
    report['hierarchy']='nested groups, world-preserving reparent, cycle, inherited lock, clone, removal, undo and subscene reload'
    print('PASS',report['hierarchy'])


def mixer():
    d=Document()
    d.state['A']['fk/rHandZ']=15.
    d.state['A']['curl/rMid']=.7
    m=mirror_pose(d.state['A'])
    assert m['fk/lHandZ']==-15 and m['curl/lMid']==.7
    d.state['A']['headYaw']=0
    d.key(0,'A.body')
    d.state['A']['headYaw']=40
    d.key(2,'A.body')
    d.curve('A.body',[.3,0.,.7,.2])
    d.evaluate(1)
    assert abs(d.state['A']['headYaw']-8)<.001
    d.lock_bone('A','head')
    d.evaluate(2)
    assert abs(d.state['A']['headYaw']-8)<.001
    d.lock_bone('A','head')
    d.evaluate(0)
    d2=Document()
    d2.movement('wave','A')
    d.layer(clips.extract(d2,'A'),['A','B'],.5,.6,1,.1,'body','Wave')
    d.evaluate(1.5)
    assert all(abs(d.state[k]['raiseR']-.6)<1e-5 for k in 'AB')
    for _ in range(50):d.evaluate(1.5)
    assert d.state['B']['raiseR']==.6
    d.evaluate(.1)
    assert d.state['B']['raiseR']==0
    d.evaluate(1.5)
    d.remove_layer(1,1.5)
    assert d.state['B']['raiseR']==0
    d.validate_data(d.data)
    fails(lambda:d.curve('A.body',[.8,0,.2,1]))
    report['animation']='mirror, lock, cubic timing, synchronized layers, seek parity, removal'
    print('PASS',report['animation'])


def signals():
    doc=Document()
    block=doc.add('block',x=2)
    light=doc.add('light')
    doc.world['variables']['score']=0
    actions=[dict(op='increase',field='score',value=1),dict(op='emit',field='blink',delay=.25)]
    install(doc,dict(name='go',event='button',actions=actions))
    install(doc,dict(name='blink',event='signal',when=['score','>=',1],
                     actions=[dict(op='set',field='blink',target='A',value=1),dict(op='emit',field='go')]))
    install(doc,dict(name='time',event='timer',threshold=1,actions=[dict(op='play')]))
    install(doc,dict(name='time2',event='time',threshold=.5,actions=[dict(op='seek',value=2)]))
    for action in ('enter','exit','contact'):
        install(doc,dict(name=action,event=action,threshold=1,source='A',target=block,
                         actions=[dict(op='add',field='level',target=light,value=1)]))
    calls=[]
    lg=Logic(doc,lambda *args:calls.append(args))
    lg.signal('go')
    lg.step(.1,0)
    assert doc.state['A']['blink']==0
    lg.step(.15,0)
    assert doc.state['A']['blink']==1 and lg.blocked==1 and not lg.pending
    doc.state[block]['x']=-.88
    lg.step(.75,.5)
    doc.state[block]['x']=2.
    lg.step(.1,.6,[frozenset(('A',block))])
    lg.step(.1,.6,[frozenset(('A',block))])
    assert doc.state[light]['level']==5 and calls==[('play',1),('seek',2)]
    doc.remove([block])
    doc.validate_data(doc.data)
    report['logic']=dict(loop_blocks=lg.blocked,transport=calls,edge_actions=3)
    print('PASS logic',report['logic'])


def physics():
    def simulate(rate):
        doc=Document()
        platform=doc.add('block',z=.2,scale=1,sx=2,sy=2,sz=.4,angle=18)
        ball=doc.add('ball',z=1.45,dynamic=1)
        sim=Interaction()
        sim.play=True
        contact=False
        for i in range(rate*2):
            sim.advance(doc,1/rate,{})
            if frozenset((platform,ball)) in sim.contacts:contact=True
        assert contact and sim.steps==240
        return doc.state[ball]['z']
    z=[simulate(k) for k in [30,60,120]]
    assert all(abs(v-.56)<.001 for v in z),z
    d=Document()
    b=d.add('ball',dynamic=1,z=1.,x=.13)
    sim=Interaction()
    sim.play=True
    sim.advance(d,1/120,{'A':[(0,0,1.)]*15})
    assert frozenset((b,'A')) in sim.contacts and d.state[b]['x']>.30
    report['interaction']=dict(rest_30_60_120=z,actor_contact=True)
    print('PASS',report['interaction'])


def original():
    folder=Path(os.environ.get('STUDIO_PACKAGES','D:/BaiduNetdiskDownload/1.22.0.3/AddonPackages'))
    f=next(folder.glob('MeshedVR.3PointLightSetup.*.var'))
    doc=Document()
    result=import_scene(doc,f)
    assert len(doc.world['rules'])==7
    light=result['nodes']['LightBack']
    control=Logic(doc)
    for suffix,value,k,expected in [('Intensity',.31,'level',1.24),('On',0,'visible',0),('On',1,'visible',1)]:
        control.signal(next(r['name'] for r in doc.world['rules'] if r['name'].endswith('LightBack'+suffix)),value)
        control.step(0,0)
        assert abs(doc.state[light][k]-expected)<.00001
    with tempfile.TemporaryDirectory() as folder:
        def pkg(name,deps):
            fn=Path(folder)/(name+'.var')
            with zipfile.ZipFile(fn,'w') as z:z.writestr('meta.json',json.dumps(dict(dependencies=deps)))
            return fn
        x=pkg('Local.A.1',{'Local.B.latest':{},'Local.C.2':{}})
        pkg('Local.B.1',{})
        pkg('Local.B.10',{'Local.A.1':{}})
        versions,missing=package_versions(x)
        assert versions[x.stem]['Local.B.latest']=='Local.B.10' and missing==['Local.C.2']
        fails(lambda:import_scene(doc,x))
    cloned=doc.clone([result['root']])
    assert len(doc.world['rules'])==14
    control=Logic(doc)
    control.signal(doc.world['rules'][7]['name'],.56)
    control.step(0,0)
    assert doc.state[cloned[light]]['level']==2.24 and doc.state[light]['level']==1.24
    doc.remove([cloned[result['root']]])
    assert len(doc.world['rules'])==7
    doc.validate_data(doc.data)
    report['native']=dict(package=f.name,lights=3,actions=len(doc.world['rules']),omitted=result['omitted'])
    print('PASS',report['native'])


def models():
    folder=out/'fixture'
    folder.mkdir(exist_ok=True)
    run([BLENDER,'--background','--factory-startup','--disable-autoexec','--python-exit-code','1',
         '--python',TOOLS.parent/'Tests/model_fixture.py','--',folder],folder)
    info={}
    for ext in sorted(FORMATS):
        model=convert(folder/('sample'+ext))
        clip=retarget(model)
        mid=clip['keys'].get('0.500',{})
        if ext!='.obj':
            assert len(clip['keys'])==25 and abs(mid['fk/headX']-20.6265)<.01
            if ext!='.bvh':assert abs(mid['smile']-.96)<.001
        if ext!='.bvh':
            doc=Document()
            doc.add('mesh',asset=model['asset'])
            preflight(doc.data)
        info[ext]=dict(asset=model.get('asset'),vertices=model.get('vertices'),frames=len(clip['keys']),middle=mid)
        print('PASS',ext,info[ext],flush=True)
    report['models']=info


if __name__=='__main__':
    hierarchy()
    mixer()
    signals()
    physics()
    original()
    if '--quick' not in sys.argv:
        models()
        atomic(out/'workshop.json',report)
