#!/bin/sh
# Build the matching compiler: GCC 2.8.1 cc1 for mipsel (PsyQ cc1psx 2.8.1
# equivalent) from the pristine GNU release. Output: tools/gcc-2.8.1/cc1
#
# Requirements: gcc with 32-bit support (gcc-multilib), make, curl, python3.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=${GCC_WORK:-$ROOT/build/gcc}
VER=2.8.1
mkdir -p "$WORK"
cd "$WORK"
[ -f gcc-$VER.tar.gz ] || curl -fLO https://ftp.gnu.org/gnu/gcc/gcc-$VER.tar.gz
echo "311829e9c36080fb54b0145285746a9e  gcc-$VER.tar.gz" | md5sum -c -
rm -rf gcc-$VER b
tar xzf gcc-$VER.tar.gz
# Modern host compilers reject lvalue casts used by obstack.h
python3 "$ROOT/tools/patch_obstack.py" gcc-$VER/obstack.h
mkdir b
cd b
../gcc-$VER/configure --target=mipsel-unknown-ecoff \
    --host=i386-pc-linux --build=i386-pc-linux > configure.log 2>&1
make cc1 CC="gcc -m32" \
    CFLAGS="-std=gnu89 -O1 -w -fcommon -Dbool=char -fno-strict-aliasing" > make.log 2>&1
mkdir -p "$ROOT/tools"
rm -rf "$ROOT/tools/gcc-$VER"
mkdir -p "$ROOT/tools/gcc-$VER"
cp cc1 "$ROOT/tools/gcc-$VER/cc1"
echo "built $ROOT/tools/gcc-$VER/cc1"
