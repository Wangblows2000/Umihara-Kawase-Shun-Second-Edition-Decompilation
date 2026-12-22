#!/bin/sh
# Fresh clone -> matching build.
#   sh tools/bootstrap.sh /path/to/SLPS_025.49
# Installs the Python packages into .venv/, builds both cc1, regenerates asm/ from your
# executable (tools/extract.py), builds and checks the SHA-1.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
cd "$ROOT"
if [ -n "$1" ]; then cp "$1" iso/SLPS_025.49; fi
[ -f iso/SLPS_025.49 ] || { echo "usage: sh tools/bootstrap.sh /path/to/SLPS_025.49"; exit 1; }
# the packages go into a virtual environment: some of them do not install into the Python of a distribution
[ -d .venv ] || python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -q -r requirements.txt
[ -x tools/gcc-2.8.1/cc1 ] && [ -x tools/gcc-2.7.2/cc1 ] || sh tools/build_gcc.sh
python3 tools/extract.py
make
make progress
