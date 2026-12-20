"""Independently count actual non-adjacent triangle intersections with Blender."""
import argparse
import json
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parent))
from surface_contact_audit import Surface, proper_crossings


def welded(points, normals, faces):
    vertices=np.unique(faces)
    loc={}
    ids=np.arange(len(points),dtype=np.int32)
    cells=(np.sign(points[vertices])*np.floor(np.abs(points[vertices])*1e5+.5)).astype(np.int32)
    for i,cell in zip(vertices,cells):
        group=loc.setdefault(tuple(cell),[])
        for other in group:
            if np.dot(normals[i],normals[other])>.1 and np.sum((points[i]-points[other])**2)<1e-10:
                ids[i]=ids[other]
                break
        group.append(i)
    return ids


def self_crossings(surface, weld, contour_stats=None):
    pairs=np.asarray(surface.tree.overlap(surface.tree),dtype=np.int32).reshape(-1,2)
    pairs=pairs[pairs[:,0]<pairs[:,1]]
    count=0
    length,largest=0.,0.
    for start in range(0,len(pairs),20000):
        p=pairs[start:start+20000]
        a,b=surface.faces[p[:,0]],surface.faces[p[:,1]]
        keep=~np.any(weld[a][:,:,None]==weld[b][:,None,:],axis=(1,2))
        a,b=surface.points[a[keep]],surface.points[b[keep]]
        crossing=proper_crossings(a,b)
        count+=int(crossing.sum())
        if contour_stats is not None and crossing.any():
            lengths=contour_lengths(a[crossing],b[crossing])
            length+=float(lengths.sum())
            largest=max(largest,float(lengths.max()))
    if contour_stats is not None:
        contour_stats.update(total_mm=length*1000.,max_segment_mm=largest*1000.)
    return count


def contour_lengths(a, b):
    """Length of the common interval of two triangle/plane cuts, in metres."""
    a, b = a.astype(np.float64), b.astype(np.float64)
    an = np.cross(a[:, 1]-a[:, 0], a[:, 2]-a[:, 0])
    bn = np.cross(b[:, 1]-b[:, 0], b[:, 2]-b[:, 0])
    an /= np.maximum(np.linalg.norm(an, axis=1)[:, None], 1e-20)
    bn /= np.maximum(np.linalg.norm(bn, axis=1)[:, None], 1e-20)
    axis = np.cross(an, bn)
    magnitude = np.linalg.norm(axis, axis=1)
    axis /= np.maximum(magnitude[:, None], 1e-20)

    def interval(source, target, normal):
        height = np.einsum('ijk,ik->ij', source-target[:, :1], normal)
        nxt = np.roll(height, -1, axis=1)
        valid = (height*nxt <= 0) & (np.abs(height-nxt) > 1e-15)
        t = np.divide(height, height-nxt, out=np.zeros_like(height), where=valid)
        cut = source + (np.roll(source, -1, axis=1)-source)*t[:, :, None]
        project = np.einsum('ijk,ik->ij', cut-a[:, :1], axis)
        lower = np.min(np.where(valid, project, np.inf), axis=1)
        upper = np.max(np.where(valid, project, -np.inf), axis=1)
        return lower, upper

    lo_a, hi_a = interval(a, b, bn)
    lo_b, hi_b = interval(b, a, an)
    overlap = np.minimum(hi_a, hi_b)-np.maximum(lo_a, lo_b)
    return np.where(magnitude > 1e-10, np.maximum(overlap, 0.), 0.)


def cross_stats(surface, other):
    candidates = np.asarray(surface.tree.overlap(other.tree), dtype=np.int32).reshape(-1, 2)
    count, length, largest = 0, 0., 0.
    for start in range(0, len(candidates), 20000):
        pairs = candidates[start:start+20000]
        a, b = surface.faces[pairs[:, 0]], other.faces[pairs[:, 1]]
        keep = ~np.any(a[:, :, None] == b[:, None, :], axis=(1, 2))
        a, b = surface.points[a[keep]], other.points[b[keep]]
        crossing = proper_crossings(a, b)
        count += int(crossing.sum())
        if crossing.any():
            segments = contour_lengths(a[crossing], b[crossing])
            length += float(segments.sum())
            largest = max(largest, float(segments.max()))
    return count, dict(total_mm=length*1000., max_segment_mm=largest*1000.)


