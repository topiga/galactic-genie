#!/usr/bin/env python3
"""Measure concurrent farm targets in a native --farm-trace sample."""

import argparse
from collections import Counter
import gzip
import math
from pathlib import Path

from compare_object_samples import checkpoint_finished, fields, next_checkpoint, sample_timing


def summarize(lines, *, checkpoints=None):
    return analyze_trace(lines, checkpoints=checkpoints)[0]


def analyze_trace(lines, *, checkpoints=None, activity=None, sites=None):
    """Return counts and whether the input confirms farm tracing was enabled."""
    header = next(lines, '')
    if not header.startswith('sample '):
        raise ValueError('Missing sample header')
    meta, end, interval = sample_timing(header)
    objects = {}
    object_frame = None
    targets = {}
    busy = set()
    changed = set()
    frame = previous = claims = periods = overlap = 0
    worker_frames = field_frames = 0
    working, delivering = set(), set()
    work_frames = delivery_frames = 0
    finished = False

    elapsed = meta.get('elapsed_ms')

    def seconds(units):
        return units / 1000 if elapsed is not None else units * 60 / interval

    def advance(stop):
        nonlocal periods, overlap, busy, worker_frames, field_frames
        nonlocal work_frames, delivery_frames
        # A change on frame n applies to the interval ending at n.
        span = stop - frame if elapsed is None else elapsed[stop - 1] - elapsed[max(0, frame - 1)]
        work_frames += len(working) * span
        delivery_frames += len(delivering) * span
        # Apply every change on a frame before testing ownership. Handing off a
        # field to another worker in one update never produces a conflict.
        counts = Counter(targets.values())
        current = {farm for farm, n in counts.items() if n > 1}
        worker_frames += len(targets) * span
        field_frames += len(counts) * span
        periods += len(current - busy)
        overlap += len(current) * (stop - frame)
        busy = current
        changed.clear()

    for line in lines:
        if finished:
            raise ValueError('Data after final frame')
        if sites is not None and line.startswith('object '):
            row = fields(line[7:], 'frame id owner unit x y hp shield cargo supply gather attack refs')
            t, actor = int(row['frame']), int(row['id'])
            if actor <= 0 or actor in objects or object_frame not in (None, t):
                raise ValueError('Duplicate or misaligned object sample')
            object_frame = t
            objects[actor] = row
            continue
        if line.startswith(('gather ', 'object ')):
            continue
        if line.startswith('farm '):
            keys = 'frame worker target phase'
            if ' depot=' in line:
                keys += ' depot'
            row = fields(line[5:], keys)
            depot = int(row.get('depot', 0))
            t, worker, target, phase = (int(row[k]) for k in ('frame', 'worker', 'target', 'phase'))
            if not previous < t <= end or t < frame or worker <= 0 or target < 0:
                raise ValueError('Invalid farm transition')
            if depot < 0 or (not target and depot):
                raise ValueError('Invalid farm depot')
            if t != frame:
                advance(t)
                frame = t
            if worker in changed:
                raise ValueError('Multiple changes for one worker in one frame')
            changed.add(worker)
            if activity is not None:
                if target and 'depot' not in row:
                    raise ValueError('Activity requires farm transitions with depot information')
                working.discard(worker)
                delivering.discard(worker)
                if depot:
                    delivering.add(worker)
                elif target and phase == 7:
                    working.add(worker)
            if target:
                if not 0 <= phase <= 255:
                    raise ValueError('Invalid preparation phase')
                claims += int(targets.get(worker) != target)
                targets[worker] = target
            elif phase != -1 or targets.pop(worker, None) is None:
                raise ValueError('Invalid farm release')
            continue
        row = fields(line, 'frame reads population food carbon ore nova result')
        t = int(row['frame'])
        finished = checkpoint_finished(row, t, end)
        expected = next_checkpoint(meta, previous, end, interval)
        if not previous < t <= expected or frame > t or (not finished and t != expected):
            raise ValueError('Invalid checkpoint')
        # Credit the observed assignment on each update, including the last
        # update of a partial minute. Preserve ongoing conflicts across reports.
        advance(t + 1)
        if sites is not None:
            if object_frame != t:
                raise ValueError('Site reporting requires --object-samples at each checkpoint')
            # Join live references, not gather orders that may outlast a field.
            occupied = []
            for worker, farm in targets.items():
                if worker not in objects:
                    raise ValueError(f'Frame {t} missing worker {worker}')
                obj = objects.get(farm)
                if obj is None or obj['unit'] != '50':
                    raise ValueError(f'Frame {t} missing farm {farm}')
                x, y = float.fromhex(obj['x']), float.fromhex(obj['y'])
                if not math.isfinite(x) or not math.isfinite(y):
                    raise ValueError(f'Frame {t} invalid farm coordinates')
                occupied.append((int(obj['owner']), x, y, farm, worker))
            sites.append((t, sorted(occupied)))
            objects.clear()
            object_frame = None
        if checkpoints is not None:
            checkpoints.append((t, seconds(worker_frames), seconds(field_frames)))
        if activity is not None:
            activity.append((t, seconds(work_frames), seconds(delivery_frames)))
        work_frames = delivery_frames = 0
        worker_frames = field_frames = 0
        frame = t + 1
        previous = t
    if not finished:
        raise ValueError('Incomplete sample')
    traced = bool(claims) or 'farm_trace' in meta
    if sites is not None and not traced:
        raise ValueError('Site reporting requires --farm-trace')
    return (claims, periods, overlap), traced


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('paths', type=Path, nargs='+')
    parser.add_argument('--coverage', action='store_true',
                        help='report assigned worker-seconds and distinct targeted field-seconds per checkpoint')
    parser.add_argument('--activity', action='store_true',
                        help='report field work and drop-off worker-seconds per checkpoint')
    parser.add_argument('--sites', action='store_true',
                        help='show occupied field centers and workers at checkpoints '
                             '(sample with --farm-trace --object-samples)')
    args = parser.parse_args()
    for path in args.paths:
        opener = gzip.open if path.suffix == '.gz' else open
        checkpoints = [] if args.coverage else None
        activity = [] if args.activity else None
        sites = [] if args.sites else None
        try:
            with opener(path, 'rt') as stream:
                (claims, periods, overlap), traced = analyze_trace(
                    stream, checkpoints=checkpoints, activity=activity, sites=sites)
        except (OSError, EOFError, ValueError, OverflowError) as exc:
            parser.error(f'{path}: {exc}')
        if sites is not None:
            for frame, occupied in sites:
                if not occupied:
                    print(f'{path}: frame={frame} sites=none')
                for owner, x, y, farm, worker in occupied:
                    print(f'{path}: frame={frame} owner={owner} x={x} y={y} farm={farm} worker={worker}')
        if traced and checkpoints:
            for frame, workers, fields_used in checkpoints:
                print(f'{path}: frame={frame} worker_seconds={workers:.3f} field_seconds={fields_used:.3f}')
        if traced and activity:
            for frame, work, delivery in activity:
                print(f'{path}: frame={frame} work_seconds={work:.3f} delivery_seconds={delivery:.3f}')
        if traced:
            print(f'{path}: assignments={claims} conflicts={periods} farm_frames_in_conflict={overlap}')
        else:
            print(f'{path}: no farm transitions recorded, verify --farm-trace was enabled')
