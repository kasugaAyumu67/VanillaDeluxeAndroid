"""What is known about a stretch of code, to write a unit from: annotated instructions, callers and data.

  brief.py MODULE FIRST [LAST]    writes build/brief/MODULE_FIRST.txt (git-ignored: it is the game's code)
"""
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402

from game import ROOT, Game  # noqa: E402

ARM = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM | capstone.CS_MODE_V5 if hasattr(capstone, 'CS_MODE_V5') else capstone.CS_MODE_ARM)
THUMB = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB)


def words(game, f):
    """(address, instruction text, note) for one function; literal pool words are shown as data."""
    s = game.sections[f.module]
    pool, a, end, out = set(), f.addr, f.addr + f.size, []
    step = 2 if f.thumb else 4
    while a < end:
        if a in pool or (a & ~3) in pool:
            v = s.u32(a & ~3)
            out.append((a & ~3, f'.word 0x{v:08X}', game.name_of(v, f.module) or ''))
            a = (a & ~3) + 4
            continue
        raw = s.image[a - s.base:a - s.base + 4]
        ins = next((THUMB if f.thumb else ARM).disasm(raw, a, 1), None)
        if ins is None:
            out.append((a, f'.word 0x{struct.unpack("<I", raw.ljust(4, bytes(1)))[0]:08X}', '?'))
            a += step
            continue
        note = ''
        m = re.search(r'\[pc, #(-?)(0x[0-9a-f]+|\d+)\]|\[pc\]', ins.op_str)
        if m and ins.mnemonic.startswith('ldr'):
            off = int(m.group(2), 0) * (-1 if m.group(1) else 1) if m.group(2) else 0
            lit = ((a + 4) & ~3) + off if f.thumb else a + 8 + off
            if s.contains(lit, 4):
                pool.add(lit)
                v = s.u32(lit)
                note = f'={v:#x} {game.name_of(v, f.module) or ""}'.rstrip()
        elif ins.mnemonic[0] == 'b' and ins.op_str.startswith('#'):
            t = int(ins.op_str[1:], 0)
            if not f.addr <= t < end:
                note = game.name_of(t, f.module) or ''
        out.append((a, f'{ins.mnemonic} {ins.op_str}', note))
        a += ins.size
    return out


def callers(game, wanted):
    """Which functions call the wanted addresses directly: {address: [names]}."""
    found = {a: [] for a in wanted}
    for m, s in game.sections.items():
        for i in range(0, len(s.image) - 3, 4):
            w = struct.unpack_from('<I', s.image, i)[0]
            if w >> 24 & 15 == 11 or w >> 25 == 0x7D:
                a = s.base + i
                t = a + 8 + ((w & 0xFFFFFF) - ((w & 0x800000) << 1)) * 4
                if w >> 25 == 0x7D:
                    t += w >> 23 & 2
                if t in found:
                    f = game.function_at(m, a)
                    if f and f.name not in found[t]:
                        found[t].append(f.name)
    return found


def main():
    game = Game()
    module, first = sys.argv[1], int(sys.argv[2], 16)
    last = int(sys.argv[3], 16) if len(sys.argv) > 3 else first
    fs = [f for f in game.functions if f.module == module and first <= f.addr <= last]
    who = callers(game, {f.addr for f in fs})
    path = os.path.join(ROOT, 'build', 'brief', f'{module}_{first:08X}.txt')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='\n') as out:
        for f in fs:
            c = who[f.addr]
            out.write(f'\n== {f.addr:08X} {f.name}  ({f.size} bytes{", Thumb" if f.thumb else ""})\n'
                      f'   called by {len(c)}: {", ".join(c[:5])}\n')
            for a, text, note in words(game, f):
                out.write(f'{a:08X}  {text:<38}{"; " + note if note else ""}\n')
    print(path, len(fs), 'functions')


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()
