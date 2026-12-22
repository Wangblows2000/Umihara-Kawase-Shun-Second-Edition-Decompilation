#!/bin/sh
# verify_clone.sh [COMMIT]: build a commit from a fresh clone, with only the
# executable and the compilers taken from this tree, and compare the SHA-1.
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd); C=$(git rev-parse "${1:-HEAD}"); D=$ROOT/build/vclone
rm -rf "$D"; git clone -q . "$D"; cd "$D"; git fetch -q "$ROOT" "$C"; git checkout -q "$C"
cp "$ROOT/iso/SLPS_025.49" iso/
for v in 2.8.1 2.7.2; do ln -s "$ROOT/tools/gcc-$v" "tools/gcc-$v"; done
python3 tools/asm_pack.py unpack
make -j4 > build.log 2>&1 || true
grep "^OK:" build.log || { grep -v "^python3\|^mips" build.log | head -20; exit 1; }
