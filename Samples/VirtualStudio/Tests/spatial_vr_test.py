"""Exercise the runtime spatial interaction with a process-local OpenXR mock."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import time

from capture9 import REPORT, ROOT, Document, Runtime, preflight
from world import people


def run(output):
    output.mkdir(parents=True,exist_ok=True)
    log=output/'runtime.log';log.write_text('',encoding='utf8')
    os.environ.update(VS9_OPENXR='1',VS9_SET='atelier',CRY_OPENXR_TEST_INTERACTION='1',CRY_OPENXR_MOCK_LOG=str(log.resolve()))
    doc=Document();doc.load(REPORT/'Atelier'/'Ensemble.vstudio',check=preflight)
    s=doc.state
    cast=[n for n in people(s) if s[n]['visible'] and doc.nodes[n].get('skeleton')]
    for n in cast:s[n].update(collisions=0,nativeRuntime=1,engineIK=1)
    # The mock uses a recentered standing-height tracking origin. The authored
    # camera is the virtual head position, so hands are roughly .37 m below it.
    s['view'].update(distance=1.1,x=0.,y=0.,z=1.65,pitch=0.,yaw=0.,focus=0,nativePhysics=1,spatialVR=1)
    doc.add('block','Reachable platform',x=0.,y=-.30,z=.76,scale=.82,collision=1)
    for x in (-.28,.28):doc.add('ball','Hand prop',x=x,y=-.30,z=1.29,scale=.24,collision=1,dynamic=1)
    s.runtime_actor=cast[1];s.runtime_running=True
    rt=Runtime(s,test=True,fixed=True)
    result=dict(log=rt.log,frames=[],handTracking=[False,False],grabbed=[set(),set()],released=[False,False])
    print('OpenXR test',rt.proc.pid,rt.log,flush=True)
    try:
        rt.wait(2,timeout=160)
        origin=rt.status()['frames'];previous=[0,0]
        deadline=time.monotonic()+120
        while time.monotonic()<deadline:
            rt.send(s);rt.wait(1,timeout=35)
            feedback=rt.native_feedback()
            if not feedback:continue
            for i,hand in enumerate(feedback['hands']):
                result['handTracking'][i]|=(hand['flags']&7)==7
                if hand['object']:result['grabbed'][i].add(hand['object'])
                if previous[i] and not hand['object']:result['released'][i]=True
                previous[i]=hand['object']
            result['frames'].append(dict(tick=rt.status()['frames'],actor=feedback['actor'],hands=feedback['hands']))
            rt.sync_native_bodies(doc,feedback)
            if rt.status()['frames']-origin>190 and all(result['released']):break
        rt.image+=1;rt.send(s);rt.wait(2,True,timeout=80)
    finally:
        if rt.proc.poll() is None:rt.send(s,quit=True)
        try:result['exit']=rt.proc.wait(60)
        except subprocess.TimeoutExpired:
            rt.proc.terminate();result['exit']=rt.proc.wait(15)
        result['grabbed']=[sorted(x) for x in result['grabbed']]
        result['selectedActors']=list(dict.fromkeys(frame['actor'] for frame in result['frames']))
        evidence=log.read_text(encoding='utf8',errors='replace')
        result['haptics']=evidence.count('haptic')
        result['stereoBalanced']='balanced=1' in evidence
        engine=(ROOT/rt.log).read_text(encoding='utf8',errors='replace')
        result['assertions']=[line for line in engine.splitlines() if '[Assert]' in line]
        (output/'result.json').write_text(json.dumps(result,indent=2),encoding='utf8')
    print({k:v for k,v in result.items() if k!='frames'},flush=True)
    assert result['exit']==0 and not result['assertions'] and result['stereoBalanced']
    assert all(result['handTracking']) and all(result['grabbed']) and all(result['released']) and result['haptics']>=4
    assert set(result['grabbed'][0]).isdisjoint(result['grabbed'][1]) and len(result['selectedActors'])>=2


if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('output',type=Path)
    run(parser.parse_args().output)
