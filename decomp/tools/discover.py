#!/usr/bin/env python3
"""Finds the ARM9 code of a DS ROM without symbols: which bytes of the main program,
its autoload blocks and its overlays are ARM code, Thumb code or data.

The decompilation-based recompilers know this from the linker's mapping symbols; here it
is worked out from the code itself, by recursive descent: decoding starts at addresses
known to be code and follows every branch and call, stopping at returns and jumps.
Addresses known to be code are the entry point, the overlays' static initializers,
function prologues, values in literal pools and data that point at code which decodes
cleanly, and code the game ran in an earlier session without recompiled code for it
(user/recomp/missed.txt, written by the program).

Nothing here has to be perfect: the runtime enters recompiled code only after comparing
its bytes with memory, every recompiled instruction checks its own opcode, and code that
was not found runs on the interpreter. Missing code only costs speed; data taken for
code only costs size.
"""
import struct

# ---------------------------------------------------------------- sections


class Section:
    """A block of ARM9 code and data at a fixed address: the main program, an autoload
    block or an overlay."""

    def __init__(self, name, base, image, kind):
        self.name = name
        self.base = base
        self.image = image
        self.end = base + len(image)
        self.kind = kind            # 'main', 'itcm', 'auto', 'overlay' or 'bios'
        self.code = {}              # address -> 0 (ARM) or 1 (Thumb), every decoded instruction
        self.data = set()           # word addresses read as literals
        self.entries = set()        # addresses entered from elsewhere (calls, pointers): (addr, thumb)

    def contains(self, addr, size=1):
        return self.base <= addr and addr + size <= self.end

    def u32(self, addr):
        return struct.unpack_from('<I', self.image, addr - self.base)[0]

    def u16(self, addr):
        return struct.unpack_from('<H', self.image, addr - self.base)[0]


def sections_from_rom(rom):
    secs = [Section('main', rom.arm9_ram, rom.main[:rom.static_end - rom.arm9_ram], 'main')]
    for a in rom.autoloads:
        if not a.image:
            continue
        if 0x01FF8000 <= a.ram < 0x02000000:
            secs.append(Section('itcm', a.ram, a.image, 'itcm'))
        elif 0x02000000 <= a.ram < 0x02400000:
            secs.append(Section(f'auto_{a.ram:08X}', a.ram, a.image, 'auto'))
        # DTCM holds data only
    for o in rom.overlays:
        secs.append(Section(f'ov{o.id:03d}', o.ram, o.image, 'overlay'))
    return secs


# ---------------------------------------------------------------- decoding

def sext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


# Instruction kinds for control flow.
NORMAL, END, BRANCH, CALL, INVALID = range(5)


