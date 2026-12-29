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


def check_build_trace(binary, data):
    args = [binary, data, '--ai-sample-clock', '5722', '32', '135',
            '--session-seed', '1895', '--local-clock', '--farm-trace', '--world-trace']
    baseline = subprocess.run(args, check=True, capture_output=True)
    traced = subprocess.run([*args, '--build-trace'], check=True, capture_output=True)
    if subprocess.run([*args, '--build-trace', '--build-trace'], capture_output=True).returncode != 2:
        raise ValueError('Repeated build trace flag accepted')
    other = b''.join(line for line in traced.stderr.splitlines(True) if not line.startswith(b'build '))
    if (traced.stdout, other) != (baseline.stdout, baseline.stderr):
        raise ValueError('Build tracing changed the sample or world trace')
    visits = {}
    resumed = set()
    queued = {}
    executed = set()
    ties = 0
    tie_sites = {}
    for line in traced.stderr.decode().splitlines():
        if not line.startswith('build '):
            continue
        row = fields(line[6:], 'event frame player sequence prototype phase stage next_x reads rng worker x y')
        key = row['player'], row['sequence'], row['prototype']
        event = row['event']
        if event == 'visit':
            if key in visits and visits[key]['event'] == 'pause':
                pause = visits[key]
                if (pause['stage'], pause['next_x']) != (row['stage'], row['next_x']):
                    raise ValueError(f'Search lost its cursor at {row}')
                resumed.add(key)
            else:
                tie_sites.pop(key, None)
        elif event in ('prepare', 'tie'):
            if draw(int(visits[key]['rng'])) != int(row['rng']):
                raise ValueError(f'Unexpected placement RNG at {row}')
            if event == 'tie':
                ties += 1
                site = float(row['x']), float(row['y'])
                if min(site) <= 0 or int(row['worker']) != 0:
                    raise ValueError(f'Expected a candidate site before worker selection at {row}')
                if key[2] in ('50', '70'):
                    offset = 0.5 if key[2] == '50' else 0.0
                    if any(coord % 1 != offset for coord in site):
                        raise ValueError(f'Incorrect footprint center at {row}')
                if key in tie_sites and site <= tie_sites[key]:
                    raise ValueError(f'Out-of-order tie candidate at {row}')
                tie_sites[key] = site
        elif event == 'queued':
            if int(row['worker']) <= 0:
                raise ValueError(f'Missing builder at {row}')
            queued[key] = row
        elif event == 'execute':
            order = queued.pop(key)
            if (int(order['frame']) + 1 != int(row['frame']) or
                    any(order[k] != row[k] for k in ('worker', 'x', 'y'))):
                raise ValueError(f'Queued order changed at {row}')
            executed.add(key)
        visits[key] = row
    if not ties or not any(key[2] == '50' for key in resumed & executed):
        raise ValueError('Expected tie draws and a resumed farm search followed by execution')


def check_host_steps(binary, data):
    from tempfile import TemporaryDirectory
    with TemporaryDirectory() as tmp:
        path = Path(tmp) / 'steps.txt'
        args = [binary, data, '--ai-sample-clock', '5722', '32']
        flags = ['--session-seed', '1895', '--world-trace', '--build-trace', '--farm-trace']
        path.write_text('50 ' * 14)
        fixed = subprocess.run([*args, '1', '--local-clock', *flags], check=True, capture_output=True)
        replay = subprocess.run([*args, '--host-steps', path, *flags], check=True, capture_output=True)
        if fixed.stderr != replay.stderr or fixed.stdout.splitlines()[1:] != replay.stdout.splitlines()[1:]:
            raise ValueError('Uniform steps failed to reproduce the local sampler')
        path.write_text('100\n' * 400 + '51 50')
        replay = subprocess.run([*args, '--host-steps', path, *flags], check=True, capture_output=True)
        samples = [line.split()[0] for line in replay.stdout.splitlines() if line.startswith(b'frame=')]
        if samples != [b'frame=400', b'frame=402']:
            raise ValueError('Expected a full minute and the final two steps')
        for bad in ('', '49', '101', '50 51x', '50 -1', '100 ' * 80001):
            path.write_text(bad)
            result = subprocess.run([*args, '--host-steps', path], capture_output=True)
            if result.returncode != 2 or result.stdout:
                raise ValueError('Invalid host interval file accepted')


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
    check_build_trace(options.binary.resolve(), options.data)
    print('PASS build trace')
    check_host_steps(options.binary.resolve(), options.data)
    print('PASS host steps')
