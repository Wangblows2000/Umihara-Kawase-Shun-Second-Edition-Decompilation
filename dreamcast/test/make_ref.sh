#!/bin/sh
# Records all references of the PS1 original into $1 (default build/dc/ref), takes about 2 minutes.
here=$(dirname "$(readlink -f "$0")")
out=${1:-$here/../../build/dc/ref}
mkdir -p "$out"
run() { # name, script, further options
    name=$1; script=$2; shift 2
    echo "== $name"
    "$here/ps1.sh" -o "$out/$name" -s "$script" "$@" | grep -E "timeout|Segm|lrrun: [0-9]"
}
run demos "$here/scripts/demos.txt" -a sound
for s in new_game pause_menu practice replay_menu game_over exit_picture ending music0 music1 music2 music3; do
    run $s "$here/scripts/$s.txt"
done
run stages "$here/stages/stages.txt"
gzip -nf "$out"/*/*.trc
