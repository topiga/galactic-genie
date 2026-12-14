#!/usr/bin/env python3
"""Measure concurrent farm targets in a native --farm-trace sample."""

import argparse
from collections import Counter
import gzip
from pathlib import Path

from compare_object_samples import fields


def summarize(lines):
    header = next(lines, '')
    if not header.startswith('sample '):
        raise ValueError('Missing sample header')
    keys = 'seed reads_per_ms seconds'
    if ' session_seed=' in header:
        keys += ' session_seed'
    meta = fields(header[7:], keys)
    end = int(meta['seconds']) * 30
    targets = {}
    busy = set()
    changed = set()
    frame = previous = claims = periods = overlap = 0
    finished = False

    def advance(stop):
        nonlocal periods, overlap, busy
        # Apply every change on a frame before testing ownership. Handing off a
        # field to another worker in one update never produces a conflict.
        current = {farm for farm, n in Counter(targets.values()).items() if n > 1}
        periods += len(current - busy)
        overlap += len(current) * (stop - frame)
        busy = current
        changed.clear()

    for line in lines:
        if finished:
            raise ValueError('Data after final frame')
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
        finished = t == end or int(row['result']) >= 0
        if not previous < t <= min(previous + 1800, end) or frame > t or (not finished and t != previous + 1800):
            raise ValueError('Invalid checkpoint')
        previous = t
    if not finished:
        raise ValueError('Incomplete sample')
    advance(previous + 1)
    return claims, periods, overlap


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('paths', type=Path, nargs='+')
    args = parser.parse_args()
    for path in args.paths:
        opener = gzip.open if path.suffix == '.gz' else open
        try:
            with opener(path, 'rt') as stream:
                claims, periods, overlap = summarize(stream)
        except (OSError, EOFError, ValueError) as exc:
            parser.error(f'{path}: {exc}')
        if claims:
            print(f'{path}: assignments={claims} conflicts={periods} farm_frames_in_conflict={overlap}')
        else:
            print(f'{path}: no farm transitions recorded, verify --farm-trace was enabled')
