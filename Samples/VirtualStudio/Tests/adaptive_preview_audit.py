"""Independent triangle, strain and motion audit of the native adaptive preview."""

import argparse
import json
from pathlib import Path
import sys
import time

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from articulated_contacts_audit import Asset, contour_lengths
from cloth_source_contact_audit import adjacent, material_neighbours
from surface_contact_audit import Surface, proper_crossings


KINDS = ('skin', 'self', 'layers', 'body')


def intersections(asset, points):
    surfaces = {role: Surface(points, faces) for role, faces in asset.faces.items() if role >> 16 != 5}
    result = {}
    for outer, surface in sorted(surfaces.items()):
        for inner, other in sorted(surfaces.items()):
            if inner > outer or (outer >> 16 == 1 and inner != outer):
                continue
            same = inner == outer
            kind = 'skin' if outer >> 16 == 1 else 'self' if same else 'body' if inner >> 16 == 1 else 'layers'
            pairs = np.asarray(surface.tree.overlap(other.tree), dtype=np.int32).reshape(-1, 2)
            if same:
                pairs = pairs[pairs[:, 0] < pairs[:, 1]]
            for begin in range(0, len(pairs), 20000):
                candidates = pairs[begin:begin + 20000]
                a, b = surface.faces[candidates[:, 0]], other.faces[candidates[:, 1]]
                if same:
                    weld = asset.weld[outer]
                    keep = ~np.any(weld[a][:, :, None] == weld[b][:, None, :], axis=(1, 2))
                else:
                    keep = ~np.any(a[:, :, None] == b[:, None, :], axis=(1, 2))
                candidates, a, b = candidates[keep], points[a[keep]], points[b[keep]]
                crossed = proper_crossings(a, b)
                lengths = contour_lengths(a[crossed], b[crossed])
                for (x, y), length in zip(candidates[crossed], lengths):
                    result[(kind, outer, int(x), inner, int(y))] = float(length)
    return result


def counts(pairs):
    result = dict.fromkeys(KINDS, 0)
    for key in pairs:
        result[key[0]] += 1
    return result


def comparison(source, raw, final, neighbours):
    authored, before, after = set(source), set(raw), set(final)
    added = after - before
    new = added - authored
    independent = {key for key in new if not adjacent(key, authored, neighbours)
                   and not adjacent(key, before, neighbours)}
    aggravated = {key for key in before & after if final[key] > raw[key] + max(.0001, .02 * raw[key])}
    return dict(authored=counts(authored), raw=counts(before), raw_animation_new=counts(before - authored),
                final=counts(after), final_authored=counts(after & authored),
                correction_new=counts(new), correction_reintroduced_source=counts(added & authored),
                correction_added_exact=counts(added), correction_unrelated=counts(independent),
                correction_removed=counts(before - after), aggravated=counts(aggravated),
                raw_contour_mm={k: 1000. * sum(v for p, v in raw.items() if p[0] == k) for k in KINDS},
                final_contour_mm={k: 1000. * sum(v for p, v in final.items() if p[0] == k) for k in KINDS},
                max_added_contour_mm=1000. * max((final[k] for k in added), default=0.))


def strain_topology(asset):
    groups = {}
    for role, triangles in asset.faces.items():
        if role >> 16 == 5:
            continue
        edges = np.unique(np.sort(np.concatenate((triangles[:, [0, 1]], triangles[:, [1, 2]], triangles[:, [2, 0]])), axis=1), axis=0)
        groups[role] = (edges, triangles)
    return groups


def measure_strain(topology, raw, final):
    output = {}
    for role, (edges, triangles) in topology.items():
        length = np.linalg.norm(raw[edges[:, 1]] - raw[edges[:, 0]], axis=1)
        after = np.linalg.norm(final[edges[:, 1]] - final[edges[:, 0]], axis=1)
        regular = length >= .00025
        ratio = after[regular] / length[regular]
        distortion = np.maximum(ratio, 1. / np.maximum(ratio, 1.e-8))
        a, b = raw[triangles].astype(np.float64), final[triangles].astype(np.float64)
        e, f = a[:, 1] - a[:, 0], a[:, 2] - a[:, 0]
        length = np.linalg.norm(e, axis=1)
        x = np.einsum('ij,ij->i', e, f) / np.maximum(length, 1.e-20)
        height = np.linalg.norm(f - e * (x / np.maximum(length, 1.e-20))[:, None], axis=1)
        regular_faces = (length >= .00025) & (height >= .00025)
        a, b, length, x, height = a[regular_faces], b[regular_faces], length[regular_faces], x[regular_faces], height[regular_faces]
        if len(length):
            u = (b[:, 1] - b[:, 0]) / length[:, None]
            v = (b[:, 2] - b[:, 0] - u * x[:, None]) / height[:, None]
            uu, vv, uv = np.einsum('ij,ij->i', u, u), np.einsum('ij,ij->i', v, v), np.einsum('ij,ij->i', u, v)
            radius = np.sqrt(np.maximum(0., (uu - vv) ** 2 + 4. * uv ** 2))
            principal_max = np.sqrt(np.maximum(0., .5 * (uu + vv + radius)))
            principal_min = np.sqrt(np.maximum(0., .5 * (uu + vv - radius)))
            reference_normal = np.cross(a[:, 1] - a[:, 0], a[:, 2] - a[:, 0])
            corrected_normal = np.cross(b[:, 1] - b[:, 0], b[:, 2] - b[:, 0])
            flipped = int((np.einsum('ij,ij->i', reference_normal, corrected_normal) <= 0.).sum())
        else:
            principal_max = principal_min = np.ones(1)
            flipped = 0
        output[f'{role:08x}'] = dict(role=role >> 16, regular_edges=int(regular.sum()),
            edge_p99=float(np.percentile(distortion, 99)) if len(distortion) else 1.,
            edge_max=float(distortion.max()) if len(distortion) else 1., severe_edges=int((distortion > 1.5).sum()),
            edges_over_material=int((distortion > 1.1002).sum()), regular_faces=int(regular_faces.sum()),
            principal_max=float(principal_max.max()), principal_min=float(principal_min.min()),
            faces_over_material=int(((principal_max > 1.1002) | (principal_min < 1. / 1.1002)).sum()), flipped_faces=flipped)
    return output


