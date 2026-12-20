"""Replay actual captured character poses through the native IPC asset solver."""

import argparse
import ctypes as c
import json
from pathlib import Path
import time

import numpy as np
import ipctk

from cloth_ipc_test import Parameters, Stats, FloatPtr, IntPtr, BytePtr, read_dll, grid


class Capsule(c.Structure):
    _fields_ = [('a', c.c_float*3), ('b', c.c_float*3), ('radius', c.c_float)]


class ActorMesh(c.Structure):
    _fields_ = [('vertex_count', c.c_uint32), ('triangle_count', c.c_uint32),
                ('bind', FloatPtr), ('initial', FloatPtr), ('triangles', IntPtr), ('triangle_groups', IntPtr),
                ('spacing', c.c_float), ('face_budget', c.c_uint32), ('capsules', c.POINTER(Capsule)),
                ('capsule_count', c.c_uint32), ('pinned_render_vertices', BytePtr),
                ('triangle_charts', IntPtr), ('animation_weight', FloatPtr), ('simulation_pinned', BytePtr)]


class AssetStats(c.Structure):
    _fields_ = [('solver', Stats)] + [(name, c.c_uint32) for name in (
        'source_vertices', 'physical_vertices', 'physical_faces', 'physical_dynamic_vertices',
        'garment_groups', 'reconstructed', 'initialized_from_pose', 'decimated_faces', 'decimation_status', 'reconstruction_passes',
        'explicit_body','bound_render_vertices','unbound_render_vertices')] + [(name, c.c_float) for name in (
        'spacing', 'max_render_binding_distance', 'max_animation_binding_distance','render_binding_p95','render_displacement_scale')] + [('exact_render_binding',c.c_uint32)]


class RenderFace(c.Structure):
    _fields_ = [('group', c.c_uint32), ('chart', c.c_uint32), ('physical_vertices', c.c_uint32*3),
                ('source_faces', c.c_uint32*3), ('source_barycentric', (c.c_float*3)*3)]


class RenderSurfaceInfo(c.Structure):
    _fields_ = [(name, c.c_uint32) for name in ('vertices', 'faces', 'source_charts', 'represented_charts', 'motion_status')] + [
        ('revision', c.c_uint64), ('max_source_distance', c.c_float), ('source_distance_p95', c.c_float)]


def prepared_surface(dll, actor, source_faces, groups, charts):
    info = RenderSurfaceInfo()
    assert dll.CryClothIPCActorCopyRenderSurface(actor, c.byref(info), None, 0, None, 0)==0
    assert info.vertices and info.faces
    faces = (RenderFace*info.faces)()
    points = np.empty((info.vertices,3), dtype=np.float32)
    assert dll.CryClothIPCActorCopyRenderSurface(actor, c.byref(info), faces, len(faces)-1, None, 0)==1
    assert dll.CryClothIPCActorCopyRenderSurface(actor, c.byref(info), faces, len(faces), points.ctypes.data_as(FloatPtr), len(points))==0
    # The ABI packs the per-corner weights separately from the source face
    # indices. Actual physical triangles share indices across UV islands.
    packed=np.frombuffer(faces,dtype=np.dtype([('group','<u4'),('chart','<u4'),('physical','<u4',(3,)),
                                             ('source','<u4',(3,)),('bary','<f4',(3,3))]))
    assert packed['physical'].max()<len(points) and packed['source'].max()<len(source_faces)
    assert np.isfinite(points).all() and np.isfinite(packed['bary']).all()
    np.testing.assert_array_equal(groups[packed['source']],np.repeat(packed['group'][:,None],3,axis=1))
    np.testing.assert_array_equal(charts[packed['source']],np.repeat(packed['chart'][:,None],3,axis=1))
    np.testing.assert_allclose(packed['bary'].sum(axis=2),1.,atol=2.e-6)
    assert packed['bary'].min()>=0. and packed['bary'].max()<=1.
    assert len(np.unique(np.c_[packed['group'],packed['chart']],axis=0))==info.represented_charts
    return {key:getattr(info,key) for key,_ in RenderSurfaceInfo._fields_}, packed.copy(), points


