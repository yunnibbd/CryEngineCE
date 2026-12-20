"""Verify the native CryAnimation pose, secondary simulation and skinning stages together."""
import argparse
import json
import math
import os
from pathlib import Path
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Tools'))
import studio_model as studio
from articulated_contacts_test import POSES, pose_from_landmarks


def state_for_native():
    doc = studio.Document()
    state = doc.state
    for actor in 'BCD':
        state[actor]['visible'] = 0
    state['A'].update(x=0, kit=0, jumper=5, pants=3, hair=6, solid=1, triangles=1,
                      strands=1, compute=1, adaptive=0, collisions=1, separation=1)
    state['view'].update(z=1.06, distance=2.94, x=0, pitch=1)
    return doc, state


def read_frame(rt, actor, previous_seq, detailed=True):
    deadline = time.monotonic() + 75
    while True:
        pose = rt.native_pose(actor)
        joints = rt.joint_contacts(actor)
        mesh = rt.mesh_stats(actor)
        complete = (pose['version'] == joints['version'] == 1 and
                    pose['requested'] == pose['completed'] != 0 and
                    pose['surface_seq'] == joints['seq'] > previous_seq)
        if detailed:
            complete &= (pose['mesh_request'] == pose['completed'] and
                         all(v['seq'] == joints['seq'] and v['finite'] == 1 for v in mesh.values()))
        if complete:
            assert pose['joint_delta_mm'] < .01 and pose['joint_delta_deg'] < .01, pose
            return pose, joints, mesh
        if time.monotonic() >= deadline:
            raise AssertionError((pose, joints, mesh, rt.status()))
        rt.wait(1, timeout=120)


def run(folder, audit, targets=None):
    folder.mkdir(parents=True, exist_ok=True)
    raw = folder / 'raw'
    raw.mkdir(exist_ok=True)
    doc, state = state_for_native()
    p = state['A']
    previous = {k: os.environ.get(k) for k in ('VS_BENCH_RECORD', 'VS_CONTACT_FRAME_RECORD')}
    os.environ['VS_BENCH_RECORD'] = raw.resolve().as_posix()
    os.environ['VS_CONTACT_FRAME_RECORD'] = '1'
    try:
        rt = studio.Runtime(state, test=True, fixed=True, output_rate=60, joint_audit=audit)
    finally:
        for key, value in previous.items():
            if value is None:
                os.environ.pop(key, None)
            else:
                os.environ[key] = value
    print('native', 'audit' if audit else 'repair', rt.proc.pid, rt.log, flush=True)
    rows = []
    try:
        rt.wait(8, timeout=120)
        if targets is None:
            j = rt.joints('A')
            shoulder = abs(j[6][0]-j[3][0])
            targets = {name: pose_from_landmarks(name, j[0], j[1], j[2], shoulder, j[11]) for name in POSES}
        for i, name in enumerate(POSES):
            p.update(targets[name])
            previous_seq = rt.native_pose('A')['surface_seq']
            rt.image += 1
            started = time.perf_counter()
            rt.send(state)
            status = rt.wait(3, shot=True, timeout=150)
            pose, joints, mesh = read_frame(rt, 'A', previous_seq)
            contacts = rt.contacts('A')
            assert joints['proxies'] >= 40 and pose['body_samples'] > 0, (joints, pose)
            assert joints['after'] <= joints['before'] and joints['error_after'] <= joints['error_before'] + .001
            if audit:
                assert joints['after'] == joints['before'] and joints['rotation_deg'] == 0
            else:
                if name == 'reach_across':
                    assert joints['after_mm'] < 1., joints
                if name == 'folded_arms':
                    assert contacts['hair']['swept'] == 0, contacts['hair']
            assert all(mesh[k]['inverted'] == 0 for k in mesh)
            assert all(contacts[k]['expected'] != 0 and contacts[k]['expected'] == contacts[k]['resolved']
                       and contacts[k]['crossings_after'] <= contacts[k]['crossings_before'] for k in ('top', 'pants', 'hair'))
            seq = joints['seq']
            assert all((raw / f'{seq:03}-{slot}.bin').is_file() for slot in range(4))
            (folder / f'{i:02}-{name}.jpg').write_bytes(rt.capture_file().read_bytes())
            rows.append(dict(case='native', pose=i, name=name, seq=seq, active=list(mesh), mesh=mesh,
                             contacts=contacts, counters=rt.counters('A'), native_pose=pose, joint_contacts=joints,
                             joints=rt.joints('A'), rig=rt.rig('A'), kit=p['kit'], hair=p['hair'], top=p['jumper'],
                             pants=p['pants'], fps=status['fps'], elapsed=time.perf_counter()-started))
            studio.atomic(folder / 'samples.json', rows)
            print(name, 'joints', joints['before'], joints['after'], round(joints['after_mm'], 3),
                  'pose', pose, flush=True)

        if not audit:
            # Native skeleton contacts also run with all mesh simulators off.
            p.update(solid=0, triangles=0, strands=0)
            p.update(targets['folded_arms'])
            rt.image += 1; rt.send(state); rt.wait(6, timeout=120)
            pose, joints, _ = read_frame(rt, 'A', 0, detailed=False)
            assert joints['proxies'] >= 40 and pose['mesh_request'] == 0
            lightweight = dict(pose=pose, joints=joints)

            # Lock the authored elbow before changing another limb. Its local
            # orientation must remain identical, including the collision pass.
            doc.data['world']['locks']['A'] = ['rForeArm']
            rt.send(state); rt.wait(5, timeout=120)
            locked = rt.rig('A')['bones']['rForeArm']
            p.update(targets['overhead'])
            rt.image += 1; rt.send(state); rt.wait(5, timeout=120)
            after = rt.rig('A')['bones']['rForeArm']
            dot = abs(sum(a*b for a, b in zip(locked, after)))
            angle = 2*math.degrees(math.acos(min(1., dot)))
            assert angle < .1, (locked, after, angle)

            p['collisions'] = 0
            rt.image += 1; rt.send(state); rt.wait(5, timeout=120)
            assert rt.joint_contacts('A')['proxies'] == 0
            p['visible'] = 0
            rt.send(state); rt.wait(5, timeout=120)
            assert rt.native_pose('A')['requested'] == 0
            p.update(visible=1, collisions=1)
            rt.image += 1; rt.send(state); rt.wait(5, timeout=120)
            assert rt.joint_contacts('A')['proxies'] >= 40
            studio.atomic(folder / 'toggles.json', dict(lightweight=lightweight, lock_delta_deg=angle,
                          restored_pose=rt.native_pose('A'), restored_contacts=rt.joint_contacts('A')))
    finally:
        if rt.proc.poll() is None:
            rt.send(state, quit=True)
        assert rt.proc.wait(40) == 0, rt.log
    return targets


