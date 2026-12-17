"""Use a dedicated project containing the original level copies and the studio plug-in only."""
import sys
import os
import shutil
import studio_model
from capture9 import Runtime,LAB,REPORT,scene9,atomic


def shots(level):
    # Local coordinates, camera follows subject. Keep the origin fixed while crossing volumes.
    if level=='testlevel':
        return [('window',2.55,.5,90),('inside',-.5,.4,110),('edge-in',2.8,.38,80),
                ('edge-out',3.3,.38,80),('route-start',8.41,-1,60),('route-mid',12.85,-1,60),
                ('route-end',17.20,-1,60)]
    return [('gate',.5,4.6,155),('overlap',.2,1.8,155),('inside',-.4,-.7,155)]


def run(mode,level,gi):
    dest=LAB/'stage'
    out=REPORT/'locations'/mode/level/gi
    out.mkdir(exist_ok=True,parents=True)
    plugin=LAB/'baseline' if mode=='v8' else LAB.parent/'virtualstudio-qa'
    dll='bin/win_x64/VirtualStudio.dll'
    shutil.copy2(plugin/dll,dest/dll)
    os.environ.update(VS9_STAGE=level,VS9_GI=gi)
    studio_model.QA=dest
    d,cast,inputs=scene9(mode)
    s=d.state
    for n in cast:s[n]['visible']=int(n==cast[0])
    for i in range(4):s[str(i)]['enabled']=0
    def place(x,y,yaw):
        s[cast[0]].update(x=x,y=y,angle=yaw)
        s['view'].update(x=x,y=y,z=1.06,distance=2.86,pitch=5,yaw=yaw,cove=0,carVisible=0,chairVisible=0)
    take=shots(level)
    place(*take[0][1:])
    rt=Runtime(s,test=True,fixed=True)
    print(mode,level,gi,rt.proc.pid,rt.log,flush=True)
    rows=[]
    try:
        rt.wait(320,timeout=145)
        for name,x,y,yaw in take:
            place(x,y,yaw)
            for n in range(2):
                rt.send(s)
                rt.wait(45)
            rt.image+=1
            rt.send(s)
            rt.wait(25,True)
            shutil.copy2(rt.capture_file(),out/(name+'.jpg'))
            rows.append(dict(name=name,view=dict(s['view']),joints=rt.joints(cast[0])))
        atomic(out/'locations.json',rows)
    finally:
        if rt.proc.poll() is None:
            rt.send(s,quit=True)
            try:rt.proc.wait(25)
            except Exception:rt.proc.terminate()
        print('exit',rt.proc.poll(),flush=True)
        for log in [dest/'user'/rt.log,dest/rt.log,studio_model.ROOT/rt.log]:
            if log.exists():shutil.copyfile(log,out/'runtime.log');break

if __name__=='__main__':
    for level in sys.argv[2].split(','):
        for gi in sys.argv[3].split(','):run(sys.argv[1],level,gi)
