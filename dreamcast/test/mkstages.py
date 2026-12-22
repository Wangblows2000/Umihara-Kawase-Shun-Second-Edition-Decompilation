#!/usr/bin/env python3
"""Makes a script for lrrun that plays every stage with made-up input (the same on both systems).

  mkstages.py DIR [--frames 900] [--stages 0-63] [--seed 1]

The demo of the title is used for it: the script puts a replay into gReplayLoadBuffer, lets kDemoReplays point to it and
waits for the end. The replay is a plausible mix of walking, jumps, casts, reeling and swinging."""
import argparse
import os
import random
import struct

# seeds with a long life of the player; seed 1 where nothing stands here. Stage 5 with seed 1 ends in FatalError in the
# original, too.
SEEDS = {5: 4, 6: 3, 8: 6, 9: 5, 11: 2, 21: 3, 23: 4, 24: 5, 25: 3, 27: 4, 28: 2, 29: 3, 31: 5, 32: 5, 37: 3, 39: 4,
         40: 2, 41: 3, 42: 2, 43: 4, 47: 3, 51: 4, 53: 5, 55: 3, 56: 2}

L2, R2, L1, R1, CANCEL, CONFIRM, UP, RIGHT, DOWN, LEFT = 1, 2, 4, 8, 0x40, 0x80, 0x1000, 0x2000, 0x4000, 0x8000


def pads(rnd, frames):
    """[(pad, frames)]"""
    out, total = [(0, 20)], 20

    def add(pad, n):
        nonlocal total
        out.append((pad, n))
        total += n

    while total < frames:
        way = rnd.choice((LEFT, RIGHT))
        k = rnd.randrange(9)
        if k <= 1:
            add(way, rnd.randrange(10, 60))
        elif k == 2:
            add(way, rnd.randrange(5, 20))
            add(way | CANCEL, rnd.randrange(2, 20))
            add(way, rnd.randrange(5, 30))
        elif k <= 6: # cast, wait for the hook, reel in, swing, let go
            aim = rnd.choice((0, UP, UP, way, R1, L1, UP | way, DOWN, R2, L2))
            if aim in (R1, L1, R2, L2):
                add(aim, rnd.randrange(2, 5))
            else:
                add(aim, 2)
                add(aim | CONFIRM, rnd.randrange(2, 6))
            add(0, rnd.randrange(10, 30))
            for _ in range(rnd.randrange(1, 6)):
                add(rnd.choice((UP, UP, DOWN, LEFT, RIGHT, UP | way, 0)), rnd.randrange(5, 40))
            if rnd.random() < 0.4:
                add(way | CANCEL, 4)
            add(CONFIRM, 3)
        elif k == 7:
            add(rnd.choice((UP, DOWN)), rnd.randrange(5, 50))
        else:
            add(0, rnd.randrange(5, 30))
    return out


def replay(stage, items):
    data = []
    for pad, n in items:
        data += [pad, n - 1]
    return struct.pack(f'<{4 + len(data)}H', 0, 4 + len(data), stage, 0, *data)


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('dir')
    p.add_argument('--frames', type=int, default=900)
    # the others are empty entries of the table
    p.add_argument('--stages', default='0-9,11-15,18-25,27-56', help='like 0-5,9')
    p.add_argument('--seed', type=int, default=0, help='another seed for all stages (default: SEEDS)')
    a = p.parse_args()
    os.makedirs(a.dir, exist_ok=True)
    stages = []
    for part in a.stages.split(','):
        x, _, y = part.partition('-')
        stages += range(int(x), int(y or x) + 1)
    lines = ['# made by mkstages.py', 'until gTitleState==1 3000', 'trace stages']
    for stage in stages:
        seed = a.seed or SEEDS.get(stage, 1)
        items = pads(random.Random(seed * 1000 + stage), a.frames)
        with open(os.path.join(a.dir, f'{stage:02}.bin'), 'wb') as f:
            f.write(replay(stage, items))
        lines += ['until gTitleState==1 3000', f'pokefile gReplayLoadBuffer {stage:02}.bin']
        lines += [f'poke kDemoReplays+{4 * k}:u32 gReplayLoadBuffer' for k in range(4)]
        lines += ['poke gTitleSlideOffset 0', 'until gTitleState==2 60', 'poke gTitleTimer 600',
                  'until gStageFlags&0x2000 1200', 'until gStageFrameCount==1 1500', f'log stage {stage}',
                  'until gStageFrameCount==200 400', f'shot stage{stage:02}_200',
                  # no ranking behind the stage: with 1 of 5 random numbers RankingShow of the original takes a picture
                  # that REG.BIN does not have and hangs. The four real demos never lead to such a number.
                  f'until gStageEndTimer==5||gTitleSlideOffset==177 {a.frames * 2 + 3000}',
                  'if gStageEndTimer==5 press start 2',
                  'until gTitleSlideOffset==177 3000']
    with open(os.path.join(a.dir, 'stages.txt'), 'w') as f:
        f.write('\n'.join(lines) + '\n')


if __name__ == '__main__':
    main()
