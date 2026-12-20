"""Native Windows IPC bridge regression, using the actual DLL and CCD library."""

import argparse
import ctypes as c
from pathlib import Path

import ipctk
import numpy as np


class Parameters(c.Structure):
    _fields_ = [(name, c.c_float) for name in (
        'activation_distance', 'max_stretch', 'membrane_stiffness', 'strain_stiffness', 'bending_stiffness',
        'animation_stiffness', 'contact_stiffness', 'max_kinematic_step', 'tolerance',
        'gravity', 'damping')] + [('iterations', c.c_uint32), ('substeps', c.c_uint32)] + [
        ('minimum_distance', c.c_float), ('friction', c.c_float), ('friction_velocity', c.c_float),
        ('project_animation_targets', c.c_uint32)]


FloatPtr = c.POINTER(c.c_float)
IntPtr = c.POINTER(c.c_uint32)
BytePtr = c.POINTER(c.c_uint8)


class Mesh(c.Structure):
    _fields_ = [('vertex_count', c.c_uint32), ('dynamic_count', c.c_uint32),
                ('triangle_count', c.c_uint32), ('bind', FloatPtr), ('initial', FloatPtr),
                ('triangles', IntPtr), ('animation_weight', FloatPtr), ('pinned', BytePtr)]


class Stats(c.Structure):
    _fields_ = [(name, c.c_uint32) for name in ('status', 'vertices', 'triangles', 'contacts',
                'iterations', 'substeps', 'ccd_limits', 'strain_limits', 'xpbd_steps')] + [
                (name, c.c_float) for name in ('max_stretch', 'max_kinematic_error',
                'max_target_error', 'min_distance')]


def read_dll(path):
    dll = c.CDLL(str(path.resolve()))
    dll.CryClothIPCVersion.restype = c.c_uint32
    dll.CryClothIPCVersion.argtypes = []
    assert dll.CryClothIPCVersion() == 11
    dll.CryClothIPCCreate.argtypes = [c.POINTER(Mesh), c.POINTER(Parameters), c.POINTER(Stats)]
    dll.CryClothIPCCreate.restype = c.c_void_p
    dll.CryClothIPCDestroy.argtypes = [c.c_void_p]
    dll.CryClothIPCDestroy.restype = None
    dll.CryClothIPCStep.argtypes = [c.c_void_p, FloatPtr, c.c_float, FloatPtr, c.POINTER(Stats)]
    dll.CryClothIPCStep.restype = c.c_uint32
    dll.CryClothIPCCheck.argtypes = [c.POINTER(Mesh)]
    dll.CryClothIPCCheck.restype = c.c_uint32
    return dll


def grid(size=5, half=.1, z=0.):
    v = np.array([(x, y, z) for y in np.linspace(-half, half, size)
                 for x in np.linspace(-half, half, size)], dtype=np.float32)
    f = []
    for y in range(size - 1):
        for x in range(size - 1):
            a = y * size + x
            f.extend(((a, a + 1, a + size + 1), (a, a + size + 1, a + size)))
    return v, np.array(f, dtype=np.uint32)


params = Parameters(.002, 1.1, 4., 1., .025, 12., 500000., .025, .00005, 0., .9, 24, 32, 0., .3, .01)


def describe(v, f, dynamic, pins=None):
    if pins is None:
        pins = np.zeros(dynamic, dtype=np.uint8)
    return Mesh(len(v), dynamic, len(f), v.ctypes.data_as(FloatPtr), v.ctypes.data_as(FloatPtr),
                f.ctypes.data_as(IntPtr), None, pins.ctypes.data_as(BytePtr)), pins


def verify(bind, triangles, dynamic, final, stretch):
    faces = triangles.astype(np.int32)
    mesh = ipctk.CollisionMesh(bind.astype(np.float64), ipctk.edges(faces), faces)
    mesh.can_collide = ipctk.make_static_obstacle_filter(dynamic)
    assert not ipctk.has_intersections(mesh, final.astype(np.float64))
    assert stretch <= params.max_stretch + 2.e-5, stretch


