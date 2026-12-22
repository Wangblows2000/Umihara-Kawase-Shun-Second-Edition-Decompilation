#!/usr/bin/env python3
"""Takes the sound tracks that the game plays out of its XA files.

xa_tracks.py DIR

DIR is the output directory of extract.py. An XA file of the PlayStation disc has up to 8 tracks, one sector of each in
turn; the drive leaves the other ones out. Here each track gets its own file, so the Dreamcast reads only a quarter as
much and has no gaps between the sectors. The sound itself is copied without a change.
    DIR/cd/XA/TRACK<n>.XA    written; n is the number for XaPlayTrack
    DIR/cd/CM.XA, U3MUS.XA   read and removed, they are not needed on the Dreamcast disc

A track file begins with 2048 bytes: "XATR", the length of the track in sectors of the original disc (75 for each
second, the time after which the game starts it again) and the number of sound groups, as 32 bit words, then zeros.
The sound groups follow: 128 bytes each, 4 bit ADPCM, stereo, 37800 Hz."""
import os
import struct
import sys

EXE = "SLPS_025.49"
EXE_BASE = 0x80010100 - 0x800
CHANNELS = 0x8006ABA4  # kXaChannels
LENGTHS = 0x8006ABB0   # kXaLengths
TRACKS = {0: "CM.XA", 4: "U3MUS.XA"}  # XA_GAME_OVER, XA_RANKING; the game does not play 1 to 3

SECTOR = 2336
SUBMODE_AUDIO = 0x04
CODING_STEREO_37800_4BIT = 0x01
GROUPS_SIZE = 18 * 128  # in each sector
HEADER_SIZE = 2048


def main():
    if len(sys.argv) != 2 or sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    root = sys.argv[1]
    with open(os.path.join(root, EXE), "rb") as f:
        exe = f.read()
    os.makedirs(os.path.join(root, "cd", "XA"), exist_ok=True)
    for track, name in TRACKS.items():
        channel = exe[CHANNELS - EXE_BASE + track * 2]
        length, = struct.unpack_from("<i", exe, LENGTHS - EXE_BASE + track * 4)
        groups = []
        with open(os.path.join(root, "cd", name), "rb") as f:
            while sector := f.read(SECTOR):
                if sector[1] != channel or not sector[2] & SUBMODE_AUDIO:
                    continue
                if sector[3] != CODING_STEREO_37800_4BIT:
                    sys.exit(f"{name}: unexpected sound format {sector[3]:#x} in track {track}")
                groups.append(sector[8:8 + GROUPS_SIZE])
        if not groups:
            sys.exit(f"{name}: no sound in channel {channel}")
        header = struct.pack("<4sII", b"XATR", length, len(groups) * GROUPS_SIZE // 128)
        with open(os.path.join(root, "cd", "XA", f"TRACK{track}.XA"), "wb") as f:
            f.write(header.ljust(HEADER_SIZE, b"\0") + b"".join(groups))
        print(f"track {track}: {len(groups) * 4 / 75:.1f} s")
    for name in set(TRACKS.values()):
        os.remove(os.path.join(root, "cd", name))


if __name__ == "__main__":
    main()