def mesh_uv_charts(faces, uv, first):
    # Identify chart islands using complete source edges, not only material
    # names or geometric position. The source UV samples are per corner.
    roots = np.arange(len(faces), dtype=np.int32)
    def root(i):
        while roots[i]!=i:
            roots[i]=roots[roots[i]];i=roots[i]
        return int(i)
    uv=np.rint(uv.astype(np.float64)*1e7).astype(np.int64)
    parity=np.sign((uv[:,1,0]-uv[:,0,0])*(uv[:,2,1]-uv[:,0,1])-
                   (uv[:,1,1]-uv[:,0,1])*(uv[:,2,0]-uv[:,0,0]))
    edges={}
    for i in range(len(faces)):
        keys=[(int(faces[i,j]),int(uv[i,j,0]),int(uv[i,j,1])) for j in range(3)]
        for j in range(3):
            key=(*sorted((keys[j],keys[(j+1)%3])),int(parity[i]))
            previous=edges.setdefault(key,i)
            if previous!=i:
                a,b=root(i),root(previous);roots[max(a,b)]=min(a,b)
    unique,labels=np.unique([root(i) for i in range(len(faces))],return_inverse=True)
    return (labels+first).astype(np.uint32), first+len(unique)


def describe_stats(stats):
    result = {name: getattr(stats, name) for name, _ in AssetStats._fields_ if name != 'solver'}
    result['solver'] = {name: getattr(stats.solver, name) for name, _ in Stats._fields_}
    return result


def physical_mesh(dll, handle, stats):
    bind = np.empty((stats.physical_vertices, 3), dtype=np.float32)
    positions = np.empty_like(bind)
    animated = np.empty_like(bind)
    faces = np.empty((stats.physical_faces, 3), dtype=np.uint32)
    groups = np.empty(len(bind), dtype=np.uint32)
    status = dll.CryClothIPCActorCopyPhysicalMesh(handle, bind.ctypes.data_as(FloatPtr),
                                                    positions.ctypes.data_as(FloatPtr), faces.ctypes.data_as(IntPtr),
                                                    groups.ctypes.data_as(IntPtr), animated.ctypes.data_as(FloatPtr))
    assert status == 0
    assert np.isfinite(bind).all() and np.isfinite(positions).all()
    return bind, positions, faces, groups, animated


