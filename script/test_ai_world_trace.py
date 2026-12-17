#!/usr/bin/env python3
"""Check --world-trace against untraced asset-backed samples on both clocks.

The sampler writes diagnostics to stderr. A step is one sampler call. A match
ending before the world advances can repeat the preceding state on its last call.
"""

import argparse
from pathlib import Path
import subprocess

from compare_object_samples import fields


def draw(state):
    return (214013 * state + 2531011) & 0xffffffff


def check_prepasses(lines, initial):
    rows = [fields(line[8:], 'pass owner before objects after')
            for line in lines if line.startswith('prepass ')]
    if [(int(r['pass']), int(r['owner'])) for r in rows] != [
            (turn, owner) for turn in range(3) for owner in range(3)]:
        raise ValueError('Expected three ascending owner passes including Gaia')
    previous = None
    for row in rows:
        before, objects, after = (int(row[key]) for key in ('before', 'objects', 'after'))
        if previous is not None and before != previous:
            raise ValueError(f'Broken RNG chain at {row}')
        # AI wrappers restore the high 15 bits of one draw. Gaia has no wrapper.
        expected = (draw(objects) >> 16) & 32767 if int(row['owner']) else objects
        if after != expected:
            raise ValueError(f'Unexpected owner reseed at {row}')
        previous = after
    # Both players already have a center, so the common tail needs no placement.
    saved = draw(draw(previous))
    if int(initial['checkpoint']) != ((saved >> 16) & 32767):
        raise ValueError('World checkpoint does not follow the final prepass')
    for _ in range(2):
        saved = (draw(saved) >> 16) & 32767
    if int(initial['rng']) != saved:
        raise ValueError('Unexpected post-activation RNG')


def check_trace(binary, data, local):
    args = [binary, data, '--ai-sample-clock', '1', '32', '1',
            '--session-seed', '0', '--object-samples', '--farm-trace']
    if local:
        args.append('--local-clock')
    baseline = subprocess.run(args, check=True, capture_output=True)
    traced = subprocess.run([*args, '--world-trace'], check=True, capture_output=True)
    if subprocess.run([*args, '--world-trace', '--world-trace'], capture_output=True).returncode != 2:
        raise ValueError('Repeated world trace flag accepted')
    if baseline.stdout != traced.stdout:
        raise ValueError('World tracing changed the sample')
    rows = [fields(line[6:], 'stage frame next_owner checkpoint rng reads')
            for line in traced.stderr.decode().splitlines() if line.startswith('world ')]
    expected = [('init', 0)]
    if local:
        expected.append(('zero', 0))
    expected.extend(('step', i) for i in range(1, 15 if local else 31))
    if [(row['stage'], int(row['frame'])) for row in rows] != expected:
        raise ValueError('Unexpected world trace sequence')
    if any(line.startswith(b'prepass ') for line in baseline.stderr.splitlines()):
        raise ValueError('Prepass trace enabled by default')
    check_prepasses(traced.stderr.decode().splitlines(), rows[0])
    reads = 0
    for i, row in enumerate(rows):
        if int(row['next_owner']) != i % 3 or int(row['reads']) < reads:
            raise ValueError(f'Unexpected owner or clock at {row}')
        reads = int(row['reads'])
        # Initialization activates owners after saving the checkpoint.
        if i and int(row['checkpoint']) != ((int(row['rng']) >> 16) & 32767):
            raise ValueError(f'Unexpected post-update checkpoint at {row}')
    final = fields(traced.stdout.decode().splitlines()[-1],
                   'frame reads population food carbon ore nova result')
    if final['reads'] != rows[-1]['reads']:
        raise ValueError('Trace and final sample disagree on clock reads')


def check_phase(binary, data):
    args = [binary, data, '--ai-sample-clock', '5722', '32', '1', '--session-seed', '1895',
            '--local-clock', '--world-trace']
    baseline = subprocess.run(args, check=True, capture_output=True)
    zero = subprocess.run([*args, '--clock-phase', '0'], check=True, capture_output=True)
    if (zero.stdout, zero.stderr) != (baseline.stdout, baseline.stderr):
        raise ValueError('Phase zero changed the default trace')
    shifted = subprocess.run([*args, '--clock-phase', '31'], check=True, capture_output=True)
    if b' clock_phase=31' not in shifted.stdout.splitlines()[0]:
        raise ValueError('Missing phase in sample header')
    if shifted.stderr == baseline.stderr:
        raise ValueError('Shifting the first clock boundary had no effect on the opening')
    for values in ([], ['-1'], ['32'], ['0', '--clock-phase', '1']):
        if subprocess.run([*args, '--clock-phase', *values], capture_output=True).returncode != 2:
            raise ValueError(f'Accepted invalid clock phase arguments {values}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('binary', type=Path)
    parser.add_argument('data', type=Path)
    options = parser.parse_args()
    for local in (False, True):
        check_trace(options.binary.resolve(), options.data, local)
        print('PASS', 'local clock' if local else '30 Hz')
    check_phase(options.binary.resolve(), options.data)
    print('PASS clock phase')
