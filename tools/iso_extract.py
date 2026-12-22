"""Extract every file of a raw disc image (2352 bytes per sector, ISO 9660).
   iso_extract.py IMAGE.bin OUTDIR"""
import sys, os, struct
img, out = sys.argv[1], sys.argv[2]
f = open(img, 'rb')


def sec(n):
    f.seek(n * 2352)
    r = f.read(2352)
    if len(r) < 2352:
        return b'\0' * 2048
    return r[24:24 + 2048] if r[15] == 2 else r[16:16 + 2048]


def read(lba, size):
    d = b''
    for i in range((size + 2047) // 2048):
        d += sec(lba + i)
    return d[:size]


pvd = sec(16)
root = pvd[156:156 + 34]


def walk(lba, size, path):
    d = read(lba, size)
    i = 0
    while i < len(d):
        l = d[i]
        if l == 0:
            i = (i // 2048 + 1) * 2048
            continue
        e = d[i:i + l]
        elba = struct.unpack('<I', e[2:6])[0]
        esz = struct.unpack('<I', e[10:14])[0]
        fl = e[25]
        nl = e[32]
        name = e[33:33 + nl]
        i += l
        if name in (b'\0', b'\1'):
            continue
        name = name.decode().split(';')[0]
        p = os.path.join(path, name)
        if fl & 2:
            os.makedirs(p, exist_ok=True)
            walk(elba, esz, p)
        else:
            open(p, 'wb').write(read(elba, esz))
            print(f'{elba:6d} {esz:9d} {p}')


os.makedirs(out, exist_ok=True)
walk(struct.unpack('<I', root[2:6])[0], struct.unpack('<I', root[10:14])[0], out)
