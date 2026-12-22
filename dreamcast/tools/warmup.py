#!/usr/bin/env python3
"""Makes WARM.DAT: how each block of the program can be executed once without any effect.

    warmup.py umihara.elf umihara.map WARM.DAT [--report FILE]

Emulators with a recompiler translate a block of code when it is executed for the first time. src/warmup.c lets them do
that before the code is needed: it executes single blocks with chosen registers. This tool looks for the blocks
(everything from a place where a jump can arrive to the next branch) and executes each one symbolically. It chooses what
the registers and the variables that the block reads have to contain, so that every access goes to

  - a scratch buffer (the default of all registers and of all memory that is read is the address P in the middle of it),
  - constants of the program, only for reading,
  - variables of the program, which are listed: warmup.c saves and restores them.

and so that a jump over a register goes to a harmless place. A block for which there is no such choice, or that has an
instruction with another effect, is left out.

The file: u32 size of the part for the scratch buffer below P, u32 above P, u32 address of the code of the game, u32
its size in words, u32 checksum of it (warmup.c does nothing with another program), then the blocks (little endian, not
aligned):
  u8   distance from the last block in units of 2 bytes; 0: u32 address of the block follows, address 0 ends the file
  u8   bit 0: u16 mask of registers that are 0 instead of P
       bit 1: u8 register that is the address of the harmless place
       bit 2: u8 count, s16 each: words of the scratch buffer, distance from P with one of KIND_* in the low bits
       bit 3: u8 count, u32 each: address of a variable (32 bits) with one of KIND_* in the low bits
"""
import argparse
import re
import struct

KIND_ZERO, KIND_CODE, KIND_POINTER = 0, 1, 2   # what a word contains; in the scratch buffer KIND_POINTER: only written
SCRATCH_BELOW, SCRATCH_ABOVE = 0x2000, 0x6000  # size of the buffer on both sides of P
SPACING = 0x40                                 # register n is P + n * SPACING; memory contains P
WINDOW_BELOW, WINDOW_ABOVE = 0x100, 0x400      # words that are always restored
MASK = 0xFFFFFFFF
MAX_TRIES = 400
NO_ATOMS = frozenset()

# Object files in the order in which their code gets prepared: logo movie and title screen, what a player needs in the
# first stage, the rest of the stages, then menus. Everything else, above all KallistiOS, has been executed already or is not needed.
ORDER = (
    "movie/logo", "movie/str", "menu/title.o", "rope/", "player/", "sound/", "lib/", "audio/", "collision/", "object/", "enemy/", "gimmick/", "gfx.o", "gfx_hd.o",
    "video_memory.o", "graphics/", "map/", "hud/", "main/", "system/", "replay/", "input.o", "timer.o", "vmu_lcd.o",
    "libm.a", "libgcc.a", "hd_files.o", "boss/", "menu/title.o", "menu/ranking.o", "menu/", "ending/", "save/", "movie/",
    "libkallisti.a(vmu", "libc.a(libc_a-tz", "libc.a(libc_a-gmtime", "libc.a(libc_a-lcltime", "libc.a(libc_a-getenv")

# Buffers that the hardware reads or writes at any time
DMA_BUFFERS = ("_gReadBuffer", "_gStrSoundLeft", "_gStrSoundRight")


class Bad(Exception):
    """The block cannot be executed like this. atoms: inputs that could be changed, code: it is about a jump"""
    def __init__(self, reason, atoms=NO_ATOMS, code=False):
        super().__init__(reason)
        self.reason, self.atoms, self.code = reason, atoms, code