class Asset:
    def __init__(self, key, directory):
        info=json.loads((directory/(key+'.json')).read_text())
        roles=np.fromfile(directory/(key+'.vsc'),'<u4',offset=8)
        groups={}
        rest=[];normals=[]
        with np.load(directory/(key+'.npz'),allow_pickle=False) as source:
            for index,part in enumerate(info['parts']):
                rest.append(source[f'{index}_xyz'])
                normals.append(source[f'{index}_normal'])
                triangles=source[f'{index}_tri']+part['start']
                slots=source[f'{index}_mat']
                for slot,material in enumerate(part['slots']):
                    role=int(roles[material])
                    if role and (role>>16==1 or not info['materials'][material].get('hidden')):
                        groups.setdefault(role,[]).append(triangles[slots==slot])
        self.faces={k:np.concatenate(v) for k,v in groups.items() if len(np.concatenate(v))}
        points=np.concatenate(rest);normal=np.concatenate(normals)
        self.weld={k:welded(points,normal,f) for k,f in self.faces.items() if k>>16!=5}

    def audit(self, points, contours=None, self_contours=None):
        surfaces={role:Surface(points,faces) for role,faces in self.faces.items()}
        own={}
        for role,weld in self.weld.items():
            key=f'{role:08x}'
            lengths=None if self_contours is None else self_contours.setdefault(key,{})
            own[key]=self_crossings(surfaces[role],weld,lengths)
        pairs={}
        for outer in sorted(surfaces):
            if outer>>16==1:continue
            for inner in sorted(surfaces):
                if inner>=outer:continue
                key=f'{inner:08x}/{outer:08x}'
                if contours is None:
                    pairs[key]=surfaces[outer].crossings(surfaces[inner],shared=True)
                else:
                    pairs[key],contours[key]=cross_stats(surfaces[outer],surfaces[inner])
        return own,pairs


    def strain_comparison(self, reference, baseline, candidate):
        """Use actual render edges, including both parts of a multi-layer garment."""
        panels = [faces for role, faces in self.faces.items() if 2 <= role >> 16 <= 4]
        if not panels:
            return {}
        faces = np.concatenate(panels)
        edges = np.unique(np.sort(np.concatenate((faces[:, [0, 1]], faces[:, [1, 2]],
                                                  faces[:, [2, 0]])), axis=1), axis=0)
        lengths = np.linalg.norm(reference[edges[:, 1]] - reference[edges[:, 0]], axis=1)
        keep = lengths >= .00025
        edges, lengths = edges[keep], lengths[keep]
        if not len(edges):
            return {}

        def strain(points):
            ratio = np.linalg.norm(points[edges[:, 1]] - points[edges[:, 0]], axis=1) / lengths
            return np.maximum(ratio, 1. / np.maximum(ratio, 1e-8))

        before, after = strain(baseline), strain(candidate)
        return dict(edges=len(edges), p99_before=float(np.percentile(before, 99)),
                    p99_after=float(np.percentile(after, 99)), max_before=float(before.max()),
                    max_after=float(after.max()), over_before=int((before > 1.5).sum()),
                    over_after=int((after > 1.5).sum()),
                    new_over=int(((before <= 1.5) & (after > 1.5)).sum()),
                    worse_over=int(((before > 1.5) & (after > before + 1e-4)).sum()))


