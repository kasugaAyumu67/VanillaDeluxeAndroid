#!/usr/bin/env python3
"""Lee del juego ORIGINAL (RAM de melonDS en una zona) todas las constantes documentadas en
NSMB-Code-Reference (MammaMiaTeam): líneas "// 0212xxxx" seguidas de "static const TIPO nombre[N];".
  python3 tools/emu/constantes.py RAM.bin [filtro]   ->  clase.nombre = valores (fx32 en px)
RAM.bin: volcado de 0x02000000 (4 MiB) con el comando "dump" del arnés dentro de un nivel."""
import os, re, struct, sys
REF = os.environ.get('NSMB_REF', '/home/claude/ref/NSMB-Code-Reference/include')
STRUCTS = {  # estructuras de NSMB-Code-Reference: tamaño y decodificación (px)
    'AcConfig': (0x1C, lambda b: 'caja x%.4g y%.4g medio-ancho %.4g medio-alto %.4g' % tuple(int.from_bytes(b[i:i + 4], 'little', signed=True) / 4096 for i in (0, 4, 8, 12))),
    'PointSensor': (12, lambda b: 'punto x%.4g y%.4g' % tuple(int.from_bytes(b[i:i + 4], 'little', signed=True) / 4096 for i in (4, 8))),
    'LineSensorH': (16, lambda b: 'línea H %.4g..%.4g y%.4g' % tuple(int.from_bytes(b[i:i + 4], 'little', signed=True) / 4096 for i in (4, 8, 12))),
    'LineSensorV': (16, lambda b: 'línea V %.4g..%.4g x%.4g' % tuple(int.from_bytes(b[i:i + 4], 'little', signed=True) / 4096 for i in (4, 8, 12))),
}
SIZES = {'fx32': 4, 's32': 4, 'u32': 4, 'u16': 2, 's16': 2, 'u8': 1, 's8': 1, 'bool': 1, 'bool32': 4}


def main():
    ram = open(sys.argv[1], 'rb').read()
    sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
    from ndsrom import Rom
    ovs = {o['id']: o for o in Rom(os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')).overlays9()}
    filt = sys.argv[2].lower() if len(sys.argv) > 2 else ''
    for dp, _, fs in os.walk(REF):
        for f in sorted(fs):
            if not f.endswith('.hpp'):
                continue
            path = os.path.join(dp, f)
            txt = open(path, encoding='utf-8', errors='ignore').read()
            mo = re.search(r'/ov(\d+)/', path)
            ov = ovs.get(int(mo.group(1))) if mo else None  # constantes de un overlay: del ROM, no de la RAM
            cls = (re.findall(r'class (\w+)\s*(?::|\{)', txt) or [f[:-4]])[0]
            for m in re.finditer(r'//\s*(0[0-9A-Fa-f]{7})\s*\n\s*static const (\w+) (\w+)(?:\[(\d+)\])?(?:\[(\d+)\])?;', txt):
                addr, typ, name = int(m.group(1), 16), m.group(2), m.group(3)
                n = int(m.group(4) or 1) * int(m.group(5) or 1)
                key = '%s.%s' % (cls, name)
                if filt and filt not in key.lower():
                    continue
                st = STRUCTS.get(typ.split('::')[-1]) or STRUCTS.get(typ)
                if st and 0x2000000 <= addr < 0x2400000:
                    src, o = (ov['data'], addr - ov['ram']) if ov and ov['ram'] <= addr < ov['ram'] + len(ov['data']) else (ram, addr - 0x2000000)
                    print('%-46s = %s' % (key, ' ; '.join(st[1](src[o + i * st[0]:o + (i + 1) * st[0]]) for i in range(min(n, 8)))))
                    continue
                if typ not in SIZES or not (0x2000000 <= addr < 0x2400000):
                    print("%-46s @%08x (%s, sin leer)" % (key, addr, typ), flush=True)
                    continue
                sz = SIZES[typ]
                src, o = (ov['data'], addr - ov['ram']) if ov and ov['ram'] <= addr < ov['ram'] + len(ov['data']) else (ram, addr - 0x2000000)
                vals = []
                for i in range(min(n, 32)):
                    raw = src[o + i * sz:o + (i + 1) * sz]
                    v = int.from_bytes(raw, 'little', signed=typ in ('fx32', 's32', 's16', 's8'))
                    vals.append(round(v / 4096, 5) if typ == 'fx32' else v)
                print('%-46s = %s' % (key, vals if n > 1 else vals[0]))


if __name__ == '__main__':
    main()
