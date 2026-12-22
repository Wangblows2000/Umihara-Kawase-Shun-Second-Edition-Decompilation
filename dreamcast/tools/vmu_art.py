#!/usr/bin/env python3
"""Makes the pictures for the display of the VMU from the files of the disc: vmu_art.py FILES_DIR OUT.c

  - the digits: the large ones of the font of the game (12x16), which its messages use
  - the backpack: the icon of the lives in the font (10x8), in double size
  - the fish: the horse mackerel on legs (set 9 of U3TEKI.BIN), its six pictures of walking, reduced to the height of
    the display

The display only knows black and white. A picture of the output is a list of rows of 64 bits; the highest bit is the
left pixel, 1 = black. With a second argument "-" for OUT.c the pictures are printed as text."""
import os
import struct
import sys

DISPLAY_HEIGHT = 32

FONT_STRIDE = 128          # bytes in a row, 4 bits per pixel
FONT_FACE = 9              # colors of the letters; below: shadow and the pink icons
DIGIT_WIDTH, DIGIT_HEIGHT = 12, 16
DIGIT_X, DIGIT_Y = 0, 144
ICON_WIDTH, ICON_HEIGHT = 10, 8
ICON_X, ICON_Y = 0, 16
ICON_DARK = 6, 7           # red and pink
ICON_LIGHT = 5, 8          # the highlight

FISH_SET = 9
FISH_FRAMES = range(1, 7)  # picture 0 is the one when it is caught
FISH_SCALE = 18, 25        # 44 rows become 32 with the outline
FISH_SAMPLES = 6           # per direction and pixel
FISH_COVER = 0.42          # part of a pixel that has to be covered; less would lose the feet
# Center of the eye in each picture (fish looking to the right), in pixels of the original.
FISH_EYES = ((48.5, 19.5), (49, 19.5), (48, 22), (48.5, 19.5), (49, 19.5), (48, 22))
FISH_BELLY_ENDS = (31.5, 31.5, 33, 31.5, 31.5, 33)  # what is below this row and behind the head are legs and small fins
FISH_CHEST = 26, 42        # columns of the fin on the side and of the legs, the head is behind them
EYE_RADIUS = 5.6           # the ring around it included, in pixels of the original


def unpack(data):
    """DataUnpack of src/system/util.c"""
    size = struct.unpack_from("<i", data, 0)[0]
    at, out, ring, place, bits, flags = 8, bytearray(), bytearray(256), 0, 0, 0
    while len(out) < size:
        if bits == 0:
            flags, bits, at = data[at], 8, at + 1
        if flags & 0x80:
            back, count, at = data[at] - 0x100, data[at + 1], at + 2
            if count == 0:
                count, at = struct.unpack_from("<H", data, at)[0], at + 2
            for _ in range(count + 1):
                out.append(ring[(place + back) & 0xFF])
                ring[place] = out[-1]
                place = (place + 1) & 0xFF
        else:
            out.append(data[at])
            ring[place] = data[at]
            place, at = (place + 1) & 0xFF, at + 1
        flags, bits = flags << 1 & 0xFF, bits - 1
    return bytes(out)


