#!/usr/bin/env python3
"""Makes the pictures of the game in double resolution: HD.IDX and HD.DAT.

enhance.py FILES OUTDIR --tool HDTOOL [options]

FILES is the output of extract.py (program and "cd" directory), HDTOOL the compiled hdtool.c. The originals are not
changed. A picture in double resolution has the color depth and the palettes of the original, so the game can go on
changing palettes and blending. It is found by the content of the original at the moment of its upload to the texture
memory.

enhance_list.txt names the method for each picture. Pictures are enlarged as a whole and cut into uploads afterwards.
The results are kept in OUTDIR/cache by their content; the same input gives the same files, byte for byte.

HD.IDX, little endian: "UKHD", version 1, number of groups, number of entries (32 bits each); for each group sector in
HD.DAT, packed size, size, flags (1: stays in memory); for each entry two hashes of the original, its width in 16-bit
words and height, group, 0 (16 bits each), offset in the group. The entries are sorted by the hashes. HD.DAT: each
group starts at a sector and is an LZ4 block, or not packed if both sizes are equal.
The data of an entry has 2 * height rows of 2 * width words."""
import argparse
import concurrent.futures
import fnmatch
import hashlib
import os
import struct
import subprocess
import sys
import zlib

import hdpictures
from hdpictures import MARGIN, pack_texels, unpack_texels

HERE = os.path.dirname(os.path.abspath(__file__))
MODEL = os.path.join(HERE, "waifu2x", "scale2x_art.bin")
LIST = os.path.join(HERE, "enhance_list.txt")
METHODS = ("waifu2x", "edges", "original")
GROUP_MAX = 1500000
GROUP_KEEP = 1
SECTOR = 2048


