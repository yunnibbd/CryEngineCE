"""Matched V8/off/V9 DX11 samples and presentation tracing. Requires local dressed test sources."""
from pathlib import Path
import ctypes
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import numpy as np
from studio_model import ROOT,LIBRARY,Document,Runtime,atomic
from live_pose import install,load_asset
from scene_packs import preflight

LAB=Path(os.environ.get('VS9',ROOT/'solutions_cmake/virtualstudio-content9'))
REPORT=Path(os.environ.get('VS9_REPORT',LIBRARY/'Reports/Desktop-v9'))
BASE=ROOT/'solutions_cmake/virtualstudio-content8'
NAMES=['Joy','A01','Studio']


def memory(rt):
    from ctypes import wintypes as wt
    class Usage(ctypes.Structure):
        _fields_=[('cb',wt.DWORD),('faults',wt.DWORD)]+[(n,ctypes.c_size_t) for n in 'peak resident a b c d commit max private'.split()]
    usage=Usage()
    usage.cb=ctypes.sizeof(usage)
    if ctypes.windll.psapi.GetProcessMemoryInfo(wt.HANDLE(int(rt.proc._handle)),ctypes.byref(usage),usage.cb):
        return {k:round(getattr(usage,k)/1048576,2) for k in ('resident','private','peak')}


def gpu_memory(pid):
    # Query once outside of the timing interval. GPU memory counters are per process and adapter.
    cmd=f"Get-CimInstance Win32_PerfFormattedData_GPUPerformanceCounters_GPUProcessMemory | Where-Object Name -like 'pid_{pid}_*' | Select-Object Name,DedicatedUsage,SharedUsage | ConvertTo-Json -Compress"
    p=subprocess.run(['powershell.exe','-NoProfile','-Command',cmd],creationflags=subprocess.CREATE_NO_WINDOW,capture_output=True)
    return json.loads(p.stdout) if p.stdout.strip() and not p.returncode else None


def performance(rt,d,cast,out):
    exe=Path(os.environ.get('VS9_PM','PresentMon.exe'))
    if exe.is_file():
        with (out/'monitor.log').open('wb') as f:
            mon=subprocess.Popen([exe,'--process_id',str(rt.proc.pid),'--output_file',str(out/'presents.csv'),
                 '--qpc_time_ms','--session_name','VS9_'+str(rt.proc.pid),'--no_console_stats','--timed','18','--terminate_after_timed','--terminate_on_proc_exit'],
                 stdout=f,stderr=subprocess.STDOUT,cwd=out,creationflags=subprocess.CREATE_NO_WINDOW)
        time.sleep(1.2)
    for i in range(9):
        d.evaluate(.065*i)
        rt.send(d.state)
        rt.wait(0)
    t0=time.perf_counter()
    prev=t0
    st=rt.status()
    times=[]
    for i in range(110):
        d.evaluate(i*.065)
        rt.send(d.state)
        while rt.status()['ack']!=rt.counter:
            if time.perf_counter()-prev>8:raise TimeoutError(rt.status())
            time.sleep(.0008)
        end=time.perf_counter()
        assert not rt.status()['error']
        times.append([end*1000.,(end-prev)*1000.,sum(rt.mesh_stats(n)['body']['us'] for n in cast)/1.e3])
        prev=end
    steps=rt.status()['frames']-st['frames']
    elapsed=prev-t0
    m=dict(tick_hz=steps/elapsed,pose_hz=len(times)/elapsed,cpu_skin_ms=float(np.mean(np.array(times)[:,2])),
           p95_ack_ms=float(np.percentile(np.array(times)[:,1],95)),start_ms=t0*1000,end_ms=prev*1000,elapsed=elapsed,
           frames=steps,updates=len(times),memory_mib=memory(rt))
    m['adapter']=gpu_memory(rt.proc.pid)
    atomic(out/'bench.json',m)
    np.savetxt(out/'ticks.csv',times,delimiter=',',header='qpc_ms,ack_ms,mesh_ms')
    print('measured',m,flush=True)
    if exe.is_file() and mon.poll() not in (None,0):print('PresentMon exit',mon.returncode,flush=True)


def scene9(mode):
    d=Document()
    inputs=json.loads((BASE/'imports.json').read_text())
    s=d.state
    s['A']['visible']=s['B']['visible']=0
    cast=[]
    for i,label in enumerate(NAMES):
        info=load_asset(inputs[label]['id'])
        n=install(d,info,label)
        cast.append(n)
        s[n].update(x=(i-1)*1.13)
    s['view'].update(distance=3.87,pitch=1,z=.96)
    if mode!='v8':
        from portrait import configure
        for n in cast:configure(d,n,mode!='off')
    return d,cast,inputs


