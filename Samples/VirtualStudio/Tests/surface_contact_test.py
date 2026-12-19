"""Matched, current-pose contact regression in the isolated Win64 workspace."""
import argparse
import os
from pathlib import Path
import sys
import tempfile
import time

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Tools'))
from studio_model import Document, QA, Runtime, atomic
from capture9 import scene9


POSES = [
    dict(raiseL=0., raiseR=0., crouch=0., step=0., headYaw=0., lean=0.),
    dict(raiseL=.4, raiseR=.2, crouch=.05, step=.5, headYaw=12., lean=4.),
    dict(raiseL=.86, raiseR=.63, crouch=.1, step=-.25, headYaw=30., lean=-7.),
    dict(raiseL=.32, raiseR=.47, crouch=.73, step=.18, headYaw=-24., lean=3.),
    dict(raiseL=.12, raiseR=.92, crouch=.56, step=-.52, headYaw=37., lean=-8.),
    dict(raiseL=0., raiseR=0., crouch=0., step=0., headYaw=0., lean=0.),
]


def native(folder, audit, record):
    s = Document().state
    for who in 'BCD':
        s[who]['visible'] = 0
    p = s['A']
    p.update(x=0, kit=0, jumper=5, pants=3, hair=12, solid=1, triangles=1, strands=1)
    s['view'].update(z=1.06, distance=2.94, x=0, pitch=1)
    raw_folder = folder / 'raw'
    previous_env = os.environ.get('VS_BENCH_RECORD')
    previous_frame_env = os.environ.get('VS_CONTACT_FRAME_RECORD')
    if record:
        raw_folder.mkdir(exist_ok=True)
        os.environ['VS_BENCH_RECORD'] = raw_folder.resolve().as_posix()
        os.environ['VS_CONTACT_FRAME_RECORD'] = '1'
    try:
        rt = Runtime(s, test=True, fixed=True, output_rate=60, collision_audit=audit)
    finally:
        if previous_env is None:
            os.environ.pop('VS_BENCH_RECORD', None)
        else:
            os.environ['VS_BENCH_RECORD'] = previous_env
        if previous_frame_env is None:
            os.environ.pop('VS_CONTACT_FRAME_RECORD', None)
        else:
            os.environ['VS_CONTACT_FRAME_RECORD'] = previous_frame_env
    print('native', audit, rt.log, rt.proc.pid, flush=True)
    rows = []
    try:
        rt.wait(35, timeout=120)
        cases = [
            ('suit', dict(kit=0, jumper=5, pants=3, hair=12, solid=1, compute=1, adaptive=1)),
            ('layered', dict(kit=5, hair=6, solid=1, compute=1, adaptive=1)),
            # A disabled soft-body simulator still supplies the current body
            # surface to the active CPU cloth and hair.
            ('capture_cpu', dict(kit=3, hair=6, solid=0, compute=0, adaptive=1)),
        ]
        for label, settings in cases:
            p.update(settings)
            rt.reset += 1
            for i, pose in enumerate(POSES):
                p.update(pose)
                previous_seq=rt.mesh_stats('A')['top']['seq']
                rt.image += 1
                rt.send(s)
                rt.wait(3, timeout=120)
                active = ['top', 'hair'] + (['pants'] if not p['kit'] else [])
                if p['solid']:
                    active.append('body')
                deadline = time.monotonic() + 40
                while True:
                    mesh = rt.mesh_stats('A')
                    contacts = rt.contacts('A')
                    stamps = {mesh[k]['seq'] for k in active}
                    complete = all(contacts[k]['version'] == 2 and contacts[k]['seq'] == mesh[k]['seq'] and
                                   contacts[k]['expected'] and contacts[k]['expected'] == contacts[k]['resolved']
                                   for k in active if k != 'body')
                    if len(stamps) == 1 and next(iter(stamps))>previous_seq and complete:
                        break
                    if time.monotonic() >= deadline:
                        raise AssertionError((mesh, contacts))
                    rt.wait(1, timeout=120)
                assert all(mesh[k]['finite'] == 1 and mesh[k]['inverted'] == 0 for k in active)
                assert all(contacts[k]['crossings_after'] <= contacts[k]['crossings_before']
                           for k in active if k != 'body')
                assert contacts['hair']['self_after'] <= contacts['hair']['self_before']
                counters = rt.counters('A')
                assert all(counters[k]['backend'] == (1 if p['compute'] else 0) for k in active)
                if not p['solid']:
                    assert mesh['body']['kind'] == 0 and contacts['top']['resolved'] & 1
                seq = int(next(iter(stamps)))
                row = dict(case=label, pose=i, seq=seq, active=active, mesh=mesh, contacts=contacts,
                           counters=counters, kit=p['kit'], hair=p['hair'], top=p['jumper'], pants=p['pants'])
                if record:
                    for slot in [0, 1, 3] + ([2] if not p['kit'] else []):
                        assert (raw_folder / f'{seq:03}-{slot}.bin').is_file(), (seq, slot)
                rows.append(row)
                atomic(folder / 'samples.json', rows)
                print(label, i, {k:(contacts[k]['crossings_before'], contacts[k]['crossings_after'],
                                   contacts[k]['self_before'], contacts[k]['self_after'],
                                   round(mesh[k]['us']/1000,1)) for k in active}, flush=True)
        # Exercise removal and reappearance after ordered jobs have run.
        p['visible'] = 0
        rt.send(s)
        rt.wait(6, timeout=90)
        p['visible'] = 1
        rt.image += 1
        rt.send(s)
        rt.wait(8, timeout=90)
        assert rt.contacts('A')['hair']['expected'] == rt.contacts('A')['hair']['resolved']
    finally:
        if rt.proc.poll() is None:
            rt.send(s, quit=True)
        assert rt.proc.wait(40) == 0
    print('PASS native ordered contacts', flush=True)


