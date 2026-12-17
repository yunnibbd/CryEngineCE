"""Repeat the same 110 updates with a warm shader cache, alternating order."""
import sys
import shutil
from capture9 import Runtime,LAB,REPORT,Document,performance,preflight
import studio_model

mode=sys.argv[1]
out=REPORT/'timing'/(mode+'-'+sys.argv[2])
out.mkdir(parents=True,exist_ok=True)
qa=LAB/'timing'
dll='bin/win_x64/VirtualStudio.dll'
src=LAB/'baseline' if mode=='v8' else studio_model.QA
shutil.copy2(src/dll,qa/dll)
studio_model.QA=qa
d=Document()
d.load(REPORT/mode/'Cast.vstudio',check=preflight)
cast=[k for k,v in d.nodes.items()if v.get('skeleton')]
assert len(cast)==3
rt=Runtime(d.state,test=True,fixed=True)
try:
    print(rt.log,rt.proc.pid,flush=True)
    rt.wait(200,timeout=120)
    performance(rt,d,cast,out)
finally:
    if rt.proc.poll() is None:rt.send(d.state,quit=True)
    print('exit',rt.proc.wait(25))
