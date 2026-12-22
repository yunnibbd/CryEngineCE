"""Exercise seated and paired native poses in a non-Atelier level."""
import argparse
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import time

from capture9 import Document, REPORT, ROOT, Runtime, preflight
from full_scene_runtime_test import verify_visible_scene
from world import people


def run(output):
    output.mkdir(parents=True, exist_ok=True)
    os.environ.pop('VS9_SET', None)
    os.environ['VS9_LEVEL'] = 'example'
    doc = Document()
    doc.load(REPORT / 'Atelier' / 'Ensemble.vstudio', check=preflight)
    state = doc.state
    cast = {doc.nodes[n]['name']: n for n in people(state)
            if state[n]['visible'] and doc.nodes[n].get('skeleton')}
    assert set(cast) == {'Joy', 'A01', 'Studio'}
    for n in cast.values():
        state[n].update(nativeRuntime=1, engineIK=1, collisions=0)
    state['view'].update(nativePhysics=1, spatialVR=0, traceTextures=128)
    chair = doc.add('chair', 'Seat', x=0., y=.05, z=0., scale=1., collision=1)
    original = {n: state[n].copy() for n in cast.values()}
    rt = Runtime(state, test=True, fixed=False)
    result = {'log': rt.log, 'level': 'example', 'cast': list(cast)}
    print('launcher', rt.proc.pid, rt.log, flush=True)

    def shot(name):
        rt.image += 1
        rt.send(state)
        rt.wait(1, True, timeout=150)
        image = output / (name + '.jpg')
        shutil.copyfile(rt.capture_file(), image)
        verify_visible_scene(image)

    def save():
        (output / 'result.json').write_text(json.dumps(result, indent=2), encoding='utf8')

    try:
        rt.wait(10, timeout=180)
        who = cast['A01']
        feet = [rt.joints(who)[i] for i in (11, 14)]
        doc.bind(who, 4, chair, (0., 0., .57))
        rt.send(state)
        rt.wait(3, timeout=150)
        joints = rt.joints(who)
        result['seat_hip_error_mm'] = 1000 * math.dist(joints[0], (0., .05, .57))
        result['seat_foot_error_mm'] = [1000 * math.dist(joints[i], neutral)
                                        for i, neutral in zip((11, 14), feet)]
        print('seat', result['seat_hip_error_mm'], result['seat_foot_error_mm'], flush=True)
        assert result['seat_hip_error_mm'] < 50 and max(result['seat_foot_error_mm']) < 100
        shot('seat')
        doc.bind(who, 4)
        state[who].update(original[who])
        state[chair]['visible'] = 0
        save()

        actor, partner = cast['Joy'], cast['A01']
        state[actor].update(x=-.78, raiseL=.15)
        state[partner]['raiseR'] = .30
        offset = (0., -.055, 0.)
        doc.link_pose(actor, 1, partner, 5, offset)
        result['paired_hand_error_mm'] = []
        for raise_r in (.3, .36, .27):
            state[partner]['raiseR'] = raise_r
            rt.send(state)
            rt.wait(2, timeout=150)
            expected = tuple(v + d for v, d in zip(rt.joints(partner)[5], offset))
            error = 1000 * math.dist(rt.joints(actor)[8], expected)
            result['paired_hand_error_mm'].append(error)
            assert error < 100
        print('paired hand', result['paired_hand_error_mm'], flush=True)
        shot('paired')
        doc.link_pose(actor, 1)
        for n in cast.values():
            state[n].update(original[n])
            state[n]['collisions'] = 1
        # Exercise the existing adaptive deformation pipeline with the new
        # assembly, body anchors and facial controls present in the document.
        result['adaptive_deformation'] = []
        for sample in range(3):
            for n in cast.values():
                state[n].update(raiseL=.12+.08*sample, crouch=.06*sample,
                                **{'au/12L': .25*sample, 'au/26': .1*sample})
            rt.send(state)
            status = rt.wait(2, timeout=180)
            meshes = {name: rt.mesh_stats(n) for name, n in cast.items()}
            assert all(math.isfinite(value) for actor_data in meshes.values()
                       for part in actor_data.values() for value in part.values())
            assert all(parts['body']['vertices'] > 0 and parts['body']['finite'] == 1
                       and parts['body']['written'] > 0 for parts in meshes.values())
            result['adaptive_deformation'].append({'sample': sample, 'fps': status['fps'],
                                                    'meshes': meshes})
            print('adaptive frame', sample, status['fps'], flush=True)
            save()
        shot('adaptive')
        result['passed'] = True
    finally:
        if rt.proc.poll() is None:
            rt.send(state, quit=True)
        try:
            result['exit'] = rt.proc.wait(90)
        except subprocess.TimeoutExpired:
            rt.proc.terminate()
            result['exit'] = rt.proc.wait(15)
        log_path = ROOT / rt.log
        if log_path.exists():
            log = log_path.read_text(encoding='utf8', errors='replace')
            result['assertions'] = [line for line in log.splitlines() if '[Assert]' in line or
                                    'DEVICE_LOST' in line or 'DEVICE_REMOVED' in line]
        save()
    if result['exit'] != 0 or result.get('assertions'):
        raise AssertionError(result)


