"""Windows integration exercise for the assembled native runtime scene."""
import argparse
from copy import deepcopy
import json
import math
import os
from pathlib import Path
import shutil
import statistics
import subprocess
import time
import zlib

from capture9 import REPORT, Document, Runtime, preflight, ROOT
from portrait import configure, slots
from rig_asset import load_asset, DEST
from live_pose import install
from world import people


def verify_visible_scene(path):
    from PIL import Image, ImageStat
    with Image.open(path) as image:
        low=image.convert('L').resize((16,9),Image.Resampling.BOX)
        if ImageStat.Stat(low).stddev[0]<7.5 or low.getextrema()[1]-low.getextrema()[0]<35:
            raise AssertionError('The frame has no visible scene detail: '+str(path))


def run(output):
    output.mkdir(parents=True,exist_ok=True)
    os.environ['VS9_SET']='atelier'
    doc=Document()
    doc.load(REPORT/'Atelier'/'Ensemble.vstudio',check=preflight)
    state=doc.state
    cast=[n for n in people(state) if state[n]['visible'] and doc.nodes[n].get('skeleton')]
    assert len(cast)==3
    for n in cast:state[n].update(nativeRuntime=1,engineIK=1,collisions=0)
    state['view'].update(nativePhysics=1)
    platform=doc.add('block','Physics platform',x=2.04,y=.35,z=.22,scale=.72,collision=1)
    ball=doc.add('ball','Rigid body',x=2.04,y=.35,z=1.45,scale=.28,collision=1,dynamic=1)
    light=doc.add('light','Editable scene light',x=0.,y=-1.7,z=2.,level=1.4,radius=3.)
    start={n:state[n].copy() for n in cast}
    rt=Runtime(state,test=True,fixed=True)
    result=dict(log=rt.log,actors={doc.nodes[n]['name']:n for n in cast},physics=[],motion=[])
    print('launcher',rt.proc.pid,rt.log,flush=True)

    def save():
        (output/'result.json').write_text(json.dumps(result,indent=2),encoding='utf8')

    def snapshot(name,trace=None):
        rt.image+=1
        rt.send(state,trace=trace)
        status=rt.wait(0,True,timeout=150)
        source=rt.capture_file()
        if source.is_file():
            target=output/(name+'.jpg');shutil.copyfile(source,target);verify_visible_scene(target)
        return status

    def body():
        feedback=rt.native_feedback()
        if not feedback:return None
        return feedback['bodies'].get(zlib.crc32(('g'+ball).encode('ascii')))

    def sample(seconds,tag):
        until=time.monotonic()+seconds
        samples=[]
        while time.monotonic()<until:
            status=rt.status()
            if status['error'] or rt.proc.poll() is not None:raise RuntimeError(status)
            current=body()
            if current:samples.append(dict(tag=tag,**current))
            time.sleep(.09)
        result['physics']+=samples
        save()
        if not samples:raise RuntimeError('No native rigid body feedback')
        print(tag,samples[0]['position'],samples[-1]['position'],samples[-1]['flags'],flush=True)
        return samples

    def trace_ready(options,timeout=150):
        rt.send(state,trace=options)
        deadline=time.monotonic()+timeout
        while time.monotonic()<deadline:
            status=rt.status()
            if status['error'] or rt.proc.poll() is not None:raise RuntimeError(status)
            if status['ack']==rt.counter and status['trace_device']==6 and status['motion'][0]>0:return status
            time.sleep(.06)
        raise TimeoutError(rt.status())

    try:
        rt.wait(10,timeout=180)
        # A missing replacement guide must reject the candidate without
        # tearing down the visible character or poisoning the next request.
        who=cast[0]
        cfg=doc.nodes[who]['portrait']
        previous_guide=cfg['guides']
        missing='0'*32
        assert not (DEST/(missing+'.v9g')).exists()
        before=rt.joints(who)
        rt.image+=1
        cfg['guides']=missing
        try:
            rt.send(state)
            deadline=time.monotonic()+120
            while time.monotonic()<deadline:
                status=rt.status()
                if rt.proc.poll() is not None:raise RuntimeError('Launcher quit during candidate rejection')
                if status['ack']==rt.counter and status['shot']==rt.image:break
                time.sleep(.05)
            else:raise TimeoutError(rt.status())
            assert status['error']==256, status
            delta=max(math.dist(a,b) for a,b in zip(before,rt.joints(who)))
            assert delta<.001,'Rejected candidate moved the mounted rig'
            target=output/'assembly-rejected.jpg'
            shutil.copyfile(rt.capture_file(),target);verify_visible_scene(target)
            result['assembly_rejection']={'error':status['error'],'retained_joint_delta_mm':delta*1000}
        finally:
            cfg['guides']=previous_guide
        rt.send(state);rt.wait(2,timeout=150)
        result['assembly_rejection']['recovered']=True
        print('Assembly rejection',result['assembly_rejection'],flush=True)
        save()
        state.runtime_running=True
        rt.send(state);rt.wait(1,timeout=120)
        dropped=sample(4.,'drop')
        assert min(v['position'][2] for v in dropped)<1.15,'Gravity did not move the rigid body'
        state.runtime_grips={ball:((2.04,.35,1.45),0.)}
        rt.send(state);rt.wait(1,timeout=120)
        lifted=sample(4.,'grab')
        assert any(v['flags']&4 for v in lifted),'Native constraint was not installed'
        assert max(v['position'][2] for v in lifted)>min(v['position'][2] for v in dropped)+.12,'Grab did not lift the object'
        state.runtime_grips={}
        rt.send(state);rt.wait(1,timeout=120)
        released=sample(3.,'release')
        assert not released[-1]['flags']&4,'Constraint was retained after release'
        rt.sync_native_bodies(doc,rt.native_feedback())
        state.runtime_running=False
        result['raster']=snapshot('ensemble-raster')
        print('Raster, objects',rt.objects(),flush=True)
        result['objects']=rt.objects()
        save()

        # The hand binds to a world-space object, including when it was moved
        # by the rigid body simulation. Validate the actual native joint result.
        who=cast[-1]
        original_ball=state[ball].copy()
        target=(state[who]['x']-.32,state[who]['y']-.22,1.18)
        state[ball].update(zip('xyz',target))
        doc.bind(who,0,ball,(0.,0.,0.))
        rt.send(state);rt.wait(0,timeout=150)
        first=math.dist(rt.joints(who)[5],target)
        target=(target[0]-.12,target[1],target[2]+.08)
        state[ball].update(zip('xyz',target))
        rt.send(state);rt.wait(0,timeout=150)
        second=math.dist(rt.joints(who)[5],target)
        result['native_hand_target_error_mm']=[first*1000,second*1000]
        doc.bind(who,0);state[ball].update(original_ball)
        rt.send(state);rt.wait(0,timeout=150)
        assert max(first,second)<.15,'Native hand failed to follow the reachable prop'
        print('Native hand target error mm',result['native_hand_target_error_mm'],flush=True)
        save()

        # Rebuild garments' bind-space guide and materials while the actor is
        # already assembled, then restore the original document controls.
        who=cast[0];old_cfg=doc.nodes[who]['portrait'].copy()
        source=load_asset(old_cfg['source'])
        garment=next((i for i,kind,*_ in slots(source,old_cfg) if kind=='fabric'),None)
        previous=doc.nodes[who]['portrait']['guides']
        t0=time.monotonic()
        configure(doc,who,True,anchor={**old_cfg.get('anchor',{}),'pin':.62})
        assert doc.nodes[who]['portrait']['guides']!=previous
        rt.send(state);rt.wait(0,timeout=150)
        result['assembly_seconds']=time.monotonic()-t0
        result['assembly_native']=rt.native_pose(who)
        doc.nodes[who]['portrait']=old_cfg
        rt.send(state);rt.wait(0,timeout=150)
        if garment is not None and f'mat/{garment}/visible' in state[who]:
            key=f'mat/{garment}/visible';value=state[who][key]
            state[who][key]=0;rt.send(state);rt.wait(0,timeout=150)
            state[who][key]=value;rt.send(state);rt.wait(0,timeout=150)
        result['guide_rebuilt']=True;save()

        # Reuse an already imported compatible outfit/hair derivative when it
        # exists in the local asset catalogue. Exercise a true skin addition.
        who=next(n for n in cast if doc.nodes[n]['name']=='Studio')
        original_node=deepcopy(doc.nodes[who]);original_actor=state[who].copy()
        source=load_asset(original_node['skeleton']);variant=None
        for path in DEST.glob('*.json'):
            if len(path.stem)!=32 or path.stem==source['id']:continue
            try:other=load_asset(path.stem)
            except (ValueError,KeyError,FileNotFoundError):continue
            if other['bones']!=source['bones']:continue
            kinds={p['kind'] for p in other['parts'][len(source['parts']):]}
            if {'garment','hair'}<=kinds:variant=other;break
        if variant:
            t0=time.monotonic();install(doc,variant,'Studio wardrobe',who)
            configure(doc,who,True)
            new_parts=variant['parts'][len(source['parts']):]
            for part in source['parts']:
                if part['kind']=='hair' or (part['kind']=='garment' and part['name'] in {p['name'] for p in new_parts}):
                    for slot in part['slots']:state[who][f'mat/{slot}/visible']=0
            rt.send(state);rt.wait(0,timeout=180)
            result['wardrobe_swap']=dict(old_parts=len(source['parts']),new_parts=len(variant['parts']),
                new_kinds=sorted({p['kind'] for p in new_parts}),seconds=time.monotonic()-t0,native=rt.native_pose(who))
            result['wardrobe_snapshot']=snapshot('wardrobe-replaced')
            variant_node=deepcopy(doc.nodes[who])
            variant_materials={key:value for key,value in state[who].items() if key.startswith('mat/')}
            doc.nodes[who]=original_node;state[who].clear();state[who].update(original_actor)
            rt.send(state);rt.wait(0,timeout=150)
            print('Wardrobe',result['wardrobe_swap'],flush=True)
        save()

        options=(256,144,1,3,0.,10)
        t0=time.monotonic()
        try:
            result['native_live']=trace_ready(options)
            result['native_first_seconds']=time.monotonic()-t0
            print('Native full scene ready',result['native_live'],flush=True)
        except RuntimeError:
            log=(ROOT/rt.log).read_text(encoding='utf8',errors='replace')
            if 'Initialization failed (-2147024882)' not in log:raise
            result['native_live']='RX 550 VRAM allocation limit; restored raster'
            options=None
            rt.send(state);rt.wait(1,timeout=120)
            print(result['native_live'],flush=True)
        for frame in range(12):
            phase=frame*math.pi/6
            for j,n in enumerate(cast):
                p=state[n];base=start[n]
                p.update(raiseL=.23+.18*math.sin(phase+j),headYaw=14.*math.sin(phase+j),
                         crouch=.14+.10*math.cos(phase),step=.4*math.sin(phase),
                         **{'au/01':.45*(1+math.sin(phase+j)), 'au/12L':.5*(1+math.cos(phase)),
                            'au/43R':max(0.,math.cos(phase*2)), 'au/26':.25*(1+math.sin(phase))})
            state[light]['level']=1.4+.6*math.sin(phase)
            state[ball]['x']=2.04+.17*math.sin(phase)
            state['view']['x']=.12*math.sin(phase)
            t0=time.monotonic()
            if options:status=trace_ready(options)
            else:rt.send(state);status=rt.wait(1,timeout=150)
            result['motion'].append(dict(frame=frame,seconds=time.monotonic()-t0,fps=status['fps'],
                samples=status['motion'][0],native=[rt.native_pose(n)['completed'] for n in cast]))
            print('motion',frame,result['motion'][-1],flush=True)
            save()
        result['trace_snapshot']=snapshot('ensemble-native' if options else 'ensemble-motion-raster',options)
        result['median_motion_fps']=statistics.median(v['fps'] for v in result['motion'])
        if variant and options:
            current_node=doc.nodes[who];current_actor=state[who].copy()
            def openings():
                return (ROOT/rt.log).read_text(encoding='utf8',errors='replace').count('[PathTracingLive] Open')
            def await_open(previous):
                deadline=time.monotonic()+120
                while time.monotonic()<deadline:
                    if openings()>previous:return
                    status=rt.status()
                    if status['error'] or rt.proc.poll() is not None:raise RuntimeError(status)
                    time.sleep(.1)
                raise TimeoutError('Wardrobe did not refresh the live scene')
            previous=openings()
            try:
                doc.nodes[who]=variant_node;state[who].update(variant_materials)
                t0=time.monotonic()
                ready=trace_ready(options)
                await_open(previous)
                result['wardrobe_during_trace']={'seconds':time.monotonic()-t0,'status':ready,'native':rt.native_pose(who)}
                snapshot('wardrobe-native',options)
            finally:
                doc.nodes[who]=current_node;state[who].clear();state[who].update(current_actor)
            previous=openings()
            ready=trace_ready(options)
            await_open(previous)
            result['wardrobe_during_trace']['restored']=ready['trace_device']==6
            print('Wardrobe during tracing',result['wardrobe_during_trace'],flush=True)
        rt.send(state);rt.wait(5,timeout=150)
        result['raster_restored']=snapshot('ensemble-raster-restored')
        result['passed']=True
    finally:
        if rt.proc.poll() is None:rt.send(state,quit=True)
        try:result['exit']=rt.proc.wait(90)
        except subprocess.TimeoutExpired:
            rt.proc.terminate();result['exit']=rt.proc.wait(15)
        engine_log=(ROOT/rt.log)
        if engine_log.is_file():
            log=engine_log.read_text(encoding='utf8',errors='replace')
            result['assertions']=[line for line in log.splitlines() if '[Assert]' in line or 'DEVICE_REMOVED' in line or 'DEVICE_LOST' in line]
            result['commits']=sum('Assembly committed' in line for line in log.splitlines())
            result['capture_summaries']=[line for line in log.splitlines() if '[PathTracing] Snapshot' in line or '[PathTracingLive] Open' in line]
        save()
    if result['exit']!=0 or result.get('assertions'):raise AssertionError(result)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('output',type=Path)
    run(parser.parse_args().output)
