"""Build reduced deformation bases for the local VirtualStudio LOD0 skins.
Input is an unmodified local RC output. Preserve topology, UV seams and bone mapping.
"""
import json
import struct
from pathlib import Path
from itertools import product
import numpy as np

BODIES=('vs_body','vs_coveredbody')
TOPS=('vs_shirt','vs_jumper','vs_newport','vs_denimtop','vs_dressshirt','vs_blazer','vs_waistcoat')
PANTS=('vs_jeans','vs_slacks','vs_knitpants','vs_suitpants')
HAIR=('motion_hair','fancy','soleil','soleil2','vs_bob','vs_bun','vs_curls','vs_long','vs_half','vs_medium','vs_bangs','vs_wavy',
      'vs_lexi','vs_simone','vs_chace','vs_omri','vs_chace2')


def match_vertices(reference,positions):
    # RC may reorder or split vertices at seams. Never borrow a neighbouring face's delta.
    grid={}
    for idx,point in enumerate(np.rint(reference*100000).astype(int)):
        grid.setdefault(tuple(point),[]).append(idx)
    result=[]
    for point,cell in zip(positions,np.rint(positions*100000).astype(int)):
        cand=grid.get(tuple(cell))
        if not cand:
            a,b,c=cell
            cand=[j for dx,dy,dz in product((-1,0,1),repeat=3)
                  for j in grid.get((a+dx,b+dy,c+dz),())]
        j=min(cand,key=lambda i:np.sum((reference[i]-point)**2))
        if np.linalg.norm(reference[j]-point)>3e-6:raise ValueError('Body bind pose mismatch')
        result.append(j)
    return np.array(result)