def moving_collider(dll, pinned=False):
    cloth, cf = grid(); body, bf = grid(size=2, half=.3, z=-.08)
    dynamic = len(cloth); bind = np.vstack((cloth, body)); faces = np.vstack((cf, bf + dynamic))
    pins = np.ones(dynamic, dtype=np.uint8) if pinned else np.zeros(dynamic, dtype=np.uint8)
    mesh, pins = describe(bind, faces, dynamic, pins)
    stats = Stats(); handle = dll.CryClothIPCCreate(c.byref(mesh), c.byref(params), c.byref(stats))
    assert handle, stats.status
    try:
        animated = bind.copy(); animated[dynamic:, 2] = .045
        output = np.zeros_like(bind)
        result = dll.CryClothIPCStep(handle, animated.ctypes.data_as(FloatPtr), 0.,
                                        output.ctypes.data_as(FloatPtr), c.byref(stats))
        if pinned:
            assert result == 4, result
            np.testing.assert_array_equal(output, bind)
            animated[dynamic:, 2] = -.06
            result = dll.CryClothIPCStep(handle, animated.ctypes.data_as(FloatPtr), 0.,
                                            output.ctypes.data_as(FloatPtr), c.byref(stats))
        assert result == 0, (result, stats.iterations, stats.substeps, stats.max_kinematic_error)
        verify(bind, faces, dynamic, output, stats.max_stretch)
        np.testing.assert_allclose(output[dynamic:], animated[dynamic:], atol=5.1e-5)
        if not pinned:
            assert output[:dynamic, 2].min() > animated[dynamic, 2]
        print('moving collider', 'rollback verified' if pinned else 'separated',
              'strain', stats.max_stretch, 'CCD limits', stats.ccd_limits, 'constraint predictions',stats.xpbd_steps,flush=True)
    finally:
        dll.CryClothIPCDestroy(handle)


def tangential_kinematic_motion(dll):
    # Tilt both plates so their AABBs overlap. At a microscopic separation
    # the additive CCD iteration limit must not turn a collision-free slide
    # into an artificial time-of-impact. All vertices are prescribed here.
    angle = .64
    rotation = np.array([[np.cos(angle), 0., np.sin(angle)], [0., 1., 0.],
                         [-np.sin(angle), 0., np.cos(angle)]])
    cloth, cf = grid(size=3)
    body, bf = grid(size=3, half=.12, z=-.00001)
    dynamic = len(cloth)
    bind = np.ascontiguousarray(np.vstack((cloth, body)) @ rotation, dtype=np.float32)
    faces = np.vstack((cf, bf + dynamic))
    mesh, pins = describe(bind, faces, dynamic, np.ones(dynamic, dtype=np.uint8))
    config = Parameters.from_buffer_copy(params)
    config.activation_distance = .000001
    config.minimum_distance = .0000098
    config.max_kinematic_step = .5
    config.tolerance = 1.e-7
    config.iterations = 8
    config.substeps = 1
    stats = Stats()
    handle = dll.CryClothIPCCreate(c.byref(mesh), c.byref(config), c.byref(stats))
    assert handle, stats.status
    try:
        output = np.empty_like(bind)
        target = bind.copy()
        target[dynamic:] += (np.array([.1, 0., 0.]) @ rotation).astype(np.float32)
        status = dll.CryClothIPCStep(handle, target.ctypes.data_as(FloatPtr), 1./60.,
                                     output.ctypes.data_as(FloatPtr), c.byref(stats))
        assert status == 0, (status, stats.ccd_limits, stats.max_kinematic_error)
        np.testing.assert_array_equal(output, target)

        crossing = target.copy()
        crossing[dynamic:] += (np.array([0., 0., .00003]) @ rotation).astype(np.float32)
        status = dll.CryClothIPCStep(handle, crossing.ctypes.data_as(FloatPtr), 1./60.,
                                     output.ctypes.data_as(FloatPtr), c.byref(stats))
        assert status == 4, status
        np.testing.assert_array_equal(output, target)
        print('parallel swept motion completes and crossing motion rolls back', flush=True)
    finally:
        dll.CryClothIPCDestroy(handle)


