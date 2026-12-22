"""The pictures of the game as LoadImage gets them: which files hold them, how they are cut into uploads, and which
colors belong to each texel. Used by enhance.py; only reads the files of the disc.

Everything here follows the loaders in src/: FontLoad, TimArchiveLoad, SpriteSetLoad (graphics/texture.c),
BackgroundLoad (map/map_draw.c), TimLoadPacked (menu/ranking.c), ExitPictureLoad, PlayerDraw, GameOverRun, the staff
roll (main/stage_loop.c) and PanelUploadTexture (menu/practice_select.c).

Not here is what the game puts together itself: the digits of the display and the numbers on the panels of the practice.
The renderer makes them out of the font and the pictures of the panels."""
import os
import struct

# addresses in the program, see symbol_addrs.txt
COMMON_TIM_LIST = 0x8006A8D8
BACKGROUND_FILE_NAMES = 0x8006A9FC
BACKGROUND_TIM_LISTS = 0x8006AA0C
WALL_PATTERN_MODES = 0x8006AA1C

STAGE_COUNT = 64
TRAP_SPRITES = (2, 3, 8, 9, 12, 13, 16, 17)  # water, lifts, pistons, pegs
BELT_CLUTS = (28, 29, 30, 31)    # their colors from BELT_COLOR on rotate, see map/conveyor_palette.c
BELT_COLOR = 8
BELT_STRIPS = [(0, 64, 64, 16), (0, 208, 64, 16)]  # sides of lifts and belts: vertical bars
PANEL_SIZE = 80
MARGIN = 4                       # texels around a picture that count for its edges


class Picture:
    """One picture, made larger as a whole.

    texels: color numbers row by row (the color itself with 16 bits per texel), width: texels in a row including the
    unused ones that fill the last word, palette: its colors, shared: name of the pictures with the same palette, units:
    (x, y, w, h) of the uploads, x and w in words, around: function that names the texel (x, y) for a place outside, if
    the picture repeats, keep: rectangles (x, y, w, h) where the color numbers from BELT_COLOR on must not move,
    cells: (x, y, w, h, open) in texels, parts that have nothing to do with each other, for example letters; the borders
    of open cells go on in the next one."""

    def __init__(self, name, group, depth, words, height, data, palette=(), units=None, shared=None, around=None):
        self.name = name
        self.group = group
        self.depth = depth       # 4, 8 or 16 bits per texel
        self.words = words
        self.height = height
        self.width = words * 16 // depth
        self.data = bytes(data[:words * 2 * height])
        if len(self.data) != words * 2 * height:
            raise ValueError(f"{name}: the picture is not complete")
        self.palette = tuple(palette)
        self.shared = shared or name
        self.units = units or [(0, 0, words, height)]
        self.around = around
        self.keep = []
        self.cells = []
        self.texels = unpack_texels(self.data, depth)

    def unit_data(self, unit):
        x, y, w, h = unit
        if (x, w) == (0, self.words):
            return self.data[y * w * 2:(y + h) * w * 2]
        return b"".join(self.data[((y + row) * self.words + x) * 2:((y + row) * self.words + x + w) * 2]
                        for row in range(h))


def unpack_texels(data, depth):
    if depth == 4:
        return [value for byte in data for value in (byte & 15, byte >> 4)]
    if depth == 8:
        return list(data)
    return list(struct.unpack(f"<{len(data) // 2}H", data))


def pack_texels(texels, depth):
    if depth == 4:
        return bytes(low | high << 4 for low, high in zip(texels[::2], texels[1::2]))
    if depth == 8:
        return bytes(texels)
    return struct.pack(f"<{len(texels)}H", *texels)


