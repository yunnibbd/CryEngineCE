"""Audit animation-induced surface contacts independently of the engine's proxies.

When running this audit through Blender, pass --python-exit-code 1 so a
failed production check also produces a failing process exit code.
"""

import argparse
import json
from pathlib import Path
import sys
import time

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from adaptive_preview_audit import KINDS, comparison, counts, intersections, measure_strain, strain_topology
from articulated_contacts_audit import Asset
from cloth_source_contact_audit import adjacent, material_neighbours


def classify(source, current, neighbours):
    authored = set(source)
    present = set(current)
    added = present - authored
    separate = {key for key in added if not adjacent(key, authored, neighbours)}
    return dict(total=counts(present), inherited=counts(present & authored),
                animation_new=counts(added), independent=counts(separate),
                independent_contour_mm={kind: 1000. * sum(current[p] for p in separate if p[0] == kind)
                                        for kind in KINDS})


def principal_strain(topology, reference, baseline, candidate):
    """Compare objective in-plane stretch in the same morphed material."""
    output = {}
    for role, (_, faces) in topology.items():
        source=reference[faces].astype(np.float64)
        e,f=source[:,1]-source[:,0],source[:,2]-source[:,0]
        length=np.linalg.norm(e,axis=1)
        x=np.einsum('ij,ij->i',e,f)/np.maximum(length,1e-20)
        height=np.linalg.norm(f-e*(x/np.maximum(length,1e-20))[:,None],axis=1)
        regular=(length>=.00025)&(height>=.00025)
        length,x,height=length[regular],x[regular],height[regular]
        triangles=faces[regular]

        def distortion(points):
            p=points[triangles].astype(np.float64)
            u=(p[:,1]-p[:,0])/length[:,None]
            v=(p[:,2]-p[:,0]-u*x[:,None])/height[:,None]
            uu,vv,uv=np.einsum('ij,ij->i',u,u),np.einsum('ij,ij->i',v,v),np.einsum('ij,ij->i',u,v)
            radius=np.sqrt(np.maximum(0.,(uu-vv)**2+4.*uv**2))
            high=np.sqrt(np.maximum(0.,.5*(uu+vv+radius)))
            low=np.sqrt(np.maximum(0.,.5*(uu+vv-radius)))
            return np.maximum(high,1./np.maximum(low,1e-8))

        before,after=distortion(baseline),distortion(candidate)
        output[f'{role:08x}']=dict(role=role>>16,regular_faces=len(triangles),
            severe_before=int((before>1.5).sum()),severe_after=int((after>1.5).sum()),
            new_severe=int(((before<=1.5)&(after>1.5)).sum()),
            worsened_severe=int(((before>1.5)&(after>before+1e-4)).sum()))
    return output


def check_production(records):
    violations = {
        'animation contacts': [],
        'severe fabric edge strain': [],
        'severe source principal strain': [],
        'preview contacts': [],
        'preview strain': [],
    }
    for result in records:
        sample = (result['actor'], result['pose'])
        if sum(result['final']['independent'].values()):
            violations['animation contacts'].append(sample)
        strain = result['final_strain']
        if strain.get('new_over') or strain.get('worse_over'):
            violations['severe fabric edge strain'].append(sample)
        if any(v['new_severe'] or v['worsened_severe']
               for v in result['source_principal_strain'].values()):
            violations['severe source principal strain'].append(sample)
        if sum(result['preview_contacts']['correction_added_exact'].values()):
            violations['preview contacts'].append(sample)
        if any(v['edge_p99'] > 1.0302 or v['edges_over_material'] or
               v['faces_over_material'] or v['flipped_faces']
               for v in result['preview_strain'].values()):
            violations['preview strain'].append(sample)
    summary = {name: len(samples) for name, samples in violations.items()}
    print(f'Production check: {len(records)} samples, {summary}', flush=True)
    failed = {name: samples for name, samples in violations.items() if samples}
    if failed:
        first = {name: samples[0] for name, samples in failed.items()}
        raise AssertionError(f'Production acceptance failed: {first}')
    print('PASS animation contact and strain audit', flush=True)


