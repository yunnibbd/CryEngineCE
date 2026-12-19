"""Measure PT_SET=18 combat runs. CSV output goes to stdout."""
import csv
import math
from pathlib import Path
import re
import sys
from measure import percentile


def summarize(folder):
    with (folder / 'trace.csv').open(encoding='utf-8', errors='replace') as source:
        rows = list(csv.reader(source))
    events = {row[2]: float(row[1]) for row in rows if row and row[0] == 'event'}
    start, end = events['measured'], events['return']
    seconds = (end - start) / 1000
    window = [row for row in rows if row and row[0] in ('frame', 'rt', 'shader', 'info', 'game-input')
              and start <= float(row[1]) < end]
    frames = [r for r in window if r[0] == 'frame' and r[2] == '6']
    rays = [r for r in window if r[0] == 'rt']
    shaders = [r for r in window if r[0] == 'shader' and r[2] == '6']
    players = [r for r in rows if r and r[0] == 'player']
    inputs = [r for r in window if r[0] == 'game-input']
    config = next(r for r in rows if r and r[0] == 'config')
    messages = '\n'.join(','.join(r[2:]) for r in window if r[0] == 'info')
    cpu = re.findall(r'CPU update (\S+) ms:.*?stream decode (\S+),', messages)
    lights = [int(x) for x in re.findall(r'\[PathTracingLive\] Work .*? lights (\d+)', messages)]
    rebuilds = re.findall(r'\[PathTracingLive\] Work .*? rebuiltBLAS (\d+) rebuiltTriangles (\d+)', messages)
    intervals = [float(r[5]) for r in frames]
    gpu = [float(r[6]) for r in frames if float(r[6]) > 0] if int(config[6]) else []
    first = next((float(r[1]) for r in rows if r and r[0] == 'rt'), None)
    origin = [float(x) for x in frames[0][9:12]]

    def q(values, fraction=.5):
        result = percentile(values, fraction)
        return round(result, 3) if result is not None else None

    return dict(
        run=folder.name, resolution=config[1]+'x'+config[2], dynamic_scale=int(config[13]), profiler=int(config[6]),
        seconds=round(seconds, 3), submitted=len(frames), completed=len(rays),
        submit_fps=round(len(frames) / seconds, 3),
        fresh_fps=round(min(len(frames), len(rays)) / seconds, 3) if rays else None,
        p50_ms=q(intervals), p99_ms=q(intervals, .99), max_ms=max(intervals),
        over_16_7_ms=sum(x > 1000 / 60 for x in intervals), over_100_ms=sum(x > 100 for x in intervals),
        gpu_p50_ms=q(gpu), gpu_p99_ms=q(gpu, .99),
        structure_p50_ms=q([float(r[8]) for r in rays]), trace_p50_ms=q([float(r[9]) for r in rays]),
        trace_p95_ms=q([float(r[9]) for r in rays], .95), filter_p50_ms=q([float(r[10]) for r in rays]),
        cpu_update_p50_ms=q([float(r[0]) for r in cpu]), decode_p50_ms=q([float(r[1]) for r in cpu]),
        light_min=min(lights, default=None), light_max=max(lights, default=None),
        light_count_changes=sum(a != b for a, b in zip(lights, lights[1:])),
        rebuilt_blas=sum(int(r[0]) for r in rebuilds), rebuilt_triangles=sum(int(r[1]) for r in rebuilds),
        shader_pending_max=max((int(r[4]) for r in shaders), default=None),
        shader_miss_sample_delta=int(shaders[-1][6])-int(shaders[0][6]) if len(shaders)>1 else None,
        first_trace_s=round((first-events['switch'])/1000, 3) if first is not None else None,
        ready_s=round((start-events['switch'])/1000, 3), input_events=len(inputs),
        missing_input_symbols=sum(r[5]=='0' for r in inputs),
        excursion_m=round(max(math.dist(origin,[float(x) for x in r[9:12]]) for r in frames), 3),
        health_min=min((float(r[2]) for r in players), default=None),
        dead_samples=sum(r[3]=='1' for r in players),
        particles=sum(r[0]=='fixture-particle' and r[2]=='1' for r in rows if r),
        recorded_frames=sum(r[0]=='video' for r in rows if r), done='done' in events,
    )


if __name__ == '__main__':
    records = [summarize(Path(arg)) for arg in sys.argv[1:]]
    if not records:
        raise SystemExit('Usage: python gameplay.py <run directory> ...')
    writer = csv.DictWriter(sys.stdout, fieldnames=list(records[0]), lineterminator='\n')
    writer.writeheader()
    writer.writerows(records)
