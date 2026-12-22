#!/bin/sh
# Dreamcast: dc.sh PROGRAM.elf|DISC.gdi|DISC.cdi [lrrun options]
# With a disc image, ELF=program.elf gives the symbols. DC_DISC=image: disc in the drive when an .elf is started.
here=$(dirname "$(readlink -f "$0")")
content=$1; shift
case $content in
*.elf) elf=${ELF:-$content};;
*) elf=$ELF;;
esac
exec "$here/lrrun" ${elf:+-y "$elf"} ${elf:+-F "$here/game.fields" -w gFlipEnabled==1} ${DC_DISC:+-d "$DC_DISC"} "$@" \
    "${DC_CORE:?set it to flycast_libretro.so}" "$content"
