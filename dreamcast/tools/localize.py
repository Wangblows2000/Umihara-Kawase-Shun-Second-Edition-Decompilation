#!/usr/bin/env python3
"""Makes the English versions of the pictures that hold Japanese text, from the files of your disc.

localize.py FILES OUTDIR

FILES is the output directory of extract.py; its files are not changed.
    OUTDIR/cd/...      the changed files, with the names and formats of the disc
    OUTDIR/hd/NAME.hdr each changed picture in double resolution (below), NAME = file and number of the picture in it
    OUTDIR/hd/NAME.msk which part of it is new

The lettering is in dreamcast/en/art: maps of coverage in the resolution of the output (640x480), and glyphs.txt. Here
it gets the colors of the original lettering, which is taken away first: behind it the background is put together from
the other pictures with the same background. The palettes stay as they are.

A .hdr file is the line "w h" (w in 16-bit words, h rows), the picture as it is in OUTDIR/cd (w * h words), and the
same picture in double resolution (2w * 2h words), color numbers packed as in the original. A picture that the game
loads in rows is one .hdr file here. Only the lettering is really finer: the rest is every texel four times. The .msk
file has a byte for each texel of the double resolution, row by row: 1 = lettering, 0 = anything else, to be replaced by
a better enlargement of the picture in OUTDIR/cd, if there is one."""
import os
import struct
import sys
import zlib

ART = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "en", "art")
EXIT_LETTERS = "ABCDE"
TIM_HAS_CLUT = 8

FONT_WIDTH = 256   # texels
GLYPH_WIDTH, GLYPH_HEIGHT = 10, 8  # of the small font, 16 glyphs in a row
GLYPH_SHADOW = 1   # color number
GLYPH_FIRST, GLYPH_LAST = 8, 15    # color numbers of the gradient


# ---- files of the game ----

def unpack(data, pos):
    """DataUnpack of the game: groups of 8 items, a byte or a copy from the last 256 bytes. Returns also the end."""
    size, = struct.unpack_from("<i", data, pos)
    if not 0 < size <= 0x200000:
        sys.exit("a packed picture has an impossible size")
    pos += 8
    out = bytearray()
    while len(out) < size:
        flags = data[pos]
        pos += 1
        for _ in range(8):
            if len(out) >= size:
                break
            if not flags & 0x80:
                out.append(data[pos])
                pos += 1
            else:
                distance, length = 0x100 - data[pos], data[pos + 1]
                pos += 2
                if length == 0:
                    length, = struct.unpack_from("<H", data, pos)
                    pos += 2
                for _ in range(length + 1):
                    out.append(out[-distance])
            flags <<= 1
    return bytes(out)


def pack(data):
    """The reverse of unpack. Greedy: always the longest copy."""
    out = bytearray(struct.pack("<ii", len(data), 0))
    pos, end = 0, len(data)
    while pos < end:
        flag_pos, flags = len(out), 0
        out.append(0)
        for bit in range(8):
            if pos >= end:
                break
            length, start = 2, -1
            low = max(0, pos - 0x100)
            while length < end - pos:   # look for a longer one until there is none
                found = data.find(data[pos:pos + length + 1], low, pos + length)
                if found < 0:
                    break
                start = low = found
                length += 1
                while length < min(end - pos, 0x10000) and data[start + length] == data[pos + length]:
                    length += 1
                if length >= 0x10000:
                    break
            if start < 0:
                out.append(data[pos])
                pos += 1
                continue
            flags |= 0x80 >> bit
            out.append(0x100 - (pos - start))
            if length <= 0x100:
                out.append(length - 1)
            else:
                out += b"\0" + struct.pack("<H", length - 1)
            pos += length
        out[flag_pos] = flags
    return bytes(out) + b"\0"  # so that a reader may already take the flags of a further group


