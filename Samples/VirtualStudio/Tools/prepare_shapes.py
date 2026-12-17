"""Project pre-resolved shape displacements onto matching body, garment and hair topology."""
from pathlib import Path
import numpy as np,json,sys
from scipy.spatial import cKDTree
from mesh_detail import positions,match_vertices,chunks,with_targets
from surface_basis import BODIES,TOPS,PANTS,HAIR
lab=Path(sys.argv[1])
src=lab/'before/Assets/objects/studio'
out=lab/'adapt'
body=np.array(json.loads((lab.parent/'virtualstudio-content5/staging/body.json').read_text())['pts'])
tree=cKDTree(body)
index=json.loads((out/'forms6.json').read_bytes())
vals={'StudioForm%02d'%r['id']:np.load(out/('form%02d.npy'%r['id'])) for r in index}
def spread(p,kind):
 if kind=='skin':
  indices=match_vertices(body,p)
  return {key:val[indices]for key,val in vals.items()}
 # Same smooth interpolation at both sides of an accessory seam.
 d,indices=tree.query(p,k=8)
 w=1./(.000012+d*d)
 w/=w.sum(1)[:,None]
 if kind=='hair':
  w*=np.clip((p[:,2:3]-1.38)/.23,0,1)
 from scipy.sparse import csr_matrix
 proj=csr_matrix((w.ravel(),indices.ravel(),np.arange(0,indices.size+1,8)),shape=(len(p),len(body)))
 return {key:(proj @ val).astype('f') for key,val in vals.items()}
def add(n,kind):
 file=n+'.skin'
 source=src/file
 b=source.read_bytes()
 if not any(t==0x2002 for t,_,_,_,_ in chunks(b)):raise ValueError(n)
 p=positions(b)
 dst=with_targets(b,spread(p,kind))
 (out/file).write_bytes(dst)
 assert all(('#'+key+'\0').encode()in dst for key in vals)
 print(n,len(p),len(dst),flush=True)
for n in BODIES+('vs_liner',):add(n,'skin')
for n in TOPS+PANTS+tuple('outfit%02d'%i for i in range(1,18)):add(n,'cloth')
for n in HAIR+tuple('fiber%02d'%i for i in range(1,16)):add(n,'hair')