def audit_physical(mesh, dynamic):
    bind, positions, faces, _, animated = mesh
    surface = faces.astype(np.int32)
    collision_mesh = ipctk.CollisionMesh(bind.astype(np.float64), ipctk.edges(surface), surface)
    collision_mesh.can_collide = ipctk.make_static_obstacle_filter(dynamic)
    clear = not ipctk.has_intersections(collision_mesh, positions.astype(np.float64))
    fabric = surface[(surface < dynamic).all(axis=1)]
    fabric_edges = np.sort(np.concatenate((fabric[:, [0, 1]], fabric[:, [1, 2]], fabric[:, [2, 0]])), axis=1)
    _, incidence = np.unique(fabric_edges, axis=0, return_counts=True)
    triangle = bind[fabric].astype(np.float64)
    edge = triangle[:, 1:] - triangle[:, :1]
    axis = edge[:, 0] / np.linalg.norm(edge[:, 0], axis=1)[:, None]
    other = edge[:, 1] - np.sum(edge[:, 1] * axis, axis=1)[:, None] * axis
    length = np.linalg.norm(other, axis=1)
    basis = np.zeros((len(fabric), 2, 2), dtype=np.float64)
    basis[:, 0, 0] = np.linalg.norm(edge[:, 0], axis=1)
    basis[:, 0, 1] = np.sum(edge[:, 1] * axis, axis=1)
    basis[:, 1, 1] = length
    deformed = positions[fabric].astype(np.float64)
    gradient = (deformed[:, 1:] - deformed[:, :1]).transpose(0, 2, 1) @ np.linalg.inv(basis)
    stretch = np.linalg.svd(gradient, compute_uv=False)
    target_tri = animated[fabric].astype(np.float64)
    target_gradient = (target_tri[:, 1:] - target_tri[:, :1]).transpose(0, 2, 1) @ np.linalg.inv(basis)
    target_stretch = np.linalg.svd(target_gradient, compute_uv=False)
    body_faces = surface[(surface >= dynamic).all(axis=1)]-dynamic
    body_intersection = False
    body_edge_stretch=1.
    if len(body_faces):
        body = ipctk.CollisionMesh(bind[dynamic:].astype(np.float64), ipctk.edges(body_faces), body_faces)
        body_intersection = bool(ipctk.has_intersections(body, animated[dynamic:].astype(np.float64)))
        edges=ipctk.edges(body_faces)+dynamic
        rest_length=np.linalg.norm(bind[edges[:,0]].astype(np.float64)-bind[edges[:,1]],axis=1)
        posed_length=np.linalg.norm(animated[edges[:,0]].astype(np.float64)-animated[edges[:,1]],axis=1)
        ratio=posed_length/rest_length
        body_edge_stretch=float(np.max(np.maximum(ratio,1/np.maximum(ratio,1.e-12))))
    return dict(intersection_free=clear, max_stretch=float(stretch.max()),
                min_stretch=float(stretch.min()), min_rest_altitude_m=float(length.min()),
                material_boundary_edges=int(np.count_nonzero(incidence == 1)),
                material_nonmanifold_edges=int(np.count_nonzero(incidence > 2)),
                animation_target_intersects=bool(ipctk.has_intersections(collision_mesh, animated.astype(np.float64))),
                animated_body_intersects=body_intersection, animated_body_max_edge_stretch=body_edge_stretch,
                target_max_stretch=float(target_stretch.max()))


def topology(directory, asset, include_charts=False):
    info = json.loads((directory / (asset + '.json')).read_text(encoding='utf-8'))
    roles = np.fromfile(directory / (asset + '.vsc'), '<u4', offset=8)
    bind, faces, groups, charts = [], [], [], []
    next_chart=1
    with np.load(directory / (asset + '.npz'), allow_pickle=False) as data:
        for i, part in enumerate(info['parts']):
            bind.append(data[f'{i}_xyz'])
            triangles = data[f'{i}_tri'] + part['start']
            material = data[f'{i}_mat']
            for slot, mat in enumerate(part['slots']):
                group = int(roles[mat]); role = group >> 16
                if role == 1 or (2 <= role <= 4 and not info['materials'][mat].get('hidden')):
                    selected=material==slot
                    values = triangles[selected]
                    faces.append(values)
                    groups.append(np.full(len(values), 0 if role == 1 else group, dtype=np.uint32))
                    if include_charts:
                        chart,next_chart=mesh_uv_charts(values,data[f'{i}_uv'][selected],next_chart)
                        charts.append(chart)
    result=(np.concatenate(bind).astype(np.float32),np.concatenate(faces).astype(np.uint32),np.concatenate(groups))
    return (*result,np.concatenate(charts)) if include_charts else result


def collider_snapshot(path):
    raw=path.read_bytes()
    magic, vertices, triangles, capsules=np.frombuffer(raw,'<u4',count=4)
    assert int(magic)==0x31434956
    offset=16
    bind=np.frombuffer(raw,'<f4',count=int(vertices)*3,offset=offset).reshape(-1,3).copy()
    offset+=int(vertices)*12
    posed=np.frombuffer(raw,'<f4',count=int(vertices)*3,offset=offset).reshape(-1,3).copy()
    offset+=int(vertices)*12
    faces=np.frombuffer(raw,'<u4',count=int(triangles)*3,offset=offset).reshape(-1,3).copy()
    offset+=int(triangles)*12
    assert len(raw)==offset+int(capsules)*28
    volumes=(Capsule*int(capsules)).from_buffer_copy(raw[offset:])
    return bind,posed,faces,volumes