def strain_limit(dll, project=False):
    bind, faces = grid(); animated = bind.copy(); animated[:, 0] *= 2.
    mesh, pins = describe(bind, faces, len(bind)); stats = Stats()
    config=Parameters.from_buffer_copy(params)
    config.project_animation_targets=project
    handle = dll.CryClothIPCCreate(c.byref(mesh), c.byref(config), c.byref(stats))
    assert handle, stats.status
    try:
        out = np.zeros_like(bind)
        status = dll.CryClothIPCStep(handle, animated.ctypes.data_as(FloatPtr), 0.,
                                        out.ctypes.data_as(FloatPtr), c.byref(stats))
        assert status == 0, status
        verify(bind, faces, len(bind), out, stats.max_stretch)
        print('strain bound', stats.max_stretch, 'target error', stats.max_target_error, 'projected',project,flush=True)
    finally:
        dll.CryClothIPCDestroy(handle)


def repeated_strain_boundary(dll):
    bind,faces=grid(size=4);mesh,pins=describe(bind,faces,len(bind));stats=Stats()
    config=Parameters.from_buffer_copy(params)
    config.animation_stiffness=5000.
    config.strain_stiffness=.05
    handle=dll.CryClothIPCCreate(c.byref(mesh),c.byref(config),c.byref(stats))
    assert handle,stats.status
    try:
        output=np.empty_like(bind)
        for factor in (2.,1.95,1.8,1.1):
            target=bind.copy();target[:,0]*=factor
            result=dll.CryClothIPCStep(handle,target.ctypes.data_as(FloatPtr),0.,output.ctypes.data_as(FloatPtr),c.byref(stats))
            assert result==0,(factor,result,stats.max_stretch,stats.iterations)
            verify(bind,faces,len(bind),output,stats.max_stretch)
        print('repeated strain-limited states remain inside the next energy domain',flush=True)
    finally:
        dll.CryClothIPCDestroy(handle)


def opposing_panels(dll):
    # Two free clothing panels try to exchange their layer order. Every
    # primitive participates in the same full self-contact set.
    lower, f = grid(size=3, z=0.)
    upper = lower.copy(); upper[:, 2] = .025
    bind = np.vstack((lower, upper)); faces = np.vstack((f, f+len(lower)))
    mesh, pins = describe(bind, faces, len(bind)); stats = Stats()
    config = Parameters.from_buffer_copy(params)
    config.minimum_distance = .00025
    handle = dll.CryClothIPCCreate(c.byref(mesh), c.byref(config), c.byref(stats))
    assert handle, stats.status
    try:
        target = bind.copy(); target[:len(lower), 2] = .04; target[len(lower):, 2] = -.015
        output = np.empty_like(bind)
        result = dll.CryClothIPCStep(handle, target.ctypes.data_as(FloatPtr), 0.,
                                        output.ctypes.data_as(FloatPtr), c.byref(stats))
        assert result == 0, result
        verify(bind, faces, len(bind), output, stats.max_stretch)
        assert np.mean(output[len(lower):, 2]) > np.mean(output[:len(lower), 2])
        assert stats.min_distance >= config.minimum_distance or stats.contacts == 0
        print('opposing garment panels remain separated, strain', stats.max_stretch, flush=True)
    finally:
        dll.CryClothIPCDestroy(handle)


