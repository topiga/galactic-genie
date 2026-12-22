#!/usr/bin/env python3
"""Compare two bounded skirmish samples, ignoring optional gather and farm event lines."""
import argparse
import gzip
from bisect import bisect_left
from itertools import zip_longest
from pathlib import Path
import sys


def fields(line, expected):
    tokens = line.split()
    row = dict(token.split('=', 1) for token in tokens)
    if len(tokens) != len(row) or row.keys() != set(expected.split()) or not all(row.values()):
        raise ValueError(f'Unexpected sample fields: {line[:100]}')
    return row


def sample_timing(header):
    keys = 'seed reads_per_ms seconds'
    for key in ('session_seed', 'farm_trace', 'step_ms', 'host_steps', 'clock_phase'):
        if f' {key}=' in header:
            keys += ' ' + key
    meta = fields(header[7:], keys)
    if 'clock_phase' in meta and not 0 <= int(meta['clock_phase']) < int(meta['reads_per_ms']):
        raise ValueError('Invalid clock phase')
    if 'farm_trace' in meta and meta['farm_trace'] != '1':
        raise ValueError('Invalid farm trace marker')
    meta.setdefault('session_seed', meta['seed'])
    seconds = int(meta['seconds'])
    if 'host_steps' in meta:
        if 'step_ms' in meta:
            raise ValueError('Conflicting simulation clocks')
        elapsed = [0]
        for token in meta['host_steps'].split(','):
            if not token.isdecimal() or not 50 <= int(token) <= 100:
                raise ValueError('Invalid host interval')
            elapsed.append(elapsed[-1] + int(token) * 3 // 2)
        if seconds > 12000 or seconds != (elapsed[-1] + 999) // 1000:
            raise ValueError('Host intervals disagree with sample duration')
        meta['elapsed_ms'] = elapsed
        return meta, len(elapsed) - 1, None
    if 'step_ms' not in meta:
        return meta, seconds * 30, 1800
    if meta['step_ms'] != '75':
        raise ValueError('Unsupported simulation step')
    return meta, (seconds * 1000 + 74) // 75, 800


def next_checkpoint(meta, previous, end, interval):
    if interval is not None:
        return min(previous + interval, end)
    elapsed = meta['elapsed_ms']
    minute = elapsed[previous] // 60000 + 1
    return min(end, bisect_left(elapsed, minute * 60000))


def checkpoint_finished(row, frame, end):
    # The result is the last token written. A truncated "-1" must not pass
    # validation just because the run reached its requested final frame.
    result = row['result']
    if result not in ('-1', '0', '1', '2'):
        raise ValueError('Invalid match result')
    return frame == end or result != '-1'


def snapshots(path):
    opener = gzip.open if path.suffix == '.gz' else open
    with opener(path, 'rt') as stream:
        header = stream.readline()
        if not header.startswith('sample '):
            raise ValueError(f'{path}: expected a sample header')
        meta, end, interval = sample_timing(header)
        previous = 0
        objects = {}
        finished = False
        for line in stream:
            if finished:
                raise ValueError(f'{path}: extra data after the last sample')
            if line.startswith(('gather ', 'farm ')):
                continue
            is_object = line.startswith('object ')
            if is_object:
                row = fields(line[7:], 'frame id owner unit x y hp shield cargo supply gather attack refs')
            else:
                row = fields(line, 'frame reads population food carbon ore nova result')
            frame = int(row.pop('frame'))
            expected = next_checkpoint(meta, previous, end, interval)
            if not previous < frame <= expected:
                raise ValueError(f'{path}: unexpected frame {frame}')
            if is_object:
                actor = int(row.pop('id'))
                if not actor:
                    raise ValueError(f'{path}: zero is not a registered spawn ID')
                if actor in objects:
                    raise ValueError(f'{path}: duplicate object {actor} at frame {frame}')
                objects[actor] = (frame, row)
                continue
            if not objects or any(f != frame for f, _ in objects.values()):
                raise ValueError(f'{path}: missing or misaligned objects at frame {frame}')
            finished = checkpoint_finished(row, frame, end)
            if not finished and frame != expected:
                raise ValueError(f'{path}: unexpected intermediate sample at {frame}')
            yield meta, frame, row, {i: data for i, (_, data) in objects.items()}
            previous = frame
            objects = {}
        if not finished:
            raise ValueError(f'{path}: incomplete sample')


def compare(left, right):
    count = total = 0
    first = None
    for a, b in zip_longest(snapshots(left), snapshots(right)):
        if a is None or b is None:
            first = first or 'Different sample counts'
            continue
        if any(a[0].get(key) != b[0].get(key) for key in ('step_ms', 'host_steps')):
            raise ValueError('Compare the same simulation step')
        if any(a[0][key] != b[0][key] for key in ('seed', 'session_seed', 'seconds')):
            raise ValueError('Compare the same map seed, session seed and duration')
        count += 1
        total += len(a[3])
        if first:
            continue
        if a[1] != b[1]:
            first = f'Different sample frames {a[1]} and {b[1]}'
            continue
        for actor in sorted(a[3].keys() | b[3].keys()):
            x, y = a[3].get(actor), b[3].get(actor)
            if x == y:
                continue
            if x is None or y is None:
                detail = 'only in ' + ('right' if x is None else 'left')
            else:
                detail = ', '.join(f'{k}={x.get(k)} vs {y.get(k)}' for k in sorted(x.keys() | y.keys())
                                   if x.get(k) != y.get(k))
            first = f'Frame {a[1]}, object {actor}, {detail}'
            break
    return first, count, total


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('left', type=Path)
    parser.add_argument('right', type=Path)
    args = parser.parse_args()
    try:
        difference, samples, objects = compare(args.left, args.right)
    except (OSError, EOFError, ValueError, KeyError) as error:
        parser.error(str(error))
    if difference:
        print(difference)
        sys.exit(1)
    print(f'Matched {objects} active object rows across {samples} samples')
