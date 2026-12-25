#!/usr/bin/env python3
"""Lee del ROM las constantes de un actor que documenta NSMB-Code-Reference (sin emulador).

  python3 tools/refconst.py <texto del nombre del .hpp> [ROM] [carpeta de NSMB-Code-Reference]

Busca en include/nsmb/game/stage/actors/ovNN/<nombre>.hpp las líneas
  // 0215182C
  static const fx32 verticalShootOffsets[2];
y lee esos valores del ARM9 o del overlay NN del ROM del jugador. fx32 se muestra /4096.
La referencia se clona con: git clone --depth 1 https://github.com/MammaMiaTeam/NSMB-Code-Reference
"""
import glob, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ndsrom import Rom, blz

ROM = sys.argv[2] if len(sys.argv) > 2 else os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')
REF = sys.argv[3] if len(sys.argv) > 3 else os.environ.get('NSMB_REF', '/home/claude/ncr')
SIZES = {'fx32': 4, 's32': 4, 'u32': 4, 'fx16': 2, 's16': 2, 'u16': 2, 's8': 1, 'u8': 1, 'bool': 1}


def main():
    pat = sys.argv[1].lower()
    r = Rom(ROM)
    ovs = {o['id']: o for o in r.overlays9()}
    a9off, a9ram, a9size = struct.unpack_from('<I', r.d, 0x20)[0], struct.unpack_from('<I', r.d, 0x28)[0], struct.unpack_from('<I', r.d, 0x2C)[0]
    arm9 = r.d[a9off:a9off + a9size]
    for f in sorted(glob.glob(os.path.join(REF, 'include/nsmb/game/stage/actors/*/*.hpp'))):
        if pat not in os.path.basename(f).lower():
            continue
        ov = int(re.search(r'ov(\d+)', f).group(1))
        lines = open(f, encoding='utf-8', errors='replace').read().splitlines()
        print('==', os.path.relpath(f, REF), 'overlay', ov)
        for i, l in enumerate(lines):
            m = re.match(r'\s*static const (\w+) (\w+)((?:\[\d+\])*);(.*)', l)
            if not m or i == 0:
                continue
            am = re.match(r'\s*//\s*([0-9A-Fa-f]{8})', lines[i - 1])
            if not am or m.group(1) not in SIZES:
                continue
            addr = int(am.group(1), 16)
            n = 1
            for d in re.findall(r'\[(\d+)\]', m.group(3)):
                n *= int(d)
            sz = SIZES[m.group(1)]
            o = ovs.get(ov)
            if o and o['ram'] <= addr < o['ram'] + len(o['data']):
                buf, base = o['data'], o['ram']
            elif a9ram <= addr < a9ram + len(arm9):
                buf, base = arm9, a9ram
            else:
                print('  %-28s ?' % m.group(2))
                continue
            fmt = {4: 'i' if m.group(1) != 'u32' else 'I', 2: 'h' if m.group(1)[0] != 'u' else 'H', 1: 'b' if m.group(1) == 's8' else 'B'}[sz]
            vals = struct.unpack_from('<%d%s' % (n, fmt), buf, addr - base)
            if m.group(1) in ('fx32', 'fx16'):
                vals = [round(v / 4096, 4) for v in vals]
            print('  %-28s %s %s' % (m.group(2), list(vals), m.group(4).strip()))


if __name__ == '__main__':
    main()