class Elf:
    def __init__(self, path):
        self.data = data = open(path, 'rb').read()
        offset, = struct.unpack_from('<I', data, 32)
        size, count, names = struct.unpack_from('<HHH', data, 46)
        heads = [struct.unpack_from('<10I', data, offset + i * size) for i in range(count)]
        name = lambda table, at: data[table + at:data.index(b'\0', table + at)].decode()
        self.sections = {name(heads[names][4], h[0]): h for h in heads}
        text, table = self.sections['.text'], self.sections['.symtab']
        strings = heads[table[6]][4]
        self.functions, self.buffers = {}, []
        for at in range(table[4], table[4] + table[5], 16):
            n, value, length, info, _, section = struct.unpack_from('<IIIBBH', data, at)
            kind = info & 15
            if section and section < 0xFF00:
                if text[3] <= value < text[3] + text[5] and kind in (0, 2):
                    self.functions.setdefault(value, name(strings, n))
                elif kind == 1 and name(strings, n) in DMA_BUFFERS:
                    self.buffers.append((value, value + length))
        self.text = (text[3], text[3] + text[5])
        self.constants = (text[3], self.sections['.ctors'][3])
        self.variables = (self.sections['.data'][3], self.sections['.bss'][3] + self.sections['.bss'][5])
        self.parts = [(h[3], h[3] + h[5], h[4]) for n, h in self.sections.items() if h[2] & 2 and h[1] != 8]

    def read(self, address, size):
        for start, end, offset in self.parts:
            if start <= address and address + size <= end:
                at = offset + address - start
                return int.from_bytes(self.data[at:at + size], 'little')
        return None


def signed(value, bits):
    value &= (1 << bits) - 1
    return value - (1 << bits) if value >> (bits - 1) else value


# A value is (base, number, atoms). base 0: the number itself; 1: P + number; 2: address of the harmless place;
# None: not known. atoms: the registers and words from which it was made.
UNKNOWN = (None, 0, NO_ATOMS)


def unknown(*values):
    return (None, 0, frozenset().union(*(v[2] for v in values)))


def add(a, b):
    atoms = a[2] | b[2]
    if a[0] in (0, 1) and b[0] in (0, 1) and a[0] + b[0] < 2:
        return (a[0] + b[0], (a[1] + b[1]) & MASK, atoms)
    return (None, 0, atoms)


def subtract(a, b):
    atoms = a[2] | b[2]
    if a[0] in (0, 1) and b[0] in (0, 1) and a[0] >= b[0]:
        return (a[0] - b[0], (a[1] - b[1]) & MASK, atoms)
    return (None, 0, atoms)


def number(function, *values):
    atoms = frozenset().union(*(v[2] for v in values))
    if all(v[0] == 0 for v in values):
        return (0, function(*(v[1] for v in values)) & MASK, atoms)
    return (None, 0, atoms)


def bit_and(a, b):
    if a[0] == 0 and b[0] == 1:
        a, b = b, a
    if a[0] == 1 and b[0] == 0 and b[1] >> 12 == 0xFFFFF and a[1] < 0x1000:
        return (1, a[1] & b[1], a[2] | b[2])  # P is a multiple of 4096
    if (a[0] == 0 and a[1] == 0) or (b[0] == 0 and b[1] == 0):
        return (0, 0, a[2] | b[2])
    return number(lambda x, y: x & y, a, b)


def shift_arithmetic(x, n):
    n = signed(n, 32)
    if n >= 0:
        return x << (n & 31)
    return signed(x, 32) >> ((-n & 31) or 32)


def shift_logical(x, n):
    n = signed(n, 32)
    if n >= 0:
        return x << (n & 31)
    return x >> ((-n & 31) or 32)


UNARY = {  # 6xxN
    7: lambda x: ~x, 8: lambda x: (x & 0xFFFF0000) | (x >> 8 & 0xFF) | (x & 0xFF) << 8, 9: lambda x: x << 16 | x >> 16,
    0xB: lambda x: -x, 0xC: lambda x: x & 0xFF, 0xD: lambda x: x & 0xFFFF, 0xE: lambda x: signed(x, 8),
    0xF: lambda x: signed(x, 16)}