def data_unpack(data, pos=0):
    """DataUnpack of the game: LZ with a window of 256 bytes."""
    size = struct.unpack_from("<i", data, pos)[0]
    if not 0 <= size <= 0x200000:
        raise ValueError("not a packed file")
    pos += 8
    out = bytearray()
    while True:
        flags = data[pos]
        pos += 1
        for _ in range(8):
            if len(out) >= size:
                return bytes(out)
            if not flags & 0x80:
                out.append(data[pos])
                pos += 1
            else:
                distance = 0x100 - data[pos]
                length = data[pos + 1]
                pos += 2
                if length == 0:
                    length = data[pos] | data[pos + 1] << 8
                    pos += 2
                length += 1
                start = len(out) - distance
                if start < 0:
                    raise ValueError("bad packed data")
                if length <= distance:
                    out += out[start:start + length]
                else:
                    piece = bytes(out[start:])
                    out += (piece * (length // distance + 1))[:length]
            flags <<= 1


class Tim:
    """TIM file: palettes and picture. data starts with the magic number."""

    def __init__(self, data):
        flags = struct.unpack_from("<I", data, 4)[0]
        self.depth = {0: 4, 1: 8, 2: 16}[flags & 7]
        self.colors = ()
        pos = 8
        if flags & 8:
            size, _, _, w, h = struct.unpack_from("<IHHHH", data, pos)
            self.colors = struct.unpack_from(f"<{w * h}H", data, pos + 12)
            pos += size
        _, _, _, self.words, self.height = struct.unpack_from("<IHHHH", data, pos)
        self.data = data[pos + 12:pos + 12 + self.words * self.height * 2]

    def palettes(self):
        if self.depth == 16:
            return []
        count = 1 << self.depth
        return [self.colors[i:i + count] for i in range(0, len(self.colors), count)]


class Disc:
    """Files by their name on the disc; the later directories replace files of the earlier ones."""

    def __init__(self, files, overlays=()):
        self.directories = [os.path.join(files, "cd")] + list(overlays)
        with open(os.path.join(files, "SLPS_025.49"), "rb") as f:
            self.program = f.read()
        self.base = struct.unpack_from("<I", self.program, 0x18)[0] - 0x800

    def read(self, name):
        for directory in reversed(self.directories):
            path = os.path.join(directory, name)
            if os.path.exists(path):
                with open(path, "rb") as f:
                    return f.read()
        raise FileNotFoundError(name)

    def archive(self, name):
        """Parts of a file that starts with their offsets; the last offset can be the end of the file."""
        data = self.read(name)
        count = struct.unpack_from("<i", data)[0] // 4
        offsets = [offset for offset in struct.unpack_from(f"<{count}i", data) if 0 < offset < len(data)]
        return data, offsets

    def values(self, layout, address):
        return struct.unpack_from("<" + layout, self.program, address - self.base)

    def string(self, address):
        start = address - self.base
        return self.program[start:self.program.index(b"\0", start)].decode("ascii")

    def tim_list(self, address):
        """TimPlacement list: (index, x, y, clut x, clut y)"""
        entries = []
        while True:
            entry = self.values("5h", address)
            if entry[0] < 0:
                return entries
            entries.append(entry)
            address += 10


# ---------------------------------------------------------------- pictures that repeat

def repeat(width, height, column_shift=0, row_shift=0):
    """Place of the texel (x, y) in a pattern whose columns or rows are shifted against each other."""
    def around(x, y):
        return (x - y // height * row_shift) % width, (y - x // width * column_shift) % height
    return around


def repeat_wall(mode, width, height):
    """WALL_PATTERN_GRID, _ROW_SHIFT, _COLUMN_SHIFT"""
    return repeat(width, height, height // 2 if mode == 2 else 0, width // 2 if mode == 1 else 0)


# ---------------------------------------------------------------- all pictures

def packed_tim(data, offset):
    return Tim(data[offset:] if data[offset:offset + 4] == b"\x10\0\0\0" else data_unpack(data, offset))


def tim_picture(name, group, tim, palette=0, **more):
    palettes = tim.palettes()
    colors = palettes[palette] if palettes else ()
    return Picture(name, group, tim.depth, tim.words, tim.height, tim.data, colors, **more)


def sprite_set(name, group, data, start, palette=None, shared=None, around=None):
    """Pictures of a set as SpriteSetLoad and PlayerDraw take it; those that only name another one are left out."""
    depth, colors, end = struct.unpack_from("<2hi", data, start)
    if colors:
        # all pictures use the last row of colors
        first = (colors - 1) // (1 << depth) * (1 << depth)
        palette = struct.unpack_from(f"<{colors - first}H", data, start + end + first * 2)
        palette += (0,) * ((1 << depth) - len(palette))
    pictures = []
    for i in range((end - 8) // 12):
        _, _, w, h, offset = struct.unpack_from("<4hi", data, start + 8 + 12 * i)
        if offset < 0:
            continue
        words = (w * depth + 15) // 16
        pictures.append(Picture(f"{name}_{i:02d}", group, depth, words, h, data[start + offset:], palette,
                                shared=shared or name, around=around and around(words * 16 // depth, h)))
    return pictures, palette


def belt_places(disc):
    """Rectangles of the texture page (0x200, 0) that the maps use for conveyor belts."""
    places = set()
    data = disc.read("U3MAP.BIN")
    for stage in range(STAGE_COUNT):
        offset, size = struct.unpack_from("<2i", data, stage * 8)
        if not size:
            continue
        layers = data_unpack(data, offset)
        head, width, height = struct.unpack_from("<3h", layers)
        for i in range(width * height):
            mode, clut, u, v = layers[(head + 1) * 2 + i * 4:(head + 3) * 2 + i * 4]
            if mode == 0x40 and clut in BELT_CLUTS:
                places.add((u, v, 16, 16))
    return sorted(places)


def font_picture(disc):
    picture = tim_picture("U3FONT", "U3FONT", Tim(data_unpack(disc.read("U3FONT.BIN"))), 1)
    # The letters stand close together, but on the screen beside others. The frames of the menus are in the row at 96.
    picture.cells = [(x, y, 10, 8, y == 96) for y in range(0, 128, 8) for left, count in ((0, 16), (176, 8))
                     for x in range(left, left + count * 10, 10)]
    picture.cells += [(x, y, 12, 16, False) for y in range(128, 192, 16) for x in range(0, 192, 12)]
    picture.cells += [(x, y, 16, 16, False) for y in range(192, 256, 16) for x in range(0, 256, 16)]
    return picture


def background_pictures(disc):
    pictures = []
    data, offsets = disc.archive("BGS.BIN")
    belts = belt_places(disc)
    for index, _, _, _, clut_y in disc.tim_list(COMMON_TIM_LIST):
        name = f"BGS_{index:02d}"
        tim = packed_tim(data, offsets[index])
        if tim.depth == 4:
            # the edges of the walls: one shape for all palettes; the chosen one shows all its parts
            picture = tim_picture(name, "BGS", tim, (1, 12)[index])
            if index == 0:
                picture.keep = belts + BELT_STRIPS
        else:
            around = repeat(tim.words * 2, tim.height) if index == 3 else None
            picture = tim_picture(name, "BGS", tim, around=around)
        pictures.append(picture)
    for area in range(4):
        file = disc.string(disc.values("4I", BACKGROUND_FILE_NAMES)[area]).strip("\\").split(";")[0]
        mode = disc.values("4H", WALL_PATTERN_MODES)[area]
        data, offsets = disc.archive(file)
        for index, *_ in disc.tim_list(disc.values("4I", BACKGROUND_TIM_LISTS)[area]):
            tim = packed_tim(data, offsets[index])
            around = repeat_wall(mode, tim.words * 2, tim.height) if index >= 3 else None
            pictures.append(tim_picture(f"{file[:-4]}_{index:02d}", file[:-4], tim, around=around))
        # shown behind the map; loaded in rows of 256 and 64 texels
        tim = Tim(disc.read(f"BGP{area}.TIM"))
        pictures.append(tim_picture(f"BGP{area}", f"BGP{area}", tim, units=[
            (x, y, w, 1) for y in range(tim.height) for x, w in ((0, 128), (128, 32))]))
    return pictures


def practice_pictures(disc):
    """The background and the pictures of the four areas and the ending, which stand one below the other in the file."""
    data, offsets = disc.archive("RENSYUU.BIN")
    panels = packed_tim(data, offsets[2])
    units = [(0, y, panels.words, PANEL_SIZE) for y in range(0, panels.height, PANEL_SIZE)]
    areas = tim_picture("RENSYUU_02", "RENSYUU", panels, units=units)
    areas.cells = [(0, y, PANEL_SIZE, PANEL_SIZE, True) for y in range(0, panels.height, PANEL_SIZE)]
    return [tim_picture("RENSYUU_00", "RENSYUU", packed_tim(data, offsets[0])), areas]


def object_pictures(disc):
    pictures = []
    data = disc.read("U3PLY.BIN")
    body, arms, lure = struct.unpack_from("<3i", data)
    cels, palette = sprite_set("U3PLY_BODY", "U3PLY", data, body, shared="U3PLY")
    pictures += cels
    pictures += sprite_set("U3PLY_ARM", "U3PLY", data, arms, palette, shared="U3PLY")[0]
    pictures.append(tim_picture("U3PLY_LURE", "U3PLY", Tim(data[lure:])))

    # sprites without own palette are drawn with the first ones of the walls
    data, offsets = disc.archive("BGS.BIN")
    walls = packed_tim(data, offsets[0]).colors
    data = disc.read("U3TRAP.BIN")
    for index in TRAP_SPRITES:
        offset = struct.unpack_from("<i", data, index * 4)[0]
        # the surface of the water is a row of the same picture
        around = (lambda w, h: lambda x, y: (x % w, min(max(y, 0), h - 1))) if index <= 3 else None
        pictures += sprite_set(f"U3TRAP_{index:02d}", "U3TRAP", data, offset, walls[16:32], around=around)[0]
    data = disc.read("U3TEKI.BIN")
    for index in range(struct.unpack_from("<i", data)[0] // 8):
        offset, size = struct.unpack_from("<2i", data, index * 8)
        if size:
            name = f"U3TEKI_{index:02d}"
            pictures += sprite_set(name, name, data, offset)[0]
    return pictures


def screen_pictures(disc):
    pictures = []
    for file in ("U3TITL", "REG", "U3GMOV", "MUSIC/EX_A", "MUSIC/EX_B", "MUSIC/EX_C", "MUSIC/EX_D", "MUSIC/EX_E"):
        data, offsets = disc.archive(file + ".BIN")
        name = file.split("/")[-1]
        for index, offset in enumerate(offsets):
            # the pictures of REG.BIN are loaded one at a time
            group = f"{name}_{index:02d}" if name == "REG" else name
            tim = packed_tim(data, offset)
            around = repeat(256, 256) if (name, index) == ("U3TITL", 3) else None  # scrolls
            pictures.append(tim_picture(f"{name}_{index:02d}", group, tim, around=around))
    staff = Tim(data_unpack(disc.read("U3STAFF.BIN")))
    lines = [(0, y, staff.words, 1) for y in range(staff.height)]
    pictures.append(tim_picture("U3STAFF", "U3STAFF", staff, units=lines))
    # the window of the staff roll starts with color 15
    empty = b"\xFF" * staff.words * 2
    pictures.append(Picture("U3STAFF_EMPTY", "U3STAFF", 4, staff.words, 1, empty, staff.palettes()[0]))
    return pictures


def all_pictures(disc):
    return ([font_picture(disc)] + object_pictures(disc) + background_pictures(disc) + screen_pictures(disc) +
            practice_pictures(disc))
