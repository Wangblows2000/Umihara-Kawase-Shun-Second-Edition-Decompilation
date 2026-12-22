#!/usr/bin/env python3
"""Makes a GDI image from a directory: mkgdi.py DIR OUT_DIR [--elf PROGRAM.elf] [--ip IP.BIN]

DIR is the content of the data track. --elf: the program goes to 1ST_READ.BIN (not scrambled, as on a GD-ROM).
Without --ip a boot sector is made with makeip of KallistiOS. Result: OUT_DIR/disc.gdi."""
import argparse
import os
import shutil
import subprocess
import tempfile

KOS = os.environ['KOS_BASE']
OBJCOPY = os.environ.get('OBJCOPY', 'sh-elf-objcopy')
START = 45000 # first sector of the high density area

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
p.add_argument('dir')
p.add_argument('out')
p.add_argument('--elf')
p.add_argument('--ip')
a = p.parse_args()
os.makedirs(a.out, exist_ok=True)
with tempfile.TemporaryDirectory() as tmp:
    graft = ['/=' + os.path.abspath(a.dir)]
    if a.elf:
        subprocess.run([OBJCOPY, '-R', '.stack', '-O', 'binary', a.elf, f'{tmp}/1ST_READ.BIN'], check=True)
        graft.append(f'/1ST_READ.BIN={tmp}/1ST_READ.BIN')
    ip = a.ip
    if not ip:
        ip = f'{tmp}/IP.BIN'
        tool = shutil.which('makeip') or f'{KOS}/utils/makeip/makeip'
        subprocess.run([tool, '-f', ip], check=True, stdout=subprocess.DEVNULL)
    subprocess.run(['genisoimage', '-quiet', '-C', f'0,{START}', '-V', 'DC', '-G', ip, '-J', '-r', '-l', '-graft-points',
                    '-o', f'{a.out}/track03.iso', *graft], check=True)
# the low density area: a small data track and a silent audio track
open(f'{a.out}/track01.iso', 'wb').write(bytes(2048 * 600))
open(f'{a.out}/track02.raw', 'wb').write(bytes(2352 * 600))
open(f'{a.out}/disc.gdi', 'w').write(f'3\n1 0 4 2048 track01.iso 0\n2 750 0 2352 track02.raw 0\n3 {START} 4 2048 track03.iso 0\n')
print(f'{a.out}/disc.gdi')
