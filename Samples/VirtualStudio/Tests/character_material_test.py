"""Render the same dressed actors and cameras through the CPU and Compute path tracer."""
import argparse
import os
from pathlib import Path
import shutil
import struct
import tempfile
import time

import numpy as np
from PIL import Image

from capture9 import REPORT, Document, Runtime, preflight, atomic
from trace_scene import prepare
from rig_asset import DEST
from world import people


def material_stats(doc):
    results = dict(materials=0, enhanced=0, maps=[0] * 11, relative_specular_maps=0, roles={}, optical_models={})
    for actor in people(doc.state):
        node = doc.nodes[actor]
        cfg = node.get('portrait')
        if not cfg or not cfg['enabled'] or not doc.state[actor]['visible']:
            continue
        data = (DEST / (cfg['surface'] + '.pt9')).read_bytes()
        magic, count = struct.unpack_from('<4sI', data)
        assert magic == b'MAT4'
        results['materials'] += count
        offset = 8
        for _ in range(count):
            role, width, height, *_ = struct.unpack_from('<IIIfff', data, offset)
            offset += 24 + width * height * 4
            enabled = struct.unpack_from('<I', data, offset)[0]
            offset += 40
            model = struct.unpack_from('<I', data, offset)[0]
            offset += 68
            results['enhanced'] += enabled
            results['roles'][role] = results['roles'].get(role, 0) + enabled
            results['optical_models'][model] = results['optical_models'].get(model, 0) + enabled
            for slot in range(11):
                width, height, channel = struct.unpack_from('<III', data, offset)
                offset += 12 + width * height * 4
                results['maps'][slot] += int(width > 0 and height > 0)
                if slot == 2 and width and height and channel & 16:
                    results['relative_specular_maps'] += 1
        assert offset == len(data)
    assert results['enhanced'] > 0 and results['maps'][0] > 0
    return results


def render(runtime, scene, width, samples, mode, output):
    runtime.send(scene, trace=(width, width * 9 // 16, samples, 5, 0., mode))
    path = Path(tempfile.gettempdir()) / f'CryPath_{runtime.proc.pid}_{runtime.counter}.bmp'
    start = time.monotonic()
    while time.monotonic() - start < 500:
        if runtime.proc.poll() is not None:
            raise RuntimeError(runtime.log)
        status = runtime.status()
        if status['error']:
            raise RuntimeError(status)
        if status['ack'] == runtime.counter and status['motion'][0] == samples and path.exists():
            with Image.open(path) as film:
                image = np.asarray(film.convert('RGB')).copy()
                assert film.size == (width, width * 9 // 16)
                film.save(output)
            path.unlink()
            assert status['trace_device'] == mode
            assert image.std() > 5
            metrics = dict(seconds=round(time.monotonic() - start, 3), device=mode,
                           samples=samples, rgb_mean=float(image.mean()), rgb_std=float(image.std()))
            runtime.send(scene)
            runtime.wait(12)
            return metrics, image
        time.sleep(.1)
    raise TimeoutError(runtime.status())


def run(output, width, samples):
    output.mkdir(exist_ok=True, parents=True)
    os.environ['VS9_SET'] = 'atelier'
    doc = Document()
    names = ('Joy', 'A01', 'Studio')

    def load(name):
        doc.load(REPORT / 'Atelier' / (name + '.vstudio'), check=preflight)
        for actor in people(doc.state):
            if doc.nodes[actor].get('skeleton'):
                doc.state[actor].update(collisions=0, nativeRuntime=1)
        prepare(doc.state)

    load(names[0])
    runtime = Runtime(doc.state, test=True, fixed=True)
    result = dict(width=width, height=width * 9 // 16, samples=samples, actors={}, engineLog=runtime.log)
    print('process', runtime.proc.pid, runtime.log, flush=True)
    try:
        runtime.wait(80, timeout=90)
        for name in names:
            load(name)
            row = dict(materials=material_stats(doc))
            result['actors'][name] = row
            runtime.image += 1
            runtime.send(doc.state)
            runtime.wait(30, True, timeout=80)
            shutil.copyfile(runtime.capture_file(), output / (name + '-raster.jpg'))
            images = []
            for mode, label in ((6, 'compute'), (2, 'cpu')):
                row[label], image = render(runtime, doc.state, width, samples, mode, output / (name + '-' + label + '.png'))
                images.append(image)
                print(name, label, row[label], flush=True)
                atomic(output / 'result.json', result)
            row['cpu_compute_mean_abs_rgb'] = float(np.abs(images[0].astype(np.float32) - images[1]).mean())
            print(name, row['materials'], 'MAE', row['cpu_compute_mean_abs_rgb'], flush=True)
            atomic(output / 'result.json', result)
    finally:
        if runtime.proc.poll() is None:
            runtime.send(doc.state, quit=True)
        result['exit'] = runtime.proc.wait(35)
        atomic(output / 'result.json', result)
    assert result['exit'] == 0


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('output', type=Path)
    parser.add_argument('--width', type=int, default=384)
    parser.add_argument('--samples', type=int, default=8)
    args = parser.parse_args()
    run(args.output, args.width, args.samples)
