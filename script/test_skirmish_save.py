"""Run with the swgb-save-test executable and installed Data directory."""
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib


def verify(executable, data):
    with tempfile.TemporaryDirectory() as work:
        slot = Path(work)/'skirmish.ggs'

        def run(mode, *args):
            return subprocess.check_output([executable, data, slot, mode, *args], timeout=240)

        for mode in ('write', 'testmap'):
            original = run(mode)
            if len(original.splitlines()) != 25 or run('resave') != original:
                raise AssertionError(f'{mode} diverged after reload')
            continued = run('read').splitlines()
            if len(continued) != 25 or float(continued[-1].split()[0]) <= float(original.splitlines()[-1].split()[0]):
                raise AssertionError(f'{mode} failed to advance after a second save')
            print(f'PASS {mode} matches across 500 updates after process restart', flush=True)
        for civ in '12345678':
            original = run('write', civ)
            if len(original.splitlines()) != 8 or run('read', civ) != original:
                raise AssertionError(f'Civilization {civ} diverged over a finished game')
            if civ == '7':
                # Fast was selected after suspending, immediately before saving.
                times = [float(line.split()[0]) for line in original.splitlines()]
                if abs(times[-1] - times[0] - 14) > .001:
                    raise AssertionError('Fast speed did not survive suspension')
                bad = bytearray(slot.read_bytes())
                if struct.unpack_from('<II', bad, len(bad)-8) != (14, 2):
                    raise AssertionError('Missing final speed choice')
                struct.pack_into('<I', bad, len(bad)-4, 3)
                struct.pack_into('<I', bad, 16, zlib.crc32(bad[:16] + bad[20:]))
                slot.write_bytes(bad)
                run('reject')
                print('PASS rejected invalid speed with valid checksum', flush=True)
            print(f'PASS civilization {civ} reloaded over a finished game', flush=True)
        valid = slot.read_bytes()
        for name, damaged in [('truncated', valid[:-1]), ('trailing', valid+b'x'),
                              ('checksum', valid[:-1]+bytes([valid[-1] ^ 1])),
                              ('version', valid[:4]+b"xxxx"+valid[8:])]:
            slot.write_bytes(damaged)
            run('reject')
            print(f'PASS rejected {name} file', flush=True)


if __name__ == '__main__':
    verify(*sys.argv[1:])
