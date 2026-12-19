"""Summarize the native QA plugin's render submissions, including gaps."""
import sys, statistics as stat, re, math, csv, itertools, datetime
from pathlib import Path
from collections import defaultdict, Counter
def percentile(a,p):
    if not a:return None
    return sorted(a)[max(0,math.ceil(p*len(a))-1)]
def avg(a):return stat.mean(a) if a else None
def measures(root):
    path=next((root/name for name in ('trace.csv','frames.csv') if (root/name).exists()),None)
    if not path:return
    events=[];frames=defaultdict(list);rays=[];modes=[];sizes=[];poses=[]
    work=[];samples=[];scheduling=[]
    for line in path.open(errors='replace'):
        fields=line.rstrip().split(',')
        if fields[0]=='frame' and len(fields)==18:
            frames[int(fields[2])].append([float(s) for s in fields[1:]])
        if fields[0]=='rt':rays.append([float(s) for s in fields[1:]])
        if fields[0]=='event':events.append((fields[2],float(fields[1]),int(fields[3])))
        if fields[0]=='info':
            m=re.search(r'Work \d+ vertices (\d+) BLAS (\d+) opaquePromotions (\d+) reservoirs (\d+) sharedParts (\d+)(?: movedInstances (\d+))?',line)
            if m:work.append((float(fields[1]),*map(int,m.groups('0'))))
            m=re.search(r'Scheduling \d+ early (\d+) spatial (\S+) extent (\d+x\d+) resizes (\d+) history (\d+)',line)
            if m:scheduling.append((float(fields[1]),int(m[1]),float(m[2]),int(m[4]),int(m[5])))
            m=re.search('extent (\\d+x\\d+)',line)
            if m:sizes.append((float(fields[1]),m[1]))
            n=re.search(r'Open (.+), (\d+)x(\d+), (\d+) spp, (\d+) bounces, ([-.\d]+) EV, (\d+) static triangles, (\d+) dynamic triangles, (\d+) poses',line)
            if n:modes.append((float(fields[1]),*n.groups()))
            m=re.search(r'Poses (\d+) matched (\d+) unseen (\d+) unbound (\d+) buffers (\d+)',line)
            if m:poses.append((float(fields[1]),*map(int,m.groups())))
    logfile=next((root/name for name in ('capture.log','run.log','render.log') if (root/name).is_file()),None)
    if logfile:
        for line in logfile.open(errors='replace'):
            m=re.search(r'Frame \d+ builds \d+ refits .+ dirty (\d+)/(\d+) tris (\d+) upload (\d+) direct (\d+) copy (\S+) wait (\S+)',line)
            if m:samples.append(tuple(map(float,m.groups())))
    workByRay=dict(zip((f[0] for f in rays),samples)) if len(rays)==len(samples) else {}
    gpu=[]
    if (root/'gpu.csv').exists():
        data=list(csv.reader((root/'gpu.csv').open()))[1:]
        # Coarse time base. The GPU monitor starts just before the launcher.
        # Preserve real inter-sample spacing. Do not align clocks per frame.
        for row in data:
            if len(row)<9: continue
            when=datetime.datetime.strptime(row[0],"%Y/%m/%d %H:%M:%S.%f")
            if not gpu: start=when
            gpu.append(((when-start).total_seconds()*1000,row))
    for phase in sorted(frames):
        if phase not in [2,3,4,5,6]:continue
        a=frames[phase]
        dt=[f[4] for f in a]
        t0=a[0][0]-dt[0]
        t1=a[-1][0]
        times=[f[5] for f in a if f[5]>0]
        r=[s for s in rays if t0<s[0]<=t1]
        active=[s for s in modes if t0<s[0]<=t1]
        size=Counter(s for t,s in sizes if t0<t<=t1)
        # The render worker may publish multiple completions between two
        # main-thread markers. Count distinct completed work, and report the
        # per-submit intervals as well as gaps in the completion stream.
        rt=[f[0] for f in r]
        gaps=[y-x for x,y in zip([t0]+rt,rt+[t1])]
        long=max([len(list(q)) for k,q in itertools.groupby(dt,key=lambda x:x>1000/60) if k] or [0])
        opened=next((o for o in reversed(modes) if o[0]<=t0),None)
        power=[row for t,row in gpu if t0<t<=t1]
        dirty=[workByRay[t] for t in rt if t in workByRay]
        task=[row for row in work if t0<row[0]<=t1]
        hist=[row for row in scheduling if t0<row[0]<=t1]
        pose=[row for row in poses if t0<row[0]<=t1]
        first=next((t for name,t,_ in events if name=='switch'),None)
        initial=[f[4] for f in frames[1] if first is not None and first<=f[0] and rays and f[0]<=rays[0][0]]
        stats=lambda data,i:avg([row[i] for row in data])
        d=dict(job=root.name,phase=phase,seconds=(t1-t0)/1000,submitted=len(dt),completed=len(rt),
               submitFPS=len(dt)*1000/(t1-t0),newFPS=min(len(rt),len(dt))*1000/(t1-t0) if rays else None,unmatched=max(0,len(dt)-len(rt)) if rays else None,
               p50=percentile(dt,.5),p95=percentile(dt,.95),p99=percentile(dt,.99),worst=max(dt),
               over16=sum(v>1000/60 for v in dt),over33=sum(v>1000/30 for v in dt),streak=long,
               completionP99=percentile(gaps,.99) if r else None,completionMax=max(gaps) if r else None,
               invalidGPU=len(a)-len(times),repeatGPU=sum(i==j for i,j in zip(times,times[1:])),gpuMean=avg(times),gpuP50=percentile(times,.5),gpuP99=percentile(times,.99),
               missing=avg([f[5] for f in r]),structure=avg([f[7] for f in r]),trace=avg([f[8] for f in r]),filter=avg([f[9] for f in r]),
               captures=len(active),dips=avg([f[6] for f in a]),poses=opened[-1] if opened else None,
               zMin=min(f[10] for f in a),zMax=max(f[10] for f in a),simSeconds=a[-1][16]-a[0][16],
               extents=' '.join(f'{name}={n}' for name,n in size.most_common()),
               clock=avg([int(row[1]) for row in power if len(row)>8 and row[1].strip().isdigit()]),
               gpuMem=max([int(row[8]) for row in power if len(row)>8 and row[8].strip().isdigit()] or [None]),
               switch=rays[0][0]-first if phase in (2,6) and rays and first is not None else None,
               switchWorst=max(initial or [0]) if phase in (2,6) and initial else None,
               avgDirty=stats(dirty,0),updatedTriangles=stats(dirty,2),poseUpload=stats(dirty,3),direct=stats(dirty,4),
               copyMs=stats(dirty,5),waitMs=stats(dirty,6),updatedVertices=stats(task,1),updatedBLAS=stats(task,2),
               sharedParts=stats(task,5),movedInstances=stats(task,6),spatialMs=stats(hist,2),
               maxHistory=max([row[4] for row in hist] or [0]) if hist else None,
               maxUnknown=max([row[4] for row in pose] or [0]) if pose else None,
               maxUnseenSkinned=max([row[3] for row in pose] or [0]) if pose else None,
               done=bool(events and events[-1][0]=='done'))
        yield {k:round(v,4) if isinstance(v,float) else v for k,v in d.items()}
if __name__=='__main__':
    data=[d for root in map(Path,sys.argv[1:]) for d in measures(root)]
    if not data:raise SystemExit('No measured frames')
    w=csv.DictWriter(sys.stdout,fieldnames=list(data[0]),lineterminator='\n')
    w.writeheader();w.writerows(data)
