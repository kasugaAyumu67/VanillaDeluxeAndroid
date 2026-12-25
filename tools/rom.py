#!/usr/bin/env python3
"""Buscar recursos en la ROM sin abrir Godot.

  python3 tools/rom.py ls togezo        archivos cuyo nombre contiene el texto (sin mayúsculas)
  python3 tools/rom.py names /enemy/togezo.nsbca   nombres de modelos/clips/texturas del archivo
"""
import os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ndsrom import Rom, lz

ROM = os.environ.get('FIXTURE', '/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds')


def names(d):
    """Nombres de los diccionarios Nitro (entradas de 16 bytes) de cada bloque del archivo."""
    out = []
    if d[:4] == b'LZ77':
        d = d[4:]
    if d[:1] == b'\x10':
        d = lz(d)
    pat = re.compile(rb'^[A-Za-z][A-Za-z0-9_\-]{2,15}\x00*$')
    n_blocks = struct.unpack_from('<H', d, 14)[0] if len(d) > 16 else 0
    for k in range(n_blocks):
        bo = struct.unpack_from('<I', d, 16 + 4 * k)[0]
        end = struct.unpack_from('<I', d, 16 + 4 * (k + 1))[0] if k + 1 < n_blocks else len(d)
        tag = d[bo:bo + 4].decode('latin1')
        for i in range(bo + 8, min(end, len(d)) - 15, 4):
            c = d[i:i + 16]
            if pat.match(c):
                out.append('%s %s' % (tag, c.rstrip(b'\x00').decode()))
    return sorted(set(out))


def main():
    r = Rom(ROM)
    if sys.argv[1] == 'ls':
        pat = sys.argv[2].lower()
        for p, fid in sorted(r.files.items()):
            if pat in p.lower():
                print('%-40s %7d' % (p, len(r.file_by_id(fid))))
    elif sys.argv[1] == 'names':
        print('\n'.join(names(r.get(sys.argv[2]))))


if __name__ == '__main__':
    main()