SHIFTS = {  # 4nXX
    0x00: lambda x: x << 1, 0x01: lambda x: x >> 1, 0x20: lambda x: x << 1, 0x21: lambda x: signed(x, 32) >> 1,
    0x08: lambda x: x << 2, 0x18: lambda x: x << 8, 0x28: lambda x: x << 16, 0x09: lambda x: x >> 2,
    0x19: lambda x: x >> 8, 0x29: lambda x: x >> 16, 0x04: lambda x: x << 1 | x >> 31, 0x05: lambda x: x >> 1 | x << 31}
COMPARES = {  # 3nmX
    0x0: lambda x, y: x == y, 0x2: lambda x, y: x >= y, 0x3: lambda x, y: signed(x, 32) >= signed(y, 32),
    0x6: lambda x, y: x > y, 0x7: lambda x, y: signed(x, 32) > signed(y, 32)}


def branch(op):
    """None, or (kind, has a delay slot); kinds: cond, jump, call (both with a fixed target), dynamic, dynamic call"""
    if op & 0xF900 == 0x8900:
        return ('cond', bool(op & 0x0400))
    if op >> 12 == 0xA:
        return ('jump', True)
    if op >> 12 == 0xB:
        return ('call', True)
    if op == 0x000B or op & 0xF0FF in (0x402B, 0x0023):
        return ('dynamic', True)
    if op & 0xF0FF in (0x400B, 0x0003):
        return ('dynamic call', True)
    if op in (0x002B, 0x001B) or op >> 8 == 0xC3:
        return ('system', op == 0x002B)
    return None


def target(pc, op):
    if op & 0xF900 == 0x8900:
        return pc + 4 + signed(op, 8) * 2
    return pc + 4 + signed(op, 12) * 2


def changes_mode(op):
    """FPSCR and register banks of the FPU: how the code after it is translated depends on them"""
    return op & 0xF0FF in (0x406A, 0x4066) or op in (0xF3FD, 0xFBFD, 0xF7FD)


