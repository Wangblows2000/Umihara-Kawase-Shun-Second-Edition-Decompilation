#!/usr/bin/env python3
"""Makes a bootable Dreamcast disc image (DiscJuggler .cdi), to burn on a CD-R or for an emulator.

mkcdi.py BOOT.BIN DATADIR OUT.cdi [options]

BOOT.BIN is the program as a plain binary (objcopy -O binary), DATADIR the "cd" directory of extract.py. The same files
and options always give the same image, byte for byte.

The disc has two sessions like a MIL-CD: 4 seconds of silence, then the data track at sector 11702 with the ISO 9660
file system. The boot sectors (IP.BIN) come from the template of KallistiOS, utils/makeip/rsrc/templates/ip.tmpl, found
with KOS_BASE or --ip-template. The Dreamcast unscrambles the program of a CD while it loads it, so the file on the
disc is scrambled."""
import argparse
import operator
import os
import re
import struct
import sys

BOOT_NAME = "1ST_READ.BIN"
IP_SIZE = 16 * 2048
MAX_BOOT_SIZE = 0x8D000000 - 0x8C010000  # from the load address to the end of the memory

AUDIO_SECTORS = 302   # shortest track (4 seconds), with the 2 sectors behind it
PREGAP = 150
POSTGAP = 2
SESSION_GAP = 11400   # lead-out of session 1, lead-in and pregap of session 2
DATA_START = AUDIO_SECTORS + SESSION_GAP
MIN_DATA_SECTORS = 300
END_PADDING = 150     # drives read ahead beyond the last file

# Order on the disc: that in which the game loads the files from the start on (then dreamcast/src/system/disc_cache.c),
# so the drive seeks little. The streams of the game come last: they are the biggest part and need one seek only. Files
# that are not in the list come between the two groups.
SMALL_FILES = (
    "WARM.DAT", "HD.IDX", "U3PLY.BIN", "U3MAP.BIN", "U3TEKI.BIN", "XING119.STR", "U3FONT.BIN", "U3SE.BIN", "U3TITL.BIN",
    "U3TRAP.BIN", "BGS.BIN", "BG0.BIN", "BGP0.TIM", "BG1.BIN", "BGP1.TIM", "BG2.BIN", "BGP2.TIM",
    "BG3.BIN", "BGP3.TIM", "MUSIC/UMIS_01.VQ", "MUSIC/UMIS_01.VB", "MUSIC/UMIS_02.VQ", "MUSIC/UMIS_02.VB",
    "MUSIC/UMIS_03.VQ", "MUSIC/UMIS_03.VB", "MUSIC/UMIS_04.VQ", "MUSIC/UMIS_04.VB", "U3GMOV.BIN", "RENSYUU.BIN",
    "REG.BIN")
STREAMS = ("XA/TRACK0.XA", "XA/TRACK4.XA", "TV.STR")


# ---------------------------------------------------------------- boot program and boot sectors

