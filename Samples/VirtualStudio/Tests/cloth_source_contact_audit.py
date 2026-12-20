"""Independent Blender audit of authored, animation and correction contact pairs."""

import argparse
import json
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from articulated_contacts_audit import Asset, contour_lengths
from surface_contact_audit import Surface, proper_crossings


def contacts(asset, points):
    surfaces = {role: Surface(points, faces) for role, faces in asset.faces.items() if role >> 16 != 5}
    output = {}
    for outer, surface in sorted(surfaces.items()):
        if outer >> 16 == 1:
            continue
        for inner, other in sorted(surfaces.items()):
            if inner > outer:
                continue
            same = inner == outer
            name = 'self' if same else 'body' if inner >> 16 == 1 else 'layers'
            candidates = np.asarray(surface.tree.overlap(other.tree), dtype=np.int32).reshape(-1, 2)
            if same:
                candidates = candidates[candidates[:, 0] < candidates[:, 1]]
            for offset in range(0, len(candidates), 20000):
                pairs = candidates[offset:offset + 20000]
                a, b = surface.faces[pairs[:, 0]], other.faces[pairs[:, 1]]
                if same:
                    weld = asset.weld[outer]
                    keep = ~np.any(weld[a][:, :, None] == weld[b][:, None, :], axis=(1, 2))
                else:
                    keep = ~np.any(a[:, :, None] == b[:, None, :], axis=(1, 2))
                pairs, a, b = pairs[keep], points[a[keep]], points[b[keep]]
                crossed = proper_crossings(a, b)
                lengths = contour_lengths(a[crossed], b[crossed])
                for (x, y), length in zip(pairs[crossed], lengths):
                    output[(name, outer, int(x), inner, int(y))] = float(length)
    return output


def count(keys):
    output = {'self': 0, 'layers': 0, 'body': 0}
    for key in keys:
        output[key[0]] += 1
    return output


def material_neighbours(asset):
    result={}
    for role,faces in asset.faces.items():
        if role>>16==5:continue
        weld=asset.weld[role]
        neighbours=[{i} for i in range(len(faces))]
        edges={}
        for i,f in enumerate(weld[faces]):
            for k in range(3):
                a,b=int(f[k]),int(f[(k+1)%3])
                if a!=b:edges.setdefault((min(a,b),max(a,b)),[]).append(i)
        for attached in edges.values():
            for i in attached:neighbours[i].update(attached)
        result[role]=neighbours
    return result


def adjacent(key, existing, neighbours):
    kind,outer,x,inner,y=key
    for a in neighbours[outer][x]:
        for b in neighbours[inner][y]:
            if outer==inner:
                candidate=(kind,outer,min(a,b),inner,max(a,b))
            else:candidate=(kind,outer,a,inner,b)
            if candidate in existing:return True
    return False


def report(bind, raw, current, neighbours):
    old, original, latest = set(raw), set(bind), set(current)
    inherited = latest & original
    aggravated = {key for key in inherited if current[key] > bind[key] + max(.0001, .02 * bind[key])}
    new=latest-original
    adjacent_source={key for key in new if adjacent(key,original,neighbours)}
    correction=latest-old-original
    unrelated={key for key in correction if key not in adjacent_source and not adjacent(key,old,neighbours)}
    return dict(total=count(latest), inherited=count(inherited), animation_new=count(latest-original),
                correction_new=count(correction), aggravated_source=count(aggravated),
                adjacent_source=count(adjacent_source), unrelated_correction=count(unrelated))


def run(args):
    prior = {}
    if args.baseline:
        prior = {(r['actor'], r['name']): r for r in json.loads((args.baseline/'samples.json').read_text(encoding='utf-8'))}
    results, cache = [], {}
    for row in json.loads((args.captures/'samples.json').read_text(encoding='utf-8')):
        key = row['asset']
        if key not in cache:
            asset = Asset(key, args.assets)
            info = json.loads((args.assets/(key+'.json')).read_text())
            with np.load(args.assets/(key+'.npz'), allow_pickle=False) as data:
                positions = np.concatenate([data[f'{i}_xyz'] for i in range(len(info['parts']))])
            cache[key] = asset, contacts(asset, positions), material_neighbours(asset)
        asset, source, neighbours = cache[key]
        raw_positions = np.load(args.captures/row['input'])
        raw = contacts(asset, raw_positions)
        result = dict(actor=row['actor'], pose=row['name'], authored=count(source),
                      raw=report(source, raw, raw, neighbours))
        if not args.raw_only:
            final_positions = np.load(args.captures/row['path'])
            final = contacts(asset, final_positions)
            result['final'] = report(source, raw, final, neighbours)
            previous = prior.get((row['actor'], row['name']))
            if previous:
                previous_raw = np.load(args.baseline/previous['input'])
                result['matched_input'] = bool(np.allclose(previous_raw, raw_positions, rtol=0., atol=1.e-6))
                old_positions = np.load(args.baseline/previous['path'])
                old = contacts(asset, old_positions)
                result['previous'] = report(source, contacts(asset, previous_raw), old, neighbours)
                if result['matched_input']:
                    result['solver_delta'] = report(source, old, final, neighbours)
                    result['solver_strain'] = asset.strain_comparison(raw_positions,old_positions,final_positions)
        results.append(result)
        print(json.dumps(result), flush=True)
        args.output.write_text(json.dumps(results, indent=2), encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures', type=Path)
    parser.add_argument('assets', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--baseline', type=Path)
    parser.add_argument('--raw-only', action='store_true', help='Audit the authored model and all uncorrected animation poses.')
    run(parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None))