class Machine:
    """Executes one block; choice: what the inputs contain, if it is not P"""
    def __init__(self, elf, start, choice):
        self.elf, self.choice = elf, choice
        self.r = []
        for n in range(15):
            value = self.input(('r', n))
            self.r.append((1, n * SPACING, value[2]) if value[0] == 1 else value)
        self.r.append((1, 0, NO_ATOMS))
        self.t = UNKNOWN
        self.special = {'pr': (0, start, NO_ATOMS), 'fpul': (0, 0, NO_ATOMS), 'mach': (0, 0, NO_ATOMS),
                        'macl': (0, 0, NO_ATOMS)}
        self.memory, self.used, self.written = {}, set(), set()

    def input(self, atom):
        kind = self.choice.get(atom, KIND_POINTER)
        return ((0, 1)[kind == KIND_POINTER] if kind != KIND_CODE else 2, 0, frozenset((atom,)))

    def place(self, address, size, write):
        """the word that is accessed: ('s', offset) or ('g', address); a number: a constant of the program"""
        base, value, atoms = address
        if base is None or base == 2:
            raise Bad('unknown address', atoms)
        if value % size:
            raise Bad('address not aligned', atoms)
        if base == 1:
            value = signed(value, 32)
            if not -SCRATCH_BELOW <= value <= SCRATCH_ABOVE - size:
                raise Bad('outside of the buffer', atoms)
            return ('s', value & ~3)
        if self.elf.constants[0] <= value < self.elf.constants[1]:
            if write:
                raise Bad('writes a constant', atoms)
            return value
        if any(start <= value < end for start, end in self.elf.buffers):
            raise Bad('buffer of the hardware', atoms)
        if self.elf.variables[0] <= value < self.elf.variables[1]:
            return ('g', value & ~3)
        raise Bad('address %08X' % value, atoms)

    def load(self, address, size):
        place = self.place(address, size, False)
        if isinstance(place, int):
            value = self.elf.read(place, size)
            if value is None:
                return unknown(address)
            return (0, signed(value, size * 8) & MASK, address[2])
        self.used.add(place)
        value = self.memory.get(place)
        if value is None:
            value = self.input(place)
        if size < 4:
            if value[0] == 0 and value[1] == 0:
                return (0, 0, value[2])
            return unknown(value)
        return value

    def store(self, address, size, value):
        place = self.place(address, size, True)
        self.used.add(place)
        self.written.add(place)
        self.memory[place] = value if size == 4 else unknown(value, self.memory.get(place) or self.input(place))

    def jump(self, address):
        base, value, atoms = address
        if base == 2 or (base == 0 and self.elf.text[0] <= value < self.elf.text[1] and value % 2 == 0):
            return
        raise Bad('jump', atoms, True)

    def step(self, pc, op):
        r, s = self.r, self.special
        a, n, m, low = op >> 12, op >> 8 & 15, op >> 4 & 15, op & 15
        four = lambda x: (0, x & MASK, NO_ATOMS)
        if a == 0:
            byte = op & 0xFF
            if low in (4, 5, 6):
                self.store(add(r[0], r[n]), 1 << (low - 4), r[m])
            elif low in (0xC, 0xD, 0xE):
                r[n] = self.load(add(r[0], r[m]), 1 << (low - 0xC))
            elif low == 7:
                s['macl'] = number(lambda x, y: x * y, r[n], r[m])
            elif low == 0xF:
                self.multiply_add(n, m, 4)
            elif op in (0x0008, 0x0018):
                self.t = four(m)
            elif op in (0x0009, 0x0048, 0x0058, 0x0019):
                if op == 0x0019:
                    self.t = four(0)
            elif op == 0x0028:
                s['mach'] = s['macl'] = four(0)
            elif byte == 0x29:
                r[n] = self.t
            elif byte in (0x0A, 0x1A, 0x2A, 0x5A):
                r[n] = s[{0: 'mach', 1: 'macl', 2: 'pr', 5: 'fpul'}[m]]
            elif byte in (0x02, 0x12, 0x22, 0x6A):  # sts or stc of SR, GBR, VBR, FPSCR
                r[n] = UNKNOWN
            elif byte in (0x83, 0x93, 0xA3, 0xB3):  # cache
                self.place(r[n], 1, True)
            elif byte == 0xC3:
                self.store(r[n], 4, r[0])
            else:
                raise Bad('instruction %04X' % op)
        elif a == 1:
            self.store(add(r[n], four(low * 4)), 4, r[m])
        elif a == 2:
            if low < 3:
                self.store(r[n], 1 << low, r[m])
            elif 4 <= low <= 6:
                size = 1 << (low - 4)
                value = r[m]
                address = add(r[n], four(-size))
                self.store(address, size, value)
                r[n] = address
            elif low == 7:
                self.t = unknown(r[n], r[m])
            elif low == 8 or low == 0xC:
                self.t = number((lambda x, y: x & y == 0) if low == 8 else
                                (lambda x, y: any((x ^ y) >> i & 0xFF == 0 for i in (0, 8, 16, 24))), r[n], r[m])
            elif low == 9:
                r[n] = bit_and(r[n], r[m])
            elif low == 0xA:
                r[n] = four(0) if n == m else number(lambda x, y: x ^ y, r[n], r[m])
            elif low == 0xB:
                r[n] = r[n] if n == m else number(lambda x, y: x | y, r[n], r[m])
            elif low == 0xD:
                r[n] = number(lambda x, y: y << 16 | x >> 16, r[n], r[m])
            elif low == 0xE:
                s['macl'] = number(lambda x, y: (x & 0xFFFF) * (y & 0xFFFF), r[n], r[m])
            elif low == 0xF:
                s['macl'] = number(lambda x, y: signed(x, 16) * signed(y, 16), r[n], r[m])
            else:
                raise Bad('instruction %04X' % op)
        elif a == 3:
            if low in COMPARES:
                x, y = r[n], r[m]
                if n == m:
                    x = y = four(0)
                self.t = number(COMPARES[low], x, y)
            elif low == 4:
                r[n] = self.t = unknown(r[n], r[m])
            elif low == 5 or low == 0xD:
                s['mach'] = s['macl'] = unknown(r[n], r[m])
                if r[n][0] == 0 and r[m][0] == 0:
                    x, y = (r[n][1], r[m][1]) if low == 5 else (signed(r[n][1], 32), signed(r[m][1], 32))
                    s['macl'] = (0, x * y & MASK, r[n][2] | r[m][2])
                    s['mach'] = (0, x * y >> 32 & MASK, r[n][2] | r[m][2])
            elif low == 8:
                r[n] = four(0) if n == m else subtract(r[n], r[m])
            elif low == 0xC:
                r[n] = add(r[n], r[m])
            elif low == 0xA or low == 0xE:
                x, y, t = r[n], r[m], self.t
                if low == 0xA and n == m:
                    x = y = four(0)
                r[n] = number((lambda x, y, t: x - y - t) if low == 0xA else (lambda x, y, t: x + y + t), x, y, t)
                self.t = number((lambda x, y, t: x - y - t < 0) if low == 0xA else (lambda x, y, t: x + y + t > MASK),
                                x, y, t)
            elif low == 0xB or low == 0xF:
                r[n] = subtract(r[n], r[m]) if low == 0xB else add(r[n], r[m])
                self.t = unknown(r[n], r[m])
            else:
                raise Bad('instruction %04X' % op)
        elif a == 4:
            byte = op & 0xFF
            if byte in SHIFTS:
                self.t = (None, 0, r[n][2]) if low in (0, 1, 4, 5) else self.t
                r[n] = number(SHIFTS[byte], r[n])
            elif byte in (0x24, 0x25):
                r[n] = self.t = unknown(r[n], self.t)
            elif low == 0xC:
                r[n] = number(shift_arithmetic, r[n], r[m])
            elif low == 0xD:
                r[n] = number(shift_logical, r[n], r[m])
            elif byte == 0x10:
                r[n] = add(r[n], four(-1))
                self.t = number(lambda x: x == 0, r[n])
            elif byte in (0x11, 0x15):
                self.t = number((lambda x: signed(x, 32) >= 0) if byte == 0x11 else (lambda x: signed(x, 32) > 0), r[n])
            elif low == 0xF:
                self.multiply_add(n, m, 2)
            elif byte in (0x02, 0x12, 0x22, 0x52):
                address = add(r[n], four(-4))
                self.store(address, 4, s[{0: 'mach', 1: 'macl', 2: 'pr', 5: 'fpul'}[m]])
                r[n] = address
            elif byte in (0x62, 0x13, 0x03):  # sts.l FPSCR, stc.l GBR, SR
                r[n] = add(r[n], four(-4))
                self.store(r[n], 4, UNKNOWN)
            elif byte in (0x06, 0x16, 0x26, 0x56):
                s[{0: 'mach', 1: 'macl', 2: 'pr', 5: 'fpul'}[m]] = self.load(r[n], 4)
                r[n] = add(r[n], four(4))
            elif byte in (0x0A, 0x1A, 0x2A, 0x5A):
                s[{0: 'mach', 1: 'macl', 2: 'pr', 5: 'fpul'}[m]] = r[n]
            elif byte == 0x1B:
                self.t = unknown(self.load(r[n], 1))
                self.store(r[n], 1, UNKNOWN)
            else:
                raise Bad('instruction %04X' % op)
        elif a == 5:
            r[n] = self.load(add(r[m], four(low * 4)), 4)
        elif a == 6:
            if low < 3:
                r[n] = self.load(r[m], 1 << low)
            elif low == 3:
                r[n] = r[m]
            elif 4 <= low <= 6:
                value = self.load(r[m], 1 << (low - 4))
                r[m] = add(r[m], four(1 << (low - 4)))
                r[n] = value
            elif low == 0xA:
                x, t = r[m], self.t
                r[n] = number(lambda x, t: -x - t, x, t)
                self.t = number(lambda x, t: -x - t < 0, x, t)
            else:
                r[n] = number(UNARY[low], r[m])
        elif a == 7:
            r[n] = add(r[n], four(signed(op, 8)))
        elif a == 8:
            if n in (0, 1):
                self.store(add(r[m], four(low << n)), 1 << n, r[0])
            elif n in (4, 5):
                r[0] = self.load(add(r[m], four(low << (n - 4))), 1 << (n - 4))
            elif n == 8:
                self.t = number(lambda x: x == signed(op, 8) & MASK, r[0])
            else:
                raise Bad('instruction %04X' % op)
        elif a == 9:
            r[n] = self.load(four(pc + 4 + (op & 0xFF) * 2), 2)
        elif a == 0xC:
            value = four(op & 0xFF)
            if n == 7:
                r[0] = four((pc & ~3) + 4 + (op & 0xFF) * 4)
            elif n == 8:
                self.t = number(lambda x, y: x & y == 0, r[0], value)
            elif n == 9:
                r[0] = bit_and(r[0], value)
            elif n == 0xA:
                r[0] = number(lambda x, y: x ^ y, r[0], value)
            elif n == 0xB:
                r[0] = number(lambda x, y: x | y, r[0], value)
            else:
                raise Bad('instruction %04X' % op)
        elif a == 0xD:
            r[n] = self.load(four((pc & ~3) + 4 + (op & 0xFF) * 4), 4)
        elif a == 0xE:
            r[n] = four(signed(op, 8))
        else:
            self.float(op, n, m, low)

    def multiply_add(self, n, m, size):
        r, s = self.r, self.special
        values = []
        for i in (n, m):
            values.append(self.load(r[i], size))
            r[i] = add(r[i], (0, size, NO_ATOMS))
        s['mach'] = s['macl'] = unknown(*values)

    def float(self, op, n, m, low):
        """Numbers in the registers of the FPU are not known, but only loads and stores and FPUL matter."""
        r = self.r
        if low in (6, 8, 9):
            self.load(add(r[0], r[m]) if low == 6 else r[m], 4)
            if low == 9:
                r[m] = add(r[m], (0, 4, NO_ATOMS))
        elif low in (7, 0xA, 0xB):
            address = add(r[0], r[n]) if low == 7 else r[n] if low == 0xA else add(r[n], (0, MASK - 3, NO_ATOMS))
            self.store(address, 4, UNKNOWN)
            if low == 0xB:
                r[n] = address
        elif low in (4, 5):
            self.t = UNKNOWN
        elif low == 0xD and m in (1, 3):
            self.special['fpul'] = UNKNOWN
        elif low == 0xD and m > 9 and not (m == 0xF and n & 3 == 1) and m != 0xE:
            raise Bad('instruction %04X' % op)