def run(args):
    saved, previous, cache, complete = [], {}, {}, set()
    baseline = {}
    if args.baseline:
        baseline = {(r['actor'], r['name']): r for r in json.loads((args.baseline / 'samples.json').read_text(encoding='utf-8'))}
    expected = args.stream
    while expected is None or len(saved) < expected:
        deadline = time.monotonic() + 600.
        while True:
            try:
                rows = json.loads((args.captures / 'samples.json').read_text(encoding='utf-8'))
                pending = [r for r in rows if (r['actor'], r['name']) not in complete]
            except (OSError, json.JSONDecodeError):
                pending = []
            if pending:
                break
            if time.monotonic() > deadline:
                raise TimeoutError(('waiting for a native preview capture', len(saved)))
            time.sleep(.5)
        for row in pending:
            key = row['asset']
            if key not in cache:
                asset = Asset(key, args.assets)
                info = json.loads((args.assets / (key + '.json')).read_text())
                with np.load(args.assets / (key + '.npz'), allow_pickle=False) as data:
                    bind = np.concatenate([data[f'{i}_xyz'] for i in range(len(info['parts']))])
                cache[key] = (asset, intersections(asset, bind), material_neighbours(asset), strain_topology(asset))
            asset, source, neighbours, topology = cache[key]
            raw = np.load(args.captures / row['input'])
            final = np.load(args.captures / row['path'])
            before, after = intersections(asset, raw), intersections(asset, final)
            result = dict(actor=row['actor'], pose=row['name'], contacts=comparison(source, before, after, neighbours),
                          material=measure_strain(topology, raw, final),
                          garment_strain=asset.strain_comparison(raw, raw, final))
            vertices = np.unique(np.concatenate([faces.ravel() for role, faces in asset.faces.items() if role >> 16 != 5]))
            offset = final[vertices] - raw[vertices]
            result['correction'] = dict(moved_vertices=int((np.linalg.norm(offset, axis=1) > 1.e-6).sum()),
                                        maximum_mm=float(np.linalg.norm(offset, axis=1).max() * 1000.))
            last = previous.get(row['actor'])
            if last:
                result['motion'] = dict(raw_max_mm=float(np.linalg.norm(raw[vertices] - last[0], axis=1).max()*1000.),
                                        correction_max_delta_mm=float(np.linalg.norm(offset - last[1], axis=1).max()*1000.))
            previous[row['actor']] = (raw[vertices], offset)
            old = baseline.get((row['actor'], row['name']))
            if old:
                old_raw = np.load(args.baseline / old['input'])
                result['matches_previous_input'] = bool(np.allclose(old_raw, raw, rtol=0., atol=1.e-6))
                if result['matches_previous_input']:
                    old_final = np.load(args.baseline / old['path'])
                    result['previous'] = comparison(source, before, intersections(asset, old_final), neighbours)
                    result['previous_garment_strain'] = asset.strain_comparison(raw, raw, old_final)
            saved.append(result); complete.add((row['actor'], row['name']))
            args.output.write_text(json.dumps(saved, indent=2), encoding='utf-8')
            new = result['contacts']['correction_added_exact']
            print(f"{len(saved)} {row['actor']} {row['name']} added={tuple(new.values())}, "
                  f"edge={result['garment_strain'].get('max_after', 1.):.5f}, "
                  f"moved={result['correction']['moved_vertices']}", flush=True)
        if expected is None:
            break
    if expected is not None:
        assert len(saved) == expected
    if args.require_production:
        for row in saved:
            assert sum(row['contacts']['correction_unrelated'].values()) == 0, (row['actor'], row['pose'], 'new independent intersection')
            assert sum(row['contacts']['correction_added_exact'].values()) == 0, (row['actor'], row['pose'], 'new exact intersection')
            assert all(v['edge_p99'] <= 1.0302 and not v['edges_over_material'] and not v['faces_over_material'] and not v['flipped_faces'] for v in row['material'].values()), (row['actor'], row['pose'], 'material strain or face orientation')
        print('PASS adaptive preview production contact and strain audit', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures', type=Path)
    parser.add_argument('assets', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--stream', type=int)
    parser.add_argument('--baseline', type=Path)
    parser.add_argument('--require-production', action='store_true')
    run(parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else None))
