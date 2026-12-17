"""Run progressive C++ stills, request cancellation, save raw film and the matching raster view."""
from capture9 import REPORT,Document,Runtime,preflight,atomic
import tempfile
from pathlib import Path
import os
import time
import sys
import shutil
from trace_scene import prepare
from PIL import Image

os.environ['VS9_SET']='atelier'
src=REPORT/'Atelier'
dest=REPORT/(sys.argv[1] if len(sys.argv)>1 else 'Native')
dest.mkdir(exist_ok=True)
w=int(sys.argv[2])
samples=int(sys.argv[3])
names=sys.argv[4:]
doc=Document()
doc.load(src/(names[0]+'.vstudio'),check=preflight)
rt=Runtime(doc.state,test=True,fixed=True)
print(rt.log,rt.proc.pid,flush=True)
stats={}
try:
    rt.wait(185,timeout=80)
    for label in names:
        doc.load(src/(label+'.vstudio'),check=preflight)
        s=doc.state
        prepare(s)
        rt.image+=1
        rt.send(s)
        rt.wait(40,True,timeout=70)
        shutil.copyfile(rt.capture_file(),dest/(label+'-DX11.jpg'))
        if label==names[0]:
            rt.send(s,trace=(320,180,256,4,0.))
            rt.wait(3)
            rt.send(s)
            rt.wait(15)
        t=time.perf_counter()
        rt.send(s,trace=(w,w*9//16,samples,5,float(os.environ.get('VS9_EV','0'))))
        path=Path(tempfile.gettempdir())/f'CryPath_{rt.proc.pid}_{rt.counter}.bmp'
        print('Start',label,rt.counter,flush=True)
        last=-1
        passes=[]
        while True:
            if time.perf_counter()-t>800:raise TimeoutError(rt.status())
            if rt.proc.poll() is not None:raise RuntimeError(rt.proc.returncode)
            st=rt.status()
            if st['error']:raise RuntimeError(st)
            count,limit=st['motion']
            if st['ack']==rt.counter and int(limit)==samples and count>last and (count<samples or path.exists()):
                last=int(count)
                passes.append([last,round(time.perf_counter()-t,3)])
                print(label,passes[-1],flush=True)
            if path.exists() and last==samples:break
            time.sleep(.05)
        with Image.open(path)as img:
            assert img.size==(w,w*9//16)
            img.save(dest/(label+'.png'))
        path.unlink()
        stats[label]=dict(size=img.size,passes=passes,seconds=passes[-1][1])
        atomic(dest/'timings.json',stats)
        rt.send(s)
        rt.wait(12)
finally:
    if rt.proc.poll() is None:rt.send(doc.state,quit=True)
    print('exit',rt.proc.wait(25))