def run(args):
    baseline = {(r['actor'], r['name']): r for r in json.loads((args.baseline/'samples.json').read_text())}
    records, cache, done, last_contacts = [], {}, set(), {}
    while args.stream is None or len(records) < args.stream:
        deadline = time.monotonic()+600.
        while True:
            try:
                rows = json.loads((args.captures/'samples.json').read_text())
                pending = [r for r in rows if (r['actor'], r['name']) not in done]
            except (OSError, json.JSONDecodeError):
                pending = []
            if pending:
                break
            if time.monotonic() > deadline:
                raise TimeoutError(('waiting for skinning captures', len(records)))
            time.sleep(1.)
        for row in pending:
            key = row['asset']
            if key not in cache:
                asset = Asset(key, args.assets)
                with (args.assets/(key+'.vsr')).open('rb') as handle:
                    header = np.fromfile(handle, '<u4', 8)
                    bind = np.fromfile(handle, '<f4', int(header[1])*6).reshape(-1, 6)[:, :3]
                cache[key] = asset, intersections(asset, bind), material_neighbours(asset), strain_topology(asset)
            asset, source, neighbours, topology = cache[key]
            ident = row['actor'], row['name']
            old = baseline[ident]
            assert old['asset'] == key
            shaped = np.load(args.captures/row['skinning_source'])
            saved_baseline = np.load(args.baseline/old['input'])
            previous = np.load(args.captures/row['skinning_baseline']) if 'skinning_baseline' in row else saved_baseline
            raw = np.load(args.captures/row['skinning_raw']) if 'skinning_raw' in row else np.load(args.captures/row['input'])
            current = np.load(args.captures/row['input'])
            final = np.load(args.captures/row['path'])
            reuse = last_contacts.get(ident[0], [])
            captured = []

            def audit_points(points):
                for last, contact in captured+reuse:
                    if np.array_equal(last, points):
                        captured.append((points,contact))
                        return contact
                contact=intersections(asset,points)
                captured.append((points,contact))
                return contact

            old_contacts = audit_points(previous)
            raw_contacts = audit_points(raw)
            current_contacts = audit_points(current)
            final_contacts = audit_points(final)
            source_contacts = audit_points(shaped)
            last_contacts[ident[0]]=captured
            result = dict(actor=ident[0], pose=ident[1], authored=counts(source),
                          shaped_source=classify(source, source_contacts, neighbours),
                          previous=classify(source, old_contacts, neighbours),
                          raw=classify(source, raw_contacts, neighbours),
                          skinned=classify(source, current_contacts, neighbours),
                          final=classify(source, final_contacts, neighbours),
                          animation_correction=comparison(source,old_contacts,current_contacts,neighbours),
                          joint_pose_strain=asset.strain_comparison(shaped, previous, raw),
                          pose_strain=asset.strain_comparison(shaped, previous, current),
                          final_strain=asset.strain_comparison(shaped, previous, final),
                          source_principal_strain=principal_strain(topology,shaped,previous,final),
                          preview_strain=measure_strain(topology, current, final),
                          preview_contacts=comparison(source,current_contacts,final_contacts,neighbours),
                          joint=row.get('native_joint_contacts',row.get('joint_contacts')),
                          baseline_delta_mm=float(np.linalg.norm(previous-saved_baseline, axis=1).max()*1000.),
                          pose_delta_mm=float(np.linalg.norm(current-previous, axis=1).max()*1000.))
            records.append(result)
            done.add(ident)
            args.output.write_text(json.dumps(records, indent=2), encoding='utf-8')
            print(f'{len(records)} {ident[0]} {ident[1]} '
                  f'{tuple(result["previous"]["independent"].values())} -> '
                  f'{tuple(result["skinned"]["independent"].values())} -> '
                  f'{tuple(result["final"]["independent"].values())} '
                  f'severe new/worse={result["final_strain"].get("new_over", 0)}/{result["final_strain"].get("worse_over", 0)} '
                  f'maximum pose delta={result["pose_delta_mm"]:.1f} mm', flush=True)
        if args.stream is None:
            break
    if args.stream is not None:
        assert len(records) == args.stream
    if args.require_production:
        check_production(records)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('captures', type=Path)
    parser.add_argument('assets', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--baseline', type=Path, required=True)
    parser.add_argument('--stream', type=int)
    parser.add_argument('--require-production', action='store_true')
    run(parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None))
