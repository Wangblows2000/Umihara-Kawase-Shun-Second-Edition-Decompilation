#!/usr/bin/env python3
"""Reads the files for the Dreamcast version from your own disc image of the PlayStation game.

extract.py IMAGE OUTDIR

IMAGE is the .cue of the disc, the .bin of its first track (MODE2/2352) or an .iso with 2048 bytes per sector.
    OUTDIR/SLPS_025.49   the executable; mkdata.py takes the data of the game from it
    OUTDIR/cd/...        the files for the Dreamcast disc (mkcdi.py)

Files with XA sound (.XA, .STR) get 2336 bytes per sector: subheader, data and error correction as on the disc, because
a sound sector has 2324 bytes of data. An .iso does not hold these bytes; such files are left out then, with a
warning. All other files are plain copies."""
import argparse
import hashlib
import os
import re
import struct
import sys

EXE = "SLPS_025.49"
EXE_SHA1 = "c963181767813564e494bc3423de3b65ef6194e1"
SYNC = b"\0" + b"\xFF" * 10 + b"\0"
# on the disc, but never opened by the game: the start file of the PlayStation and the sound track
UNUSED = ("SYSTEM.CNF", "DUMMY.DA")
STREAM_SECTOR = 2336
SUBMODE_AUDIO = 0x04
SUBMODE_FORM2 = 0x20
XA_ATTR_FORM2 = 0x1000
XA_ATTR_INTERLEAVED = 0x2000


class Image:
    """Sectors of the disc image."""

    def __init__(self, path):
        if path.lower().endswith(".cue"):
            path = first_track(path)
        self.file = open(path, "rb")
        start = self.file.read(16)
        self.raw = start[:12] == SYNC
        if self.raw and start[15] != 2:
            sys.exit(f"{path}: the first track is not MODE2/2352")
        self.sector_size = 2352 if self.raw else 2048
        self.sector_count = os.path.getsize(path) // self.sector_size
        if self.data(16, 1)[:6] != b"\x01CD001":
            sys.exit(f"{path}: no ISO 9660 file system; the tool needs the first track of the disc")

    def read(self, sector, count):
        if sector + count > self.sector_count:
            sys.exit(f"the image ends before sector {sector + count}: it is not complete")
        self.file.seek(sector * self.sector_size)
        return self.file.read(count * self.sector_size)

    def data(self, sector, count):
        """2048 bytes per sector."""
        raw = self.read(sector, count)
        if not self.raw:
            return raw
        return b"".join(raw[i + 24:i + 24 + 2048] for i in range(0, len(raw), 2352))

    def stream(self, sector, count):
        """2336 bytes per sector, from the subheader on."""
        raw = self.read(sector, count)
        return b"".join(raw[i + 16:i + 2352] for i in range(0, len(raw), 2352))

    def is_stream(self, sector, count, attributes):
        if not self.raw:
            return bool(attributes & (XA_ATTR_FORM2 | XA_ATTR_INTERLEAVED))
        raw = self.read(sector, count)
        return any(submode & (SUBMODE_AUDIO | SUBMODE_FORM2) for submode in raw[18::2352])


def first_track(cue):
    with open(cue, encoding="utf-8", errors="surrogateescape") as f:
        m = re.search(r'^\s*FILE\s+(?:"([^"]+)"|(\S+))', f.read(), re.M | re.I)
    if not m:
        sys.exit(f"{cue}: no FILE line")
    return os.path.join(os.path.dirname(cue), m.group(1) or m.group(2))


def list_files(image, sector, size, prefix=""):
    """(path, first sector, size in bytes, XA attributes) of all files below a directory."""
    data = image.data(sector, (size + 2047) // 2048)
    pos = 0
    while pos < size:
        length = data[pos]
        if length == 0:  # the records do not cross a sector; the rest of this one is empty
            pos = (pos // 2048 + 1) * 2048
            continue
        record = data[pos:pos + length]
        pos += length
        start, = struct.unpack_from("<I", record, 2)
        file_size, = struct.unpack_from("<I", record, 10)
        name_length = record[32]
        name = record[33:33 + name_length]
        if name in (b"\0", b"\1"):
            continue
        name = name.decode("ascii").split(";")[0].upper()
        if not re.fullmatch(r"[A-Z0-9_]+(\.[A-Z0-9_]*)?", name):
            sys.exit(f"unexpected file name on the disc: {name!r}")
        if record[25] & 2:
            yield from list_files(image, start, file_size, prefix + name + "/")
            continue
        # CD-ROM XA: 14 bytes behind the name, "XA" at the 6th
        extra = record[33 + name_length + (name_length + 1) % 2:]
        attributes = struct.unpack_from(">H", extra, 4)[0] if extra[6:8] == b"XA" else 0
        yield prefix + name, start, file_size, attributes


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("image", metavar="IMAGE")
    parser.add_argument("outdir", metavar="OUTDIR")
    args = parser.parse_args()

    image = Image(args.image)
    root = image.data(16, 1)[156:190]
    files = {}
    for path, start, size, attributes in list_files(image, *struct.unpack("<I4xI", root[2:14])):
        files[path] = (start, size, attributes)

    if EXE not in files:
        sys.exit(f"{EXE} is not on this disc: the tool needs Umihara Kawase Shun - Second Edition (Japan)")
    start, size, _ = files.pop(EXE)
    exe = image.data(start, (size + 2047) // 2048)[:size]
    sha1 = hashlib.sha1(exe).hexdigest()
    if sha1 != EXE_SHA1:
        sys.exit(f"{EXE} is not the one of the original disc (SHA-1 {sha1}, expected {EXE_SHA1}):\n"
                 "another version of the game, a patched image or a bad copy")
    write(os.path.join(args.outdir, EXE), exe)

    missing = []
    count = 0
    for path, (start, size, attributes) in files.items():
        if path in UNUSED:
            continue
        sectors = (size + 2047) // 2048
        if not image.is_stream(start, sectors, attributes):
            data = image.data(start, sectors)[:size]
        elif image.raw:
            data = image.stream(start, sectors)
        else:
            missing.append(path)
            continue
        write(os.path.join(args.outdir, "cd", path), data)
        count += 1
    print(f"{EXE} and {count} files written to {args.outdir}")
    if missing:
        sys.exit(f"MISSING: {', '.join(missing)}\nThis image has 2048 bytes per sector and does not hold the XA sound "
                 "of these files.\nThe game needs them: use a .bin/.cue image (MODE2/2352).")


if __name__ == "__main__":
    main()
