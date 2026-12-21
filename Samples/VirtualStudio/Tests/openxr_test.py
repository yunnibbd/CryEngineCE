"""Test the optional Windows OpenXR bridge with the official loader.

The test runtime is supplied as a DLL. Only this child process sees the
runtime manifest; no installed headset configuration is changed.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shutil

from capture9 import REPORT, ROOT, Document, Runtime, preflight, atomic
from world import people


def load_scene(label='Joy'):
    doc=Document()
    doc.load(REPORT/'Atelier'/(label+'.vstudio'),check=preflight)
    for n in people(doc.state):
        if doc.nodes[n].get('skeleton'):
            doc.state[n].update(collisions=0,nativeRuntime=1)
    doc.state['view'].update(distance=3.55,x=0,y=0,z=.92,pitch=2,yaw=0,focus=0)
    return doc


def run(output,mock=None,direct=False):
    output.mkdir(exist_ok=True,parents=True)
    os.environ['VS9_OPENXR']='1'
    os.environ['VS9_SET']='atelier'
    log=output/'runtime.log'
    if mock:
        if not direct:
            manifest=output/'runtime.json'
            atomic(manifest,dict(file_format_version='1.0.0',runtime=dict(name='CryEngine test runtime',library_path=str(mock.resolve()))))
            os.environ['XR_RUNTIME_JSON']=str(manifest.resolve())
        os.environ['CRY_OPENXR_MOCK_LOG']=str(log.resolve())
        log.write_text('',encoding='utf8')
    doc=load_scene()
    runtime=Runtime(doc.state,test=True,fixed=True)
    print('process',runtime.proc.pid,runtime.log,flush=True)
    summary=dict(engineLog=runtime.log,mock=bool(mock),directTestPlugin=direct,actors={})
    try:
        runtime.wait(100,timeout=120)
        for label in (('Joy','A01','Studio') if mock else ('Joy',)):
            doc=load_scene(label)
            runtime.image+=1;runtime.send(doc.state)
            summary['status']=runtime.wait(40,True,timeout=80)
            summary['actors'][label]=summary['status']
            capture=runtime.capture_file()
            if mock:
                for eye in ('l','r'):
                    source=capture.with_name(capture.stem+'_'+eye+capture.suffix)
                    shutil.copyfile(source,output/(label+'-'+eye+'.jpg'))
            else:
                shutil.copyfile(capture,output/'mirror.jpg')
    finally:
        if runtime.proc.poll() is None:runtime.send(doc.state,quit=True)
        summary['exit']=runtime.proc.wait(35)
        atomic(output/'result.json',summary)
    if mock:
        evidence=log.read_text(encoding='utf8')
        rows=re.findall(r'projection frame=(\d+) layers=(\d+) left=([0-9a-f]+) right=([0-9a-f]+) ipd=([\d.]+)',evidence)
        summary['projections']=rows
        summary['handTrackers']=evidence.count('hand tracker created')
        summary['handJointSamples']=evidence.count('hand joints located 26')
        summary['balanced']='balanced=1' in evidence
        atomic(output/'result.json',summary)
        if len(rows)<2 or not any(l!=r and int(l,16) and int(r,16) for _,_,l,r,_ in rows) or not summary['balanced']:
            raise AssertionError('No completed two-eye swapchain submission or unbalanced frames')
        if summary['handTrackers']!=2 or summary['handJointSamples']<2:
            raise AssertionError('Hand joint tracking was not exercised')
    if summary['exit']:raise AssertionError(summary)
    engine_log=(ROOT/runtime.log).read_text(encoding='utf8',errors='replace')
    summary['assertions']=[line for line in engine_log.splitlines() if '[Assert]' in line]
    atomic(output/'result.json',summary)
    if summary['assertions']:raise AssertionError(summary['assertions'])
    print(summary,flush=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('output',type=Path)
    parser.add_argument('--mock',type=Path)
    parser.add_argument('--direct',action='store_true',help='Use an isolated plugin compiled with CRY_OPENXR_TEST_RUNTIME')
    args=parser.parse_args()
    if args.direct and not args.mock:parser.error('--direct requires --mock')
    run(args.output,args.mock,args.direct)
