"""Independent studio lamp exposures in the real DX11 viewport."""
from capture9 import scene9,REPORT,Runtime,shutil,atomic
from measure9 import luminance
d,cast,_=scene9('on')
folder=REPORT/'lamps'
folder.mkdir(exist_ok=True)
s=d.state
rt=Runtime(s,test=True,fixed=True)
print(rt.proc.pid,rt.log,flush=True)
try:
    rt.wait(165,timeout=90)
    results={}
    for name,index in [('base',-1),('key',0),('fill',1),('rim',2),('front',3),('all',4)]:
        for j in range(4):s[str(j)]['enabled']=int(j==index or index==4)
        rt.image+=1
        rt.send(s)
        rt.wait(25,True)
        file=folder/(name+'.jpg')
        shutil.copyfile(rt.capture_file(),file)
        results[name]={k:luminance(file,(x-35,195,x+35,518)) for k,x in zip(('Joy','A01','Studio'),(334,640,946))}
    atomic(folder/'lights.json',results)
    print('PASS lamps',flush=True)
finally:
    if rt.proc.poll() is None:rt.send(s,quit=True)
    print('exit',rt.proc.wait(25))
