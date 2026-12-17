"""Summarize one or more Tools/measure.ps1 directories (requires numpy and Pillow)."""
from pathlib import Path
import json
import re
import sys

import numpy as np
from PIL import Image


def frame(folder, step):
    with Image.open(folder / (step + '.jpg')) as f:
        if f.size != (1280, 720):
            raise ValueError('Expected 1280x720')
        return np.asarray(f.convert('RGB'), dtype=np.float64)


def log(folder):
    return (folder / 'studio.log').read_text(errors='replace')


def face_error(folder, cpu):
    return float(np.abs(frame(folder, 'face') - frame(cpu, 'face'))[210:412, 530:745].mean())


def summarize(root, reference):
    samples = np.array(re.findall(r'\[StudioTiming\] \d+ ([\d.]+) ([\d.]+)', log(root)), dtype=float)
    if samples.shape != (240, 2) or not np.all(np.isfinite(samples)) or np.any(samples <= 0):
        raise ValueError(f'Invalid timers in {root}')
    return dict(run=str(root), fps=1000 / samples[:, 0].mean(), p99_ms=np.percentile(samples[:, 0], 99),
                gpu_ms=samples[:, 1].mean(), face_mae=face_error(root, reference))


def main(folders):
    runs = {}
    excluded = []
    binaries = None
    for root in folders:
        hashes = json.loads((root / 'binaries.json').read_text(encoding='utf-8-sig'))
        if binaries and hashes != binaries:
            raise ValueError('Different binaries across measurements')
        binaries = hashes
        for path in sorted(root.iterdir()):
            if not path.is_dir() or not (path / 'studio.log').is_file():
                continue
            if 'System:Quit' not in log(path) or len(list(path.glob('*.jpg'))) != 12:
                excluded.append(str(path))
                continue
            if path.name in runs:
                raise ValueError(f'Duplicate run {path.name}')
            runs[path.name] = path
    report = dict(excluded=excluded, binaries=binaries)
    indices = sorted({int(m.group(1)) for name in runs if (m := re.fullmatch(r'(?:baseline|candidate)(\d+)', name))})
    for label in ('baseline', 'candidate'):
        rows = [summarize(runs[label + str(n)], runs['manualCPU']) for n in indices]
        report[label] = dict(rows=rows, median={k: np.median([r[k] for r in rows]) for k in rows[0] if k != 'run'})
    pose = runs['poseGPU']
    state = re.findall(r'\[Studio\] Studio [AB] body mesh=(\w+) instance=(\w+)', log(pose))
    if len(state) < 2 or state[0][0] != state[1][0] or state[0][1] == state[1][1]:
        raise ValueError('Expected shared mesh and separate instances')
    report['pose'] = dict(face_mae=face_error(pose, runs['poseCPU']), instances=state[:2],
                          controls=re.findall(r'\[StudioPose\] face (\w+) joint=\d+ value=([\d.]+)', log(pose)))
    changes = {}
    for a, b in [('pair', 'edit'), ('edit', 'outfit'), ('edit', 'undo'), ('edit', 'return'),
                 ('pair', 'reset'), ('return', 'other')]:
        diff = np.abs(frame(pose, a) - frame(pose, b))
        changes[a + '_' + b] = [diff[:, :640].mean(), diff[:, 640:].mean()]
    report['half_frame_mae'] = changes
    print(json.dumps(report, indent=2, allow_nan=False))


if __name__ == '__main__':
    main(list(map(Path, sys.argv[1:])))
