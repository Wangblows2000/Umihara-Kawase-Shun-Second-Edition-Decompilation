#!/usr/bin/env python3
"""Looks into the traces of lrrun and compares two of them game frame by game frame. See README.md.

  trace.py info FILE                         segments (one per run of a stage), number of frames, slow frames
  trace.py show FILE [-s SEG] [-f A[:B]] [NAME...]   values
  trace.py cmp REF NEW [-s SEG[:SEG2]] [--only NAME,..] [--ignore NAME,..] [-n N]   first difference
  trace.py addr SYMBOLS NAME...              addresses of variables (ELF, symbol_addrs.txt, nm output)
"""
import argparse
import bisect
import gzip
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.realpath(__file__))
REPO = os.environ.get('REPO') or os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')

# ---- layout of the structures, from the headers of the game ----

SIZES = {'short': (2, 1), 'u_short': (2, 0), 'int': (4, 1), 'u_int': (4, 0), 'u_char': (1, 0), 'char': (1, 1),
         'signed char': (1, 1), 'u_long': (4, 0)}


def load_structs():
    """name -> (size, [(offset, size, signed, name)]). Reading stops at the first type that is not known (packets)."""
    structs, consts = {}, {}
    for header in ('player.h', 'object.h', 'gimmick.h'):
        text = open(os.path.join(REPO, 'include/game', header), encoding='utf-8').read()
        text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
        for m in re.finditer(r'^#define (\w+) (\d+|0x[0-9A-Fa-f]+)\s*$', text, re.M):
            consts[m[1]] = int(m[2], 0)
        text = re.sub(r'^\s*#.*$', '', text, flags=re.M)
        for m in re.finditer(r'typedef struct \w*\s*\{(.*?)\}\s*(\w+)\s*;', text, re.S):
            offset, leaves, largest = 0, [], 1
            for decl in m[1].split(';'):
                decl = ' '.join(decl.split())
                if not decl:
                    continue
                if '(*' in decl or '*' in decl:
                    name = re.sub(r'.*\*\s*(\w+).*', r'\1', decl)
                    offset = (offset + 3) & ~3
                    leaves.append((offset, 4, 'p', name))
                    offset, largest = offset + 4, 4
                    continue
                w = re.match(r'(signed char|\w+) (.*)', decl)
                kind = w[1]
                if kind in SIZES:
                    size, signed = SIZES[kind]
                    sub, align = [(0, size, signed, '')], size
                elif kind in structs:
                    size, sub, align = structs[kind]
                else:
                    break
                largest = max(largest, align)
                for item in w[2].split(','):
                    item = item.strip()
                    dims = [consts[d] if d in consts else int(d, 0) for d in re.findall(r'\[(\w+)\]', item)]
                    name = item.split('[')[0]
                    count = 1
                    for d in dims:
                        count *= d
                    offset = (offset + align - 1) & -align
                    for k in range(count):
                        index = f'[{k}]' if dims else ''
                        for o, s, sg, n in sub:
                            leaves.append((offset + o, s, sg, name + index + ('.' + n if n else '')))
                        offset += size
            structs[m[2]] = ((offset + largest - 1) & -largest, leaves, largest)
    return structs


# variables that are not a (array of) short: type
TYPES = {'gPlayer': 'Player', 'gObjects': 'Object', 'gPegRows': 'PegRow', 'gLoopLifts': 'Lift', 'gLoadLifts': 'Lift',
         'gTallLoadLifts': 'Lift', 'gPistons': 'Piston', 'gPadHeld': 'u_int', 'gPadPressed': 'u_int', 'gPadRaw': 'u_int',
         'gLivePadHeld': 'int', 'gLivePadPressed': 'int', 'gActiveGimmickKinds': 'int', 'gReplayPos': 'u_short',
         'gTileAttrSpeedAccum': 'u_short', 'gRandomState': 'u_short'}
