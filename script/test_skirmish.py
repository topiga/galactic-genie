#!/usr/bin/env python3
"""Build and run the skirmish lifecycle test with Apple Clang sanitizers."""
import argparse
import os
from pathlib import Path
import re
import subprocess
from progress_capture import record_run

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--original-ai', action='store_true', help='run the four Arid Conquest seeds with the packaged AI')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
build = Path(os.environ.get('SWGB_DESKTOP_BUILD', Path.home()/'.local/share/swgb/galactic-genie-build')).resolve()
game = Path(os.environ['SWGB_GAME_DIR']).resolve()
build.mkdir(parents=True, exist_ok=True)
core = re.search(r'set\(SWGB_CORE_SOURCES\s+(.*?)\)', (root/'CMakeLists.txt').read_text(), re.S).group(1).split()
sources = ['tools/skirmish_test.cpp', *core, 'src/render/soft_renderer.cpp']
# The combined fixture puts several ASan-instrumented games on the test process stack.
command = ['xcrun', 'clang++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
           '-fno-sanitize-recover=all', '-Wl,-stack_size,0x4000000', *[str(root/p) for p in sources], '-lz', '-o', str(build/'skirmish-test')]
with (build/'test-build.log').open('w') as log:
    subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=1800, check=True)
# Full RMS reference cases and sanitizer matches exceed the old smoke-test limit.
test = [str(build/'skirmish-test'), str(game/'Data')]
if args.original_ai:
    raise SystemExit(record_run('original-ai', [*test, '--original-ai'], cwd=build))
raise SystemExit(record_run('gameplay-suite', test, cwd=build, timeout=1800))