class Block:
    def __init__(self, elf, start):
        self.start, self.ops, pc = start, [], start
        while True:
            op = elf.read(pc, 2)
            if op is None or pc >= elf.text[1]:
                raise ValueError('no end')
            self.ops.append((pc, op))
            pc += 2
            kind = branch(op)
            if kind:
                self.kind, slot = kind
                self.branch = self.ops[-1]
                if slot:
                    self.ops.append((pc, elf.read(pc, 2)))
                    pc += 2
                break
            if len(self.ops) > 2000:
                raise ValueError('no end')
        self.end = pc


def execute(elf, block, choice):
    machine = Machine(elf, block.start, choice)
    if block.kind == 'system':
        raise Bad('instruction %04X' % block.branch[1])
    where = None
    for pc, op in block.ops:
        if (pc, op) == block.branch:
            if block.kind.startswith('dynamic'):
                n = op >> 8 & 15
                where = machine.special['pr'] if op == 0x000B else machine.r[n]
                if op & 0xFF in (0x03, 0x23):
                    where = add(where, (0, pc + 4, NO_ATOMS))
            if 'call' in block.kind:
                machine.special['pr'] = (0, pc + 4, NO_ATOMS)
        else:
            machine.step(pc, op)
    if where is not None:
        machine.jump(where)
    return machine