SCALARS = {'gPlayer'}
SIZES_OF_STRUCT = {'Player': 0x5B8}
OBJECT_DEF_SIZE = 0x3C
# depends on the machine, not on the game: never compared
TIMING = {'gFrameCpuTime', 'gFrameTotalTime', 'gFlipEnabled', 'gDrawBufferIndex', 'gDisplayBufferIndex', 'gObjectDefs'}
MODES = {0x100: 'lesson', 0x800: 'practice', 0x1000: 'replay', 0x2000: 'demo'}


class Trace:
    structs = None

    def __init__(self, path):
        if Trace.structs is None:
            Trace.structs = load_structs()
        data = (gzip.open if path.endswith('.gz') else open)(path, 'rb').read()
        if data[:8] != b'LRTRACE1':
            sys.exit(f'{path}: not a trace of lrrun')
        n = struct.unpack_from('<I', data, 8)[0]
        head = json.loads(data[12:12 + n])
        self.path, self.data, self.system = path, data, head['system']
        self.fields, offset = {}, 4
        for f in head['fields']:
            self.fields[f['name']] = (offset, f['len'], f['addr'])
            offset += f['len']
        self.record = offset
        self.base = 12 + n
        self.count = (len(data) - self.base) // offset
        self.leaves = {name: self.leaves_of(name) for name in self.fields}
        self.segments = self.find_segments()

    def leaves_of(self, name):
        """[(offset in the record, size, signed, name)]"""
        offset, length, _ = self.fields[name]
        kind = TYPES.get(name.split('+')[0], 'short') if '+' not in name else 'short'
        if kind in SIZES:
            size, signed = SIZES[kind]
            if length == 1:
                size = 1
            count = length // size
            return [(offset + i * size, size, signed, name + (f'[{i}]' if count > 1 else '')) for i in range(count)]
        size, sub, _ = self.structs[kind]
        if name in SCALARS:
            return [(offset + o, s, sg, f'{name}.{n}') for o, s, sg, n in sub if o + s <= length]
        return [(offset + i * size + o, s, sg, f'{name}[{i}].{n}') for i in range(length // size) for o, s, sg, n in sub]

    def value(self, record, leaf):
        o, size, signed, name = leaf
        o += self.base + record * self.record
        v = int.from_bytes(self.data[o:o + size], 'little', signed=signed == 1)
        if signed == 'p' and name.endswith('.def') and v and 'gObjectDefs' in self.fields:
            return (v - self.fields['gObjectDefs'][2]) / OBJECT_DEF_SIZE
        return v

    def raw(self, record, name):
        o, length, _ = self.fields[name]
        o += self.base + record * self.record
        return self.data[o:o + length]

    def short(self, record, name):
        if name not in self.fields: # another program than the game
            return 0
        return struct.unpack('<h', self.raw(record, name)[:2])[0]

    def emu_frame(self, record):
        return struct.unpack_from('<I', self.data, self.base + record * self.record)[0]

    def find_segments(self):
        """A segment is one run of a stage: gStageFrameCount goes up from 1. Of the records with the same count (pause,
        menus and loading afterwards) only the first one is kept."""
        segments, current = [], None
        last_stage = last_count = None
        for r in range(self.count):
            count, stage = self.short(r, 'gStageFrameCount'), self.short(r, 'gStageIndex')
            if count <= 0:
                current = None
                last_count = None
                continue
            if current is None or stage != last_stage or count < last_count:
                flags = self.short(r, 'gStageFlags') & 0x3900
                current = {'stage': stage, 'mode': MODES.get(flags, 'game'), 'frames': {}, 'counts': []}
                segments.append(current)
                last_count = None
            if last_count is None or count > last_count:
                current['frames'][count] = r
                current['counts'].append(count)
            last_stage, last_count = stage, count
        return segments

    def gaps(self, seg):
        """(count, emulated frames) of the game frames that took longer than one vertical blank"""
        out = []
        c = seg['counts']
        for a, b in zip(c, c[1:]):
            d = self.emu_frame(seg['frames'][b]) - self.emu_frame(seg['frames'][a])
            if d != b - a or b - a != 1:
                out.append((b, d, b - a))
        return out


def dead(t, r, name):
    """True for values that the game does not use in this record: free slots of objects and gimmicks, nodes of the line
    that are not in use. They keep what was there before, so they depend on what was played earlier."""
    m = re.match(r'(gObjects|gPegRows|gLoopLifts|gPistons|gLoadLifts|gTallLoadLifts)\[(\d+)\]\.(\w+)', name)
    if m:
        if m[3] == 'flags':
            return False
        size = Trace.structs[TYPES[m[1]]][0]
        return not struct.unpack_from('<H', t.raw(r, m[1]), int(m[2]) * size)[0] & 0x8000
    m = re.match(r'gPlayer\.ropeNodes\[(\d+)\]\.(\w+)', name)
    if m:
        player = t.raw(r, 'gPlayer')
        last = struct.unpack_from('<h', player, 0xA4)[0] + 1 # only a place, the end at the player
        return not struct.unpack_from('<h', player, 0x6C)[0] or int(m[1]) > last or \
            int(m[1]) == last and m[2] in ('flags', 'length', 'tileAttr', 'contactX', 'contactY')
    return False


# --loose: values that the game takes over from the stage before without a visible effect
LOOSE = {'footSink', 'floorAttr', 'ropeNodeCount', 'armFrame', 'gDoorPixelX', 'gDoorPixelY', 'gRopeStepBudget', 'castInput',
         'castStepX', 'castStepY', 'hookOffsetX', 'hookOffsetY', 'reelInput', 'reelHoldTime', 'reelFrames', 'ropeRestLength',
         'ropeLength', 'unk6E', 'lostLureX', 'lostLureY', 'lostLureVx', 'lostLureVy', 'lostLureSpin', 'gCameraXByDepth',
         'gCameraYByDepth', 'pixelX', 'pixelY', 'gSquidTurnHistory', 'prevVx', 'prevVy', 'gPadHeld', 'gPadPressed', 'gStageRunFlags'}


# --loose: a new cast does not set the flags and the attribute of node 1 (original, too), they stay from the cast before
LOOSE_NODE = ('gPlayer.ropeNodes[1].flags', 'gPlayer.ropeNodes[1].tileAttr')


def fmt(v):
    if isinstance(v, float):
        return f'type {v:g}'
    return f'{v} (0x{v & 0xFFFFFFFF:X})' if abs(v) > 9 else str(v)


def cmd_info(args):
    t = Trace(args.file)
    print(f'{t.path}: {t.system}, {t.count} records of {t.record} bytes, {len(t.segments)} segments')
    for i, s in enumerate(t.segments):
        c = s['counts']
        gaps = t.gaps(s)
        first = t.emu_frame(s['frames'][c[0]])
        text = f'  {i:2}: {s["mode"]:8} stage {s["stage"]:2}  game frames {c[0]}-{c[-1]}  from emulated frame {first}'
        if 'gFrameTotalTime' in t.fields and t.system == 'ps1':
            cpu = [t.short(r, 'gFrameCpuTime') for r in s['frames'].values()]
            text += f'  CPU lines max {max(cpu)} mean {sum(cpu) / len(cpu):.0f}'
        if gaps:
            text += f'  NOT ONE BLANK PER FRAME: {len(gaps)}, first (frame, blanks, frames) {gaps[:4]}'
        print(text)


def pick(t, names, defaults=True):
    """leaves for names: a field, a struct member "gPlayer.vx", or a prefix that ends in *"""
    out = []
    for name in names:
        hit = [l for f in t.fields for l in t.leaves[f]
               if l[3] == name or f == name or (name.endswith('*') and l[3].startswith(name[:-1])) or
               l[3].startswith(name + '[') or l[3].startswith(name + '.')]
        if not hit:
            sys.exit(f'{name} is not in {t.path}')
        out += [l for l in hit if l not in out]
    return out


def cmd_show(args):
    t = Trace(args.file)
    seg = t.segments[args.segment]
    a, _, b = args.frames.partition(':')
    names = args.names or ['gPadHeld', 'gRandomState', 'gCameraX', 'gCameraY', 'gPlayer.x', 'gPlayer.y', 'gPlayer.vx',
                           'gPlayer.vy', 'gPlayer.flags', 'gPlayer.ropeState', 'gPlayer.ropeLength']
    leaves = pick(t, names)
    if len(leaves) <= 16:
        print('frame ' + ' '.join(f'{l[3].replace("gPlayer.", ""):>12}' for l in leaves))
    for n in range(int(a), int(b or a) + 1):
        if n not in seg['frames']:
            print(f'{n:5} (not in the trace)')
            continue
        r = seg['frames'][n]
        if len(leaves) <= 16:
            print(f'{n:5} ' + ' '.join(f'{t.value(r, l):>12}' for l in leaves))
        else:
            print(f'frame {n}')
            for l in leaves:
                print(f'  {l[3]:36} {fmt(t.value(r, l))}')


def cmd_cmp(args):
    a, b = Trace(args.ref), Trace(args.new)
    names = args.only.split(',') if args.only else [f for f in a.fields if f in b.fields and f not in TIMING]
    ignore = args.ignore.split(',') if args.ignore else []
    bad = 0
    missing = [f for f in names if f not in b.fields and f not in ignore] if args.only else \
        [f for f in a.fields if f not in b.fields and f not in TIMING and f not in ignore]
    if missing:
        bad += 1
        print('not in the new trace:', ' '.join(missing))
    la, lb = pick(a, names), pick(b, names)
    byname = {l[3]: l for l in lb}
    pairs = [(l, byname[l[3]]) for l in la if l[3] in byname
             and not any(l[3] == i or l[3].startswith((i + '.', i + '[')) or re.search(r'(^|\.)' + re.escape(i) + '$', l[3])
                         for i in ignore)]
    if args.loose:
        pairs = [p for p in pairs if p[0][3].split('.')[-1].split('[')[0] not in LOOSE and p[0][3] not in LOOSE_NODE]
    # segments: the given ones, else in turn those with the same mode and stage
    if args.segment:
        x, _, y = args.segment.partition(':')
        todo = [(int(x), int(y or x))]
    else:
        todo, j = [], 0
        for i, s in enumerate(a.segments):
            k = next((k for k in range(j, len(b.segments))
                      if (b.segments[k]['stage'], b.segments[k]['mode']) == (s['stage'], s['mode'])), None)
            if k is None:
                print(f'segment {i} ({s["mode"]}, stage {s["stage"]}): not in the new trace')
                bad += 1
                continue
            todo.append((i, k))
            j = k + 1
    if not pairs or not todo:
        print('nothing to compare')
        bad += 1
    for i, k in todo:
        sa, sb = a.segments[i], b.segments[k]
        title = f'segment {i}:{k} ({sa["mode"]}, stage {sa["stage"]})'
        common = [n for n in sa['counts'] if n in sb['frames']]
        lost = [n for n in sa['counts'] if n not in sb['frames'] and n < sb['counts'][-1]]
        if lost:
            bad += 1
            print(f'{title}: {len(lost)} game frames missing in the new trace (first {lost[0]})')
        shown = 0
        for n in common:
            ra, rb = sa['frames'][n], sb['frames'][n]
            diff = []
            for x, y in pairs:
                oa, ob = a.base + ra * a.record + x[0], b.base + rb * b.record + y[0]
                if a.data[oa:oa + x[1]] == b.data[ob:ob + y[1]] and x[2] != 'p':
                    continue
                va, vb = a.value(ra, x), b.value(rb, y)
                if x[2] == 'p' and (isinstance(va, int) and isinstance(vb, int)) and bool(va) == bool(vb):
                    continue # addresses
                if va != vb and (args.all or not (dead(a, ra, x[3]) and dead(b, rb, y[3]))):
                    diff.append((x[3], va, vb))
            if diff:
                if not shown:
                    bad += 1
                    print(f'{title}: FIRST DIFFERENCE in game frame {n} of {sa["counts"][-1]} '
                          f'(emulated frame {a.emu_frame(ra)} / {b.emu_frame(rb)})')
                else:
                    print(f'  game frame {n}:')
                for name, va, vb in diff[:args.lines]:
                    print(f'    {name:36} ref {fmt(va):24} new {fmt(vb)}')
                if len(diff) > args.lines:
                    print(f'    ... {len(diff) - args.lines} more')
                shown += 1
                if shown >= args.n:
                    break
        if not shown:
            ends = '' if sa['counts'][-1] == sb['counts'][-1] else \
                f'; the reference ends at {sa["counts"][-1]}, the new one at {sb["counts"][-1]}'
            print(f'{title}: equal, {len(common)} frames, {len(pairs)} values each{ends}')
            if ends:
                bad += 1
    sys.exit(1 if bad else 0)


def symbols(path):
    data = open(path, 'rb').read()
    out = {}
    if data[:4] == b'\x7fELF':
        sh4 = struct.unpack_from('<H', data, 18)[0] == 42
        shoff, = struct.unpack_from('<I', data, 32)
        size, num = struct.unpack_from('<HH', data, 46)
        heads = [struct.unpack_from('<10I', data, shoff + i * size) for i in range(num)]
        for h in heads:
            if h[1] == 2:
                names = heads[h[6]][4]
                for o in range(h[4], h[4] + h[5], 16):
                    n, v = struct.unpack_from('<II', data, o)
                    name = data[names + n:data.index(b'\0', names + n)].decode()
                    out[name[1:] if sh4 and name.startswith('_') else name] = v
        return out
    for line in data.decode().splitlines():
        m = re.match(r'\s*(\w+)\s*=\s*0x([0-9A-Fa-f]+)', line)
        n = re.match(r'([0-9a-fA-F]+) \w (\S+)', line)
        if m:
            out[m[1]] = int(m[2], 16)
        elif n:
            out[n[2][1:] if n[2].startswith('_') else n[2]] = int(n[1], 16)
    return out


def cmd_addr(args):
    s = symbols(args.symbols)
    for n in args.names:
        print(f'{n} = 0x{s[n]:08X}' if n in s else f'{n}: not found')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest='cmd', required=True)
    q = sub.add_parser('info'); q.add_argument('file'); q.set_defaults(run=cmd_info)
    q = sub.add_parser('show'); q.add_argument('file'); q.add_argument('names', nargs='*')
    q.add_argument('-s', '--segment', type=int, default=0); q.add_argument('-f', '--frames', default='1:10')
    q.set_defaults(run=cmd_show)
    q = sub.add_parser('cmp'); q.add_argument('ref'); q.add_argument('new')
    q.add_argument('-s', '--segment'); q.add_argument('--only'); q.add_argument('--ignore')
    q.add_argument('-n', type=int, default=1, help='number of differing frames shown per segment')
    q.add_argument('--all', action='store_true', help='also free objects and unused nodes of the line')
    q.add_argument('--loose', action='store_true',
                   help='for runs with another history: without values left over from the stage before')
    q.add_argument('--lines', type=int, default=24); q.set_defaults(run=cmd_cmp)
    q = sub.add_parser('addr'); q.add_argument('symbols'); q.add_argument('names', nargs='+'); q.set_defaults(run=cmd_addr)
    args = p.parse_args()
    args.run(args)


if __name__ == '__main__':
    try:
        main()
    except BrokenPipeError:
        os._exit(0)