def unit_key(data, w, h):
    """The two hashes of an upload."""
    start = w << 16 | h
    h1 = 0x811C9DC5 ^ start
    h2 = (0x9E3779B9 + start) & 0xFFFFFFFF
    data = data.ljust((len(data) + 3) // 4 * 4, b"\0")
    for word in struct.unpack(f"<{len(data) // 4}I", data):
        h1 = (h1 ^ word) * 0x01000193 & 0xFFFFFFFF
        h1 ^= h1 >> 15
        h2 = ((h2 << 5 | h2 >> 27) + word) * 0x85EBCA6B & 0xFFFFFFFF
    return h1, h2


def read_list():
    rules = []
    with open(LIST, encoding="ascii") as f:
        for number, line in enumerate(f, 1):
            fields = line.split("#")[0].split(None, 2)
            if fields:
                if len(fields) < 2 or fields[1] not in METHODS:
                    sys.exit(f"{LIST}:{number}: a name, one of {', '.join(METHODS)} and the reason are needed")
                rules.append(fields[:2])
    return rules


def method_of(rules, name):
    for pattern, method in rules:
        if fnmatch.fnmatchcase(name, pattern):
            return method
    sys.exit(f"{LIST}: no line for {name}")


def read_overrides(directories):
    """Finished pictures: (w, h, original): (name, data in double resolution, mask or None)."""
    overrides = {}
    for directory in directories:
        for name in sorted(os.listdir(directory)) if os.path.isdir(directory) else ():
            if not name.endswith(".hdr"):
                continue
            with open(os.path.join(directory, name), "rb") as f:
                head, _, data = f.read().partition(b"\n")
            w, h = (int(value) for value in head.split())
            size = w * h * 2
            if len(data) != size * 5:
                sys.exit(f"{name}: {len(data)} bytes, {w} x {h} words need {size * 5}")
            mask = None
            if os.path.exists(os.path.join(directory, name[:-4] + ".msk")):
                with open(os.path.join(directory, name[:-4] + ".msk"), "rb") as f:
                    mask = f.read()
            overrides[w, h, data[:size]] = (name, data[size:], mask)
    return overrides


def merge(override, enlarged, depth):
    """The finished picture; where its mask is 0, it is only doubled and the enlarged picture is better."""
    name, data, mask = override
    if mask is None or enlarged is None:
        return data
    texels = unpack_texels(data, depth)
    if len(mask) != len(texels):
        sys.exit(f"{name}: the mask has {len(mask)} bytes, not one for each of the {len(texels)} texels")
    return pack_texels([new if is_new else old for new, old, is_new
                        in zip(texels, unpack_texels(enlarged, depth), mask)], depth)


class Tool:
    """Runs hdtool; keeps the enlarged pictures."""

    def __init__(self, path, cache):
        self.path = path
        self.cache = cache
        self.versions = {}
        with open(os.path.join(HERE, "hdtool.c"), "rb") as f:
            source = f.read()
        with open(MODEL, "rb") as f:
            self.versions["waifu2x"] = hashlib.sha256(source + f.read()).digest()
        self.versions["edges"] = hashlib.sha256(source).digest()

    def run(self, arguments, data):
        result = subprocess.run([self.path] + arguments, input=data, stdout=subprocess.PIPE)
        if result.returncode:
            sys.exit(f"{self.path} {arguments[0]} failed")
        return result.stdout

    def enlarge(self, method, width, height, palette, allowed, texels):
        """Returns the texels (16 bits each) of the picture with 2 * width x 2 * height."""
        job = struct.pack(f"<3I{len(palette) * 2}H", width, height, len(palette), *palette,
                          *(index in allowed for index in range(len(palette))))
        job += struct.pack(f"<{len(texels)}H", *texels)
        size = width * height * 8
        path = os.path.join(self.cache, hashlib.sha256(method.encode() + self.versions[method] + job).hexdigest()[:40])
        if os.path.exists(path):
            with open(path, "rb") as f:
                result = zlib.decompress(f.read())
        else:
            result = self.run([method] + ([MODEL] if method == "waifu2x" else []), job)
            with open(path + ".new", "wb") as f:
                f.write(zlib.compress(result, 1))
            os.replace(path + ".new", path)
        if len(result) != size:
            sys.exit(f"{path}: wrong size")
        return result


def with_margin(picture):
    """The texels with those around them: the other side if the picture repeats, else its border again."""
    width, height, texels = picture.width, picture.height, picture.texels
    if picture.around:
        return [texels[y * width + x] for x, y in (
            picture.around(column, row) for row in range(-MARGIN, height + MARGIN)
            for column in range(-MARGIN, width + MARGIN))]
    rows = []
    for y in range(height):
        row = texels[y * width:(y + 1) * width]
        rows.append(row[:1] * MARGIN + row + row[-1:] * MARGIN)
    rows = rows[:1] * MARGIN + rows + rows[-1:] * MARGIN
    return [texel for row in rows for texel in row]


def enlarge(tool, picture, method, allowed):
    """Returns the data of the whole picture in double resolution."""
    if picture.cells:
        return enlarge_cells(tool, picture, method, allowed)
    outer_width = picture.width + 2 * MARGIN
    result = tool.enlarge(method, outer_width, picture.height + 2 * MARGIN, picture.palette, allowed,
                          with_margin(picture))
    result = struct.unpack(f"<{len(result) // 2}H", result)
    width = picture.width * 2
    texels = []
    for y in range(2 * MARGIN, 2 * (MARGIN + picture.height)):
        start = y * outer_width * 2 + 2 * MARGIN
        texels += result[start:start + width]
    for x, y, w, h in picture.keep:
        for row in range(min(h, picture.height - y) * 2):
            for column in range(min(w, picture.width - x) * 2):
                place = (y * 2 + row) * width + x * 2 + column
                original = picture.texels[(y + row // 2) * picture.width + x + column // 2]
                if max(original, texels[place]) >= hdpictures.BELT_COLOR:
                    texels[place] = original
    return pack_texels(texels, picture.depth)


def enlarge_cells(tool, picture, method, allowed):
    """The same for a picture of independent parts: they are enlarged one below the other with empty margins."""
    outer = max(cell[2] for cell in picture.cells) + 2 * MARGIN
    column = []
    for left, top, w, h, is_open in picture.cells:
        for y in range(-MARGIN, h + MARGIN):
            for x in range(-MARGIN, outer - MARGIN):
                inside = picture.texels[(top + min(max(y, 0), h - 1)) * picture.width + left + min(max(x, 0), w - 1)]
                column.append(inside if is_open or (0 <= x < w and 0 <= y < h) else 0)
    result = tool.enlarge(method, outer, len(column) // outer, picture.palette, allowed, column)
    result = struct.unpack(f"<{len(result) // 2}H", result)
    texels = []  # each texel as 2x2, for what is outside of the cells
    for y in range(picture.height * 2):
        line = picture.texels[y // 2 * picture.width:(y // 2 + 1) * picture.width]
        texels += [texel for texel in line for _ in range(2)]
    row = 0
    for left, top, w, h, _ in picture.cells:
        for y in range(h * 2):
            place = (top * 2 + y) * picture.width * 2 + left * 2
            start = (row + 2 * MARGIN + y) * outer * 2 + 2 * MARGIN
            texels[place:place + w * 2] = result[start:start + w * 2]
        row += (h + 2 * MARGIN) * 2
    return pack_texels(texels, picture.depth)


def cut(data, words, unit):
    """The part (x, y, w, h) of a picture in double resolution; words: width of the original."""
    x, y, w, h = unit
    row = words * 4
    return b"".join(data[line * row + x * 4:line * row + (x + w) * 4] for line in range(y * 2, (y + h) * 2))


def make_pictures(disc, tool, rules, overrides, jobs):
    """Returns the pictures; .enhanced is the data in double resolution or None."""
    pictures = hdpictures.all_pictures(disc)
    allowed = {}  # colors that the pictures with the same palette use
    for picture in pictures:
        allowed.setdefault(picture.shared, set()).update(picture.texels)
    used = set()

    def make(picture):
        picture.method = method_of(rules, picture.name)
        enlarged = None
        if picture.method != "original":
            enlarged = enlarge(tool, picture, picture.method, allowed[picture.shared])
        override = overrides.get((picture.words, picture.height, picture.data))
        if override:
            picture.method += " + " + override[0]
            used.add(override[0])
            return merge(override, enlarged, picture.depth)
        return enlarged

    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        # the largest ones first, so that the threads end at about the same time
        order = sorted(pictures, key=lambda picture: -len(picture.data))
        for picture, data in zip(order, pool.map(make, order)):
            picture.enhanced = data
    return pictures, used


def collect_units(pictures, overrides, used):
    """Returns {(hashes, w, h): (name, data)} for each upload and the groups of keys."""
    units = {}
    users = {}  # groups that need the upload, in the order of the pictures
    for picture in pictures:
        for unit in picture.units:
            _, _, w, h = unit
            source = picture.unit_data(unit)
            override = overrides.get((w, h, source)) if len(picture.units) > 1 else None
            if override:
                used.add(override[0])
                enlarged = cut(picture.enhanced, picture.words, unit) if picture.enhanced else None
                data = merge(override, enlarged, picture.depth)
            elif picture.enhanced:
                data = cut(picture.enhanced, picture.words, unit)
            else:
                continue
            key = unit_key(source, w, h) + (w, h)
            if key not in units:
                units[key] = (source, data)
            elif units[key][0] != source:
                sys.exit(f"{picture.name}: another picture has the same hashes")
            groups = users.setdefault(key, [])
            if picture.group not in groups:
                groups.append(picture.group)
    # An upload that several files have in common gets a group of its own: only this one must be loaded.
    groups = {}
    for key, names in users.items():
        groups.setdefault("+".join(names), []).append(key)
    return units, groups


def write_files(outdir, tool, units, groups, jobs):
    """Packs the groups; returns lines for the report."""
    parts = []  # name, keys, size
    for name, keys in groups.items():
        size = GROUP_MAX + 1
        number = 0
        for key in keys:
            length = len(units[key][1])
            if size + length > GROUP_MAX:
                number += 1
                parts.append((name if number == 1 else f"{name}/{number}", []))
                size = 0
            parts[-1][1].append(key)
            size += (length + 3) // 4 * 4
    blocks = []
    entries = []
    for group, (name, keys) in enumerate(parts):
        block = bytearray()
        for key in keys:
            h1, h2, w, h = key
            entries.append((h1, h2, w, h, group, 0, len(block)))
            block += units[key][1]
            block += bytes(-len(block) % 4)
        blocks.append(bytes(block))
    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        packed = list(pool.map(lambda block: tool.run(["lz4"], block), blocks))
    entries.sort()
    index = struct.pack("<4s3I", b"UKHD", 1, len(parts), len(entries))
    report = []
    sector = 0
    with open(os.path.join(outdir, "HD.DAT.new"), "wb") as f:
        for (name, keys), block, data in zip(parts, blocks, packed):
            if len(data) >= len(block):
                data = block
            index += struct.pack("<4I", sector, len(data), len(block), GROUP_KEEP if name == "U3PLY" else 0)
            f.write(data + bytes(-len(data) % SECTOR))
            sector += (len(data) + SECTOR - 1) // SECTOR
            report.append(f"{name:<24}{len(keys):6}{len(block):10}{len(data):10}")
    index += b"".join(struct.pack("<IIHHHHI", *entry) for entry in entries)
    with open(os.path.join(outdir, "HD.IDX.new"), "wb") as f:
        f.write(index)
    for name in ("HD.DAT", "HD.IDX"):
        os.replace(os.path.join(outdir, name + ".new"), os.path.join(outdir, name))
    largest = max(map(len, blocks))
    report.append(f"{len(entries)} uploads in {len(parts)} groups, {sum(map(len, blocks))} bytes, packed "
                  f"{sector * SECTOR}, largest group {largest}")
    return report


# ---------------------------------------------------------------- check

def lz4_unpack(data, size):
    out = bytearray()
    pos = 0

    def length(value):
        nonlocal pos
        if value == 15:
            while True:
                value += data[pos]
                pos += 1
                if data[pos - 1] != 255:
                    break
        return value

    while True:
        token = data[pos]
        pos += 1
        count = length(token >> 4)
        out += data[pos:pos + count]
        pos += count
        if pos >= len(data):
            break
        distance = data[pos] | data[pos + 1] << 8
        pos += 2
        count = length(token & 15) + 4
        start = len(out) - distance
        if distance == 0 or start < 0:
            raise ValueError("bad distance")
        if distance >= count:
            out += out[start:start + count]
        else:
            piece = bytes(out[start:])
            out += (piece * (count // distance + 1))[:count]
    if len(out) != size:
        raise ValueError("wrong size")
    return bytes(out)


def check_files(outdir, pictures):
    """Reads the two files as the game does and looks for the upload of every picture. Returns the number found."""
    with open(os.path.join(outdir, "HD.IDX"), "rb") as f:
        index = f.read()
    with open(os.path.join(outdir, "HD.DAT"), "rb") as f:
        blocks = f.read()
    magic, version, group_count, entry_count = struct.unpack_from("<4s3I", index)
    if magic != b"UKHD" or version != 1 or len(index) != 16 + 16 * group_count + 20 * entry_count:
        sys.exit("HD.IDX: bad header")
    groups = []
    for i in range(group_count):
        sector, packed, size, _ = struct.unpack_from("<4I", index, 16 + 16 * i)
        if size > GROUP_MAX or packed > size:
            sys.exit(f"HD.IDX: group {i} is too large")
        block = blocks[sector * SECTOR:sector * SECTOR + packed]
        groups.append(block if packed == size else lz4_unpack(block, size))
    entries = {}
    last = (-1, -1)
    for i in range(entry_count):
        h1, h2, w, h, group, zero, offset = struct.unpack_from("<IIHHHHI", index, 16 + 16 * group_count + 20 * i)
        if (h1, h2) < last or offset % 4 or offset + w * h * 8 > len(groups[group]) or zero:
            sys.exit(f"HD.IDX: entry {i} is wrong")
        last = (h1, h2)
        entries[h1, h2, w, h] = groups[group][offset:offset + w * h * 8]
    found = different = 0
    for picture in pictures:
        for unit in picture.units:
            _, _, w, h = unit
            data = entries.get(unit_key(picture.unit_data(unit), w, h) + (w, h))
            if data is None:
                if picture.enhanced:
                    sys.exit(f"{picture.name}: {unit} is missing")
                continue
            found += 1
            # equal uploads of different pictures get the data of the first one
            different += not picture.enhanced or data != cut(picture.enhanced, picture.words, unit)
    return found, different


# ---------------------------------------------------------------- sheets to look at

SHEET_WIDTH = 1280
SHEET_HEIGHT = 1600
SHEET_COLOR = (72, 72, 72)
SHEET_HOLES = (b"\xA0\x30\xA0", b"\xC0\x40\xC0")
SHEET_GAP = 6


def picture_rows(picture, data, scale):
    """Rows of RGB bytes; transparent texels show a pattern."""
    texels = unpack_texels(data, picture.depth)
    width = picture.width * 2 // scale
    colors = {}
    for texel in set(texels):
        color = picture.palette[texel] if picture.palette else texel
        colors[texel] = bytes((color >> shift & 31) * 255 // 31 for shift in (0, 5, 10)) if color else None
    rows = []
    for y in range(len(texels) // width):
        row = b"".join((colors[texel] or SHEET_HOLES[(x * scale // 8 ^ y * scale // 8) & 1]) * scale
                       for x, texel in enumerate(texels[y * width:(y + 1) * width]))
        rows += [row] * scale
    return rows


def write_png(path, width, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1A\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, len(rows), 8, 2, 0, 0, 0)) +
                chunk(b"IDAT", zlib.compress(b"".join(b"\0" + row for row in rows), 6)) + chunk(b"IEND", b""))


def write_sheets(directory, pictures):
    """The original (each texel 2x2) beside the picture in double resolution, in the order of the report."""
    os.makedirs(directory, exist_ok=True)
    sheets = {}
    for picture in pictures:
        if picture.enhanced:
            sheets.setdefault(picture.name.split("_")[0], []).append(picture)
    for name, members in sheets.items():
        shelves = []  # [height, [(x, rows, width)]]
        x = SHEET_WIDTH
        for picture in members:
            width = picture.width * 2
            pair = [picture_rows(picture, picture.data, 2), picture_rows(picture, picture.enhanced, 1)]
            if 2 * width + SHEET_GAP > SHEET_WIDTH:  # one below the other
                shelves.append([len(pair[0]), [(0, pair[0], width)]])
                shelves.append([len(pair[1]), [(0, pair[1], width)]])
                x = SHEET_WIDTH
                continue
            if x + 2 * width + SHEET_GAP > SHEET_WIDTH:
                shelves.append([0, []])
                x = 0
            for rows in pair:
                shelves[-1][1].append((x, rows, width))
                x += width + 2
            shelves[-1][0] = max(shelves[-1][0], len(pair[0]))
            x += SHEET_GAP
        pages = [[]]
        sheet_width = max([SHEET_WIDTH] + [width for _, shelf in shelves for _, _, width in shelf])
        for height, shelf in shelves:
            if pages[-1] and len(pages[-1]) + height > SHEET_HEIGHT:
                pages.append([])
            for y in range(height):
                line = bytearray(bytes(SHEET_COLOR) * sheet_width)
                for x, rows, width in shelf:
                    if y < len(rows):
                        line[x * 3:(x + width) * 3] = rows[y]
                pages[-1].append(bytes(line))
            pages[-1] += [bytes(SHEET_COLOR) * sheet_width] * SHEET_GAP
        for number, rows in enumerate(pages, 1):
            write_png(os.path.join(directory, f"{name}_{number}.png" if len(pages) > 1 else f"{name}.png"),
                      sheet_width, rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", metavar="FILES")
    parser.add_argument("outdir", metavar="OUTDIR")
    parser.add_argument("--tool", required=True, metavar="HDTOOL")
    parser.add_argument("--overlay", action="append", default=[], metavar="DIR",
                        help="directory whose files replace those in FILES/cd; can be given several times")
    parser.add_argument("--lettering", action="append", default=[], metavar="DIR",
                        help="directory with finished pictures NAME.hdr: a line \"width height\" (words, rows), the "
                             "data of the original, the data in double resolution; NAME.msk, if it exists, has a "
                             "byte for each texel of the latter, 0 where the enlarged original is to be used")
    parser.add_argument("--jobs", type=int, default=2, help="pictures at the same time (default %(default)s)")
    parser.add_argument("--sheet", metavar="DIR", help="also write PNG files with original and result side by side")
    parser.add_argument("--check", action="store_true", help="read the files again and look up every picture")
    args = parser.parse_args()

    cache = os.path.join(args.outdir, "cache")
    os.makedirs(cache, exist_ok=True)
    tool = Tool(args.tool, cache)
    overrides = read_overrides(args.lettering)
    disc = hdpictures.Disc(args.files, args.overlay)
    pictures, used = make_pictures(disc, tool, read_list(), overrides, args.jobs)
    units, groups = collect_units(pictures, overrides, used)
    unused = sorted({override[0] for override in overrides.values()} - used)
    if unused:
        sys.exit("no picture of the game has the original in " + ", ".join(unused))
    report = write_files(args.outdir, tool, units, groups, args.jobs)
    with open(os.path.join(args.outdir, "report.txt"), "w", encoding="ascii") as f:
        f.write(f"{'group':<24}{'units':>6}{'bytes':>10}{'packed':>10}\n" + "\n".join(report) + "\n\n")
        for picture in pictures:
            size = f"{picture.width:4} x {picture.height}"
            f.write(f"{picture.name:<20}{picture.depth:3} bits {size:<12}{picture.method}\n")
    print(f"{args.outdir}: {report[-1]}")
    if args.check:
        found, different = check_files(args.outdir, pictures)
        print(f"all {found} uploads found, {different} with the data of an equal one in another picture")
    if args.sheet:
        write_sheets(args.sheet, pictures)


if __name__ == "__main__":
    main()