def solve(elf, block):
    """a choice of inputs that works; Bad if there is none"""
    waiting, seen, error, tries = [{}], set(), None, 0
    while waiting and tries < MAX_TRIES:
        choice = waiting.pop()
        key = frozenset(choice.items())
        if key in seen:
            continue
        seen.add(key)
        tries += 1
        try:
            return execute(elf, block, choice)
        except Bad as bad:
            error = error or bad
            atoms = [atom for atom in sorted(bad.atoms, key=str) if atom not in choice]
            if bad.code:
                waiting += [{**choice, atom: KIND_CODE} for atom in atoms]
                continue
            # one of the inputs of the address stays a pointer and the others become 0, or all of them
            zero = dict.fromkeys(atoms, KIND_ZERO)
            if atoms:
                waiting.append({**choice, **zero})
            if len(atoms) > 1:
                waiting += [{**choice, **{a: k for a, k in zero.items() if a != atom}} for atom in atoms]
    raise error


def jump_table(elf, block, limit):
    """targets of a switch: a table of bytes or words whose address comes from mova, read with an index"""
    table = size = None
    for pc, op in block.ops:
        if op >> 8 == 0xC7:
            table = (pc & ~3) + 4 + (op & 0xFF) * 4
        elif op >> 12 == 0 and op & 15 in (0xC, 0xD, 0xE):
            size = 1 << ((op & 15) - 0xC)
    pc, op = block.branch
    if table is None or size is None or op & 0xF0FF != 0x0023:
        return []
    unsigned = any(o >> 12 == 6 and o & 15 in (0xC, 0xD) for _, o in block.ops)
    # GCC doubles bytes in some variants: shll or add of the register to itself after the load
    targets, at, first = [], table, limit
    double = size == 1 and any(o & 0xF0FF in (0x4000, 0x4020) or (o >> 12 == 3 and o & 15 == 0xC and o >> 8 & 15 == o >> 4 & 15)
                               for _, o in block.ops)
    while at < first:
        value = elf.read(at, size)
        value = value if unsigned else signed(value, size * 8)
        where = pc + 4 + value * (2 if double else 1)
        if where % 2 or not elf.text[0] <= where < limit or where < table - 0x4000:
            break
        targets.append(where)
        if where > at:
            first = min(first, where)
        at += size
    return targets


