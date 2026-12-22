#!/usr/bin/env python3
"""Draws the lettering of the English pictures: the .png files beside this tool.

draw.py FONTDIR

Not part of the build: the pictures are in the repository. Needs Pillow and numpy, and in FONTDIR the fonts named in
FONTS, all of Google Fonts under the SIL Open Font License. The hand-written "The End" is drawn from the strokes below.

Every picture is a map of coverage, 0 to 255, in the resolution of the output (640x480), so twice as large as the
picture of the game it belongs to; tools/localize.py puts the colors on."""
import math
import os
import random
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageOps

HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = {
    "caption": ("MPLUS1p-Black.ttf", None),            # captions of the menu pictures
    "round": ("MPLUSRounded1c-Medium.ttf", None),      # caption of the exit pictures
    "title": ("Gelasio[wght].ttf", 700),               # strip of the title
    "staff": ("NotoSerifJP[wght].ttf", 640),           # staff roll
}
OVER = 4  # drawn larger by this factor, then made smaller


def font(name, size):
    file_name, weight = FONTS[name]
    f = ImageFont.truetype(os.path.join(sys.argv[1], file_name), size)
    if weight:
        f.set_variation_by_axes([weight])
    return f


def save(name, image):
    image.save(os.path.join(HERE, name), optimize=True)
    print(name, image.size)


def put_text(draw, f, x, y, text, spacing=0.0, stroke=0):
    """Baseline at y. With spacing each letter is set alone, with the kerning of the font."""
    for i, c in enumerate(text):
        draw.text((x + f.getlength(text[:i + 1]) - f.getlength(c) + spacing * i, y), c, font=f, fill=255, anchor="ls",
                  stroke_width=stroke)


# ---- captions of the menu pictures (REG.BIN) ----

# They stand where the window of the menu does not cover them. Picture: (text, height of a capital letter, x and y of
# the baseline start, angle in degrees, spacing), all in texels of the output
CAPTIONS = {
    0: (("Watch", 33, 146, 366, 10, 1), ("TV", 33, 262, 389, 10, 1)),
    1: (("Drink", 24, 19, 290, 57, 0), ("tea", 24, 79, 200, 50, 1)),
    2: (("Climb up", 30, 244, 426, 33, 1),),
    3: (("Set the lure down", 23, 204, 427, 0, 0),),
    4: (("Walk", 38, 228, 356, 0, 1),),
    5: (("Reel in the lure", 27, 46, 432, 0, 1),),
}


def draw_captions():
    for number, lines in CAPTIONS.items():
        whole = np.zeros((448, 640), np.uint8)
        for text, height, x, y, angle, spacing in lines:
            size = 1000
            cap = -font("caption", size).getbbox("H", anchor="ls")[1]
            f = font("caption", round(height * OVER * size / cap))
            canvas = Image.new("L", (640 * OVER, 448 * OVER))
            put_text(ImageDraw.Draw(canvas), f, x * OVER, y * OVER, text, spacing * OVER)
            canvas = canvas.rotate(angle, Image.BICUBIC, center=(x * OVER, y * OVER))
            whole = np.maximum(whole, np.asarray(canvas.resize((640, 448), Image.BOX)))
        save(f"reg_{number}.png", Image.fromarray(whole))


# ---- caption of the exit pictures (EX_*.BIN) ----

def draw_exit_caption():
    """The upper layer has the letters, the lower one their dark surrounding."""
    width, height = 292, 48
    f = font("round", 30 * OVER)
    canvas = Image.new("L", (width * OVER, height * OVER))
    draw = ImageDraw.Draw(canvas)
    before, after = "Press ", " to return"
    disc = 27 * OVER
    total = f.getlength(before) + disc + f.getlength(after)
    x = (width - 14) * OVER - total  # the end stays where it was
    baseline = 34 * OVER
    put_text(draw, f, x, baseline, before, stroke=1)
    x += f.getlength(before)
    top = baseline - 24.5 * OVER
    draw.ellipse((x, top, x + disc, top + disc), outline=255, width=round(3 * OVER))
    small = font("round", 21 * OVER)
    box = small.getbbox("A", anchor="ls")
    draw.text((x + (disc - box[2] - box[0]) / 2, top + (disc - box[1]) / 2 - 0.5 * OVER), "A", font=small, fill=255,
              anchor="ls", stroke_width=1)
    put_text(draw, f, x + disc, baseline, after, stroke=1)
    save("exit_text.png", canvas.resize((width, height), Image.BOX))
    dark = canvas.filter(ImageFilter.MaxFilter(4 * OVER + 1)).filter(ImageFilter.GaussianBlur(0.8 * OVER))
    save("exit_shade.png", dark.resize((width, height), Image.BOX))


