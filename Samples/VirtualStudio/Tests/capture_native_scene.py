"""Record renderer-native scene/pose packets for a complete Vulkan replay."""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import shutil
import struct
import subprocess
import time

from capture9 import REPORT, ROOT, Document, Runtime, preflight
from world import people
from full_scene_runtime_test import verify_visible_scene


def capture(destination):
    destination.mkdir(parents=True,exist_ok=True)
    if any(destination.glob('scene-*.geometry')):raise ValueError('Capture directory already contains a scene')
    os.environ['VS9_SET']='atelier'
    os.environ['CRY_PT_CAPTURE_DIR']=str(destination.resolve())
    doc=Document();doc.load(REPORT/'Atelier'/'Ensemble.vstudio',check=preflight)
    s=doc.state
    cast=[n for n in people(s) if s[n]['visible'] and doc.nodes[n].get('skeleton')]
    assert len(cast)==3
    for n in cast:s[n].update(nativeRuntime=1,engineIK=1,collisions=0)
    platform=doc.add('block','Rigid platform',x=2.04,y=.35,z=.22,scale=.72,collision=1)
    ball=doc.add('ball','Moving prop',x=2.04,y=.35,z=.72,scale=.28,collision=1,dynamic=1)
    light=doc.add('light','Moving light',x=0.,y=-1.7,z=2.,level=1.4,radius=3.)
    capture_only=bool(os.environ.get('CRY_PT_CAPTURE_ONLY'))
    s['view'].update(nativePhysics=0,spatialVR=0,traceTextures=1024 if capture_only else 128)
    initial={n:s[n].copy() for n in cast}
    rt=Runtime(s,test=True,fixed=False)
    print('capture process',rt.proc.pid,rt.log,flush=True)
    options=(256,144,1,3,0.,10)
    samples=[];session=None
    try:
        rt.wait(12,timeout=160)
        rt.image+=1;rt.send(s);rt.wait(0,True,timeout=120)
        raster=destination/'raster.jpg';shutil.copyfile(rt.capture_file(),raster);verify_visible_scene(raster)
        for frame in range(48):
            phase=2.*math.pi*frame/48
            for j,n in enumerate(cast):
                p=s[n];base=initial[n]
                envelope=.5-.5*math.cos(phase)
                p.update(headYaw=base['headYaw']+12.*math.sin(phase+j),headTilt=4.*math.sin(phase*2+j),
                         crouch=.15+.10*math.cos(phase),step=.45*math.sin(phase*2+j),
                         raiseL=.24+.19*math.sin(phase+j),raiseR=.16+.13*math.cos(phase+j),
                         x=base['x']+.04*math.sin(phase+j),breath=.12+.08*math.sin(phase),
                         **{'au/01':.35*(1+math.sin(phase+j)), 'au/12L':.4*(1+math.cos(phase)),
                            'au/43R':max(0.,math.cos(phase*2)), 'au/26':.2*(1+math.sin(phase))})
            s[ball].update(z=.72+.42*envelope,x=2.04+.14*math.sin(phase))
            s[light].update(x=.5*math.sin(phase),level=1.4+.4*math.sin(phase))
            s['view']['x']=.23*math.sin(phase)
            begin=time.monotonic();rt.send(s,trace=options)
            deadline=begin+150
            while time.monotonic()<deadline:
                status=rt.status()
                if status['error'] or rt.proc.poll() is not None:raise RuntimeError(status)
                if status['ack']==rt.counter and status['trace_device']==6 and status['motion'][0]>0:break
                time.sleep(.015)
            else:raise TimeoutError(status)
            rt.wait(1,timeout=100)
            if frame==0 and not capture_only:
                rt.image+=1;rt.send(s,trace=options);rt.wait(0,True,timeout=150)
                preview=destination/'native-preview.jpg';shutil.copyfile(rt.capture_file(),preview);verify_visible_scene(preview)
            temporary=destination/'request.tmp'
            temporary.write_text(str(frame),encoding='ascii');temporary.replace(destination/'request.txt')
            deadline=time.monotonic()+100
            while time.monotonic()<deadline:
                files=list(destination.glob(f'scene-*-{frame}.frame'))
                if files:
                    path=max(files,key=lambda p:p.stat().st_mtime_ns)
                    sid=path.name.split('-')[1]
                    length=path.stat().st_size
                    if length>100 and path.stat().st_size==length:break
                if rt.proc.poll() is not None or rt.status()['error']:raise RuntimeError(rt.status())
                time.sleep(.04)
            else:raise TimeoutError(f'No renderer pose capture {frame}')
            if session is None:session=sid
            if sid!=session:raise RuntimeError('Native scene topology was recaptured during motion')
            samples.append(dict(frame=frame,file=path.name,seconds=time.monotonic()-begin,sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
            print('captured',frame,length,round(samples[-1]['seconds'],3),flush=True)
    finally:
        if rt.proc.poll() is None:rt.send(s,quit=True)
        try:code=rt.proc.wait(60)
        except subprocess.TimeoutExpired:
            rt.proc.terminate();code=rt.proc.wait(15)
        log=(ROOT/rt.log).read_text(encoding='utf8',errors='replace')
        (destination/'capture-result.json').write_text(json.dumps(dict(exit=code,log=rt.log,actors={'Studio':{'unique_poses':len(set(x['sha256'] for x in samples))}},
            scene=session,capture_only=capture_only,samples=samples,assertions=[line for line in log.splitlines() if '[Assert]' in line]),indent=2),encoding='utf8')
    assert code==0 and len(samples)==48 and session
    scene=destination/f'scene-{session}.ptscene'
    geometry=destination/f'scene-{session}.geometry'
    assert scene.is_file() and geometry.is_file()
    shutil.copyfile(scene,destination/'Studio.ptscene')
    with (destination/'Studio.motion').open('wb') as stream, geometry.open('rb') as source:
        assert source.read(4)==b'PTG1'
        stream.write(b'PTM1');shutil.copyfileobj(source,stream)
        stream.write(struct.pack('<I',len(samples)))
        for sample in samples:
            with (destination/sample['file']).open('rb') as source:
                assert source.read(4)==b'PTF1'
                shutil.copyfileobj(source,stream)


if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('destination',type=Path)
    capture(parser.parse_args().destination)