def imported(folder, audit):
    d, cast, _ = scene9('on')
    s = d.state
    rt = Runtime(s, test=True, fixed=True, skin_capture=True, collision_audit=audit)
    rows = []
    print('imported', audit, rt.log, rt.proc.pid, flush=True)
    try:
        rt.wait(40, timeout=120)
        for i, pose in enumerate(POSES):
            for n in cast:
                s[n].update(pose)
            rt.image += 1
            rt.send(s)
            rt.wait(1, True, timeout=120)
            for n, label in zip(cast, ('Joy', 'A01', 'Studio')):
                contacts = rt.contacts(n)
                mesh = rt.mesh_stats(n)['body']
                assert mesh['finite'] == 1
                assert contacts['hair']['version'] == 2 and contacts['hair']['expected']
                assert all(c['expected'] == c['resolved'] and c['crossings_after'] <= c['crossings_before']
                           for c in contacts.values())
                path = Path(tempfile.gettempdir()) / f'vs_skin_{rt.proc.pid}_{rt.image}_{rt.actors.index(n)}.bin'
                data = np.fromfile(path, '<f4').reshape(-1, 6)
                assert np.isfinite(data).all()
                filename = f'{i:02}-{label}.npy'
                np.save(folder / filename, data[:, :3])
                path.unlink()
                rows.append(dict(actor=label, pose=i, asset=d.nodes[n]['skeleton'], path=filename,
                                 contacts=contacts, mesh=mesh))
                print(label, i, {k:(v['crossings_before'],v['crossings_after']) for k,v in contacts.items()}, flush=True)
            atomic(folder / 'samples.json', rows)
    finally:
        if rt.proc.poll() is None:
            rt.send(s, quit=True)
        assert rt.proc.wait(40) == 0
    print('PASS imported contacts', flush=True)


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--suite', choices=('native','imported','both'), default='both')
    ap.add_argument('--mode', choices=('audit','repair','both'), default='both')
    ap.add_argument('--out', type=Path, default=QA/'verification'/('surface-contacts-'+time.strftime('%H%M%S')))
    ap.add_argument('--record', action='store_true', help='Requires the surface audit plugin build.')
    args = ap.parse_args()
    if args.record:
        import studio_model
        studio_model.BIN=studio_model.ROOT/'solutions_cmake/virtualstudio-content7/record-bin'
    args.out.mkdir(parents=True, exist_ok=True)
    suites = [native, imported] if args.suite == 'both' else [native if args.suite == 'native' else imported]
    modes = [True,False] if args.mode == 'both' else [args.mode == 'audit']
    for audit in modes:
        for suite in suites:
            folder = args.out/(suite.__name__+('-audit' if audit else '-repair'))
            folder.mkdir(parents=True,exist_ok=True)
            if suite is native:
                suite(folder,audit,args.record)
            else:
                suite(folder,audit)