def sustained_kinematic_contact(dll):
    """Maintain clearance under repeated pressure while the collider slides."""
    cloth, cf = grid(size=4, z=.0025)
    body, bf = grid(size=3, half=.3)
    dynamic = len(cloth)
    bind = np.vstack((cloth, body))
    faces = np.vstack((cf, bf + dynamic))
    mesh, pins = describe(bind, faces, dynamic)
    config = Parameters.from_buffer_copy(params)
    config.animation_stiffness = 1500.
    config.friction = 0.
    config.tolerance = 1.e-6
    config.iterations = 32
    stats = Stats()
    handle = dll.CryClothIPCCreate(c.byref(mesh), c.byref(config), c.byref(stats))
    assert handle, stats.status
    try:
        output = np.empty_like(bind)
        gaps = []
        for step in range(1, 7):
            target = bind.copy()
            target[:dynamic, 2] -= .003 * step
            target[dynamic:, 2] += .0008 * step
            target[dynamic:, 0] += .006 * step
            status = dll.CryClothIPCStep(handle, target.ctypes.data_as(FloatPtr), 1./60.,
                                         output.ctypes.data_as(FloatPtr), c.byref(stats))
            assert status == 0, (step, status)
            verify(bind, faces, dynamic, output, stats.max_stretch)
            np.testing.assert_array_equal(output[dynamic:], target[dynamic:])
            gaps.append(stats.min_distance)
        assert min(gaps) > .01 * config.activation_distance, gaps
        print('adaptive barrier maintains clearance under sustained kinematic pressure', min(gaps), flush=True)
    finally:
        dll.CryClothIPCDestroy(handle)


def reject_invalid(dll):
    first, faces = grid(size=2); second = first.copy()
    second[:, [1, 2]] = second[:, [2, 1]]
    v = np.vstack((first, second)); f = np.vstack((faces, faces + len(first)))
    mesh, pins = describe(v, f, len(v)); stats = Stats()
    assert dll.CryClothIPCCheck(c.byref(mesh)) == 2
    assert not dll.CryClothIPCCreate(c.byref(mesh), c.byref(params), c.byref(stats))
    assert stats.status == 2
    print('intersecting initial mesh rejected', flush=True)


def thickness_and_friction(dll):
    cloth, cf = grid(size=4, z=.0015)
    body, bf = grid(size=2, half=.3, z=0.)
    dynamic = len(cloth); bind = np.vstack((cloth, body)); faces = np.vstack((cf, bf + dynamic))
    mesh, pins = describe(bind, faces, dynamic)
    stats = Stats()
    config = Parameters.from_buffer_copy(params)
    config.minimum_distance = .002
    assert not dll.CryClothIPCCreate(c.byref(mesh), c.byref(config), c.byref(stats)) and stats.status == 2
    config.minimum_distance = .0005
    config.activation_distance = .003
    config.gravity = -9.81
    config.animation_stiffness = 0.
    config.iterations = 26
    movement = []
    for coefficient in (0., .6):
        config.friction = coefficient
        handle = dll.CryClothIPCCreate(c.byref(mesh), c.byref(config), c.byref(stats))
        assert handle, stats.status
        try:
            final = np.empty_like(bind)
            for i in range(1, 7):
                target = bind.copy(); target[dynamic:, 0] += .004 * i
                result = dll.CryClothIPCStep(handle, target.ctypes.data_as(FloatPtr), .016,
                                                final.ctypes.data_as(FloatPtr), c.byref(stats))
                assert result == 0, (coefficient, i, result)
                verify(bind, faces, dynamic, final, stats.max_stretch)
                assert np.min(final[:dynamic, 2]) > config.minimum_distance
            movement.append(float(np.mean(final[:dynamic, 0] - bind[:dynamic, 0])))
        finally:
            dll.CryClothIPCDestroy(handle)
    assert movement[1] > movement[0] + 1.e-5, movement
    print('thickness and sliding friction verified, movement in metres', movement, flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('dll', type=Path)
    api = read_dll(parser.parse_args().dll)
    reject_invalid(api)
    moving_collider(api)
    moving_collider(api, pinned=True)
    tangential_kinematic_motion(api)
    strain_limit(api)
    strain_limit(api,True)
    repeated_strain_boundary(api)
    opposing_panels(api)
    sustained_kinematic_contact(api)
    thickness_and_friction(api)
    print('PASS native IPC feasibility, CCD, rollback, strain, contact thickness and friction', flush=True)