def render_strain_audit(edges,raw,baseline,candidate):
    def length(points):return np.linalg.norm(points[edges[:,0]]-points[edges[:,1]],axis=1)
    rest=length(raw);valid=rest>=.00025
    prev=length(baseline)[valid]/rest[valid]
    next_=length(candidate)[valid]/rest[valid]
    a=np.maximum(prev,1/np.maximum(prev,1.e-8));b=np.maximum(next_,1/np.maximum(next_,1.e-8))
    return dict(edges=int(valid.sum()),previous_over_1_5=int((a>1.5).sum()),candidate_over_1_5=int((b>1.5).sum()),
                new_over_1_5=int(((a<=1.5)&(b>1.5)).sum()),worsened_high=int(((a>1.5)&(b>a+1.e-4)).sum()),
                previous_p99=float(np.percentile(a,99)) if len(a) else 1.,candidate_p99=float(np.percentile(b,99)) if len(b) else 1.)


def rigid_collider_fixture(dll,parameters,nvcloth=False):
    # Authored clothing and a rigid spherical capsule. Its octahedral mesh
    # is deliberately independent from the render vertex topology.
    body=np.array([[.045,0,0],[-.045,0,0],[0,.045,0],[0,-.045,0],[0,0,.045],[0,0,-.045]],dtype=np.float32)
    body_faces=np.array([[0,2,4],[2,1,4],[1,3,4],[3,0,4],[2,0,5],[1,2,5],[3,1,5],[0,3,5]],dtype=np.uint32)
    cap=(Capsule*1)(Capsule((0.,0.,0.),(0.,0.,0.),.045))
    for z in (.07,0.):
        cloth,cf=grid(size=5,z=z)
        bind=np.vstack((cloth,body));faces=np.vstack((cf,body_faces+len(cloth)))
        groups=np.r_[np.ones(len(cf),dtype=np.uint32),np.zeros(len(body_faces),dtype=np.uint32)]
        pins=np.zeros(len(bind),dtype=np.uint8)
        mesh=ActorMesh(len(bind),len(faces),bind.ctypes.data_as(FloatPtr),bind.ctypes.data_as(FloatPtr),
                       faces.ctypes.data_as(IntPtr),groups.ctypes.data_as(IntPtr),.01,10000,cap,1,pins.ctypes.data_as(BytePtr))
        stats=AssetStats();actor=dll.CryClothIPCActorCreate(c.byref(mesh),c.byref(parameters),c.byref(stats))
        assert actor,(z,describe_stats(stats))
        try:
            assert stats.explicit_body==1 and stats.reconstructed==int(z==0.)
            audit=audit_physical(physical_mesh(dll,actor,stats),stats.physical_dynamic_vertices)
            assert audit['intersection_free']
            assert audit['material_boundary_edges'] > 0 and audit['material_nonmanifold_edges'] == 0, audit
            if z>0.:
                target=bind.copy();target[len(cloth):,2]+=.035
                output=np.empty_like(bind)
                if nvcloth:
                    moved=(Capsule*1)(Capsule((0.,0.,.035),(0.,0.,.035),.045))
                    fast=dll.CryClothIPCActorStepRealtime(actor,target.ctypes.data_as(FloatPtr),moved,1,.016,
                                                        output.ctypes.data_as(FloatPtr),c.byref(stats))
                    assert fast in (0,3,6), (fast,describe_stats(stats))
                result=dll.CryClothIPCActorStep(actor,target.ctypes.data_as(FloatPtr),0.,output.ctypes.data_as(FloatPtr),c.byref(stats))
                assert result==0,describe_stats(stats)
                audit=audit_physical(physical_mesh(dll,actor,stats),stats.physical_dynamic_vertices)
                assert audit['intersection_free'] and audit['animated_body_max_edge_stretch']<1.0001,audit
            print('rigid capsule fixture',z,describe_stats(stats),audit,flush=True)
        finally:
            dll.CryClothIPCActorDestroy(actor)


