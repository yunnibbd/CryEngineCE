"""Parametric facial folds, contact allowances, and tapered simulated ribbon width."""
from pathlib import Path
import numpy as np,sys,json
from mesh_detail import *
from scipy.spatial import cKDTree
from morph_sample import read_targets
lab=Path(sys.argv[1]).resolve()
src=lab/'adapt'
dst=lab.parent/'virtualstudio-qa/Assets/objects/studio'
def add(name,delta,key):
 f=src/(name+'.skin')
 out=dst/f.name
 tmp=dst/(name+'.skin.partial')
 assert np.isfinite(delta).all() and np.abs(delta).max()<.032
 tmp.write_bytes(with_targets(f.read_bytes(),{key:delta}))
 tmp.replace(out)
 print(name,key,len(delta),int(np.sum(np.linalg.norm(delta,axis=1)>1.e-6)),flush=True)
def pts(name):return positions((src/(name+'.skin')).read_bytes())
if '--face' in sys.argv:
 for n in ['vs_body','vs_coveredbody','vs_liner']:
  a=pts(n);u,y,z=abs(a[:,0]),a[:,1],a[:,2]
  d=np.zeros_like(a)
  # Expression-specific narrow cheek fold with a softer raised bank beside it.
  w=u-(.030-.39*(z-1.606))
  cheek=np.exp(-((z-1.613)/.019)**2)*(.00115*np.exp(-(w/.0037)**2)-.00049*np.exp(-((w-.005)/.006)**2))
  outer=np.exp(-((u-.053)/.012)**2-((z-1.677)/.009)**2)
  d[:,1]=(cheek+.00056*outer*np.sin(672*z-131*u))*np.clip((-y-.017)/.030,0,1)
  add(n,d,'StudioCrease')
if '--hair' in sys.argv:
 for i in range(1,16):
  n='fiber%02d'%i
  p=pts(n);idx=np.fromfile(dst/(n+'.vsm'),dtype='<u4',count=len(p),offset=24)
  ref=np.empty(idx.max()+1,int);ref[idx]=np.arange(len(p))
  tangent=p-p[ref[idx^1]]
  arc=(idx%22)//2/10.
  # More overlap among exposed roots, preserve the shape of the tips.
  width=.87*np.exp(-(arc/.27)**2)+.14*(1-arc)
  center=.5*(p+p[ref[idx^1]])
  d=tangent*width[:,None]
  # Close crown gaps at the part. Keep the face clear below the temples.
  s=np.clip((center[:,2]-1.702)/.07,0,1)
  d[:,0]-=.046*center[:,0]*s*(1-arc)**2
  add(n,d,'StudioRoots')
if '--fit' in sys.argv:
 mesh=json.loads((src/'detail.json').read_bytes())
 # Average the outward vector field across seams and both plies of a shell.
 base=pts('vs_coveredbody')
 faces=np.frombuffer(stream((src/'vs_coveredbody.skin').read_bytes(),5),'<u2').reshape(-1,3)
 unique,ix=np.unique(base,axis=0,return_inverse=True)
 a=ix[faces];norm=np.zeros_like(unique)
 raw=np.cross(unique[a[:,1]]-unique[a[:,0]],unique[a[:,2]]-unique[a[:,0]])
 for i in range(3):np.add.at(norm,a[:,i],raw)
 def unit(v):return v/np.maximum(.00000001,np.linalg.norm(v,axis=1)[:,None])
 norm=unit(norm);tree=cKDTree(unique)
 for row in mesh:
  n=row['mesh']
  if row['kind']!=2:continue
  p=pts(n);x,y,z=p.T;u=abs(x)
  dist,ids=tree.query(p,k=10)
  w=1/(dist**2+.00002);w/=w.sum(1,keepdims=True)
  anchor=(unique[ids]*w[:,:,None]).sum(axis=1)
  direction=unit((norm[ids]*w[:,:,None]).sum(axis=1))
  existing=np.zeros_like(p)
  if n.startswith('outfit') and int(n[6:])>=18:pass
  else:
   offsets=read_targets(src/(n+'.skin')).get('StudioEase',{})
   if offsets:existing[list(offsets)]=list(offsets.values())
  signed=((p+existing-anchor)*direction).sum(1)
  amount=np.clip(.0065-.58*signed,0,.009)*np.clip((.052-dist[:,0])/.031,0,1)
  hot=lab/('contact-'+n+'.bin')
  if hot.exists():
   hits=np.fromfile(hot,dtype='<u4')
   dist2,_=cKDTree(p[hits>0]).query(p,k=4)
   region=np.exp(-(dist2**2)/.00046).mean(1)
   amount+=region*np.clip(.0036-.055*signed,.001,.005)
  d=direction*amount[:,None]
  dist3,near=cKDTree(p).query(p,k=24)
  w3=np.exp(-dist3**2/.00024);w3/=w3.sum(1,keepdims=True)
  for _ in range(4):d=.32*d+.68*(d[near]*w3[:,:,None]).sum(1)
  d*=np.clip((z-.054)/.09,0,1)[:,None]*np.clip((1.58-z)/.061,0,1)[:,None]
  d*=np.clip((.665-u)/.058,0,1)[:,None]
  # Keep the seam where the two lapels meet continuous across layers.
  if n=='vs_blazer':
   d*=np.clip((1.53-z)/.16,.14,1)[:,None]
  add(n,d,'StudioLayerGap')