def verify_support(audit_folder, repair_folder):
    reference = json.loads((audit_folder/'samples.json').read_text())
    repaired = json.loads((repair_folder/'samples.json').read_text())
    segments = ((3,4),(4,5),(6,7),(7,8),(9,10),(10,11),(12,13),(13,14))
    assert len(reference) == len(repaired) == len(POSES)
    results = []
    for before, after in zip(reference, repaired, strict=True):
        assert before['name'] == after['name']
        maximum = max(abs(math.dist(before['joints'][a], before['joints'][b]) -
                          math.dist(after['joints'][a], after['joints'][b])) for a,b in segments)
        below = max(0., *(min(before['joints'][i][2], reference[0]['joints'][i][2]) -
                           after['joints'][i][2] for i in (11,14)))
        assert maximum < .0001, (after['name'], maximum)
        assert below < .0006, (after['name'], below)
        results.append(dict(pose=after['name'], max_segment_delta_mm=maximum*1000,
                            foot_support_violation_mm=below*1000))
    studio.atomic(repair_folder/'support.json', results)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--out', type=Path, default=studio.QA/'verification'/'native-contacts')
    parser.add_argument('--repair-only', action='store_true', help='Reuse native-targets.json from a matching audit.')
    parser.add_argument('--audit-dir', type=Path, help='Matching native audit if it is in another output directory.')
    args = parser.parse_args()
    studio.BIN = studio.ROOT/'solutions_cmake/virtualstudio-content7/record-bin'
    if args.repair_only:
        targets = json.loads((args.out/'native-targets.json').read_text())
    else:
        targets = run(args.out/'native-audit', True)
        studio.atomic(args.out/'native-targets.json', targets)
    run(args.out/'native-repair', False, targets)
    verify_support(args.audit_dir or args.out/'native-audit', args.out/'native-repair')
    print('PASS 18 native pose and mesh samples, lock/enable/visibility transitions', flush=True)
