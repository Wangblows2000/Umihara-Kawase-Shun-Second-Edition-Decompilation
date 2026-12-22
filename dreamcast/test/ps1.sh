#!/bin/sh
# PS1 original: ps1.sh [lrrun options]
here=$(dirname "$(readlink -f "$0")")
repo=${REPO:-$here/../..}
disc=${PS1_DISC:?set it to the .cue file of the PS1 disc}
: "${PS1_CORE:?set it to pcsx_rearmed_libretro.so}"
# the messages of the core are filtered out; the exit code is that of lrrun
{
    { "$here/lrrun" -y "$repo/symbol_addrs.txt" -F "$here/game.fields" -w gFlipEnabled==1 "$@" \
        "$PS1_CORE" "$disc" 2>&1; echo $? >&3; } |
        grep -v -e "^Regular mmap" -e "^Memory map is" -e "^Using 32-bit" -e "^Lightrec RAM" -e "BIOS set to" >&4
} 3>&1 4>&1 | {
    # the code is the only line that is just a number
    while IFS= read -r line; do
        case $line in
        [0-9]|[0-9][0-9]|[0-9][0-9][0-9]) code=$line;;
        *) printf '%s\n' "$line";;
        esac
    done
    exit "${code:-1}"
}