def arm_info(addr, opc):
    """(kind, target, target_thumb, literal) for one ARM instruction.
    kind END: no fallthrough; BRANCH: target and, if conditional, fallthrough; CALL:
    target is a function, execution continues after it."""
    cond = opc >> 28
    lit = None
    if cond == 0xF:
        if (opc & 0xFE000000) == 0xFA000000:            # BLX imm
            t = (addr + 8 + (sext(opc & 0xFFFFFF, 24) << 2) + ((opc >> 23) & 2)) & 0xFFFFFFFF
            return CALL, t, 1, None
        if (opc & 0xFD70F000) == 0xF550F000:            # PLD
            return NORMAL, None, 0, None
        return INVALID, None, 0, None
    always = cond == 0xE
    op = (opc >> 25) & 7
    if op == 5:                                          # B, BL
        t = (addr + 8 + (sext(opc & 0xFFFFFF, 24) << 2)) & 0xFFFFFFFF
        if opc & (1 << 24):
            return CALL, t, 0, None
        return (END if always else BRANCH), t, 0, None
    if (opc & 0x0FFFFFF0) == 0x012FFF10:                 # BX Rm
        return (END if always else NORMAL), None, 0, None
    if (opc & 0x0FFFFFF0) == 0x012FFF30:                 # BLX Rm
        return NORMAL, None, 0, None
    if (opc & 0x0E000010) == 0x06000010:                 # undefined on ARMv5
        return INVALID, None, 0, None
    if op in (6, 7):                                     # coprocessor, SWI
        if op == 7 and opc & (1 << 24):
            return NORMAL, None, 0, None                 # SWI
        if op == 7 and (opc & 0x10) and ((opc >> 8) & 0xF) == 15:
            return NORMAL, None, 0, None                 # MRC/MCR p15
        return INVALID, None, 0, None
    if op == 4:                                          # LDM/STM
        if (opc & (1 << 20)) and (opc & 0x8000):
            return (END if always else NORMAL), None, 0, None
        if not opc & 0xFFFF:
            return INVALID, None, 0, None
        return NORMAL, None, 0, None
    if op in (2, 3):                                     # LDR/STR
        rd, rn = (opc >> 12) & 0xF, (opc >> 16) & 0xF
        load = bool(opc & (1 << 20))
        if op == 2 and rn == 15 and load and (opc & (1 << 24)) and not (opc & (1 << 21)):
            off = opc & 0xFFF
            lit = (addr + 8 + (off if opc & (1 << 23) else -off)) & 0xFFFFFFFF
            if opc & (1 << 22):
                lit = None                               # LDRB: not a word
        if load and rd == 15:
            return (END if always else NORMAL), None, 0, lit
        return NORMAL, None, 0, lit
    # data processing, multiplies, misc (op 0, 1)
    if op == 0 and (opc & 0x90) == 0x90:                 # multiplies, swaps, halfword transfers
        if (opc & 0x60) == 0:                            # MUL/MLA/UMULL.../SWP
            return NORMAL, None, 0, None
        rd = (opc >> 12) & 0xF
        if (opc & (1 << 20)) and rd == 15:               # LDRH etc. to PC
            return INVALID, None, 0, None
        return NORMAL, None, 0, None
    dp = (opc >> 21) & 0xF
    s = bool(opc & (1 << 20))
    rd = (opc >> 12) & 0xF
    if 8 <= dp <= 11 and not s:                          # MRS/MSR, CLZ, QADD, BKPT...
        return NORMAL, None, 0, None
    if rd == 15 and not (8 <= dp <= 11):
        return (END if always else NORMAL), None, 0, None
    return NORMAL, None, 0, None


def thumb_info(addr, op, nxt):
    """(kind, target, target_thumb, literal, size) for one Thumb instruction; nxt is the
    following halfword (for BL pairs) or None."""
    top = op >> 11
    if top == 0x1E:                                      # BL/BLX prefix
        if nxt is None or (nxt >> 11) not in (0x1F, 0x1D):
            return INVALID, None, 0, None, 2
        off = (sext(op & 0x7FF, 11) << 12) + ((nxt & 0x7FF) << 1)
        t = (addr + 4 + off) & 0xFFFFFFFF
        if (nxt >> 11) == 0x1D:                          # BLX: to ARM
            if nxt & 1:
                return INVALID, None, 0, None, 2
            return CALL, t & ~3, 0, None, 4
        return CALL, t, 1, None, 4
    if top in (0x1D, 0x1F):                              # a lone BL suffix
        return INVALID, None, 0, None, 2
    if top == 0x1C:                                      # B
        return END, (addr + 4 + (sext(op & 0x7FF, 11) << 1)) & 0xFFFFFFFF, 1, None, 2
    if (op >> 12) == 0xD:
        cond = (op >> 8) & 0xF
        if cond == 0xE:
            return INVALID, None, 0, None, 2
        if cond == 0xF:                                  # SWI
            return NORMAL, None, 0, None, 2
        return BRANCH, (addr + 4 + (sext(op & 0xFF, 8) << 1)) & 0xFFFFFFFF, 1, None, 2
    if (op & 0xFF00) == 0x4700:                          # BX / BLX Rm
        if op & 7:
            return INVALID, None, 0, None, 2
        if op & 0x80:
            return NORMAL, None, 0, None, 2
        return END, None, 0, None, 2
    if (op & 0xFC00) == 0x4400:                          # hi register ADD/CMP/MOV
        sub = (op >> 8) & 3
        rd = (op & 7) | ((op >> 4) & 8)
        if sub != 1 and rd == 15:
            return END, None, 0, None, 2
        return NORMAL, None, 0, None, 2
    if (op & 0xF800) == 0x4800:                          # LDR Rd, [PC, #imm]
        lit = ((addr + 4) & ~3) + ((op & 0xFF) << 2)
        return NORMAL, None, 0, lit, 2
    if (op & 0xF000) == 0xB000:
        if (op & 0xFF00) == 0xBD00:                      # POP {.., PC}
            return END, None, 0, None, 2
        if (op & 0xFF00) in (0xB000, 0xB400, 0xB500, 0xBC00, 0xBE00):
            return NORMAL, None, 0, None, 2
        return INVALID, None, 0, None, 2
    return NORMAL, None, 0, None, 2


