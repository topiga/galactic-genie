#!/usr/bin/env python3
"""macOS fallback using the upstream CMake source list and installed SDL2."""
import filecmp
import fcntl
import hashlib
import json
import os
import plistlib
import shutil
from pathlib import Path
import re
import shlex
import subprocess

root = Path(__file__).resolve().parents[1]
build = Path(os.environ.get('SWGB_DESKTOP_BUILD', Path.home()/'.local/share/swgb/galactic-genie-build')).resolve()
build.mkdir(parents=True, exist_ok=True)
# Other invocations publish the same executable and app bundle.
build_lock = (build/'desktop-build.lock').open('a')
fcntl.flock(build_lock, fcntl.LOCK_EX)
libraries = shlex.split(subprocess.check_output(
    ['/opt/homebrew/bin/pkg-config', '--cflags', '--libs', 'sdl2', 'vorbisfile'], text=True))
freetype = subprocess.run(['/opt/homebrew/bin/pkg-config', '--cflags', '--libs', 'freetype2'],
                          capture_output=True, text=True)
if freetype.returncode == 0:
    libraries.extend(['-DSWGB_FREETYPE', *shlex.split(freetype.stdout)])


def build_plan():
    cmake = (root/'CMakeLists.txt').read_bytes()
    core = re.search(r'set\(SWGB_CORE_SOURCES\s+(.*?)\)', cmake.decode(), re.S).group(1).split()
    command = ['xcrun', 'clang++', '-std=c++17', '-O1',
               *[str(root/p) for p in ['src/platform/desktop/main_sdl.cpp', *core, 'src/render/soft_renderer.cpp']],
               '-lz', '-framework', 'CoreText', '-framework', 'CoreGraphics', '-framework', 'CoreFoundation',
               '-o', str(build/'swgb-desktop.next'), *libraries]
    digest = hashlib.sha256(json.dumps(command).encode())
    digest.update(cmake)
    for path in sorted([*root.glob('src/**/*.h'), *root.glob('src/**/*.cpp'), *root.glob('third_party/**/*.h')]):
        digest.update(str(path).encode())
        digest.update(path.read_bytes())
    return command, digest.hexdigest()


stamp = build/'desktop-source.sha256'
while True:
    command, signature = build_plan()
    if (build/'swgb-desktop').exists() and stamp.exists() and stamp.read_text() == signature:
        break
    (build/'desktop-build-command.json').write_text(json.dumps(command, indent=2))
    with (build/'desktop-build.log').open('w') as log:
        compilation = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT)
    if signature != build_plan()[1]:
        print('Desktop sources changed during compilation. Rebuilding before launch.', flush=True)
        continue
    compilation.check_returncode()
    (build/'swgb-desktop.next').replace(build/'swgb-desktop')
    stamp.write_text(signature)
    break
print(build/'swgb-desktop')

bundle = build/'Galactic Genie Skirmish.app'/'Contents'
(bundle/'MacOS').mkdir(parents=True, exist_ok=True)
source = build/'swgb-desktop'
installed = bundle/'MacOS'/'swgb-desktop'
if not installed.is_file() or not os.access(installed, os.X_OK) or not filecmp.cmp(source, installed, shallow=False):
    pending = installed.with_suffix('.next')
    shutil.copy2(source, pending)
    pending.replace(installed)

info = bundle/'Info.plist'
metadata = plistlib.dumps({'CFBundleExecutable': 'swgb-desktop', 'CFBundleIdentifier': 'local.swgb.galactic-genie.skirmish',
                          'CFBundleName': 'Galactic Genie Skirmish', 'CFBundlePackageType': 'APPL',
                          'NSHighResolutionCapable': True})
if not info.is_file() or info.read_bytes() != metadata:
    pending = info.with_suffix('.next')
    pending.write_bytes(metadata)
    pending.replace(info)