class Tim:
    """A TIM picture; texels are color numbers, or the colors with 16 bits."""

    def __init__(self, data):
        flags, = struct.unpack_from("<I", data, 4)
        self.depth = (4, 8, 16)[flags & 7]
        pos = 8
        self.colors = ()
        if flags & TIM_HAS_CLUT:
            size, _, _, w, h = struct.unpack_from("<IHHHH", data, pos)
            self.colors = struct.unpack_from(f"<{w * h}H", data, pos + 12)
            pos += size
        self.image_pos = pos
        self.x, self.y, self.words, self.height = struct.unpack_from("<HHHH", data, pos + 4)
        self.width = self.words * 16 // self.depth
        self.data = data[:pos + 12 + self.words * self.height * 2]
        self.tail = data[len(self.data):]
        self.texels = self.unpack_texels(self.data[pos + 12:])

    def unpack_texels(self, raw):
        if self.depth == 4:
            return [v for byte in raw for v in (byte & 15, byte >> 4)]
        if self.depth == 8:
            return list(raw)
        return list(struct.unpack(f"<{len(raw) // 2}H", raw))

    def pack_texels(self, texels):
        if self.depth == 4:
            return bytes(a | b << 4 for a, b in zip(texels[::2], texels[1::2]))
        if self.depth == 8:
            return bytes(texels)
        return struct.pack(f"<{len(texels)}H", *texels)

    def bytes(self):
        """The whole file with the present texels and size."""
        block = struct.pack("<IHHHH", 12 + self.words * self.height * 2, self.x, self.y, self.words, self.height)
        return self.data[:self.image_pos] + block + self.pack_texels(self.texels) + self.tail


class Archive:
    """A file that starts with the offsets of its parts."""

    def __init__(self, data):
        first, = struct.unpack_from("<I", data, 0)
        offsets = struct.unpack_from(f"<{first // 4}I", data, 0)
        self.ends_with_size = offsets[-1] >= len(data) - 3  # the last offset is the end of the file
        ends = list(offsets[1:]) + ([] if self.ends_with_size else [len(data)])
        self.parts = [data[a:b] for a, b in zip(offsets, ends)]
        self.count = len(offsets)

    def bytes(self):
        pos = self.count * 4
        offsets, body = [], b""
        for part in self.parts:
            part += b"\0" * (-len(part) % 4)
            offsets.append(pos + len(body))
            body += part
        if self.ends_with_size:
            offsets.append(pos + len(body))
        return struct.pack(f"<{self.count}I", *offsets) + body


def read_png(name):
    """(width, height, rows) of a map of coverage: 8 bits of gray, not interlaced."""
    with open(os.path.join(ART, name), "rb") as f:
        data = f.read()
    pos, packed, header = 8, b"", None
    while pos < len(data):
        size, kind = struct.unpack_from(">I4s", data, pos)
        body = data[pos + 8:pos + 8 + size]
        if kind == b"IHDR":
            header = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            packed += body
        pos += size + 12
    width, height = header[:2]
    if header[2:] != (8, 0, 0, 0, 0):
        sys.exit(f"{name}: only 8 bits of gray are supported")
    raw = zlib.decompress(packed)
    rows, last = [], bytearray(width)
    for y in range(height):
        kind = raw[y * (width + 1)]
        row = bytearray(raw[y * (width + 1) + 1:(y + 1) * (width + 1)])
        for x in range(width):
            a = row[x - 1] if x else 0
            b = last[x]
            c = last[x - 1] if x else 0
            if kind == 1:
                row[x] = row[x] + a & 255
            elif kind == 2:
                row[x] = row[x] + b & 255
            elif kind == 3:
                row[x] = row[x] + (a + b >> 1) & 255
            elif kind == 4:
                p = a + b - c
                row[x] = row[x] + min((abs(p - v), i, v) for i, v in enumerate((a, b, c)))[2] & 255
        rows.append(row)
        last = row
    return width, height, rows


# ---- colors ----

def rgb(color):
    return color & 31, color >> 5 & 31, color >> 10 & 31


