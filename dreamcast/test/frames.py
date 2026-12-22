#!/usr/bin/env python3
"""Pictures and times of the frames of a run (lrrun -p).

  frames.py FILE

Lines "game COUNT READY" are written at each vertical blank of the console: gStageFrameCount, and gFlipEnabled = 1 if the
game has a frame ready and waits. While a stage is played each blank must find the next step ready.
Lines "picture NUMBER HASH NEW MICROSECONDS ALL_THREADS" are written after each frame of the emulator."""
import sys
from collections import Counter


def percentile(values, part):
    values = sorted(values)
    return values[min(len(values) - 1, int(len(values) * part))]


def main():
    steps, new, late, same = Counter(), Counter(), [], 0
    wall, cpu = [], []
    count = blank = 0
    playing = False
    picture = None
    for line in open(sys.argv[1]):
        r = line.split()
        if r[0] == "game":
            step, count = int(r[1]) - count, int(r[1])
            blank += 1
            playing = count > 1 and 0 <= step
            if playing:
                steps[step] += 1
                if step != 1:
                    late.append((blank, count))
        elif playing:
            new[int(r[3])] += 1
            same += r[2] == picture
            wall.append(int(r[4]))
            cpu.append(int(r[5]))
        if r[0] == "picture":
            picture = r[2]
    if not wall:
        sys.exit("no play in this file")
    print("vertical blanks in stages: %d, steps of the game in each: %s" % (sum(steps.values()), dict(sorted(steps.items()))))
    print("others than 1 (blank, gStageFrameCount):", late[:30])
    print("new pictures in a frame of the emulator: %s, the same as before: %d" % (dict(sorted(new.items())), same))
    for name, values in ("microseconds of the clock", wall), ("microseconds of all threads", cpu):
        print("%s: mean %.0f, median %d, 99%% %d, max %d" % (name, sum(values) / len(values), percentile(values, 0.5),
                                                            percentile(values, 0.99), max(values)))


main()
