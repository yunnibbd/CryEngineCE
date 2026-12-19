"""Independent actual-triangle audit of the Windows contact captures, run with Blender."""
import json
from pathlib import Path
import sys

import numpy as np
from mathutils.bvhtree import BVHTree


def proper_crossings(a, b):
    """Vectorized two-sided edge/face test, independent of the runtime BVH."""
    result = np.zeros(len(a), dtype=bool)
    for source, target in ((a, b), (b, a)):
        normal = np.cross(target[:, 1] - target[:, 0], target[:, 2] - target[:, 0])
        length = np.linalg.norm(normal, axis=1)
        valid = length > 1e-10
        normal /= np.maximum(length[:, None], 1e-10)
        height = np.einsum('ijk,ik->ij', source - target[:, :1], normal)
        for i in range(3):
            j = (i + 1) % 3
            x, y = height[:, i], height[:, j]
            crosses = valid & (((x > 1e-7) & (y < -1e-7)) | ((y > 1e-7) & (x < -1e-7)))
            t = np.divide(x, x-y, out=np.zeros_like(x), where=crosses)
            point = source[:, i] + (source[:, j]-source[:, i])*t[:, None]
            inside = crosses
            for k in range(3):
                edge = target[:, (k + 1) % 3]-target[:, k]
                side = np.einsum('ij,ij->i', normal, np.cross(edge, point-target[:, k]))
                inside &= side >= -1e-6*np.linalg.norm(edge, axis=1)
            result |= inside
    return result


class Surface:
    def __init__(self, positions, faces):
        self.points = np.asarray(positions, dtype='f4')
        self.faces = np.asarray(faces, dtype='i4').reshape(-1, 3)
        self.tree = BVHTree.FromPolygons(self.points.tolist(), self.faces.tolist(), all_triangles=True)

    def crossings(self, other, shared=False):
        candidates = np.asarray(self.tree.overlap(other.tree), dtype='i4').reshape(-1, 2)
        count = 0
        for begin in range(0, len(candidates), 20000):
            pairs = candidates[begin:begin+20000]
            a, b = self.faces[pairs[:, 0]], other.faces[pairs[:, 1]]
            if shared:
                keep = ~np.any(a[:, :, None] == b[:, None, :], axis=(1, 2))
                a, b = a[keep], b[keep]
            count += int(proper_crossings(self.points[a], other.points[b]).sum())
        return count


def live(folder, rec, assets):
    key = rec['asset']
    info = json.loads((assets / 'imports' / (key+'.json')).read_text())
    roles = np.fromfile(assets/'imports'/(key+'.vsc'), '<u4', offset=8)
    pos = np.load(folder/rec['path'])
    groups = {}
    with np.load(assets/'imports'/(key+'.npz')) as source:
        for index, part in enumerate(info['parts']):
            triangles = source[f'{index}_tri'] + part['start']
            slots = source[f'{index}_mat']
            for slot, material in enumerate(part['slots']):
                role = int(roles[material])
                if role:
                    groups.setdefault(role, []).append(triangles[slots == slot])
    surfaces = {role:Surface(pos,np.concatenate(faces)) for role,faces in groups.items() if len(np.concatenate(faces))}
    pairs = {}
    for outer in sorted(surfaces):
        if outer >> 16 == 1:
            continue
        for inner in sorted(surfaces):
            if inner >= outer:
                continue
            pairs[f'{inner:08x}/{outer:08x}']=surfaces[outer].crossings(surfaces[inner], shared=True)
    return pairs


def native(folder, rec, assets):
    seq = rec['seq']
    surfaces = {}
    for slot, name in enumerate(('body','top','pants','hair')):
        if slot == 2 and rec['kit']:
            continue
        path = folder/'raw'/f'{seq:03}-{slot}.bin'
        if not path.is_file():
            continue
        stats = rec['mesh'][name]
        n, t = int(stats['vertices']), int(stats['triangles'])
        if slot == 0 and not n:
            _,_,n,t,*_ = np.fromfile(assets/'vs_liner.vsm','<u4',count=6)
            n,t=int(n),int(t)
        raw = path.read_bytes()
        assert len(raw) in (148+24*n+6*t,148+24*n+12*t), (path,len(raw),n,t)
        p = np.frombuffer(raw,'<f4',count=6*n,offset=148).reshape(2,n,3)
        width = (len(raw)-148-24*n)//(3*t)
        indices = np.frombuffer(raw,'<u4' if width==4 else '<u2',offset=148+24*n).reshape(-1,3)
        if slot == 3:
            # Actual ribbon triangles away from the authored scalp links.
            model=assets/f"fiber{rec['hair']:02}.vsm"
            remap=np.fromfile(model,'<u4',count=n,offset=24)
            assert len(remap)==n
            indices=indices[((remap[indices]//2)%11>=1).all(axis=1)]
        surfaces[name] = Surface(p[0]+p[1],indices)
    pairs = {}
    for inner,outer in (('body','top'),('body','pants'),('pants','top'),('body','hair'),('top','hair'),('pants','hair')):
        if inner in surfaces and outer in surfaces:
            pairs[f'{inner}/{outer}'] = surfaces[inner].crossings(surfaces[outer])
    return pairs


if __name__ == '__main__':
    root, assets = map(Path,sys.argv[sys.argv.index('--')+1:])
    rows=[]
    for folder in sorted(root.iterdir()):
        if not (folder/'samples.json').is_file():
            continue
        for rec in json.loads((folder/'samples.json').read_text()):
            pairs=live(folder,rec,assets) if 'actor' in rec else native(folder,rec,assets)
            rows.append(dict(suite=folder.name, actor=rec.get('actor',rec.get('case')),pose=rec['pose'],pairs=pairs))
        print(folder.name, len(rows), flush=True)
    (root/'triangle-audit.json').write_text(json.dumps(rows,indent=2))
