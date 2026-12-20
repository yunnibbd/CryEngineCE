"""Check imported cloth topology and motion with IPC Toolkit's native CCD.

Inputs are the actual mesh captures made by articulated_contacts_test.py.
This diagnostic needs NumPy and IPC Toolkit (ipctk 1.6.2 or later).
"""

import argparse
import json
from pathlib import Path
import time

import ipctk
import numpy as np


def read_garments(directory, key):
    info = json.loads((directory / (key + '.json')).read_text(encoding='utf-8'))
    roles = np.fromfile(directory / (key + '.vsc'), '<u4', offset=8)
    groups = {}
    points = []
    normals = []
    with np.load(directory / (key + '.npz'), allow_pickle=False) as data:
        for index, part in enumerate(info['parts']):
            points.append(data[f'{index}_xyz'])
            normals.append(data[f'{index}_normal'])
            triangles = data[f'{index}_tri'] + part['start']
            slots = data[f'{index}_mat']
            for slot, material in enumerate(part['slots']):
                role = int(roles[material])
                if 2 <= role >> 16 <= 4 and not info['materials'][material].get('hidden'):
                    groups.setdefault(role, []).append(triangles[slots == slot])
    return (np.concatenate(points), np.concatenate(normals),
            {role: np.concatenate(faces) for role, faces in groups.items()})


def collision_mesh(bind, normals, groups):
    # Match the runtime UV seam welding. Separate opposed shell surfaces
    # remain separate collision surfaces; no authored intersection is hidden.
    canonical = np.arange(len(bind), dtype=np.int32)
    labels = np.zeros(len(bind), dtype=np.int32)
    all_faces = []
    for role, triangles in sorted(groups.items()):
        ids = np.unique(triangles)
        cells = (np.sign(bind[ids]) * np.floor(np.abs(bind[ids]) * 1e5 + .5)).astype(np.int32)
        locations = {}
        for vertex, cell in zip(ids, cells):
            entries = locations.setdefault(tuple(cell), [])
            for other in entries:
                if (np.dot(normals[vertex], normals[other]) > .1
                        and np.sum((bind[vertex] - bind[other]) ** 2) < 1e-10):
                    canonical[vertex] = canonical[other]
                    break
            entries.append(vertex)
        faces = canonical[triangles]
        labels[faces.ravel()] = role
        all_faces.append(faces)

    faces = np.concatenate(all_faces)
    source_faces = len(faces)
    # Exact zero-area faces cannot enter a physical triangle solver.
    triangles = bind[faces]
    nonzero = np.linalg.norm(np.cross(triangles[:, 1] - triangles[:, 0],
                                     triangles[:, 2] - triangles[:, 0]), axis=1) > 1e-11
    faces = faces[nonzero]
    _, first = np.unique(np.sort(faces, axis=1), axis=0, return_index=True)
    faces = faces[np.sort(first)]
    vertices, indices = np.unique(faces.ravel(), return_inverse=True)
    faces = indices.reshape(-1, 3).astype(np.int32)
    edges = ipctk.edges(faces)
    positions = bind[vertices].astype(np.float64)
    mesh = ipctk.CollisionMesh(positions, edges, faces)
    return mesh, vertices, labels[vertices], source_faces - len(faces)


def run(args):
    targets = json.loads((args.captures / 'samples.json').read_text(encoding='utf-8'))
    reference = json.loads((args.reference / 'samples.json').read_text(encoding='utf-8'))
    neutral = {row['actor']: row for row in reference if row['name'] == 'neutral'}
    report = dict(ipctk=ipctk.__version__, results=[])

    def save():
        args.output.parent.mkdir(parents=True, exist_ok=True)
        temporary = args.output.with_suffix('.tmp')
        temporary.write_text(json.dumps(report, indent=2), encoding='utf-8')
        temporary.replace(args.output)

    for actor in dict.fromkeys(row['actor'] for row in targets):
        poses = [row for row in targets if row['actor'] == actor]
        if args.actors and actor not in args.actors:
            continue
        key = poses[0]['asset']
        assert all(row['asset'] == key for row in poses)
        assert neutral[actor]['asset'] == key
        bind, normals, groups = read_garments(args.assets, key)
        if not groups:
            continue
        memberships = np.bincount(np.concatenate([np.unique(faces) for faces in groups.values()]),
                                  minlength=len(bind))
        shared_vertices = int(np.count_nonzero(memberships > 1))
        rest = np.load(args.reference / neutral[actor]['path'])

        for scope in args.scope:
            if scope == 'between_layers' and shared_vertices:
                # A vertex shared by different garment roles has no unique
                # collision-filter label. Keep the full-cloth test, and report
                # why the isolated inter-layer test cannot be interpreted.
                report['results'].append(dict(actor=actor, scope=scope, asset=key,
                                              shared_source_vertices=shared_vertices,
                                              skipped='shared garment vertices'))
                save()
                continue
            mesh, vertices, labels, removed = collision_mesh(bind, normals, groups)
            if scope == 'between_layers':
                mesh.can_collide = ipctk.make_vertex_patches_filter(labels)
            start = rest[vertices].astype(np.float64)
            row = dict(actor=actor, scope=scope, asset=key,
                       vertices=len(vertices), faces=mesh.num_faces,
                       shared_source_vertices=shared_vertices,
                       removed_degenerate_or_duplicate_faces=removed,
                       bind_intersects=bool(ipctk.has_intersections(mesh, bind[vertices].astype(np.float64))),
                       neutral_intersects=bool(ipctk.has_intersections(mesh, start)), poses=[])
            report['results'].append(row)
            print(actor, scope, 'bind', row['bind_intersects'], 'neutral', row['neutral_intersects'], flush=True)
            save()
            for pose in poses:
                if args.poses and pose['name'] not in args.poses:
                    continue
                began = time.monotonic()
                raw = np.load(args.captures / pose['input'])[vertices].astype(np.float64)
                corrected = np.load(args.captures / pose['path'])[vertices].astype(np.float64)
                step = None
                # IPC guarantees the CCD step only from a feasible state.
                if args.motion and not row['neutral_intersects']:
                    step = float(ipctk.compute_collision_free_stepsize(mesh, start, corrected))
                entry = dict(pose=pose['name'], raw_intersects=bool(ipctk.has_intersections(mesh, raw)),
                             corrected_intersects=bool(ipctk.has_intersections(mesh, corrected)),
                             collision_free_step=step, seconds=time.monotonic() - began)
                row['poses'].append(entry)
                print(entry, flush=True)
                save()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures', type=Path)
    parser.add_argument('reference', type=Path, help='Captures containing the neutral pose')
    parser.add_argument('assets', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--actors', nargs='+')
    parser.add_argument('--poses', nargs='+')
    parser.add_argument('--scope', nargs='+', choices=('full_cloth', 'between_layers'),
                        default=('full_cloth', 'between_layers'))
    parser.add_argument('--motion', action='store_true', help='Compute a native CCD step from neutral to each pose')
    run(parser.parse_args())
