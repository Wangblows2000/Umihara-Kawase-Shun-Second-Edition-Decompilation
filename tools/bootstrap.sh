#!/bin/sh
# Fresh clone -> matching build.
#   sh tools/bootstrap.sh /path/to/SLPS_025.49
# Installs python deps, builds both cc1 (GCC 2.8.1 and 2.7.2.3), regenerates asm/ from your
# executable (tools/extract.py), builds and checks the SHA-1.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
if [ -n "$1" ]; then cp "$1" iso/SLPS_025.49; fi
[ -f iso/SLPS_025.49 ] || { echo "usage: sh tools/bootstrap.sh /path/to/SLPS_025.49"; exit 1; }
python3 -m pip install -q -r requirements.txt
# splat imports pylibyaml only as an optional speed-up; provide a no-op stub
python3 -c "import pylibyaml" 2>/dev/null || \
    printf '' > "$(python3 -c 'import site; print(site.getsitepackages()[0])')/pylibyaml.py"
[ -x tools/gcc-2.8.1/cc1 ] || sh tools/build_gcc.sh
python3 tools/extract.py
make
make progress
