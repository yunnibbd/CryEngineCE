"""Regression for continuous IK rotation and advancement of captured wrist targets."""

import argparse
import json
import math
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'Tools'))
from live_pose import angular_step, rotate


def rotation_angle(first, second):
    return math.acos(np.clip((np.trace(first.T @ second) - 1.) * .5, -1., 1.))


def verify_angular_step():
    target = rotate(0., 0., 173.)
    current = np.identity(3)
    maximum = math.radians(360.) / 60.
    for _ in range(32):
        next_rotation = angular_step(current, target, maximum)
        assert rotation_angle(current, next_rotation) <= maximum + 1.e-8
        np.testing.assert_allclose(next_rotation.T @ next_rotation, np.identity(3), atol=1.e-8)
        current = next_rotation
    np.testing.assert_allclose(current, target, atol=1.e-8)


def verify_captured_progress(captures, require_settled=False):
    rows = json.loads((captures / 'samples.json').read_text(encoding='utf-8'))
    for actor in sorted({row['actor'] for row in rows}):
        frames = [row for row in rows if row['actor'] == actor]
        assert len(frames) > 1, actor
        print(actor, 'maximum proxy displacement (m)', max(row['proxy_max_delta_m'] for row in frames))
        position_key = 'native_wrist_positions' if all('native_wrist_positions' in row for row in frames) else 'wrist_positions'
        if position_key=='native_wrist_positions':
            residual=max(row['native_joint_contacts']['after_mm'] for row in frames)
            assert residual<=1., (actor,'native joint penetration (mm)',residual)
            print(actor, 'maximum remaining native joint penetration (mm)', round(residual,3))
        final_targets = frames[-1]['wrist_targets']
        center_x = .5 * (final_targets['rHand'][0] + final_targets['lHand'][0])
        if require_settled:
            assert all(row['wrist_targets'] == final_targets for row in frames[-4:]), (actor, 'missing fixed-target hold')
            residual_motion = max(row['proxy_max_delta_m'] for row in frames[-3:])
            assert residual_motion < .001, (actor, 'fixed-target collider jitter (m)', residual_motion)
            print(actor, 'final hold proxy displacement (m)', residual_motion)
        for wrist in ('rHand', 'lHand'):
            target_start = np.array(frames[0]['wrist_targets'][wrist])
            target_end = np.array(frames[-1]['wrist_targets'][wrist])
            actual_start = np.array(frames[0][position_key][wrist])
            actual_end = np.array(frames[-1][position_key][wrist])
            requested = target_end - target_start
            if np.linalg.norm(requested) < .01:
                continue
            progress = float((actual_end - actual_start) @ requested / (requested @ requested))
            assert progress > .5, (actor, wrist, progress)
            if (target_start[0] - center_x) * (target_end[0] - center_x) < 0.:
                assert (actual_end[0] - center_x) * (target_end[0] - center_x) > 0., (actor, wrist, 'folded wrist did not cross the torso')
            print(actor, wrist, 'motion progress', round(progress, 3),
                  'final collision-adjusted target error (m)', round(float(np.linalg.norm(actual_end-target_end)), 3))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--captures', type=Path)
    parser.add_argument('--require-settled', action='store_true')
    args = parser.parse_args()
    verify_angular_step()
    if args.captures:
        verify_captured_progress(args.captures, args.require_settled)
    print('PASS IK continuity regression')