def scramble(data):
    """The order in which the Dreamcast loads the 32-byte slices of a program from a CD."""
    seed = len(data) & 0xFFFF
    out = []
    pos = 0
    chunk = 2048 * 1024
    while chunk >= 32:
        while len(data) - pos >= chunk:
            index = list(range(chunk // 32))
            for i in range(chunk // 32 - 1, -1, -1):
                seed = (seed * 2109 + 9273) & 0x7FFF
                x = (((seed + 0xC000) & 0xFFFF) * i) >> 16
                index[i], index[x] = index[x], index[i]
                start = pos + 32 * index[i]
                out.append(data[start:start + 32])
            pos += chunk
        chunk >>= 1
    out.append(data[pos:])
    return b"".join(out)


def crc16(data):
    crc = 0xFFFF
    for byte in data:
        crc ^= byte << 8
        for _ in range(8):
            crc = (crc << 1 ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xFFFF
    return crc


def make_ip(args):
    path = args.ip_template
    if not path:
        base = os.environ.get("KOS_BASE")
        if not base:
            sys.exit("no boot sectors: set KOS_BASE (KallistiOS) or give --ip-template")
        path = os.path.join(base, "utils/makeip/rsrc/templates/ip.tmpl")
    with open(path, "rb") as f:
        ip = bytearray(f.read())
    if len(ip) != IP_SIZE:
        sys.exit(f"{path}: {len(ip)} bytes, a boot sector template has {IP_SIZE}")

    def field(offset, size, text, name):
        data = text.encode("ascii", "replace")
        if len(data) > size:
            sys.exit(f"{name} is too long: at most {size} characters")
        ip[offset:offset + size] = data.ljust(size)

    field(0x00, 16, "SEGA SEGAKATANA", "hardware ID")
    field(0x10, 16, "SEGA ENTERPRISES", "maker ID")
    field(0x30, 8, "JUE", "region")
    field(0x38, 8, args.peripherals, "--peripherals")
    field(0x40, 10, args.product, "--product")
    field(0x4A, 6, args.version, "--version")
    field(0x50, 16, args.date, "--date")
    field(0x60, 16, BOOT_NAME, "boot file")
    field(0x70, 16, args.maker, "--maker")
    field(0x80, 128, args.title, "--title")
    field(0x20, 16, "%04X CD-ROM1/1" % crc16(ip[0x40:0x50]), "device info")
    return bytes(ip)


# ---------------------------------------------------------------- ISO 9660

def both16(value):
    return struct.pack("<H", value) + struct.pack(">H", value)


def both32(value):
    return struct.pack("<I", value) + struct.pack(">I", value)


def sector_count(size):
    return (size + 2047) // 2048


def pad_sector(data):
    return data + bytes(-len(data) % 2048)


class Directory:
    def __init__(self, name, parent):
        self.name = name
        self.parent = parent or self
        self.dirs = {}
        self.files = {}  # name: path in the file list
        self.sector = 0
        self.size = 0


def disc_order(files):
    """The boot program, small files, unknown files by size, streams."""
    def key(path):
        if path == BOOT_NAME:
            return (0, 0, path)
        if path in SMALL_FILES:
            return (1, SMALL_FILES.index(path), path)
        if path in STREAMS:
            return (3, STREAMS.index(path), path)
        return (2, files[path][0], path)
    return sorted(files, key=key)


def read_directory(datadir):
    """path on the disc: (size, path of the file)"""
    if not os.path.isdir(datadir):
        sys.exit(f"{datadir}: no such directory")
    files = {}
    for base, dirs, names in os.walk(datadir):
        dirs.sort()
        for name in names:
            source = os.path.join(base, name)
            path = os.path.relpath(source, datadir).replace(os.sep, "/").upper()
            for part in path.split("/"):
                if not re.fullmatch(r"[A-Z0-9_]{1,8}(\.[A-Z0-9_]{0,3})?", part):
                    sys.exit(f"{source}: the disc needs names like NAME.EXT with A-Z, 0-9 and _")
            with open(source, "rb") as f:
                if f.read(8) == b"PS-X EXE":
                    sys.exit(f"{source} is a PlayStation program; give the \"cd\" directory of extract.py")
            if path in files or path == BOOT_NAME:
                sys.exit(f"{source}: there are two files with this name")
            files[path] = (os.path.getsize(source), source)
    if not files:
        sys.exit(f"{datadir}: no files")
    return files


def record(name, sector, size, date, is_dir):
    length = 33 + len(name) + (len(name) + 1) % 2
    return (bytes((length, 0)) + both32(sector) + both32(size) + date + bytes((2 if is_dir else 0, 0, 0)) + both16(1) +
            bytes((len(name),)) + name).ljust(length, b"\0")


def make_iso(ip, boot, files, args):
    """Returns the first sectors (boot sectors to directories), the place of each file, and the length of the track."""
    date = bytes((int(args.date[:4]) - 1900, int(args.date[4:6]), int(args.date[6:]), 0, 0, 0, 0))
    files = dict(files)
    files[BOOT_NAME] = (len(boot), None)

    root = Directory(b"\0", None)
    for path in files:
        *parents, name = path.split("/")
        directory = root
        for part in parents:
            directory = directory.dirs.setdefault(part, Directory(part.encode(), directory))
        directory.files[name] = path
    dirs = [root]  # in the order of the path table: level by level
    for directory in dirs:
        dirs += [directory.dirs[name] for name in sorted(directory.dirs)]

    def contents(directory, sectors):
        entries = [record(b"\0", directory.sector, directory.size, date, True),
                   record(b"\1", directory.parent.sector, directory.parent.size, date, True)]
        for name in sorted(list(directory.dirs) + list(directory.files)):
            if name in directory.dirs:
                sub = directory.dirs[name]
                entries.append(record(sub.name, sub.sector, sub.size, date, True))
            else:
                path = directory.files[name]
                entries.append(record((name + ";1").encode(), sectors.get(path, 0), files[path][0], date, False))
        out = b""
        for entry in entries:
            if len(out) % 2048 + len(entry) > 2048:  # a record does not cross a sector
                out = pad_sector(out)
            out += entry
        return pad_sector(out)

    def path_table(order):
        table = b""
        for directory in dirs:
            table += struct.pack(order + "BBIH", len(directory.name), 0, directory.sector,
                                 dirs.index(directory.parent) + 1) + directory.name + bytes(len(directory.name) % 2)
        return table

    # places: 16 volume descriptor, 17 its end, path tables, directories, files
    table_size = len(path_table("<"))
    table_sectors = sector_count(table_size)
    sector = DATA_START + 18 + 2 * table_sectors
    for directory in dirs:
        directory.size = len(contents(directory, {}))
        directory.sector = sector
        sector += directory.size // 2048
    files_size = sum(sector_count(size) for size, _ in files.values()) + END_PADDING
    if args.fill:
        # the outer part of a disc is read faster: leave the place in front of the files empty
        end = args.fill * 60 * 75 - POSTGAP
        if sector + files_size > end:
            sys.exit(f"the files do not fit on a disc of {args.fill} minutes")
        sector = end - files_size
    sectors = {}
    for path in disc_order(files):
        sectors[path] = sector
        sector += sector_count(files[path][0])
    length = max(sector + END_PADDING - DATA_START, MIN_DATA_SECTORS)

    long_date = (args.date + "00000000").encode() + b"\0"
    no_date = b"0" * 16 + b"\0"
    volume = (b"\x01CD001\x01\0" + b" " * 32 + args.volume.encode().ljust(32) + bytes(8) + both32(length) + bytes(32) +
              both16(1) + both16(1) + both16(2048) + both32(table_size) +
              struct.pack("<II", DATA_START + 18, 0) + struct.pack(">II", DATA_START + 18 + table_sectors, 0) +
              record(b"\0", root.sector, root.size, date, True) + b" " * (128 * 4 + 37 * 3) +
              long_date + long_date + no_date + no_date + b"\x01\0")
    head = (ip + pad_sector(volume) + pad_sector(b"\xFFCD001\x01") + pad_sector(path_table("<")) +
            pad_sector(path_table(">")) + b"".join(contents(directory, sectors) for directory in dirs))
    return head, sectors, length


# ---------------------------------------------------------------- sectors (ECMA-130, CD-ROM XA mode 2)

def make_edc_table():
    table = []
    for i in range(256):
        for _ in range(8):
            i = i >> 1 ^ (0xD8018001 if i & 1 else 0)
        table.append(i)
    return table


EDC_TABLE = make_edc_table()


def edc(data):
    table = EDC_TABLE
    value = 0
    for byte in data:
        value = value >> 8 ^ table[(value ^ byte) & 0xFF]
    return struct.pack("<I", value)


# x * 2 in GF(2^8) and the table that divides by 3
DIVIDE_3 = bytearray(256)
for _i in range(256):
    DIVIDE_3[_i ^ (_i << 1 ^ (0x11D if _i & 0x80 else 0))] = _i


def parity(data, columns, rows):
    """Both parity rows of a Reed-Solomon code over the columns; all columns are done at once in long integers."""
    low = int.from_bytes(b"\x7F" * columns, "little")
    ones = int.from_bytes(b"\x01" * columns, "little")
    a = b = 0
    for row in range(rows):
        t = int.from_bytes(data[row * columns:(row + 1) * columns], "little")
        a ^= t
        b ^= t
        a = (a & low) << 1 ^ (a >> 7 & ones) * 0x1D
    a = (a & low) << 1 ^ (a >> 7 & ones) * 0x1D
    a = int.from_bytes((a ^ b).to_bytes(columns, "little").translate(DIVIDE_3), "little")
    return a.to_bytes(columns, "little") + (a ^ b).to_bytes(columns, "little")


# the Q code runs diagonally over data and P parity: 52 diagonals with 43 bytes
Q_ORDER = operator.itemgetter(*(((column >> 1) * 86 + (column & 1) + row * 88) % 2236
                                for row in range(43) for column in range(52)))

FORM1 = b"\0\0\x08\0" * 2
FORM2 = b"\0\0\x20\0" * 2


def data_sector(data):
    """Form 1, 2336 bytes: subheader, 2048 bytes, error detection and correction."""
    body = FORM1 + data
    body += edc(body)
    # the 4 bytes of the sector header count as 0
    body += parity(b"\0\0\0\0" + body, 86, 24)
    return body + parity(bytes(Q_ORDER(b"\0\0\0\0" + body)), 52, 43)


def gap_sector():
    body = FORM2 + bytes(2324)
    return body + edc(body)


# ---------------------------------------------------------------- DiscJuggler image

TRACK_MARK = bytes((0, 0, 1, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF))


def cdi_name(name):
    """Start of a track entry and of the disc entry. The numbers without a name here and below are always the same in
    images of DiscJuggler; their meaning is not known."""
    return (TRACK_MARK * 2 + bytes((0xAB, 0, 0x10, 2)) + bytes((len(name),)) + name + bytes(11) +
            struct.pack("<IIIII", 2, 0, 0x80000000, 80 * 60 * 75, 0x980000))


def cdi_track(name, session, start, length, audio):
    mode = 0 if audio else 2
    total = PREGAP + length
    return (cdi_name(name) +
            struct.pack("<HII6xIIIIII16x", 2, PREGAP, length, mode, 0, session, 0, start, total) +
            struct.pack("<IIBI", 2 if audio else 1, 0 if audio else 4, 0, total) +
            bytes(20) + b"\0" + b"\xFF" * 8 + struct.pack("<IIIII", 1, 0x80, 2, 0x10, 44100) + bytes(42) +
            b"\xFF" * 4 + bytes(12) + struct.pack("<B5xBBI", mode, 0, 0, start))


def cdi_descriptor(name, volume, length):
    """The part behind the sectors: sessions, tracks and disc."""
    session = struct.pack("<BHI", 0, 1, 0)
    out = b"\x02"
    out += session + cdi_track(name, 0, 0, AUDIO_SECTORS, True)
    out += session + cdi_track(name, 1, DATA_START, length + POSTGAP, False)
    out += struct.pack("<BHI", 0, 0, 0) + cdi_name(name)
    out += struct.pack("<IB", DATA_START + length + POSTGAP, 32) + volume.ljust(32)
    out += struct.pack("<BII13xIBII3xI", 0, 1, 1, 0, 0, 0, 0, 0x80000006)
    return out + struct.pack("<I", len(out) + 4)


def write_cdi(path, name, volume, head, boot, files, sectors, length):
    gap = gap_sector()
    zero = data_sector(bytes(2048))

    def write_data(out, data):
        for i in range(0, len(data), 2048):
            sector = data[i:i + 2048].ljust(2048, b"\0")
            out.write(data_sector(sector) if any(sector) else zero)

    with open(path, "wb") as out:
        out.write(bytes((PREGAP + AUDIO_SECTORS) * 2352))
        out.write(gap * PREGAP)
        write_data(out, head)
        sector = DATA_START + len(head) // 2048
        for file, start in sorted(sectors.items(), key=lambda item: item[1]):
            for _ in range(start - sector):
                out.write(zero)
            if file == BOOT_NAME:
                data = boot
            else:
                with open(files[file][1], "rb") as f:
                    data = f.read()
            write_data(out, data)
            sector = start + sector_count(len(data))
        for _ in range(DATA_START + length - sector):
            out.write(zero)
        out.write(gap * POSTGAP)
        out.write(cdi_descriptor(name, volume, length))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("boot", metavar="BOOT.BIN")
    parser.add_argument("datadir", metavar="DATADIR")
    parser.add_argument("out", metavar="OUT.cdi")
    parser.add_argument("--overlay", action="append", default=[], metavar="DIR",
                        help="directory whose files replace those of DATADIR or are added; can be given several times")
    parser.add_argument("--file", action="append", default=[], metavar="FILE",
                        help="one more file for the root of the disc; can be given several times")
    parser.add_argument("--title", default="UMIHARA KAWASE SHUN SECOND EDITION")
    parser.add_argument("--maker", default="HOMEBREW", help="name of the maker, at most 16 characters")
    parser.add_argument("--product", default="T-00000", help="product number, at most 10 characters")
    parser.add_argument("--version", default="V1.000")
    parser.add_argument("--date", default="20000101", help="YYYYMMDD, also the date of all files (default %(default)s)")
    parser.add_argument("--volume", default="UMIHARA", help="volume name, A-Z 0-9 _")
    parser.add_argument("--peripherals", default="0019810",
                        help="what the game supports (default %(default)s: VGA, memory card, buttons A B X Y Start)")
    parser.add_argument("--ip-template", help="boot sector template (default: from KOS_BASE)")
    parser.add_argument("--fill", type=int, choices=(74, 80), metavar="MINUTES",
                        help="put the files at the outer edge of a disc of 74 or 80 minutes, where the drive reads "
                             "faster; the image gets as big as the disc")
    args = parser.parse_args()

    if not re.fullmatch(r"(19|20)\d\d(0[1-9]|1[0-2])(0[1-9]|[12]\d|3[01])", args.date):
        sys.exit("--date needs YYYYMMDD")
    if not re.fullmatch(r"[A-Z0-9_]{1,32}", args.volume):
        sys.exit("--volume needs 1 to 32 characters of A-Z, 0-9 and _")

    ip = make_ip(args)
    with open(args.boot, "rb") as f:
        boot = f.read()
    if not boot or boot[:4] == b"\x7FELF":
        sys.exit(f"{args.boot}: not a plain binary; use objcopy -O binary")
    if len(boot) > MAX_BOOT_SIZE:
        sys.exit(f"{args.boot}: {len(boot)} bytes do not fit into the memory; objcopy took a section it should not")
    boot = scramble(boot)
    files = read_directory(args.datadir)
    for directory in args.overlay:
        files.update(read_directory(directory))
    for path in args.file:
        name = os.path.basename(path).upper()
        if not re.fullmatch(r"[A-Z0-9_]{1,8}(\.[A-Z0-9_]{0,3})?", name) or name == BOOT_NAME:
            sys.exit(f"{path}: the disc needs names like NAME.EXT with A-Z, 0-9 and _")
        files[name] = (os.path.getsize(path), path)
    head, sectors, length = make_iso(ip, boot, files, args)
    if DATA_START + length + POSTGAP > 80 * 60 * 75:
        sys.exit("the files do not fit on a CD")
    name = os.path.basename(args.out).encode("ascii", "replace")[-255:]
    write_cdi(args.out, name, args.volume.encode(), head, boot, files, sectors, length)
    print(f"{args.out}: {len(files) + 1} files, data track of {length} sectors")


if __name__ == "__main__":
    main()
