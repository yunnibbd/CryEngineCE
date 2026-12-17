"""Prepare private LOD0 data for the optional Win64 post-skin solver."""
import numpy as np
from pathlib import Path
import struct,json
from itertools import permutations,product
from surface_basis import match_vertices

def chunks(b):
    n,off=struct.unpack_from('<II',b,8)
    assert off==16 and b[:4]==b'CrCh'
    return list(struct.iter_unpack('<HHIII',b[16:16+16*n]))

def stream(b,kind):
    for typ,_,_,size,off in chunks(b):
        if typ==0x1016 and struct.unpack_from('<I',b,off+4)[0]==kind:
            return b[off+24:off+size]
    raise ValueError(kind)

def positions(b):
    return np.frombuffer(stream(b,0),'<f4').reshape(-1,3)

def with_targets(b,items):
    entries=chunks(b)
    out=bytearray(b[:16+16*len(entries)])
    for j,(kind,ver,idx,size,offset) in enumerate(entries):
        block=b[offset:offset+size]
        if kind==0x2002:
            raw=next(b[o:o+s] for k,_,_,s,o in entries if k==0x2006)
            ext=np.frombuffer(raw,'<u2')
            ids,first=np.unique(ext,return_index=True)
            assert np.array_equal(ids,np.arange(len(first)))
            def records(delta):
                idx=np.flatnonzero((abs(delta)>1.e-6).any(axis=1))
                z=np.empty((len(idx),4),'<f4')
                z[:,0].view('<u4')[:]=idx
                z[:,1:]=delta[idx]
                return z
            added=[]
            for name,d in items.items():
                assert np.isfinite(d).all() and len(d)==len(ext)
                label=('#'+name+'\0').encode()
                if label in block:raise ValueError(name)
                a,c=records(d[first]),records(d)
                if len(c):
                    added.append(struct.pack('<4I',0xffffffff,len(label),len(a),len(c))+label+a.tobytes()+c.tobytes())
            block=struct.pack('<I',struct.unpack_from('<I',block)[0]+len(added))+block[4:]+b''.join(added)
        out+=b'\0'*(-len(out)%4)
        struct.pack_into('<HHIII',out,16+j*16,kind,ver,idx,len(block),len(out))
        out+=block
    return out

def tetrahedra(points,spacing=.042):
    from scipy.ndimage import binary_fill_holes
    from scipy.spatial import cKDTree
    # Voxelise the bind surface, then triangulate occupied and enclosed cells consistently.
    p=points/spacing
    origin=np.floor(p.min(0)).astype(int)-2
    cell=np.floor(p).astype(int)-origin
    grid=np.zeros(cell.max(0)+3,bool)
    grid[tuple(cell.T)]=True
    grid=binary_fill_holes(grid)
    for z in range(grid.shape[2]):grid[:,:,z]=binary_fill_holes(grid[:,:,z])
    active=np.argwhere(grid)
    corners=np.array(list(product([0,1],repeat=3)))
    nodes,idx=np.unique((active[:,None,:]+corners).reshape(-1,3),return_inverse=True,axis=0)
    idx=idx.reshape(-1,8)
    at=np.zeros(grid.shape,int)
    at[tuple(active.T)]=np.arange(len(active))
    # Freudenthal tessellation. The same ordering gives positive interpolation weights.
    orders=list(permutations(range(3)))
    bits=[4,2,1]
    groups=np.array([[0,bits[a],bits[a]+bits[b],7]for a,b,c in orders])
    tet=idx[:,groups].reshape(-1,4)
    frac=p-origin-cell
    order=np.argsort(-frac,axis=1)
    select=np.zeros(len(p),int)
    for i,t in enumerate(orders):select[(order==t).all(axis=1)]=i
    w=np.take_along_axis(frac,order,axis=1)
    w=np.stack((1-w[:,0],w[:,0]-w[:,1],w[:,1]-w[:,2],w[:,2]),axis=1)
    bindings=tet[at[tuple(cell.T)]*6+select]
    coords=(nodes+origin)*spacing
    assert np.allclose((coords[bindings]*w[:,:,None]).sum(axis=1),points,atol=1e-6)
    # Reduce surface motion to all supporting nodes, including the internal nodes.
    _,ids=cKDTree(points).query(coords,k=4)
    return (coords.astype('<f4'),ids.astype('<u4'),tet.astype('<u4'),bindings.astype('<u4'),w.astype('<f4'))

