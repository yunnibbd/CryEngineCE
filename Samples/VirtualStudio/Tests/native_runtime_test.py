"""Windows acceptance of imported native characters and authored motion links.

Run with the three local Atelier scenes. VS9_BIN and VS9_PROJECT select
isolated engine binaries/project. No original GameSDK resources are modified.
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import time

import numpy as np

from capture9 import REPORT, Document, Runtime, preflight, atomic
from world import people


def imported(doc):
    return [n for n in people(doc.state) if doc.nodes[n].get('skeleton') and doc.state[n]['visible']]


def sample(runtime, doc, actors, label, output, frames=20, timeout=200):
    runtime.image += 1
    before = time.perf_counter()
    runtime.send(doc.state)
    status = runtime.wait(frames, True, timeout=timeout)
    elapsed = time.perf_counter() - before
    rows = {}
    for actor in actors:
        rows[doc.nodes[actor]['name']] = dict(native=runtime.native_pose(actor), body=runtime.mesh_stats(actor)['body'],
                                              joints=runtime.joints(actor), contacts=runtime.contacts(actor))
    shutil.copyfile(runtime.capture_file(), output/(label+'.jpg'))
    return dict(status=status, seconds=elapsed, actors=rows)


def run(output, source, contacts=True):
    output.mkdir(exist_ok=True, parents=True)
    os.environ['VS9_SET'] = 'atelier'
    doc = Document()
    doc.load(source/'Joy.vstudio',check=preflight)
    for actor in imported(doc):
        doc.state[actor].update(nativeRuntime=1, engineIK=0, collisions=0)
    runtime = Runtime(doc.state,test=True,fixed=True)
    result = dict(log=runtime.log, models={})
    print('process', runtime.proc.pid, runtime.log, flush=True)
    try:
        runtime.wait(80,timeout=130)
        for label in ('Joy','A01','Studio'):
            doc.load(source/(label+'.vstudio'),check=preflight)
            actor=imported(doc)[0]
            p=doc.state[actor]
            p.update(x=0,y=0,angle=0,size=1,z=0,collisions=0,nativeRuntime=0,engineIK=0,
                     raiseR=0,raiseL=0,step=0,crouch=0,follow=0,leftPin=0,footPin=0,leftFootPin=0)
            doc.state['view'].update(distance=3.55,x=0,y=0,z=.92,pitch=2,yaw=0,focus=0)
            rows={}
            result['models'][label]=rows
            rows['legacy']=sample(runtime,doc,[actor],label+'-legacy',output)
            p['nativeRuntime']=1
            rows['native']=sample(runtime,doc,[actor],label+'-native',output)
            p.update(raiseR=.5,raiseL=.35,smile=.45,headYaw=.15,crouch=.25,step=.3)
            rows['motion']=sample(runtime,doc,[actor],label+'-motion',output)
            pose=np.array(runtime.joints(actor))
            targets=pose[[5,8,11,14]].copy()
            targets[:2,1]-=.035;targets[:2,2]+=.025
            # Keep the already evaluated animation as the input. The native
            # solver must move the hands to the new goals itself.
            doc.state.cache_frame={actor:({'bones'},runtime.pose_history[actor]['frame'].copy(),None,None)}
            p.update(engineIK=1,follow=1,leftPin=1,footPin=1,leftFootPin=1)
            for prefix,target in zip(('hand','left','foot','leftFoot'),targets):
                p.update({prefix+c:float(v) for c,v in zip('XYZ',target)})
            for tip in ('rHand','lHand','rFoot','lFoot'):
                if 'mix/'+tip in p:p['mix/'+tip]=1.
            rows['ik']=sample(runtime,doc,[actor],label+'-ik',output)
            doc.state.cache_frame={}
            actual=np.array(runtime.joints(actor))[[5,8,11,14]]
            rows['ik']['endpoint_error_mm']=(1000*np.linalg.norm(actual-targets,axis=1)).tolist()
            if max(rows['ik']['endpoint_error_mm'])>10:
                raise AssertionError((label,'reachable hand/foot target',rows['ik']['endpoint_error_mm']))
            p.update(engineIK=0,follow=0,leftPin=0,footPin=0,leftFootPin=0,raiseR=0,raiseL=0,step=0,crouch=0)
            if contacts:
                p['collisions']=1
                rows['contact']=sample(runtime,doc,[actor],label+'-contact',output,frames=12,timeout=300)
            atomic(output/'runtime.json',result)
            print(label, {name:round(record['seconds'],2) for name,record in rows.items() if isinstance(record,dict)},flush=True)
        doc.load(source/'Ensemble.vstudio',check=preflight)
        actors=imported(doc)
        if len(actors)!=3:raise RuntimeError('Expected three imported actors in Ensemble')
        driver=next((n for n in actors if 'Joy' in doc.nodes[n]['name']),actors[0])
        for n in actors:
            doc.state[n].update(nativeRuntime=1,collisions=0,engineIK=0,raiseR=0,raiseL=0,step=0,crouch=0)
            if n!=driver:doc.set_retarget(n,driver)
        result['retarget']={}
        result['retarget']['rest']=sample(runtime,doc,actors,'Retarget-rest',output,timeout=150)
        doc.state[driver].update(raiseR=.73,raiseL=.31,crouch=.21,headYaw=.2)
        result['retarget']['motion']=sample(runtime,doc,actors,'Retarget-motion',output,timeout=150)
        atomic(output/'runtime.json',result)
    finally:
        doc.state.cache_frame={}
        if runtime.proc.poll() is None:runtime.send(doc.state,quit=True)
        result['exit']=runtime.proc.wait(40)
        atomic(output/'runtime.json',result)
        print('exit',result['exit'],flush=True)
    for rows in result['models'].values():
        for key,row in rows.items():
            for info in row['actors'].values():
                if key!='legacy' and (info['native']['version']!=2 or info['native']['joint_delta_mm']>1 or info['native']['joint_delta_deg']>.25):
                    raise AssertionError((key,info['native']))
    if result['exit']!=0:raise AssertionError('Unexpected launcher exit')
    print('PASS native imported poses and launcher shutdown',flush=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('output',type=Path)
    parser.add_argument('--source',type=Path,default=REPORT/'Atelier')
    parser.add_argument('--no-contacts',action='store_true')
    args=parser.parse_args()
    run(args.output,args.source,not args.no_contacts)
