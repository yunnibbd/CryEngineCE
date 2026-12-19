"""Independently count actual non-adjacent triangle intersections with Blender."""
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


def self_crossings(surface, weld):
    pairs=np.asarray(surface.tree.overlap(surface.tree),dtype=np.int32).reshape(-1,2)
    pairs=pairs[pairs[:,0]<pairs[:,1]]
    count=0
    for start in range(0,len(pairs),20000):
        p=pairs[start:start+20000]
        a,b=surface.faces[p[:,0]],surface.faces[p[:,1]]
        keep=~np.any(weld[a][:,:,None]==weld[b][:,None,:],axis=(1,2))
        count+=int(proper_crossings(surface.points[a[keep]],surface.points[b[keep]]).sum())
    return count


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

    def audit(self, points):
        surfaces={role:Surface(points,faces) for role,faces in self.faces.items()}
        own={f'{role:08x}':self_crossings(surfaces[role],weld) for role,weld in self.weld.items()}
        pairs={}
        for outer in sorted(surfaces):
            if outer>>16==1:continue
            for inner in sorted(surfaces):
                if inner>=outer:continue
                pairs[f'{inner:08x}/{outer:08x}']=surfaces[outer].crossings(surfaces[inner],shared=True)
        return own,pairs


if __name__=='__main__':
    folder,directory=map(Path,sys.argv[sys.argv.index('--')+1:])
    assets={}
    rows=[]
    for record in json.loads((folder/'samples.json').read_text()):
        key=record['asset']
        if key not in assets:assets[key]=Asset(key,directory)
        pos=np.load(folder/record['path'])
        own,pairs=assets[key].audit(pos)
        rows.append(dict(actor=record['actor'],pose=record['pose'],name=record['name'],self=own,cross=pairs))
        print(record['actor'],record['name'],sum(own.values()),sum(pairs.values()),flush=True)
        (folder/'triangle-audit.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