def mix(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


class Palette:
    """Finds the color number nearest to a color. usable: which numbers may be chosen."""

    def __init__(self, colors, usable=None):
        self.colors = [rgb(c) for c in colors]
        self.numbers = [i for i in range(len(colors)) if usable is None or usable(colors[i])]
        self.known = {}

    def nearest(self, color):
        key = tuple(round(v * 4) for v in color)
        number = self.known.get(key)
        if number is None:
            number = min(self.numbers, key=lambda i: (sum(
                weight * (a - b) ** 2 for weight, a, b in zip((3, 6, 1), self.colors[i], color)), i))
            self.known[key] = number
        return number


def small_coverage(rows, x, y):
    """Coverage of a texel of the small picture."""
    a, b = rows[y * 2], rows[y * 2 + 1]
    return (a[x * 2] + a[x * 2 + 1] + b[x * 2] + b[x * 2 + 1]) / (4 * 255)


def double(texels, width):
    out = []
    for i in range(0, len(texels), width):
        row = [v for v in texels[i:i + width] for _ in (0, 1)]
        out += row + row
    return out


# ---- output ----

class Output:
    def __init__(self, files, outdir):
        self.files = files
        self.outdir = outdir

    def read(self, name):
        with open(os.path.join(self.files, "cd", name), "rb") as f:
            return f.read()

    def write(self, name, data):
        path = os.path.join(self.outdir, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "wb") as f:
            f.write(data)

    def write_file(self, name, data):
        self.write(os.path.join("cd", name), data)

    def write_picture(self, name, tim, large, mask):
        """large: texels in double resolution, mask: a byte for each of them"""
        if not len(large) == len(mask) == len(tim.texels) * 4:
            sys.exit(f"{name}: wrong size of the large picture")
        self.write(f"hd/{name}.hdr", f"{tim.words} {tim.height}\n".encode() + tim.pack_texels(tim.texels)
                   + tim.pack_texels(large))
        self.write(f"hd/{name}.msk", bytes(mask))


# ---- captions of the menu pictures ----

# For each picture: color (0-255) and opacity of the lettering, and the place of the Japanese text (x0, y0, x1, y1)
REG_CAPTIONS = (
    ((237, 249, 4), 0.65, (66, 138, 186, 200)),    # terebi wo miru
    ((148, 250, 4), 0.62, (0, 72, 62, 156)),       # ocha wo nomu
    ((187, 47, 255), 0.71, (118, 132, 176, 222)),  # yojinoboru
    ((83, 198, 255), 0.65, (98, 196, 252, 222)),   # ruaa wo shita ni setto
    ((144, 243, 10), 0.70, (164, 108, 208, 178)),  # aruki
    ((236, 12, 88), 0.61, (18, 194, 174, 222)),    # ruaa wo modosu
)

# This picture shows the background alone in these places. Elsewhere the background is what most pictures agree on.
REG_CLEAN = 4
REG_CLEAN_PLACES = ((0, 0, 160, 224), (160, 190, 176, 224))

# Where the text meets the character or a thing. For each picture: is the text in front of it, and places (x0, y0, x1,
# y1) with the colors (0-31) that are found there beside the text and the background
WHITE = (31, 31, 31)
SHOE = (WHITE, (27, 30, 30), (26, 25, 24), (23, 25, 25), (22, 22, 22), (17, 20, 20))
LEG = (31, 28, 26)
SOCK = (WHITE, LEG, (28, 15, 17), (22, 10, 14))
GIRL = (WHITE, (31, 30, 26), (31, 28, 23), (28, 23, 16), (25, 24, 23), (22, 19, 16), (16, 13, 12), (12, 16, 21),
        (8, 6, 6))
REG_MEETINGS = {
    0: (False, (
        ((66, 156, 70, 183), ((20, 17, 14), (8, 6, 5), (0, 0, 0))),          # edge of the television
        ((152, 178, 160, 191), ((20, 17, 13), (16, 14, 13), (13, 12, 11))),  # line of the rod
        ((160, 163, 178, 172), GIRL),                                        # chin
        ((160, 171, 182, 187), GIRL),                                        # hand, collar and sleeve
    )),
    1: (False, (((6, 138, 24, 154), ((8, 6, 5), (20, 18, 15))),)),           # corner of the television
    4: (True, (((180, 168, 194, 178), SHOE),)),
    5: (True, (
        ((106, 195, 116, 201), SOCK),
        ((103, 201, 116, 204), SHOE + (LEG,)),
        ((86, 204, 120, 220), SHOE),
        ((142, 195, 160, 203), SOCK),
        ((142, 203, 160, 204), SHOE + (LEG,)),
        ((142, 204, 174, 220), SHOE),
    )),
}
MEETING_COST = 3.0  # a texel counts as text only if that explains its color better by this (square of a distance)
SAME_COLOR = 3.0  # largest distance (of 31) of the text from the color that it should have over the background


def distance(a, b):
    return max(abs(x - y) for x, y in zip(a, b))


def opacity_at(color, background, ink):
    """How much of the ink lies over the background in a color, and how well that explains the color."""
    direction = [i - b for i, b in zip(ink, background)]
    length = sum(v * v for v in direction)
    part = sum((c - b) * v for c, b, v in zip(color, background, direction)) / length
    return part, distance(color, mix(background, ink, part))


def color_without_text(color, background, ink, opacity, in_front, things):
    """The color at a place where the text meets one of some things, or None if there is no text. Tries how much of the
    texel the thing covers and how much the text does: the edges of both are soft."""
    best, cost = None, 1e9
    steps = 2 if in_front else 8  # the colors behind the text are inexact: no fine steps
    for step in range(steps + 1):
        covered = step / steps
        for thing in things if covered else things[:1]:
            below = mix(background, thing, covered)
            for text in range(5):
                if in_front:
                    result = mix(below, ink, text / 4 * opacity)
                else:
                    result = mix(mix(background, ink, text / 4 * opacity), thing, covered)
                seen = text and (in_front or covered < 1)
                error = sum((a - b) ** 2 for a, b in zip(result, color)) + (MEETING_COST if seen else 0)
                if error < cost:
                    best, cost = below if seen else None, error
    return best


def remove_caption(pictures, number):
    """Returns the colors of a picture without its text, as a list of the color numbers with the new ones."""
    tim = pictures[number]
    ink, opacity, (x0, y0, x1, y1) = REG_CAPTIONS[number]
    in_front, meetings = REG_MEETINGS.get(number, (False, ()))
    ink = tuple(v * 31 / 255 for v in ink)
    others = [p for i, p in enumerate(pictures) if i != number]
    palette = Palette(tim.colors)
    texels = list(tim.texels)
    backgrounds, text = {}, []
    for y in range(y0, y1):
        for x in range(x0, x1):
            place = y * tim.width + x
            is_clean = any(a <= x < c and b <= y < d for a, b, c, d in REG_CLEAN_PLACES)
            versions = sorted(rgb(p.colors[p.texels[place]]) for p in ([pictures[REG_CLEAN]] if is_clean else others))
            # the version that most others are close to: a character may stand there in some of them
            background = min(versions, key=lambda v: sum(min(distance(v, w), 6) for w in versions))
            backgrounds[x, y] = background
            part, rest = opacity_at(rgb(tim.colors[tim.texels[place]]), background, ink)
            if opacity * 0.8 < part < opacity + 0.15 and rest < SAME_COLOR:
                text.append((x, y))
    # the soft edge of the text is at most two texels wide
    near = {(x + i, y + j) for x, y in text for i in range(-2, 3) for j in range(-2, 3)}
    for x, y in near & backgrounds.keys():
        texels[y * tim.width + x] = palette.nearest(backgrounds[x, y])
    for (left, top, right, bottom), things in meetings:
        for y in range(top, bottom):
            for x in range(left, right):
                place = y * tim.width + x
                color = color_without_text(rgb(tim.colors[tim.texels[place]]), backgrounds[x, y], ink, opacity,
                                           in_front, things)
                texels[place] = tim.texels[place] if color is None else palette.nearest(color)
    return texels


def add_caption(tim, texels, number):
    """Puts the English text over the picture. Returns the texels of both sizes and the mask."""
    ink, opacity = REG_CAPTIONS[number][:2]
    ink = tuple(v * 31 / 255 for v in ink)
    palette = Palette(tim.colors)
    width, height = tim.width, tim.height
    art_width, art_height, rows = read_png(f"reg_{number}.png")
    if (art_width, art_height) != (width * 2, height * 2):
        sys.exit("a caption has the wrong size")
    colors = [rgb(tim.colors[v]) for v in texels]
    small = list(texels)
    large = double(texels, width)
    mask = bytearray(len(large))
    for y in range(height):
        for x in range(width):
            coverage = small_coverage(rows, x, y)
            if coverage > 0:
                small[y * width + x] = palette.nearest(mix(colors[y * width + x], ink, coverage * opacity))
    for y in range(height * 2):
        for x, coverage in enumerate(rows[y]):
            if not coverage:
                continue
            # the background between the texels, without steps
            fx, fy = max(0, (x - 0.5) / 2), max(0, (y - 0.5) / 2)
            left, top = int(fx), int(fy)
            right, bottom = min(left + 1, width - 1), min(top + 1, height - 1)
            background = mix(mix(colors[top * width + left], colors[top * width + right], fx - left),
                             mix(colors[bottom * width + left], colors[bottom * width + right], fx - left), fy - top)
            place = y * width * 2 + x
            large[place] = palette.nearest(mix(background, ink, coverage / 255 * opacity))
            mask[place] = 1
    return small, large, mask


def localize_captions(out):
    archive = Archive(out.read("REG.BIN"))
    pictures = [Tim(unpack(part, 0)) for part in archive.parts]
    cleaned = [remove_caption(pictures, i) for i in range(len(pictures))]
    for i, (tim, texels) in enumerate(zip(pictures, cleaned)):
        tim.texels, large, mask = add_caption(tim, texels, i)
        archive.parts[i] = pack(tim.bytes())
        out.write_picture(f"REG_{i:02}", tim, large, mask)
    out.write_file("REG.BIN", archive.bytes())


# ---- "The End" in the three pictures of the game over ----

END_X, END_Y = 180, 310                 # place of the art in the large picture
END_OLD_TEXT = (102, 158, 146, 176)     # of "owari"; around it the paper is white
END_INK = (8, 3, 0)


def localize_the_end(out):
    archive = Archive(out.read("U3GMOV.BIN"))
    for i, part in enumerate(archive.parts):
        tim = Tim(part)
        width = tim.width
        x0, y0, x1, y1 = END_OLD_TEXT
        paper = tim.texels[y0 * width + x0]
        for y in range(y0, y1):
            for x in range(x0, x1):
                tim.texels[y * width + x] = paper
        art_width, art_height, rows = read_png(f"the_end_{i}.png")

        def inked(coverage):
            r, g, b = (round(v) for v in mix(rgb(paper), END_INK, coverage))
            return r | g << 5 | b << 10 | paper & 0x8000

        large = double(tim.texels, width)
        mask = bytearray(len(large))
        for y in range(art_height):
            for x, coverage in enumerate(rows[y]):
                if coverage:
                    place = (END_Y + y) * width * 2 + END_X + x
                    large[place] = inked(coverage / 255)
                    mask[place] = 1
        for y in range(art_height // 2):
            for x in range(art_width // 2):
                coverage = small_coverage(rows, x, y)
                if coverage:
                    tim.texels[(END_Y // 2 + y) * width + END_X // 2 + x] = inked(coverage)
        archive.parts[i] = tim.bytes()
        out.write_picture(f"U3GMOV_{i:02}", tim, large, mask)
    out.write_file("U3GMOV.BIN", archive.bytes())


# ---- caption of the exit pictures ----

# The upper half of the picture is added to the screen: letters whose color changes from left to right. The lower half
# is subtracted before and gives the letters a dark surrounding.
EXIT_LEFT, EXIT_RIGHT = (16, 28, 25), (4, 31, 25)


def localize_exit_captions(out):
    text = read_png("exit_text.png")[2]
    shade = read_png("exit_shade.png")[2]
    for letter in EXIT_LETTERS:
        name = f"MUSIC/EX_{letter}.BIN"
        archive = Archive(out.read(name))
        tim = Tim(unpack(archive.parts[1], 0))
        width, half = tim.width, tim.height // 2
        # only colors with the bit for blending, and 0, which is invisible
        palette = Palette(tim.colors, lambda c: c == 0 or c & 0x8000)

        def number(layer, coverage, x):
            color = mix(EXIT_LEFT, EXIT_RIGHT, x) if layer == 0 else (31, 31, 31)
            return palette.nearest(mix((0, 0, 0), color, coverage))

        small, large = [], []
        for layer, rows in enumerate((text, shade)):
            for y in range(half):
                small += [number(layer, small_coverage(rows, x, y), x / width) for x in range(width)]
            for row in rows:
                large += [number(layer, v / 255, x // 2 / width) for x, v in enumerate(row)]
        tim.texels = small
        archive.parts[1] = pack(tim.bytes())
        out.write_picture(f"EX_{letter}_01", tim, large, bytes([1]) * len(large))
        out.write_file(name, archive.bytes())


# ---- staff roll ----

STAFF_LOGO_LINES = 33                 # the logo of the game above stays
STAFF_CLEAR = 12                      # color number of the invisible background
STAFF_RAMP = (1, 3, 4, 5, 6, 7, 8, 9, 10, 11)  # from white to the darkest edge of a letter


def staff_number(coverage):
    if coverage < 0.1:
        return STAFF_CLEAR
    return STAFF_RAMP[min(len(STAFF_RAMP) - 1, int((1 - coverage) * len(STAFF_RAMP)))]


def localize_staff_roll(out):
    tim = Tim(unpack(out.read("U3STAFF.BIN"), 0))
    width, logo = tim.width, tim.width * STAFF_LOGO_LINES
    rows = read_png("staff.png")[2]
    tim.texels[logo:] = [staff_number(small_coverage(rows, x, y))
                         for y in range(STAFF_LOGO_LINES, tim.height) for x in range(width)]
    large = double(tim.texels, width)
    large[logo * 4:] = [staff_number(v / 255) for row in rows[STAFF_LOGO_LINES * 2:] for v in row]
    mask = bytes(logo * 4) + bytes([1]) * (len(large) - logo * 4)
    out.write_file("U3STAFF.BIN", pack(tim.bytes()))
    out.write_picture("U3STAFF_00", tim, large, mask)


# ---- strip at the lower edge of the title picture ----

TITLE_STRIP = 5                       # its number in the file
TITLE_NEW_LINES = 16                  # one more line of text, "Umihara Kawase Shun", above "second edition"
TITLE_Y = 0x1D0                       # place in the texture area, see en/src/menu/title.c
TITLE_CLEAR = 2
TITLE_EDGE, TITLE_INSIDE = 4, 3       # color numbers: outer line around the letters, between the letters
TITLE_RAMP = (3, 6, 8, 11, 13)        # from there to the color of the letters


def title_number(text, edge):
    if text >= 0.1:
        return TITLE_RAMP[min(len(TITLE_RAMP) - 1, int(text * len(TITLE_RAMP)))]
    if edge > 0.75:
        return TITLE_INSIDE
    return TITLE_EDGE if edge > 0.25 else TITLE_CLEAR


def localize_title(out):
    archive = Archive(out.read("U3TITL.BIN"))
    tim = Tim(unpack(archive.parts[TITLE_STRIP], 0))
    width = tim.width
    text, edge = read_png("title_text.png")[2], read_png("title_edge.png")[2]
    lines = len(text) // 2
    old_lines = lines - TITLE_NEW_LINES
    rest = tim.texels[old_lines * width:]  # the copyright
    tim.texels = [title_number(small_coverage(text, x, y), small_coverage(edge, x, y))
                  for y in range(lines) for x in range(width)] + rest
    tim.height += TITLE_NEW_LINES
    tim.y = TITLE_Y
    large = double(tim.texels, width)
    large[:lines * width * 4] = [title_number(a / 255, b / 255) for rows in zip(text, edge) for a, b in zip(*rows)]
    mask = bytes([1]) * (lines * width * 4) + bytes(len(rest) * 4)
    archive.parts[TITLE_STRIP] = pack(tim.bytes())
    out.write_file("U3TITL.BIN", archive.bytes())
    out.write_picture("U3TITL_05", tim, large, mask)


# ---- glyphs of the font ----

def read_glyphs():
    """glyphs.txt: "glyph CODE [large]", then rows of # (letter), o (its shadow color inside a button) and dots."""
    glyphs, rows = [], None
    with open(os.path.join(ART, "glyphs.txt"), encoding="ascii") as f:
        for line in f:
            line = line.split(";")[0].rstrip()
            if line.startswith("glyph"):
                words = line.split()
                rows = []
                glyphs.append((int(words[1], 16), "large" in words, rows))
            elif line:
                rows.append(line)
    return glyphs


def paint_glyph(rows, scale):
    """Color numbers: the gradient of the font goes from the upper left to the lower right, the shadow falls there."""
    width, height = GLYPH_WIDTH * scale, GLYPH_HEIGHT * scale
    if len(rows) > height or any(len(row) > width for row in rows):
        sys.exit("a glyph is too large")

    def at(x, y):
        return rows[y][x] if 0 <= y < len(rows) and 0 <= x < len(rows[y]) else "."

    picture = []
    for y in range(height):
        for x in range(width):
            if at(x, y) == "#":
                step = (x * 0.62 + y * 0.4) / scale
                picture.append(min(GLYPH_LAST, GLYPH_FIRST + int(step + 0.4)))
            elif at(x, y) == "o" or at(x - scale, y - scale) != "." or (scale == 2 and at(x - 1, y - 1) != "."):
                picture.append(GLYPH_SHADOW)
            else:
                picture.append(0)
    return picture


def localize_font(out):
    """New signs in free places of the small font. Only the buttons have a drawing of their own in double resolution;
    the other glyphs are enlarged like the original ones beside them."""
    tim = Tim(unpack(out.read("U3FONT.BIN"), 0))
    glyphs = read_glyphs()
    for code, is_large, rows in glyphs:
        if not is_large:
            put_glyph(tim.texels, FONT_WIDTH, code, paint_glyph(rows, 1), 1)
    large = double(tim.texels, FONT_WIDTH)
    mask = bytearray(len(large))
    for code, is_large, rows in glyphs:
        if is_large:
            put_glyph(large, FONT_WIDTH * 2, code, paint_glyph(rows, 2), 2)
            put_glyph(mask, FONT_WIDTH * 2, code, bytes([1]) * (GLYPH_WIDTH * GLYPH_HEIGHT * 4), 2)
    out.write_file("U3FONT.BIN", pack(tim.bytes()))
    out.write_picture("U3FONT_00", tim, large, mask)


def put_glyph(texels, width, code, picture, scale):
    w, h = GLYPH_WIDTH * scale, GLYPH_HEIGHT * scale
    for y in range(h):
        place = (code // 16 * h + y) * width + code % 16 * w
        texels[place:place + w] = picture[y * w:(y + 1) * w]


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    out = Output(sys.argv[1], sys.argv[2])
    localize_font(out)
    localize_captions(out)
    localize_the_end(out)
    localize_exit_captions(out)
    localize_staff_roll(out)
    localize_title(out)


if __name__ == "__main__":
    main()