# ---- strip of the title (U3TITL.BIN) ----

def draw_title():
    """The size and the spacing let "second edition" end where the original does: beside it is the menu."""
    f = font("title", 24 * OVER)
    canvas = Image.new("L", (416 * OVER, 64 * OVER))
    draw = ImageDraw.Draw(canvas)
    put_text(draw, f, 6 * OVER, 25 * OVER, "Umihara Kawase Shun", 0.12 * OVER)
    put_text(draw, f, 6 * OVER, 56 * OVER, "second edition", 0.12 * OVER)
    save("title_text.png", canvas.resize((416, 64), Image.BOX))
    # the line around the letters gets another color than the small spaces between them: 128 and 255
    around = canvas.filter(ImageFilter.MaxFilter(4 * OVER + 1)).filter(ImageFilter.GaussianBlur(0.5 * OVER))
    around = around.resize((416, 64), Image.BOX).point(lambda v: 255 if v > 110 else 0)
    inside = np.asarray(ImageOps.expand(around, 1).filter(ImageFilter.MinFilter(5)).crop((1, 1, 417, 65)))
    save("title_edge.png", Image.fromarray(np.maximum(inside, np.asarray(around) // 2 + np.asarray(around) % 2)))


# ---- "The End" of the game over picture (U3GMOV.BIN), written with a pen ----

# strokes as points of a curve, 1.0 = height of a capital; the last value of a point is the pressure
STROKES = [
    # T
    [(-0.02, 0.06, 0.8), (0.25, 0.02, 1.0), (0.62, 0.05, 0.9)],
    [(0.31, 0.03, 0.9), (0.30, 0.45, 1.1), (0.26, 0.98, 0.8)],
    # h
    [(0.76, 0.05, 0.8), (0.74, 0.50, 1.0), (0.70, 0.99, 0.9)],
    [(0.72, 0.72, 0.7), (0.86, 0.52, 0.9), (0.99, 0.60, 1.0), (0.96, 0.98, 0.8)],
    # e
    [(1.16, 0.76, 0.8), (1.36, 0.72, 0.9), (1.42, 0.58, 0.9), (1.28, 0.50, 0.9), (1.14, 0.68, 1.0), (1.20, 0.94, 1.0),
     (1.48, 0.90, 0.7)],
    # E
    [(2.08, 0.06, 0.9), (2.04, 0.50, 1.1), (2.01, 0.97, 0.9)],
    [(2.06, 0.06, 0.8), (2.30, 0.04, 1.0), (2.56, 0.05, 0.8)],
    [(2.04, 0.50, 0.8), (2.24, 0.47, 0.9), (2.44, 0.49, 0.8)],
    [(2.00, 0.96, 0.9), (2.28, 0.96, 1.0), (2.58, 0.90, 0.7)],
    # n
    [(2.80, 0.52, 0.8), (2.80, 0.74, 1.0), (2.77, 0.98, 0.8)],
    [(2.79, 0.70, 0.7), (2.92, 0.53, 0.9), (3.05, 0.61, 1.0), (3.05, 0.97, 0.8)],
    # d
    [(3.62, 0.58, 0.8), (3.42, 0.50, 0.9), (3.26, 0.72, 1.0), (3.36, 0.97, 1.0), (3.60, 0.80, 0.8)],
    [(3.68, 0.04, 0.8), (3.65, 0.50, 1.1), (3.68, 0.99, 0.8)],
]


def curve(points, steps=60):
    """Catmull-Rom through the points."""
    p = [points[0]] + list(points) + [points[-1]]
    for i in range(1, len(p) - 2):
        for s in range(steps):
            t = s / steps
            yield tuple(0.5 * (2 * p[i][k] + (p[i + 1][k] - p[i - 1][k]) * t
                               + (2 * p[i - 1][k] - 5 * p[i][k] + 4 * p[i + 1][k] - p[i + 2][k]) * t * t
                               + (3 * p[i][k] - p[i - 1][k] - 3 * p[i + 1][k] + p[i + 2][k]) * t ** 3)
                        for k in range(3))


def draw_the_end():
    """Three drawings with small differences, as the picture is redrawn by hand in each frame."""
    height, left, top = 25, 203, 320
    for frame in range(3):
        rng = random.Random(100 + frame)
        canvas = Image.new("L", (512 * OVER, 448 * OVER))
        draw = ImageDraw.Draw(canvas)
        for stroke in STROKES:
            moved = [(x + rng.uniform(-0.03, 0.03), y + rng.uniform(-0.03, 0.03), w * rng.uniform(0.85, 1.15))
                     for x, y, w in stroke]
            phase = rng.uniform(0, 6)
            for n, (x, y, w) in enumerate(curve(moved)):
                r = height * OVER * 0.052 * w * (1 + 0.16 * math.sin(n * 0.21 + phase))
                px, py = (left + x * height * 0.94) * OVER, (top + y * height) * OVER
                draw.ellipse((px - r, py - r, px + r, py + r), fill=255)
        save(f"the_end_{frame}.png", canvas.resize((512, 448), Image.BOX).crop((180, 310, 332, 362)))


# ---- staff roll (U3STAFF.BIN) ----

STAFF_WIDTH, STAFF_HEIGHT = 192, 1400  # of the picture of the game
STAFF_END_LINE = 46                    # baselines: "The End" under the logo,
STAFF_FIRST_LINE, STAFF_LAST_LINE = 96, 1393  # the first and the last text
STAFF_LINES = {"h": 16, "n": 16, "t": 16, "s": 16, "i": 14.5}  # height of a line, for each kind
STAFF_AFTER_HEADINGS = 4               # more room between the last heading and the names


def draw_staff():
    with open(os.path.join(HERE, "staff.txt"), encoding="utf-8") as f:
        rows = [row.rstrip("\n") for row in f if not row.startswith("#")]
    canvas = Image.new("L", (STAFF_WIDTH * 2 * OVER, STAFF_HEIGHT * 2 * OVER))
    draw = ImageDraw.Draw(canvas)
    f = font("staff", round(23.5 * OVER))
    unit = 2 * OVER

    def put(text, x, y):
        if x < 0 or x + f.getlength(text) > canvas.width:
            sys.exit(f"too wide: {text}")
        put_text(draw, f, x, y * unit, text)

    # places without the space between the groups, and in which group a row is
    places, place, group, last = [], 0, 0, None
    for row in rows:
        if not row:
            group += 1
            last = None
            continue
        kind, text = row[0], row[2:].strip()
        if last:
            place += STAFF_LINES[kind] + (STAFF_AFTER_HEADINGS if last == "h" and kind != "h" else 0)
        places.append((place, group, kind, text))
        last = kind
    gap = (STAFF_LAST_LINE - STAFF_FIRST_LINE - place) / group
    print(f"staff roll: {gap:.1f} lines from group to group")
    middle = canvas.width / 2
    for place, group, kind, text in places:
        y = STAFF_FIRST_LINE + round(place + group * gap)
        if kind == "t":
            for part, x in zip(text.split("|"), (0.27, 0.73)):
                put(part.strip(), canvas.width * x - f.getlength(part.strip()) / 2, y)
        elif kind == "s":
            put(text, 4 * unit, y)
        elif kind == "i":
            label, name = (part.strip() for part in text.split("|"))
            put(label, 12 * unit, y)
            put(name, 74 * unit, y)
        else:
            put(text, middle - f.getlength(text) / 2, y)
    big = font("staff", round(29 * OVER))
    put_text(draw, big, 163 * unit - big.getlength("The End"), STAFF_END_LINE * unit, "The End")
    save("staff.png", canvas.resize((STAFF_WIDTH * 2, STAFF_HEIGHT * 2), Image.BOX))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    draw_captions()
    draw_exit_caption()
    draw_title()
    draw_the_end()
    draw_staff()