def run(mode,quick=False):
    out=REPORT/mode
    data=LAB/mode
    for p in [out,data]:p.mkdir(exist_ok=True,parents=True)
    d,cast,inputs=scene9(mode)
    s=d.state
    preflight(d.data)
    rt=Runtime(s,test=True,fixed=True,skin_capture=True)
    print(mode,rt.log,rt.proc.pid,flush=True)
    samples=[]
    meta={}
    def snap(tag,keep=False):
        rt.image+=1
        rt.send(s)
        rt.wait(24,True,timeout=80)
        poses={}
        for n,label in zip(cast,NAMES):
            if not s[n]['visible']:continue
            path=Path(tempfile.gettempdir())/f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(n)}.bin'
            raw=np.fromfile(path,'<f4').reshape(-1,6)
            assert np.isfinite(raw).all()
            key=d.nodes[n]['skeleton']
            assert len(raw)==load_asset(key)['vertices']
            path.unlink()
            if keep:
                file=f'{tag}-{label}.npy'
                np.save(data/file,raw[:,:3])
                samples.append(dict(sample=tag,actor=label,key=key,path=file))
            poses[label]=rt.joints(n)
        meta[tag]=dict(joints=poses,view=s['view'].copy())
        shutil.copyfile(rt.capture_file(),out/(tag+'.jpg'))
        if keep and len(samples)%48==0:
            print('geometry',tag,len(samples),flush=True)
            atomic(data/'samples.json',samples)
    try:
        rt.wait(165,timeout=80)
        snap('neutral',True)
        for n in cast:
            info=load_asset(d.nodes[n]['skeleton'])
            for i,m in enumerate(info['morphs']):
                if m['name'] in ('edit/waist','edit/cheek','PBMWaistWidth'):
                    s[n][f'morph/{i}']={'edit/waist':.72,'edit/cheek':.65,'PBMWaistWidth':.46}[m['name']]
        snap('shaped',True)
        c=cast[2]
        info=load_asset(inputs['hair']['id'])
        install(d,info,'Studio',c)
        for part in info['parts'][:-2]:
            if part['name'] in ('shirt','hair'):
                for i in part['slots']:s[c][f'mat/{i}/visible']=0
        for i in info['parts'][-2]['slots']:
            for k,value in zip(('red','green','blue','roughness'),(.75,.23,.08,.72)):s[c][f'mat/{i}/'+k]=value
        if mode!='v8':
            from portrait import configure
            configure(d,c,mode!='off')
        snap('changed',True)
        for n in cast:
            states={k:k for k in ['wave','squat','turn','walk']}
            d.machine(n,states,[dict(source=x,dest=y,after=2.,fade=.18) for x,y in zip(states,list(states)[1:])])
        d.save(out/'Cast.vstudio')
        if not quick:performance(rt,d,cast,out)
        d.evaluate(0.)
        old_lights=[s[str(i)].copy() for i in range(4)]
        original=[s[n].copy() for n in cast]
        for who,name in zip(cast,NAMES):
            for n in cast:s[n].update(visible=int(n==who))
            s[who]['x']=0.
            info=load_asset(d.nodes[who]['skeleton'])
            head=info['bones'][info['mapping']['head']]['pivot'][2]
            for light in (['front'] if quick else ['front','side','back']):
                for i in range(4):s[str(i)]['enabled']=0
                x,y,z={'front':(0,-1.45,head+.2),'side':(-1.45,-.4,head+.3),'back':(.47,1.12,head+.31)}[light]
                s['0'].update(enabled=1,x=x,y=y,z=z,level=2.6,red=1.,green=.97,blue=.95)
                s['3'].update(enabled=1,level=.44)
                for view,yaw in [('front',0),('threequarter',45),('profile',90),('neck',20)]:
                    s['view'].update(yaw=yaw,pitch=1.,x=0,y=0,z=head+(-.104 if view=='neck' else .014),
                                     distance=.43 if view=='neck' else .70)
                    snap(f'{name}-{light}-{view}')
            print('portraits',name,flush=True)
        for i in range(4):s[str(i)]=old_lights[i]
        for n,v in zip(cast,original):s[n]=v
        s['view'].update(distance=3.87,pitch=1,z=.96,yaw=0)
        for i in (range(192) if mode!='off' and not quick else (0,24,72,120,150,162,174)):
            d.evaluate(i/24.)
            snap(f't{i:03}',True)
        print('PASS',mode,len(samples),len(meta),flush=True)
    finally:
        atomic(data/'samples.json',samples)
        atomic(out/'capture.json',meta)
        if rt.proc.poll() is None:rt.send(s,quit=True)
        print('exit',rt.proc.wait(25),flush=True)

if __name__=='__main__':run(sys.argv[1],'--quick' in sys.argv)