def run_still(output):
    """The game renderer must publish progressive status and export its film."""
    output.mkdir(parents=True, exist_ok=True)
    os.environ.pop('VS9_SET', None)
    os.environ['VS9_LEVEL'] = 'example'
    doc = Document()
    doc.load(REPORT / 'Atelier' / 'Ensemble.vstudio', check=preflight)
    state = doc.state
    for n in people(state):
        if doc.nodes[n].get('skeleton'):
            state[n].update(nativeRuntime=1, engineIK=1, collisions=0)
    state['view'].update(traceTextures=128, nativePhysics=0, spatialVR=0)
    rt = Runtime(state, test=True, fixed=True)
    result = {'log': rt.log, 'level': 'example'}
    print('native still process', rt.proc.pid, rt.log, flush=True)
    try:
        rt.wait(10, timeout=150)
        rt.send(state, trace=(256, 144, 4, 3, 0., 12))
        serial = rt.counter
        start = time.monotonic()
        file = Path(tempfile.gettempdir()) / f'CryPath_{rt.proc.pid}_{serial}.bmp'
        previous = -1
        while time.monotonic() - start < 180:
            status = rt.status()
            count = status['motion'][0]
            if count != previous:
                print('native still', status, flush=True)
                previous = count
            if rt.proc.poll() is not None or status['error']:
                raise RuntimeError(status)
            if status['ack'] == serial and count >= 4 and file.is_file() and file.stat().st_size >= 256*144*4+54:
                break
            time.sleep(.12)
        else:
            raise TimeoutError(rt.status())
        result.update(status=status, seconds=time.monotonic()-start)
        shutil.move(file, output / 'native-still.bmp')
        verify_visible_scene(output / 'native-still.bmp')
        rt.send(state)
        rt.wait(3, timeout=150)
        rt.image += 1
        rt.send(state)
        rt.wait(0, True, timeout=120)
        shutil.copyfile(rt.capture_file(), output / 'raster-restored.jpg')
        verify_visible_scene(output / 'raster-restored.jpg')
        result['passed'] = True
    finally:
        if rt.proc.poll() is None:
            rt.send(state, quit=True)
        try:
            result['exit'] = rt.proc.wait(75)
        except subprocess.TimeoutExpired:
            rt.proc.terminate()
            result['exit'] = rt.proc.wait(15)
        log = (ROOT / rt.log).read_text(encoding='utf8', errors='replace')
        result['assertions'] = [line for line in log.splitlines() if '[Assert]' in line or 'DEVICE_REMOVED' in line]
        (output / 'result.json').write_text(json.dumps(result, indent=2), encoding='utf8')
    assert result['exit'] == 0 and not result['assertions']


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('output', type=Path)
    parser.add_argument('--still-only', action='store_true')
    args = parser.parse_args()
    (run_still if args.still_only else run)(args.output)
