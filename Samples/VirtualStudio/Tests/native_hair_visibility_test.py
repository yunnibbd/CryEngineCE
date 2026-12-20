"""Capture actual Windows-rendered native strands across consecutive frames."""
import argparse
from pathlib import Path
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Tools'))
from native_articulated_contacts_test import state_for_native
import studio_model as studio


def silhouette(path):
    pixels = np.asarray(Image.open(path).convert('RGB'), dtype=np.int16)
    h, w = pixels.shape[:2]
    # The fixed camera shows brown strands over a neutral grey/blue suit.
    # Measure below the scalp, so even a fully drawn cap cannot pass this test.
    crop = pixels[int(.24*h):int(.435*h), int(.445*w):int(.555*w)]
    r, g, b = crop.transpose(2, 0, 1)
    return float(np.mean((r-g > 12) & (g-b > 5) & (r < 160)))


def run(folder, cpu):
    folder.mkdir(parents=True, exist_ok=True)
    _, state = state_for_native()
    actor = state['A']
    actor.update(hair=0, compute=0 if cpu else 1)
    rt = studio.Runtime(state, test=True, fixed=True, cpu=cpu, output_rate=60)
    rows = []
    print('native strands', 'CPU' if cpu else 'compute', rt.proc.pid, rt.log, flush=True)

    def capture(label, style, yaw=0., tilt=0.):
        actor.update(hair=style, headYaw=yaw, headTilt=tilt)
        rt.image += 1
        rt.send(state)
        status = rt.wait(1, shot=True, timeout=150)
        path = folder / f'{len(rows):02}-{label}.jpg'
        path.write_bytes(rt.capture_file().read_bytes())
        row = dict(label=label, style=style, yaw=yaw, tilt=tilt, visible=bool(style),
                   frame=status['frames'], pixels=silhouette(path), file=path.name)
        if style:
            mesh = rt.mesh_stats('A')['hair']
            pose = rt.native_pose('A')
            counters = rt.counters('A')['hair']
            assert mesh['finite'] == 1 and pose['mesh_request'] == pose['completed'], (mesh, pose)
            assert counters['backend'] == (0 if cpu else 1), counters
            row.update(mesh=mesh, pose=pose, counters=counters)
        if rows:
            assert row['frame'] > rows[-1]['frame'], row
        rows.append(row)
        studio.atomic(folder/'samples.json', rows)
        print(label, style, round(row['pixels'], 4), row['frame'], flush=True)

    try:
        rt.wait(20, timeout=150)
        for _ in range(3):
            capture('hidden', 0)
        for _ in range(5):
            capture('static', 6)
        for yaw, tilt in ((-12., 5.), (-24., 9.), (12., -5.), (24., -9.)):
            capture('turn', 6, yaw, tilt)
        for _ in range(4):
            capture('long', 7)
        for _ in range(2):
            capture('hidden-again', 0)
        for _ in range(3):
            capture('restored', 6)
        # Derive the minimum foreground coverage from the actual bald
        # captures in this run. A visible hair layer must add at least 5%
        # of the selected image region over the maximum hidden reading.
        reference = max(r['pixels'] for r in rows if not r['visible'])
        threshold = reference + .05
        visible = [r for r in rows if r['visible']]
        failed = [r['file'] for r in visible if r['pixels'] < threshold]
        studio.atomic(folder/'visibility.json', dict(log=rt.log, cpu=cpu,
                      hidden_max=reference, threshold=threshold,
                      visible_frames=len(visible), failures=failed,
                      minimum_visible=min(r['pixels'] for r in visible)))
        assert not failed, (threshold, failed)
    finally:
        if rt.proc.poll() is None:
            rt.send(state, quit=True)
        assert rt.proc.wait(40) == 0, rt.log


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--out', type=Path, default=studio.QA/'verification'/'native-hair')
    args = parser.parse_args()
    run(args.out/'compute', False)
    run(args.out/'cpu', True)