def font_reader(data):
    """Returns the function that gives the color number at a place of the font."""
    tim = unpack(data)
    palette_size = struct.unpack_from("<I", tim, 8)[0]
    pixels = tim[8 + palette_size + 12:]
    return lambda x, y: pixels[y * FONT_STRIDE + x // 2] >> (x & 1) * 4 & 0xF


def make_digits(font):
    return [[[font(DIGIT_X + digit * DIGIT_WIDTH + x, DIGIT_Y + y) >= FONT_FACE for x in range(DIGIT_WIDTH)]
             for y in range(DIGIT_HEIGHT)] for digit in range(10)]


def double(picture):
    """Double size with rounded corners (the rule known as Scale2x)."""
    height, width = len(picture), len(picture[0])
    out = [[None] * (width * 2) for _ in range(height * 2)]
    for y in range(height):
        for x in range(width):
            here = picture[y][x]
            up = picture[max(y - 1, 0)][x]
            down = picture[min(y + 1, height - 1)][x]
            left = picture[y][max(x - 1, 0)]
            right = picture[y][min(x + 1, width - 1)]
            smooth = up != down and left != right
            out[y * 2][x * 2] = left if smooth and left == up else here
            out[y * 2][x * 2 + 1] = right if smooth and right == up else here
            out[y * 2 + 1][x * 2] = left if smooth and left == down else here
            out[y * 2 + 1][x * 2 + 1] = right if smooth and right == down else here
    return out


def is_edge(picture, x, y):
    """Whether a pixel of a shape has a neighbor outside (None)."""
    return any(not (0 <= y + dy < len(picture) and 0 <= x + dx < len(picture[0])) or picture[y + dy][x + dx] is None
               for dx, dy in ((-1, 0), (1, 0), (0, -1), (0, 1)))


def make_icon(font):
    """Red and pink are black, the highlight white, with an outline. Without the empty rows and columns."""
    small = [[None] * (ICON_WIDTH + 2)]
    for y in range(ICON_HEIGHT):
        row = [font(ICON_X + x, ICON_Y + y) for x in range(ICON_WIDTH)]
        small.append([None] + [color in ICON_DARK if color in ICON_DARK + ICON_LIGHT else None for color in row] + [None])
    small.append([None] * (ICON_WIDTH + 2))
    big = double(small)
    black = [[color is not None and (color or is_edge(big, x, y)) for x, color in enumerate(row)]
             for y, row in enumerate(big)]
    rows = [y for y, row in enumerate(black) if any(row)]
    columns = [x for x in range(len(black[0])) if any(row[x] for row in black)]
    return [row[columns[0]:columns[-1] + 1] for row in black[rows[0]:rows[-1] + 1]]


def load_sprites(archive, index):
    """The pictures of a sprite set (see SpriteSetLoad in src/graphics/texture.c): (x, y, rows of colors or None)."""
    start, size = struct.unpack_from("<ii", archive, index * 8)
    data = archive[start:start + size]
    bits, colors, palette = struct.unpack_from("<HHi", data, 0)
    assert bits == 8
    palette = struct.unpack_from("<256H", data, palette + (colors - 256) * 2)
    sprites = []
    for i in range(8, struct.unpack_from("<i", data, 4)[0], 12):
        x, y, width, height, offset = struct.unpack_from("<hhhhi", data, i)
        stride = (width + 1) // 2 * 2
        rows = []
        for row in range(height if offset >= 0 else 0):
            pixels = data[offset + row * stride:offset + row * stride + width]
            rows.append([(c & 31, c >> 5 & 31, c >> 10 & 31) if c else None for c in (palette[p] for p in pixels)])
        sprites.append((x, y, rows))
    return sprites


# parts of the fish by their colors
BACK, FIN, BELLY = "back", "fin", "belly"


def fish_part(color):
    red, green, blue = color
    if blue * 4 > red * 5 and blue > green:
        return BACK
    if red * 4 > blue * 5:
        return FIN if red < 26 or blue < 18 else BELLY  # the legs are as light as the belly
    return BELLY


def make_fish(sprites):
    """Black back, white belly and fins with an outline, and black legs, because they are too thin for one. All pictures get the same size, so that the body stays where the game has it. The eye is drawn by hand: it is too
    small to survive the reduction."""
    scale = FISH_SCALE[0] / FISH_SCALE[1]
    sprites = [sprites[i] for i in FISH_FRAMES]
    # the original looks to the left: mirrored at the point where the game draws it
    left = min(-(x + len(rows[0])) for x, y, rows in sprites)
    right = max(-x for x, y, rows in sprites)
    top = min(y for x, y, rows in sprites)
    width, height = round((right - left) * scale) + 1, round((max(y + len(rows) for x, y, rows in sprites) - top) * scale)
    fish = []
    for (x0, y0, rows), eye, belly_end in zip(sprites, FISH_EYES, FISH_BELLY_ENDS):
        offset_x, offset_y = -(x0 + len(rows[0])) - left, y0 - top
        parts = []
        for y in range(height):
            parts.append([])
            for x in range(width):
                count = {BACK: 0, FIN: 0, BELLY: 0}
                for i in range(FISH_SAMPLES * FISH_SAMPLES):
                    u = int((x + (i % FISH_SAMPLES + 0.5) / FISH_SAMPLES) / scale - offset_x)
                    v = int((y + (i // FISH_SAMPLES + 0.5) / FISH_SAMPLES) / scale - offset_y)
                    if 0 <= v < len(rows) and 0 <= u < len(rows[0]):
                        color = rows[v][len(rows[0]) - 1 - u]
                        if color is not None:
                            count[fish_part(color)] += 1
                covered = sum(count.values()) >= FISH_COVER * FISH_SAMPLES * FISH_SAMPLES
                parts[-1].append(max(count, key=lambda part: count[part]) if covered else None)
        eye_x, eye_y = round((eye[0] + offset_x) * scale), round((eye[1] + offset_y) * scale)
        picture = []
        for y in range(height):
            picture.append([])
            for x in range(width):
                part = parts[y][x]
                u, v = (x + 0.5) / scale - offset_x, (y + 0.5) / scale - offset_y
                black = part is not None and (part == BACK or is_edge(parts, x, y))
                if part is not None and v > belly_end and u < FISH_CHEST[1]:
                    black = True
                if part == BELLY and FISH_CHEST[0] < u < FISH_CHEST[1] and v < 25:  # line around the fin on the side
                    black = black or FIN in (parts[y][x - 1], parts[y][x + 1])
                distance = ((x + 0.5 - eye_x) ** 2 + (y + 0.5 - eye_y) ** 2) ** 0.5
                if distance < EYE_RADIUS * scale:
                    black = distance > EYE_RADIUS * scale - 1 or distance < 1.1
                picture[-1].append(black)
        for y in range(1, height - 1):  # single light pixels in the back
            for x in range(1, width - 1):
                if picture[y][x - 1] and picture[y][x + 1] and picture[y - 1][x] and picture[y + 1][x]:
                    picture[y][x] = True
        fish.append(picture)
    return fish


def write_pictures(out, name, pictures):
    out.append("const uint64_t %s[%d][%d] = {" % (name, len(pictures), len(pictures[0])))
    for picture in pictures:
        out.append("    {")
        for row in picture:
            out.append("        0x%016xULL," % sum(1 << 63 - x for x, black in enumerate(row) if black))
        out.append("    },")
    out.append("};")


def main():
    directory, target = sys.argv[1:]
    with open(os.path.join(directory, "cd", "U3FONT.BIN"), "rb") as file:
        font = font_reader(file.read())
    with open(os.path.join(directory, "cd", "U3TEKI.BIN"), "rb") as file:
        sprites = load_sprites(file.read(), FISH_SET)
    digits, icon, fish = make_digits(font), make_icon(font), make_fish(sprites)
    # the sizes in include/vmu_art.h
    assert (len(icon[0]), len(icon)) == (18, 14) and len(fish[0]) == DISPLAY_HEIGHT
    if target == "-":
        for picture in digits + [icon] + fish:
            print("\n".join("".join("#" if black else "." for black in row) for row in picture) + "\n")
        return
    out = ["/* Made by tools/vmu_art.py from the files of the disc. */", '#include "vmu_art.h"', ""]
    write_pictures(out, "kVmuDigits", digits)
    write_pictures(out, "kVmuIcon", [icon])
    out.append("const int kVmuFishWidth = %d;" % len(fish[0][0]))
    write_pictures(out, "kVmuFish", fish)
    with open(target, "w") as file:
        file.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