def render_binding_fixture(dll,parameters):
    # The shared diagonal has independent source corner IDs and UV charts.
    # The physical solver must have one shared edge while the renderer can
    # recover each face's original attributes without a nearest-face guess.
    bind=np.array([[0,0,0],[.1,0,0],[.1,.1,0],[0,0,0],[.1,.1,0],[0,.1,0]],dtype=np.float32)
    faces=np.array([[0,1,2],[3,4,5]],dtype=np.uint32)
    groups=np.ones(2,dtype=np.uint32);charts=np.array([4,7],dtype=np.uint32)
    weights=np.ones(len(bind),dtype=np.float32);weights[5]=.3
    pins=np.zeros(len(bind),dtype=np.uint8);pins[3]=1
    mesh=ActorMesh(len(bind),len(faces),bind.ctypes.data_as(FloatPtr),bind.ctypes.data_as(FloatPtr),
                   faces.ctypes.data_as(IntPtr),groups.ctypes.data_as(IntPtr),0.,0,None,0,None,charts.ctypes.data_as(IntPtr),
                   weights.ctypes.data_as(FloatPtr),pins.ctypes.data_as(BytePtr))
    stats=AssetStats(); actor=dll.CryClothIPCActorCreate(c.byref(mesh),c.byref(parameters),c.byref(stats))
    assert actor and stats.reconstructed==0 and stats.physical_vertices==4 and stats.exact_render_binding==1,describe_stats(stats)
    try:
        first, mapping, initial=prepared_surface(dll,actor,faces,groups,charts)
        assert first['revision']==1 and first['faces']==2 and first['represented_charts']==2
        np.testing.assert_array_equal(mapping['source'],[[0,0,0],[1,1,1]])
        np.testing.assert_array_equal(mapping['bary'],np.tile(np.eye(3,dtype=np.float32),(2,1,1)))
        np.testing.assert_array_equal(initial[mapping['physical']], bind[faces])
        target=bind+np.array([.02,.01,.03],dtype=np.float32)
        output=np.empty_like(bind)
        assert dll.CryClothIPCActorStep(actor,target.ctypes.data_as(FloatPtr),0.,output.ctypes.data_as(FloatPtr),c.byref(stats))==0
        advanced,mapping_next,positions=prepared_surface(dll,actor,faces,groups,charts)
        np.testing.assert_array_equal(mapping,mapping_next)
        np.testing.assert_allclose(positions[mapping['physical']],output[faces],atol=1.e-6)
        np.testing.assert_array_equal(positions[mapping['physical'][0,0]],target[0])
        assert advanced['revision']==2 and advanced['motion_status']==0
        assert dll.CryClothIPCActorStep(actor,target.ctypes.data_as(FloatPtr),-1.,output.ctypes.data_as(FloatPtr),c.byref(stats))==1
        rejected,_,last=prepared_surface(dll,actor,faces,groups,charts)
        assert rejected['revision']==advanced['revision'] and rejected['motion_status']==1
        np.testing.assert_array_equal(last,positions)
        assert dll.CryClothIPCActorReset(actor)==0
        reset,_,restored=prepared_surface(dll,actor,faces,groups,charts)
        assert reset['revision']==advanced['revision']+1 and reset['motion_status']==0
        np.testing.assert_array_equal(restored,initial)
        print('prepared render UV seam fixture',advanced,flush=True)
    finally:
        dll.CryClothIPCActorDestroy(actor)


