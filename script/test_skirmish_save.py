"""Run with the swgb-save-test executable and installed Data directory."""
from pathlib import Path
import subprocess
import sys
import tempfile


def verify(executable, data):
    with tempfile.TemporaryDirectory() as work:
        slot = Path(work)/'skirmish.ggs'

        def run(mode):
            return subprocess.check_output([executable, data, slot, mode], timeout=240)

        for mode in ('write', 'testmap'):
            original = run(mode)
            assert len(original.splitlines()) == 25
            assert run('read') == original
            print(f'PASS {mode} matches across 500 updates after process restart', flush=True)
        valid = slot.read_bytes()
        for name, damaged in [('truncated', valid[:-1]), ('trailing', valid+b'x'),
                              ('checksum', valid[:-1]+bytes([valid[-1] ^ 1])),
                              ('version', valid[:4]+b"xxxx"+valid[8:])]:
            slot.write_bytes(damaged)
            run('reject')
            print(f'PASS rejected {name} file', flush=True)


if __name__ == '__main__':
    verify(*sys.argv[1:])
