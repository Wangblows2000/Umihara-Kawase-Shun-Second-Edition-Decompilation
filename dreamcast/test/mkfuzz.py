#!/usr/bin/env python3
"""Long test with random buttons: mkfuzz.py [SECONDS [SEED]] > fuzz.txt

Plays a new game from the title for SECONDS of game time: runs, jumps, casts the line, opens the pause and its menu,
dies, enters names, starts again. The picture is stored each minute. Uses the button names of the Dreamcast."""
import random
import sys

seconds = int(sys.argv[1]) if len(sys.argv) > 1 else 600
random.seed(int(sys.argv[2]) if len(sys.argv) > 2 else 1)
MOVES = ["left", "right", "left", "right", "up", "down", "right+up", "left+down", "-"]
ACTIONS = ["a", "a", "a", "x", "x", "x", "b", "lt", "rt"]
print("# made by mkfuzz.py\ninclude title_menu.txt\npress start 4 20")
frame = minute = 0
while frame < seconds * 60:
    move = random.choice(MOVES)
    print("pad", move)
    for _ in range(random.randint(1, 5)):
        action = random.choice(ACTIONS)
        hold = random.randint(1, 40)
        print("pad", action if move == "-" else move + "+" + action)
        print("wait", hold)
        print("pad", move)
        gap = random.randint(1, 30)
        print("wait", gap)
        frame += hold + gap
    choice = random.random()
    if choice < 0.05:
        print("pad -\npress start 4 20\npress start 4 20")
        frame += 48
    elif choice < 0.07:
        print("pad -\npress start 4 20\npress y 4 40\npress a 4 40\npress start 4 20")
        frame += 136
    if frame // 3600 > minute:
        minute = frame // 3600
        print(f"shot minute{minute:03d}")