# ---------------------------------------------------------------- the search

def overlaps(sec, addr, thumb):
    """Whether an instruction at addr would share bytes with one decoded in the other mode
    (an ARM instruction covers two halfwords). Only one of them can be code; the first
    found stays, and chunks never overlap."""
    if thumb:
        return addr % 4 == 2 and sec.code.get(addr - 2) == 0
    return sec.code.get(addr + 2) == 1

class Finder:
    def __init__(self, sections):
        self.sections = sections
        self.fixed = [s for s in sections if s.kind != 'overlay']
        self.work = []
        self.pointers = []          # (value, from section) candidates found in literals
        self.rejected = 0

    def owners(self, addr, frm):
        """The sections an address reached from section frm can be in: frm itself, else
        the always-present code, else every overlay loaded there."""
        if frm is not None and frm.contains(addr):
            return [frm]
        for s in self.fixed:
            if s.contains(addr):
                return [s]
        return [s for s in self.sections if s.kind == 'overlay' and s.contains(addr)]

    def add(self, addr, thumb, frm, trusted, entry=True):
        for sec in self.owners(addr, frm):
            if not sec.contains(addr, 2 if thumb else 4):
                continue
            if thumb and sec.kind == 'overlay':         # the game's overlays are all ARM code
                continue
            if not trusted and not self.probe(sec, addr, thumb):
                self.rejected += 1
                continue
            if entry:
                sec.entries.add((addr, thumb))
            self.work.append((sec, addr, thumb))

    def probe(self, sec, addr, thumb, limit=400):
        """Whether code at addr decodes cleanly up to its first unconditional jump or
        return, without running into data or into code decoded in the other mode."""
        n = 0
        while n < limit:
            if not sec.contains(addr, 2 if thumb else 4):
                return False
            if addr in sec.data or (addr & ~3) in sec.data:
                return False
            known = sec.code.get(addr)
            if known is not None:
                return known == thumb
            if overlaps(sec, addr, thumb):
                return False
            if thumb:
                op = sec.u16(addr)
                nxt = sec.u16(addr + 2) if sec.contains(addr + 2, 2) else None
                kind, _, _, _, size = thumb_info(addr, op, nxt)
            else:
                if addr & 3:
                    return False
                kind = arm_info(addr, sec.u32(addr))[0]
                size = 4
            if kind == INVALID:
                return False
            if kind == END:
                return True
            addr += size
            n += 1
        return True

    def run(self):
        while self.work:
            sec, addr, thumb = self.work.pop()
            self.descend(sec, addr, thumb)

    def descend(self, sec, addr, thumb):
        prev = None
        while True:
            if not sec.contains(addr, 2 if thumb else 4):
                return
            known = sec.code.get(addr)
            if known is not None:
                return                      # already decoded (in either mode)
            if overlaps(sec, addr, thumb):
                return                      # inside an instruction decoded in the other mode
            if thumb:
                op = sec.u16(addr)
                nxt = sec.u16(addr + 2) if sec.contains(addr + 2, 2) else None
                kind, target, tthumb, lit, size = thumb_info(addr, op, nxt)
            else:
                if addr & 3:
                    return
                op = sec.u32(addr)
                kind, target, tthumb, lit = arm_info(addr, op)
                size = 4
            if kind == INVALID:
                return
            sec.code[addr] = thumb
            if size == 4 and thumb:
                sec.code[addr + 2] = thumb      # the BL suffix
            if lit is not None and sec.contains(lit, 4):
                sec.data.add(lit)
                self.pointers.append((sec.u32(lit), sec))
            if target is not None:
                if kind == CALL:
                    self.add(target, tthumb, sec, trusted=True)
                else:
                    self.add(target, tthumb, sec, trusted=True, entry=False)
            if not thumb and (op & 0x0FFFFFF0) == 0x008FF100:
                # add pc, pc, rX, lsl #2: a table of branches follows the next instruction
                t = addr + 8
                while sec.contains(t, 4) and (sec.u32(t) & 0xFF000000) == 0xEA000000:
                    self.add(t, 0, sec, trusted=True, entry=False)
                    t += 4
            if kind == END:
                # mov lr, pc / bx rX (an indirect call): execution comes back after it.
                if not thumb and prev == 0xE1A0E00F:
                    addr += size
                    prev = op
                    continue
                return
            prev = op
            addr += size