def augment(src,dst,reference=None,extra=None):
    name=src.stem
    raw=src.read_bytes()
    if raw[:4]!=b'CrCh':raise ValueError(src)
    count,table=struct.unpack_from('<II',raw,8)
    entries=list(struct.iter_unpack('<HHIII',raw[table:table+count*16]))
    def chunk(code):
        return next(raw[o:o+n] for typ,ver,idx,n,o in entries if typ==code)
    morph=chunk(0x2002)
    initial=struct.unpack_from('<I',morph)[0]
    if b'#VSFlex' in morph or b'#VSGuide' in morph:raise ValueError('Use the original skin as input')
    stream=chunk(0x1016)
    if struct.unpack_from('<II',stream,4)[0]!=0 or struct.unpack_from('<I',stream,12)[0]!=12:
        raise ValueError('Position data must be unpacked float3')
    pos=np.frombuffer(stream,dtype='<f4',offset=24).reshape(-1,3)
    ext=np.frombuffer(chunk(0x2006),dtype='<u2')
    ids,first=np.unique(ext,return_index=True)
    if not np.array_equal(ids,np.arange(len(ids))) or not np.array_equal(pos,pos[first[ext]]):
        raise ValueError('Invalid remap')
    frames=[]
    def records(d):
        nonzero=np.flatnonzero((np.abs(d)>0.0000001).any(axis=1))
        rows=np.empty((len(nonzero),4),dtype='<f4')
        rows[:,0].view('<u4')[:]=nonzero
        rows[:,1:]=d[nonzero]
        return rows
    def add(label,d):
        if not np.isfinite(d).all():raise ValueError(label)
        internal,external=records(d[first]),records(d)
        if not len(external):return
        encoded=('#'+label+'\0').encode('ascii')
        header=struct.pack('<IIII',0xffffffff,len(encoded),len(internal),len(external))
        frames.append(header+encoded+internal.tobytes()+external.tobytes())
    if name in BODIES:
        indices=match_vertices(reference,pos)
        for channel,offsets in extra.items():
            delta=np.zeros_like(reference)
            for i,v in offsets.items():delta[int(i)]=v
            add(channel,delta[indices])
        if len(extra)!=len(frames):raise ValueError('Incomplete face shapes')
    x,y,z=pos.T
    y=y-.015
    def clip(a):return np.clip(a,0,1)
    def radial(angle,i):
        return clip(1-abs((angle-i+4)%8-4))
    if name in HAIR:
        # Interpolate the two neighbouring guides and levels. The root has zero motion.
        azimuth=np.arctan2(y,x)*(4/np.pi)
        tip={'motion_hair':1.42,'soleil':1.57,'soleil2':1.57,'fancy':1.535,'vs_bob':1.485,'vs_bun':1.545,'vs_curls':1.16,'vs_long':1.16,'vs_half':1.33,
             'vs_medium':1.512,'vs_bangs':1.48,'vs_wavy':1.49,'vs_lexi':1.25,'vs_simone':1.396,
             'vs_chace':1.59,'vs_chace2':1.59,'vs_omri':1.59}[name]
        length=3*clip((1.692-z)/(1.692-tip))
        if name=='vs_bun':
            length=np.maximum(length,3*clip((y-.09)/.099)*clip((z-1.67)/.07))
        for i in range(8):
            for level in range(3):
                w=.225*radial(azimuth,i)*clip(1-abs(length-level-1))
                for axis in range(3):
                    d=np.zeros_like(pos)
                    d[:,axis]=w
                    add(f'VSGuide{9*i+level*3+axis:02d}',d)
    else:
        angle=np.arctan2(y/.115,x/.166)*(4/np.pi)
        ring=np.interp(z,[.77,.944,1.118,1.321,1.49],[-1,0,1,2,3])
        weight=clip((.239-abs(x))/.06)*clip((np.hypot(x,y)-.06)/.036)
        outer=np.zeros(len(pos))
        if name in ('vs_blazer','vs_waistcoat'):
            subs=chunk(0x1017)
            for k in range(struct.unpack_from('<I',subs,4)[0]):
                a,b,mat=struct.unpack_from('<III',subs,16+36*k+8)
                if mat==1:outer[a:a+b]=1.
        for i in range(8):
            normal=np.array([np.cos(i*np.pi/4),np.sin(i*np.pi/4),0])
            angular=weight*radial(angle,i)
            for level in range(3):
                index=i+8*level
                coeff=angular*clip(1-abs(ring-level))
                if name in TOPS and level==0:coeff=angular*clip(1-ring)
                delta=normal[None,:]*coeff[:,None]
                add(f'VSFlex{index:02d}',.028*delta)
                if name not in BODIES:
                    add(f'VSPanel{index:02d}',.045*delta)
                    if name in TOPS:add(f'VSCoat{index:02d}',.038*outer[:,None]*delta)
        if name not in BODIES:
            for side in (-1,1):
                if name in TOPS:
                    radius=np.stack([x*0,y-.014,z-1.46],axis=1)
                    fade=clip((side*x-.164)/.12)*clip((.673-side*x)/.055)
                else:
                    radius=np.stack([x-side*.102,y,z*0],axis=1)
                    fade=clip(side*x/.067)*clip(1-abs(z-.54)/.21)
                direction=radius/np.maximum(.02,np.linalg.norm(radius,axis=1))[:,None]
                add('VSJointR' if side<0 else 'VSJointL',.024*direction*fade[:,None])
    # Replace only the compiled morph table. Realign subsequent chunks on four bytes.
    updated=struct.pack('<I',initial+len(frames))+morph[4:]+b''.join(frames)
    out=bytearray(raw[:table+count*16])
    for j,(typ,version,idx,size,offset) in enumerate(entries):
        block=updated if typ==0x2002 else raw[offset:offset+size]
        out+=b'\0'*(-len(out)%4)
        struct.pack_into('<HHIII',out,table+16*j,typ,version,idx,len(block),len(out))
        out+=block
    dst.write_bytes(out)
    return dict(source=initial,added=len(frames),final=initial+len(frames),vertices=len(pos),bytes=len(out))


if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser()
    cli.add_argument('base',type=Path)
    cli.add_argument('stage',type=Path)
    args=cli.parse_args()
    stage=args.stage.resolve()
    target=stage/'runtime'
    ref=np.array(json.loads((stage/'staging/body.json').read_text())['pts'])
    face=json.loads((stage/'extra.json').read_text())
    report={}
    for item in BODIES+TOPS+PANTS+HAIR:
        name=item+'.skin'
        src=stage/'Assets/objects/studio'/name
        if not src.exists():src=args.base/name
        if src.resolve()==(target/name).resolve():raise ValueError('Separate output directory required')
        report[item]=augment(src,target/name,ref,face)
        print(item,report[item],flush=True)
    (stage/'basis.json').write_text(json.dumps(report,indent=1))
