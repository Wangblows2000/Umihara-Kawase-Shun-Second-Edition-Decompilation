#!/bin/sh
# Build the matching compilers from the pristine GNU releases:
#   GCC 2.8.1   cc1 -> tools/gcc-2.8.1/cc1  (game code, cc1psx 2.8.1 equivalent)
#   GCC 2.7.2.3 cc1 -> tools/gcc-2.7.2/cc1  (PsyQ library code, see docs/LIBS.md)
#   sh tools/build_gcc.sh [2.8.1|2.7.2]     (default: both)
#   sh tools/build_gcc.sh dbg               diagnostic 2.8.1 cc1 with the
#       tools/gccdbg_patch.py fprintfs -> build/gcc/bdbg/cc1 (for
#       tools/gccdbg.py; tools/gcc-2.8.1/cc1 is not touched)
#   sh tools/build_gcc.sh dbg272            the same for the library cc1
#       (2.7.2.3 + tools/patches) -> build/gcc/bdbg272/cc1
#       (tools/gcc-2.7.2/cc1 is not touched)
#
# Requirements: gcc with 32-bit support (gcc-multilib), make, curl, python3.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
WORK=${GCC_WORK:-$ROOT/build/gcc}

build() {
    VER=$1 SRCVER=$2 MD5=$3
    mkdir -p "$WORK"
    cd "$WORK"
    [ -f gcc-$SRCVER.tar.gz ] || curl -fL --retry 5 --retry-all-errors -O https://ftp.gnu.org/gnu/gcc/gcc-$SRCVER.tar.gz
    if [ -n "$DBG" ]; then
        # separate tree, so the stock build's sources are left alone
        mkdir -p dbg && cp gcc-$SRCVER.tar.gz dbg/ && cd dbg
    fi
    echo "$MD5  gcc-$SRCVER.tar.gz" | md5sum -c -
    rm -rf gcc-$SRCVER b$VER
    tar xzf gcc-$SRCVER.tar.gz
    # Modern host compilers reject lvalue casts used by obstack.h
    python3 "$ROOT/tools/patch_obstack.py" gcc-$SRCVER/obstack.h
    # Codegen patches reproducing the SN cc1psx behaviour (tools/patches/)
    for p in "$ROOT"/tools/patches/gcc-$SRCVER-*.patch; do
        [ -f "$p" ] && patch -s -d gcc-$SRCVER -p1 < "$p"
    done
    [ -n "$DBG" ] && python3 "$ROOT/tools/gccdbg_patch.py" gcc-$SRCVER
    mkdir b$VER
    cd b$VER
    ../gcc-$SRCVER/configure --target=mipsel-unknown-ecoff \
        --host=i386-pc-linux --build=i386-pc-linux > configure.log 2>&1
    make cc1 CC="gcc -m32" \
        CFLAGS="-std=gnu89 -O1 -w -fcommon -Dbool=char -fno-strict-aliasing" > make.log 2>&1
    if [ -n "$DBG" ]; then
        mkdir -p "$WORK/$DBG"
        cp cc1 "$WORK/$DBG/cc1"
        echo "built $WORK/$DBG/cc1"
        return
    fi
    rm -rf "$ROOT/tools/gcc-$VER"
    mkdir -p "$ROOT/tools/gcc-$VER"
    cp cc1 "$ROOT/tools/gcc-$VER/cc1"
    echo "built $ROOT/tools/gcc-$VER/cc1"
}

case "${1:-all}" in
    2.8.1) build 2.8.1 2.8.1 311829e9c36080fb54b0145285746a9e ;;
    2.7.2) build 2.7.2 2.7.2.3 9f75fc7a5f13b691aabe8c1b775a4604 ;;
    dbg)   DBG=bdbg build 2.8.1 2.8.1 311829e9c36080fb54b0145285746a9e ;;
    dbg272) DBG=bdbg272 build 2.7.2 2.7.2.3 9f75fc7a5f13b691aabe8c1b775a4604 ;;
    all)  build 2.8.1 2.8.1 311829e9c36080fb54b0145285746a9e
           build 2.7.2 2.7.2.3 9f75fc7a5f13b691aabe8c1b775a4604 ;;
    *)     echo "usage: $0 [2.8.1|2.7.2|dbg|dbg272]"; exit 1 ;;
esac