def constant_jump(elf, block):
    """target of a long jump: a register with a constant that is loaded in the same block"""
    pc, op = block.branch
    n = op >> 8 & 15
    if op & 0xF0FF not in (0x0023, 0x402B):
        return []
    value = None
    for at, o in block.ops:
        if at == pc:
            break
        if o >> 8 == 0x90 | n:
            value = signed(elf.read(at + 4 + (o & 0xFF) * 2, 2), 16)
        elif o >> 8 == 0xD0 | n:
            value = elf.read((at & ~3) + 4 + (o & 0xFF) * 4, 4)
    if value is None:
        return []
    return [(value + (pc + 4 if op & 0xFF == 0x23 else 0)) & MASK]


def object_files(path):
    """start and end of the code of each object file, from the map of the linker"""
    result = []
    for start, size, name in re.findall(r'^ (?:\.text\S*)?\s+0x0*([0-9a-f]+)\s+0x([0-9a-f]+) (\S+)$',
                                        open(path).read(), re.M):
        if int(size, 16):
            name = re.sub(r'.*/obj/|.*/(?=port/|game/|lib\w+\.a)', '', name)
            result.append((int(start, 16), int(start, 16) + int(size, 16), re.sub('^(port|game|en)/', '', name)))
    return sorted(result)


