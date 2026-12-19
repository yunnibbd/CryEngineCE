"""Aggregate complete, independent segments. Timings and screenshots are separate jobs."""
from pathlib import Path
from statistics import mean,median
from collections import defaultdict,Counter
import csv, math, re, sys
from measure import measures,percentile

def save(path, rows):
    if not rows: return
    with path.open('w',encoding='utf-8',newline='') as file:
        writer=csv.DictWriter(file,fieldnames=list(rows[0]),lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)

def summary(roots,dest):
    segments=[]
    switches=[]
    validation=[]
    for root in roots:
        trace=next((root/t for t in ('trace.csv','frames.csv') if (root/t).exists()),None)
        if not trace: continue
        current=0
        trigger=None
        completed=0
        reset=0
        done=False
        first=None
        reloaded=0
        opened=0
        config=None
        calls=[]
        for line in trace.open(errors='replace'):
            parts=line.rstrip().split(',')
            if parts[0]=='config':config='/'.join(parts[1:])
            if parts[0]=='event':
                if parts[2]=='done':done=True
                if parts[2]=='loaded':reloaded+=1
                if parts[2]=='switch':
                    trigger=float(parts[1])
                    current+=1
                if parts[2]=='return':reset+=1
            if parts[0]=='opened':opened+=1
            if parts[0]=='rt':
                completed+=1
                if trigger is not None:
                    switches.append(dict(job=root.name,activation=current,first_ms=round(float(parts[1])-trigger,4)))
                    trigger=None
            if parts[0]=='frame' and len(parts)==18 and int(parts[2])==6:
                calls.append(int(parts[16]))
        log=next((root/t for t in ('capture.log','run.log','render.log') if (root/t).exists()),None)
        asserts=Counter()
        errors=0
        if log:
            for line in log.open(errors='replace'):
                if '[Assert]' in line:
                    found=re.search(r'\[File=.*[\\/]([^\\/\]]+)\]',line)
                    asserts[found[1] if found else 'other']+=1
                if '---FATAL ERROR' in line:errors+=1
        validation.append(dict(job=root.name,done=int(done),configs=config,loaded=reloaded,starts=current,returned=reset,
                               opens=opened,completions=completed,game_submissions=len(calls),fatal=errors,
                               assertions=' '.join(f'{name}={n}' for name,n in asserts.items())))
        # Screenshots, reload stress and incomplete runs never enter timing groups.
        if not done or current!=1 or root.name in ['013Q','004Aq','008Bq','014Bwarm','live60-quality','live60-share','016Cx','016Dx','017Dx','017Kraster','017Lnormal','018Ioverhead']: continue
        for d in measures(root):
            if d['phase']==6 and root.name in ['005A1','009A2']:continue
            segments.append(d)
    save(dest/'segments.csv',segments)
    save(dest/'runs.csv',validation)
    save(dest/'activation.csv',switches)
    groups={'A':['005A1','009A2','014A3'],'B':['013D1','015D2','018D3'],
            'rasterA':['003Ar','016Ar','017Har'],'rasterB':['007Br','017Dr','017Idr']}
    rows=[]
    for version,jobs in groups.items():
        for phase in range(2,4 if version.startswith('raster') else 6):
            group=[d for d in segments if d['job'] in jobs and d['phase']==phase and d['seconds']>=60]
            if not group: continue
            def avg(k):
                values=[d[k] for d in group if d[k]!=None]
                return round(mean(values),4) if values else None
            def weighted(k,w):
                pairs=[(d[k],d[w]) for d in group if d[k]!=None and d[w]]
                if pairs: return round(sum(v*n for v,n in pairs)/sum(n for _,n in pairs),4)
            dt=sum(d['seconds'] for d in group)
            raster=version.startswith('raster')
            sub=sum(d['submitted'] for d in group)
            n=sum(min(d['completed'],d['submitted']) for d in group)
            def worst(k):return max(d[k] for d in group)
            def total(k):return sum(d[k] for d in group)
            rows.append(dict(version=version,phase=phase,rounds=len(group),seconds=round(dt,3),submitted=sub,
                    fps=round(sub/dt,4),newFPS=None if raster else round(n/dt,4),
                    worstRoundFPS=min(d['submitFPS' if raster else 'newFPS'] for d in group),
                    maxRoundP99=worst('p99'),maxRoundGpuP99=worst('gpuP99'),worst=worst('worst'),
                    over16=total('over16'),over33=total('over33'),maxStreak=worst('streak'),
                    unpaired=None if raster else sub-n,recaptures=total('captures'),
                    gpuMean=weighted('gpuMean','submitted'),gpuMedianOfMedians=median(d['gpuP50'] for d in group),
                    trace=weighted('trace','completed'),filter=weighted('filter','completed'),
                    structure=weighted('structure','completed'),dips=avg('dips'),meanClock=avg('clock'),
                    memMax=worst('gpuMem')))
    save(dest/'aggregate.csv',rows)
if __name__=='__main__':
    summary([Path(p) for p in sys.argv[1:]],Path(__file__).resolve().parent)