BIOS_BASE = 0xFFFF0000


def find_code(rom, missed=(), bios=None):
    """Decodes the ROM's ARM9 code. missed: (section name, address, thumb) the program
    found running without recompiled code. bios: the ARM9 BIOS the program runs (melonDS's
    free one), decoded from its eight exception vectors. Returns the sections, with code,
    data and entries filled in."""
    secs = sections_from_rom(rom)
    if bios:
        secs.append(Section('bios9', BIOS_BASE, bios, 'bios'))
    by_name = {s.name: s for s in secs}
    f = Finder(secs)
    main = by_name['main']
    f.add(rom.arm9_entry, 0, main, trusted=True)
    f.add(rom.autoload_hook, 0, main, trusted=True)
    if bios:
        for v in range(8):
            f.add(BIOS_BASE + 4 * v, 0, by_name['bios9'], trusted=True)
    for o in rom.overlays:
        sec = by_name[f'ov{o.id:03d}']
        for p in range(o.sinit[0], o.sinit[1], 4):
            if sec.contains(p, 4):
                v = sec.u32(p)
                if v:
                    f.add(v & ~1, v & 1, sec, trusted=False)
    for name, addr, thumb in missed:
        if name in by_name:
            f.add(addr, thumb, by_name[name], trusted=True)
    f.run()

    # Function prologues: stmdb sp!, {..., lr} in ARM.
    for sec in secs:
        for off in range(0, len(sec.image) - 3, 4):
            w = struct.unpack_from('<I', sec.image, off)[0]
            if (w & 0xFFFF4000) == 0xE92D4000:
                a = sec.base + off
                if a not in sec.code:
                    f.add(a, 0, sec, trusted=False)
    f.run()

    # Pointers: literal pool values first (the code itself loads them), then every word of
    # every section that points at code which decodes cleanly. Repeated until nothing new
    # is found, as new code brings new literal pools.
    done = set()
    while True:
        cands = list(f.pointers)
        f.pointers = []
        for sec in secs:
            for off in range(0, len(sec.image) - 3, 4):
                a = sec.base + off
                if a in sec.code:
                    continue
                cands.append((struct.unpack_from('<I', sec.image, off)[0], sec))
        new = 0
        for v, frm in cands:
            if v & 3 == 2 or not (0x01FF8000 <= v < 0x02400000 or (bios and BIOS_BASE <= v < BIOS_BASE + len(bios))):
                continue
            key = (v, frm.name)
            if key in done:
                continue
            done.add(key)
            thumb = v & 1
            addr = v & ~1
            before = len(f.work)
            f.add(addr, thumb, frm, trusted=False)
            new += len(f.work) - before
        f.run()
        if not new and not f.pointers:
            break
    return secs


def code_ranges(sec):
    """Maximal runs of decoded instructions of one mode: (start, end, thumb)."""
    out = []
    for addr in sorted(sec.code):
        thumb = sec.code[addr]
        if out and out[-1][1] == addr and out[-1][2] == thumb:
            out[-1][1] = addr + (2 if thumb else 4)
        else:
            out.append([addr, addr + (2 if thumb else 4), thumb])
    return [tuple(r) for r in out]


if __name__ == '__main__':
    import os
    import sys
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    from ndsrom import Rom
    rom = Rom(sys.argv[1])
    secs = find_code(rom)
    total = 0
    for s in secs:
        n_arm = sum(1 for v in s.code.values() if not v)
        n_thumb = sum(1 for v in s.code.values() if v)
        total += n_arm + n_thumb
        print(f'{s.name:16s} {s.base:08X} {len(s.image):#8x}: {n_arm:6d} ARM, {n_thumb:6d} Thumb, '
              f'{len(code_ranges(s)):5d} ranges, {len(s.entries):5d} entries, '
              f'{100.0 * (4 * n_arm + 2 * n_thumb) / max(1, len(s.image)):5.1f}% code')
    print(f'{total} instructions')