def compare_capture(asset, record, baseline, folder, baseline_folder, own, pairs):
    assert record['asset'] == baseline['asset'], 'Different character assets'
    reference = np.load(folder / record['input'])
    old_reference = np.load(baseline_folder / baseline['input'])
    before = np.load(baseline_folder / baseline['path'])
    after = np.load(folder / record['path'])
    assert reference.shape == before.shape == after.shape == old_reference.shape
    previous_contours, previous_self_contours = {}, {}
    previous_own, previous_pairs = asset.audit(before, previous_contours, previous_self_contours)
    increased_self = {key: [previous_own[key], count] for key, count in own.items()
                      if count > previous_own[key]}
    increased_pairs = {key: [previous_pairs[key], count] for key, count in pairs.items()
                       if int(key.split('/')[1], 16) >> 16 < 5 and count > previous_pairs[key]}
    strain = asset.strain_comparison(reference, before, after)
    return dict(input_max_delta_mm=float(np.linalg.norm(reference - old_reference, axis=1).max() * 1000.),
                self_before=previous_own, cross_before=previous_pairs, increased_self=increased_self,
                increased_cloth_pairs=increased_pairs, strain=strain,
                contours_before=previous_contours, self_contours_before=previous_self_contours)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('folder',type=Path)
    parser.add_argument('directory',type=Path)
    parser.add_argument('--require-cloth-order',action='store_true',
                        help='Fail if a previously disjoint clothing pair has a proper intersection after repair.')
    parser.add_argument('--output',type=Path,help='Write the audit to another file, keeping an earlier audit intact.')
    parser.add_argument('--baseline-folder', type=Path, help='Independently compare the same captured poses and render edges.')
    parser.add_argument('--require-no-regression', action='store_true',
                        help='Require no added cloth intersections or severe strain compared with the baseline capture.')
    args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    folder,directory=args.folder,args.directory
    if args.require_no_regression and not args.baseline_folder:
        parser.error('--require-no-regression requires --baseline-folder')
    baselines = {}
    if args.baseline_folder:
        baselines = {(row['actor'], row['name']): row for row in
                     json.loads((args.baseline_folder / 'samples.json').read_text())}
    assets={}
    rows=[]
    failures=[]
    for record in json.loads((folder/'samples.json').read_text()):
        key=record['asset']
        if key not in assets:assets[key]=Asset(key,directory)
        pos=np.load(folder/record['path'])
        contours,self_contours={},{}
        own,pairs=assets[key].audit(pos,contours,self_contours)
        row=dict(actor=record['actor'],pose=record['pose'],name=record['name'],self=own,cross=pairs,
                 contours=contours,self_contours=self_contours)
        if record.get('input'):
            before_contours,before_self_contours={},{}
            before_self,before_cross=assets[key].audit(np.load(folder/record['input']),before_contours,before_self_contours)
            row['input']=dict(self=before_self,cross=before_cross,contours=before_contours,self_contours=before_self_contours)
            introduced={pair:count for pair,count in pairs.items()
                        if not before_cross[pair] and count and int(pair.split('/')[1],16)>>16<5}
            row['new_cloth_pairs']=introduced
            if introduced and args.require_cloth_order:
                failures.append((record['actor'],record['name'],introduced))
        elif args.require_cloth_order:
            failures.append((record['actor'],record['name'],'missing posed input'))
        if args.baseline_folder:
            comparison = compare_capture(assets[key], record, baselines[(record['actor'], record['name'])],
                                         folder, args.baseline_folder, own, pairs)
            row['comparison'] = comparison
            strain = comparison['strain']
            if args.require_no_regression and (comparison['input_max_delta_mm'] > .1 or
                    comparison['increased_self'] or comparison['increased_cloth_pairs'] or
                    (strain and (strain['new_over'] or strain['worse_over'] or
                                 strain['p99_after'] > strain['p99_before'] + 1e-6))):
                failures.append((record['actor'], record['name'], comparison))
        rows.append(row)
        print(record['actor'],record['name'],sum(own.values()),sum(pairs.values()),flush=True)
        output=args.output or folder/'triangle-audit.json'
        output.write_text(json.dumps(rows,indent=2),encoding='utf-8')
    if failures:
        raise RuntimeError(f'Clothing contact or strain regression: {failures}')
