"""Does check.py notice mistakes? Changes one instruction of our compiled functions at a time, the way a slip in the
source would (another condition, operation, constant or offset), and counts how many of the changes come out WRONG.

  selftest.py [unit] [--each N]
"""
import argparse
import concurrent.futures as cf
import os
import random
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from check import OURS, SRC, Obj, compile_unit, load_world, signatures, target_of, test, units  # noqa: E402


def spoil(w, rng):
    """The instruction with one plausible mistake, or None."""
    cond, kind = w >> 28, w >> 25 & 7
    ways = []
    if cond < 14:
        ways.append(w ^ 1 << 28)                                    # the opposite condition
        if cond >= 8:
            ways.append(w & 0x0FFFFFFF | {8: 2, 9: 3, 10: 12, 11: 13, 12: 10, 13: 11}[cond] << 28)     # > for >=
    if kind == 1 and w >> 23 & 3 != 2 and w & 0xF000 != 0xD000 and w >> 16 & 15 != 13:
        ways.append(w ^ 1)                                          # a constant off by one
    if kind == 1 and w >> 20 & 0x1F == 0x15:
        ways.append(w ^ 1)
    if kind in (0, 1) and w >> 21 & 15 in (2, 4) and not (kind == 0 and w & 0x90 == 0x90) and w >> 16 & 15 != 13:
        ways.append(w ^ 6 << 21)                                    # + for -
    if kind == 2 and w >> 16 & 15 not in (13, 15) and w >> 24 & 1:
        ways.append(w ^ 4)                                          # the field next to it
    return rng.choice(ways) if ways else None


def one(job):
    path, each = job
    obj, code, _ = compile_unit(path, True)
    out, rng = [], random.Random(1)
    if code:
        return [(path, 'does not compile')]
    from check import sane_version
    o = Obj(obj, None)
    o.sane = sane_version(path, None)
    sigs, enums = signatures(path)
    clean = bytes(o.image)
    for name, (entry, size) in o.functions().items():
        f = target_of(name, None)
        if f is None or name not in sigs or 'D0E' in name:
            continue
        spots = [(a, spoil(struct.unpack_from('<I', clean, a - OURS)[0], rng)) for a in range(entry, entry + size, 4)]
        spots = [s for s in spots if s[1] is not None]
        o.image[:] = clean
        if test(f, entry, sigs[name], enums, o, name=name, takes=load_world(f.module, o, sigs, enums))[0] == 'WRONG':
            continue
        for a, w in rng.sample(spots, min(each, len(spots))):
            o.image[:] = clean
            struct.pack_into('<I', o.image, a - OURS, w)
            takes = load_world(f.module, o, sigs, enums)
            grade, note, _ = test(f, entry, sigs[name], enums, o, name=name, takes=takes)
            out.append((name, f'+{a - entry:#x}: {struct.unpack_from("<I", clean, a - OURS)[0]:08x} -> {w:08x}', grade))
    return out


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('unit', nargs='?', default='')
    p.add_argument('--each', type=int, default=4, help='changes to a function')
    a = p.parse_args()
    noticed = missed = 0
    with cf.ProcessPoolExecutor(8) as pool:
        for res in pool.map(one, [(u, a.each) for u in units(a.unit)]):
            for name, what, grade in res:
                if grade == 'WRONG':
                    noticed += 1
                else:
                    missed += 1
                    print(f'missed: {name} {what} ({grade})')
    print(f'{noticed} of {noticed + missed} planted mistakes noticed')


if __name__ == '__main__':
    main()
