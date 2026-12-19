"""Correlate gameplay stalls with cached-shader misses and hardware samples.
These are associations, not CPU/GPU critical-path timings. No frames are dropped.
"""
from pathlib import Path
import csv
import re
import sys
import math
from datetime import datetime
from statistics import median
from measure import measures
from aggregate import save

def inspect(folder):
    rows=[]
    events=[]
    anchors=[]
    player=[]
    game_inputs=[]
    trace=folder/'trace.csv'
    logfile=folder/'capture.log'
    if not logfile.is_file():logfile=folder/'render.log'
    if not trace.is_file() or not logfile.is_file(): return None,[]
    for line in trace.open(errors="replace"):
        v=line.split(',')
        if v[0]=='frame' and len(v)==18 and v[2]=='6':
            rows.append([float(x) for x in v[1:]])
        if v[0]=='player':player.append([float(x) for x in v[1:10]])
        if v[0]=='game-input':game_inputs.append(v)
        if v[0]=='event':
            events.append(v[2])
        if v[0]=='info':
            m=re.match(r'<(\d\d:\d\d:\d\d)>',v[2])
            if m: anchors.append(seconds(m[1])+.5-float(v[1])/1000)
    if 'done' not in events or not rows: return None,[]
    if anchors:
        origin=median(anchors)
    else:
        # Pure raster has no path tracer markers. Use the first hardware
        # poll for an approximate clock, including the process launch delay.
        first=(folder/'gpu.csv').read_text().splitlines()[1].split(',')[0]
        origin=seconds(first.split()[1][:8])
    misses=[]
    compiler=[]
    for line in logfile.open(errors='replace'):
        if not line.startswith('<') or len(line)<11: continue
        if 'GCM Global Cache Miss:' in line: misses.append(seconds(line[1:9])+.5-origin)
        if '[Vk Compiler]' in line: compiler.append(seconds(line[1:9])+.5-origin)
    # Use the same server wall clock as the log. File time resolution is
    # one second, so allow a half-second margin at the ends of a stall.
    gpu=[]
    with (folder/'gpu.csv').open() as stream:
        for v in list(csv.reader(stream))[1:]:
            if len(v)<9: continue
            dt=datetime.strptime(v[0],'%Y/%m/%d %H:%M:%S.%f')
            gpu.append((dt.hour*3600+dt.minute*60+dt.second+dt.microsecond/1e6-origin,int(v[3])))
    stalls=[]
    for f in rows:
        if f[4]<250: continue
        begin,end=(f[0]-f[4])/1000,f[0]/1000
        utilization=[x for t,x in gpu if begin<t<=end]
        stalls.append(dict(job=folder.name,step=int(f[3]),start_s=round(begin,3),
            end_s=round(end,3),gap_ms=f[4],last_reported_gpu_ms=f[5],
            cache_miss_lines=sum(begin-.5<=t<=end+.5 for t in misses),
            compiler_lines=sum(begin-.5<=t<=end+.5 for t in compiler),
            smi_samples=len(utilization),smi_zero=utilization.count(0),
            smi_median=median(utilization) if utilization else None))
    d=next(x for x in measures(folder) if x['phase']==6)
    fields=['job','seconds','submitted','completed','submitFPS','newFPS','p50','p99','worst','gpuMean','gpuP50','gpuP99','over33','streak','captures','simSeconds']
    record={name:d[name] for name in fields}
    sample=rows[0]
    start=(sample[0]-sample[4])/1000
    end=rows[-1][0]/1000
    record.update(inputs=events.count('input-done')+len(game_inputs),
        excursion_m=round(max(math.dist(row[8:11],sample[8:11]) for row in rows),3),
        cache_miss_lines=sum(start<=t<end for t in misses),compiler_lines=sum(start<=t<end for t in compiler),
        over250=len(stalls),stall_s=round(sum(x['gap_ms'] for x in stalls)/1000,3),
        stall_with_miss_s=round(sum(x['gap_ms'] for x in stalls if x['cache_miss_lines'])/1000,3),
        smi_samples=sum(start<=t<end for t,x in gpu),smi_zero=sum(start<=t<end and x==0 for t,x in gpu))
    record.update(player_records=len(player),with_item=sum(v[4]>0 for v in player),
        third_person=sum(v[3]>0 for v in player),hud_hidden=sum(v[8]>0 for v in player),
        health_min=min((v[1] for v in player),default=None),dead=sum(v[2]>0 for v in player),
        missing_mouse=events.count('mouse-no-symbol')+sum(v[2].startswith('m') and v[5].strip()=='0' for v in game_inputs),
        anchor='live' if anchors else 'host')
    return record,stalls

def seconds(hms):
    h,m,s=map(int,hms.split(':'))
    return h*3600+m*60+s

if __name__=='__main__':
    summary=[]
    stalls=[]
    for name in sys.argv[1:]:
        record,detail=inspect(Path(name))
        if record:
            summary.append(record)
            stalls+=detail
    dest=Path(__file__).resolve().parent
    save(dest/'play.csv',summary)
    save(dest/'stalls.csv',stalls)