def run(args):
    dll = read_dll(args.dll)
    dll.CryClothIPCActorCreate.argtypes = [c.POINTER(ActorMesh), c.POINTER(Parameters), c.POINTER(AssetStats)]
    dll.CryClothIPCActorCreate.restype = c.c_void_p
    dll.CryClothIPCActorDestroy.argtypes = [c.c_void_p]
    dll.CryClothIPCActorDestroy.restype = None
    dll.CryClothIPCActorReset.argtypes = [c.c_void_p]
    dll.CryClothIPCActorReset.restype = c.c_uint32
    dll.CryClothIPCActorStep.argtypes = [c.c_void_p, FloatPtr, c.c_float, FloatPtr, c.POINTER(AssetStats)]
    dll.CryClothIPCActorStep.restype = c.c_uint32
    if args.backend == 'nvcloth':
        dll.CryClothIPCActorStepRealtime.argtypes = [c.c_void_p, FloatPtr, c.POINTER(Capsule), c.c_uint32,
                                                        c.c_float, FloatPtr, c.POINTER(AssetStats)]
        dll.CryClothIPCActorStepRealtime.restype = c.c_uint32
    dll.CryClothIPCActorCopyPhysicalMesh.argtypes = [c.c_void_p, FloatPtr, FloatPtr, IntPtr, IntPtr, FloatPtr]
    dll.CryClothIPCActorCopyPhysicalMesh.restype = c.c_uint32
    dll.CryClothIPCActorCopyRenderSurface.argtypes=[c.c_void_p,c.POINTER(RenderSurfaceInfo),c.POINTER(RenderFace),c.c_uint32,FloatPtr,c.c_uint32]
    dll.CryClothIPCActorCopyRenderSurface.restype=c.c_uint32
    parameters = Parameters(.002, 1.1, 4., 1., .025, 12., 500000., .025, .00005,
                            -9.81 if args.dt>0. else 0., .9, args.iterations, args.substeps, 0., .3, .01)
    parameters.project_animation_targets=args.project_animation_targets
    if args.fixture:
        rigid_collider_fixture(dll,parameters,args.backend=='nvcloth')
        render_binding_fixture(dll,parameters)
        return
    args.output.mkdir(parents=True, exist_ok=True)
    results, frames = [], []
    def save():
        (args.output / 'results.json').write_text(json.dumps(results, indent=2), encoding='utf-8')
        (args.output / 'samples.json').write_text(json.dumps(frames, indent=2), encoding='utf-8')

    rows = json.loads((args.captures / 'samples.json').read_text(encoding='utf-8'))
    for actor in args.actors:
        captures = [r for r in rows if r['actor'] == actor and r['name'] in args.poses]
        if not captures:
            continue
        asset = captures[0]['asset']
        if args.audit_binding:bind,faces,groups,charts=topology(args.assets,asset,True)
        else:bind,faces,groups=topology(args.assets,asset);charts=groups.copy()
        render_vertices=len(bind)
        f=faces[groups>0]
        render_edges=np.unique(np.sort(np.concatenate((f[:,[0,1]],f[:,[1,2]],f[:,[2,0]])),axis=1),axis=0)
        initial_path=captures[0]['path'] if args.legacy_target else captures[0]['input']
        draped = np.ascontiguousarray(np.load(args.captures / initial_path), dtype=np.float32) if args.use_draped else None
        proxy=None; pins=None
        if captures[0].get('colliders') and not args.render_body:
            if draped is None:
                raise ValueError('Articulated collider snapshots require --use-draped for the matching starting pose')
            proxy=collider_snapshot(args.captures/captures[0]['colliders'])
            proxy_bind,proxy_pose,proxy_faces,volumes=proxy
            pins=np.zeros(render_vertices+len(proxy_bind),dtype=np.uint8)
            pins[faces[groups==0].ravel()]=1
            charts=np.concatenate((charts[groups>0],np.zeros(len(proxy_faces),dtype=np.uint32)))
            faces=np.concatenate((faces[groups>0],proxy_faces+render_vertices))
            groups=np.concatenate((groups[groups>0],np.zeros(len(proxy_faces),dtype=np.uint32)))
            bind=np.concatenate((bind,proxy_bind))
            if draped is not None:draped=np.concatenate((draped,proxy_pose))
        mesh = ActorMesh(len(bind), len(faces), bind.ctypes.data_as(FloatPtr), draped.ctypes.data_as(FloatPtr) if draped is not None else None, faces.ctypes.data_as(IntPtr),
                         groups.ctypes.data_as(IntPtr), args.spacing, args.face_budget,
                         volumes if proxy is not None else None,len(volumes) if proxy is not None else 0,
                         pins.ctypes.data_as(BytePtr) if pins is not None else None,charts.ctypes.data_as(IntPtr))
        stats = AssetStats(); start = time.perf_counter()
        handle = dll.CryClothIPCActorCreate(c.byref(mesh), c.byref(parameters), c.byref(stats))
        result = dict(actor=actor, asset=asset, backend=args.backend, prepared=bool(handle), create_seconds=time.perf_counter()-start,
                      preparation=describe_stats(stats), frames=[])
        results.append(result); print(actor, 'prepare', result, flush=True); save()
        if not handle:
            continue
        try:
            mesh_dump = physical_mesh(dll, handle, stats)
            result['initial_physical_audit'] = audit_physical(mesh_dump, stats.physical_dynamic_vertices)
            if args.audit_binding:
                info,mapping,positions=prepared_surface(dll,handle,faces,groups,charts)
                np.testing.assert_array_equal(positions,mesh_dump[1][:stats.physical_dynamic_vertices])
                np.testing.assert_array_equal(mapping['physical'],mesh_dump[2][(mesh_dump[2]<stats.physical_dynamic_vertices).all(axis=1)])
                result['render_surface']=info
                np.savez_compressed(args.output/f'{actor}-render-binding.npz', mapping=mapping, positions=positions)
            if args.dump_physical:
                np.savez_compressed(args.output / f'{actor}-initial-physical.npz', bind=mesh_dump[0], positions=mesh_dump[1],
                                    triangles=mesh_dump[2], groups=mesh_dump[3], animated=mesh_dump[4])
            save()
            if args.create_only:
                continue
            for row in captures:
                next_volumes = None
                raw = np.ascontiguousarray(np.load(args.captures / row['input']), dtype=np.float32)
                target = np.ascontiguousarray(np.load(args.captures / row['path']), dtype=np.float32) if args.legacy_target else raw
                if proxy is not None:
                    next_bind,next_pose,next_faces,next_volumes=collider_snapshot(args.captures/row['colliders'])
                    np.testing.assert_array_equal(next_bind,proxy_bind);np.testing.assert_array_equal(next_faces,proxy_faces)
                    target=np.concatenate((target,next_pose))
                corrected = np.empty_like(target); stats = AssetStats(); start = time.perf_counter()
                if args.backend == 'nvcloth':
                    status = dll.CryClothIPCActorStepRealtime(handle, target.ctypes.data_as(FloatPtr), next_volumes,
                                                               len(next_volumes) if next_volumes is not None else 0,
                                                               args.dt, corrected.ctypes.data_as(FloatPtr), c.byref(stats))
                else:
                    status = dll.CryClothIPCActorStep(handle, target.ctypes.data_as(FloatPtr), args.dt,
                                                        corrected.ctypes.data_as(FloatPtr), c.byref(stats))
                entry = dict(pose=row['name'], status=status, seconds=time.perf_counter()-start, stats=describe_stats(stats))
                mesh_dump = physical_mesh(dll, handle, stats)
                entry['physical_audit'] = audit_physical(mesh_dump, stats.physical_dynamic_vertices)
                if args.audit_binding:
                    info,next_mapping,positions=prepared_surface(dll,handle,faces,groups,charts)
                    np.testing.assert_array_equal(mapping,next_mapping)
                    if args.backend=='ipc':
                        assert info['motion_status']==status
                        np.testing.assert_array_equal(positions,mesh_dump[1][:stats.physical_dynamic_vertices])
                    entry['render_surface']=info
                if status==0:
                    entry['render_strain_audit']=render_strain_audit(render_edges,raw,target[:render_vertices],corrected[:render_vertices])
                if args.dump_physical:
                    np.savez_compressed(args.output / f"{actor}-{row['name']}-physical.npz", bind=mesh_dump[0],
                                        positions=mesh_dump[1], triangles=mesh_dump[2], groups=mesh_dump[3], animated=mesh_dump[4])
                if args.backend == 'ipc' or status == 0:
                    assert entry['physical_audit']['intersection_free'], entry
                    assert entry['physical_audit']['max_stretch'] <= parameters.max_stretch+2.e-5, entry
                if args.backend == 'ipc' and status == 0:
                    assert entry['physical_audit']['min_stretch'] > .02, entry
                    np.testing.assert_array_equal(mesh_dump[1][stats.physical_dynamic_vertices:],
                                                  mesh_dump[4][stats.physical_dynamic_vertices:])
                result['frames'].append(entry); print(actor, row['name'], entry, flush=True)
                if status == 0:
                    output_name = f"{actor}-{row['name']}.npy"
                    input_name = f"{actor}-{row['name']}-input.npy"
                    np.save(args.output / output_name, corrected[:render_vertices]); np.save(args.output / input_name, raw)
                    frames.append(dict(actor=actor, pose=row['pose'], name=row['name'], asset=asset, path=output_name, input=input_name))
                save()
                if status!=0 and args.stop_on_blocked:
                    break
        finally:
            dll.CryClothIPCActorDestroy(handle)
    if args.require_complete:
        assert len(results) == len(args.actors), results
        assert all(r['prepared'] and len(r['frames']) == (0 if args.create_only else len(args.poses))
                   and all(f['status'] == 0 for f in r['frames']) for r in results), results


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dll', type=Path)
    parser.add_argument('captures', type=Path)
    parser.add_argument('assets', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--actors', nargs='+', default=('Joy', 'A01', 'Studio'))
    parser.add_argument('--backend', choices=('ipc', 'nvcloth'), default='ipc')
    parser.add_argument('--poses', nargs='+', default=('neutral', 'folded_arms', 'reach_across', 'deep_crouch', 'crossed_legs', 'overhead', 'twisted_crouch', 'recovery'))
    parser.add_argument('--spacing', type=float, default=0.)
    parser.add_argument('--face-budget', type=int, default=16000)
    parser.add_argument('--iterations', type=int, default=12)
    parser.add_argument('--substeps', type=int, default=32)
    parser.add_argument('--dt', type=float, default=0.)
    parser.add_argument('--create-only', action='store_true')
    parser.add_argument('--legacy-target', action='store_true')
    parser.add_argument('--use-draped', action='store_true')
    parser.add_argument('--dump-physical', action='store_true')
    parser.add_argument('--render-body', action='store_true', help='Use the skinned render collider for diagnostic comparison.')
    parser.add_argument('--fixture', action='store_true', help='Verify explicit rigid capsule initialization and advancement.')
    parser.add_argument('--audit-binding', action='store_true', help='Verify prepared render face/corner provenance and committed geometry.')
    parser.add_argument('--project-animation-targets', action='store_true', help='Project over-strained skinned attachment goals into the material edge envelope.')
    parser.add_argument('--stop-on-blocked',action='store_true',help='Stop a continuous sequence at its first rejected time step.')
    parser.add_argument('--require-complete', action='store_true')
    run(parser.parse_args())