def detail(path,dst,kind,strand=None,carriers=()):
    from scipy.spatial import cKDTree
    b=path.read_bytes()
    p=positions(b)
    faces=np.frombuffer(stream(b,5),'<u2').reshape(-1,3)
    chunks_out=[]
    m=n=0
    if kind==1:
        a=tetrahedra(p)
        m,n=len(a[0]),len(a[2])
        chunks_out=list(a)
    elif kind==2:
        # Weld position duplicates at UV splits. Leave material layering intact.
        _,ids=np.unique(np.rint(p*1.e6).astype(int),axis=0,return_inverse=True)
        m=int(ids.max()+1)
        # Hardware such as buttons, buckles and eyelets is rigidly skinned.
        from scipy.sparse import coo_matrix
        from scipy.sparse.csgraph import connected_components
        tr=ids[faces]
        graph=coo_matrix((np.ones(tr.size),(tr.ravel(),tr[:,[1,2,0]].ravel())),shape=(m,m))
        groups,labels=connected_components(graph,directed=False)
        lo=np.full((groups,3),np.inf);hi=-lo.copy()
        np.minimum.at(lo,labels[ids],p);np.maximum.at(hi,labels[ids],p)
        movable=((hi-lo).max(axis=1)>=.045)[labels].astype('u1')
        links=[]
        if carriers:
            # Subsets are sorted by RC, so use their material IDs rather than
            # assuming that the first FBX slot is the first triangle block.
            off=next(o for typ,_,_,_,o in chunks(b) if typ==0x1017)
            count=struct.unpack_from('<I',b,off+4)[0]
            slots=np.full(len(tr),-1,int)
            for j in range(count):
                start,length,_,_,slot=struct.unpack_from('<5I',b,off+16+j*36)
                assert start%3==length%3==0 and 0<=start<=start+length<=tr.size
                slots[start//3:(start+length)//3]=slot
            assert (slots>=0).all()
            for child,carrier in carriers:
                chosen=slots==child
                parts=np.unique(labels[tr[chosen,0]])
                assert len(parts) and not np.isin(labels[tr[~chosen,0]],parts).any()
                host=np.unique(faces[slots==carrier])
                host=host[movable[ids[host]]>0]
                if not len(host):raise ValueError('No cloth substrate for trim')
                # Keep the authored volume of each individual fur card while
                # translating the whole card with its closest cloth support.
                _,nearest=cKDTree(p[host]).query((lo[parts]+hi[parts])*.5)
                lookup=np.full(groups,-1,int)
                lookup[parts]=ids[host[nearest]]
                child_ids=np.flatnonzero(lookup[labels]>=0)
                movable[child_ids]=0
                links.append(np.column_stack([child_ids,lookup[labels[child_ids]]]))
        n=int(movable.sum())
        chunks_out=[ids.astype('<u4'),movable]
        if links:
            pairs=np.concatenate(links).astype('<u4')
            assert len(np.unique(pairs[:,0]))==len(pairs) and movable[pairs[:,1]].all()
            chunks_out.append(pairs)
    elif kind==3:
        src=np.array(json.loads(strand.read_text())['pts'])
        dist,ids=cKDTree(src).query(p)
        assert dist.max()<.00005 and len(src)%22==0 and len(np.unique(ids))==len(src)
        m=len(src)//22
        chunks_out=[ids.astype('<u4')]
    with dst.open('wb') as f:
        f.write(struct.pack('<6I',0x34534456,kind,len(p),len(faces),m,n))
        for arr in chunks_out:f.write(arr.tobytes())
    result=dict(mesh=path.stem,kind=kind,vertices=len(p),triangles=len(faces),particles=m)
    if kind==1:result['tets']=n
    if kind==2:
        result.update(mobile_nodes=n,followers=sum(map(len,links)),active_faces=int(movable[tr[:,0]].sum()))
    if kind==3:result.update(strands=m,particles=11*m)
    return result