def find_blocks(elf, files):
    """(rank in ORDER, address of the function, its name, blocks); blocks: start -> Block"""
    starts = sorted(elf.functions)
    result = []
    for i, start in enumerate(starts):
        limit = starts[i + 1] if i + 1 < len(starts) else elf.text[1]
        file = next((f[2] for f in files if f[0] <= start < f[1]), '')
        rank = next((r for r, name in enumerate(ORDER) if file.startswith(name)), None)
        if rank is None:
            continue
        blocks, waiting = {}, [start]
        while waiting:
            at = waiting.pop()
            if at in blocks or not start <= at < limit:
                continue
            try:
                block = Block(elf, at)
            except ValueError:
                continue
            blocks[at] = block
            pc, op = block.branch
            if block.kind in ('cond', 'jump'):
                waiting.append(target(pc, op))
            if block.kind in ('cond', 'call', 'dynamic call', 'system') and op != 0x002B:
                waiting.append(block.end)
            waiting += [p + 2 for p, o in block.ops if o & 0xF0FF == 0x400E]  # ldc Rn,SR ends a block, too
            waiting += jump_table(elf, block, limit) + constant_jump(elf, block)
        result.append((rank, start, elf.functions[start], blocks))
    return sorted(result, key=lambda f: f[:2])


def own_code(elf, files):
    """address and size in words of the code of the game; KallistiOS has variables between its code"""
    names = tuple(name for name in ORDER if '.a' not in name)
    own = [f for f in files if f[2].startswith(names) and elf.text[0] <= f[0] < elf.text[1]]
    start = min(f[0] for f in own) + 3 & ~3
    return start, (max(f[1] for f in own) - start) // 4


def checksum(elf, start, words):
    """the same as in warmup.c"""
    total = 0
    for i in range(words):
        total = (total * 31 + elf.read(start + i * 4, 4)) & MASK
    return total


def encode(block, machine, last):
    out = bytearray()
    distance = (block.start - last) // 2
    if 0 < distance < 256:
        out.append(distance)
    else:
        out += b'\0' + struct.pack('<I', block.start)
    zero = sum(1 << a[1] for a, kind in machine.choice.items() if a[0] == 'r' and kind == KIND_ZERO)
    code = [a[1] for a, kind in machine.choice.items() if a[0] == 'r' and kind == KIND_CODE]
    scratch = []
    variables = []
    for place in sorted(machine.used):
        kind = machine.choice.get(place, KIND_POINTER)
        if place[0] == 'g':
            variables.append(place[1] | kind)
        elif kind != KIND_POINTER or (place in machine.written and not -WINDOW_BELOW <= place[1] < WINDOW_ABOVE):
            scratch.append(place[1] | kind)
    if len(code) > 1 or len(scratch) > 255 or len(variables) > 255:
        raise Bad('too many inputs')
    out.append((zero != 0) | (code != []) << 1 | (scratch != []) << 2 | (variables != []) << 3)
    if zero:
        out += struct.pack('<H', zero)
    out += bytes(code)
    if scratch:
        out.append(len(scratch))
        out += struct.pack('<%dh' % len(scratch), *scratch)
    if variables:
        out.append(len(variables))
        out += struct.pack('<%dI' % len(variables), *variables)
    return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('elf')
    parser.add_argument('map')
    parser.add_argument('output')
    parser.add_argument('--report')
    options = parser.parse_args()
    elf = Elf(options.elf)
    files = object_files(options.map)
    start, words = own_code(elf, files)
    out = bytearray(struct.pack('<5I', SCRATCH_BELOW, SCRATCH_ABOVE, start, words, checksum(elf, start, words)))
    last, count, left = 0, 0, 0
    report = []
    for _, start, name, blocks in find_blocks(elf, files):
        mode = any(changes_mode(op) for b in blocks.values() for _, op in b.ops)
        for at in sorted(blocks):
            block = blocks[at]
            try:
                if mode:
                    raise Bad('mode of the FPU')
                machine = solve(elf, block)
                part = encode(block, machine, last)
            except Bad as bad:
                left += 1
                report.append('- %08X %s: %s' % (at, name, bad.reason))
                continue
            out += part
            last = at
            count += 1
            report.append('+ %08X %s: %d %d %d' % (at, name, len(block.ops), len(part), len(machine.used)))
    out += b'\0' * 5
    open(options.output, 'wb').write(out)
    if options.report:
        open(options.report, 'w').write('\n'.join(report) + '\n')
    print('%s: %d blocks, %d left out, %d bytes' % (options.output, count, left, len(out)))


if __name__ == '__main__':
    main()
