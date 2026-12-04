#!/bin/bash
set -eu
cd "$(dirname "$0")"
exec python3 script/project_progress.py --watch
