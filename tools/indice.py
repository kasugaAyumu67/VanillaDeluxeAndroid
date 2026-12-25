#!/usr/bin/env python3
"""Índice del código GDScript: clase, archivo, líneas y cada función con su línea y su primera
línea de documentación. Sirve para leer solo el trozo necesario (Read con offset) en vez del archivo.

  python3 tools/indice.py              escribe INDICE.md
  python3 tools/indice.py mario        solo las funciones/archivos que contienen el texto
"""
import os, re, sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))


def scan():
    out = []
    for d in ('scripts',):
        for dp, _, fs in os.walk(os.path.join(ROOT, d)):
            for f in sorted(fs):
                if not f.endswith('.gd'):
                    continue
                p = os.path.join(dp, f)
                lines = open(p, encoding='utf-8').read().split('\n')
                cls = next((l.split()[1] for l in lines[:5] if l.startswith('class_name')), '')
                head = next((l[2:].strip() for l in lines[:8] if l.startswith('##')), '')
                funcs = []
                for i, l in enumerate(lines):
                    m = re.match(r'(static )?func (\w+)\(', l)
                    if m:
                        doc = ''
                        j = i - 1
                        while j >= 0 and lines[j].startswith('##'):
                            doc = lines[j][2:].strip()
                            j -= 1
                        funcs.append((i + 1, m.group(2), doc))
                    m = re.match(r'class (\w+)', l)
                    if m:
                        funcs.append((i + 1, 'class ' + m.group(1), ''))
                out.append((os.path.relpath(p, ROOT), cls, len(lines), head, funcs))
    return sorted(out, key=lambda x: x[0])


def main():
    data = scan()
    if len(sys.argv) > 1:
        q = sys.argv[1].lower()
        for path, cls, n, head, funcs in data:
            hit = q in path.lower() or q in cls.lower()
            for ln, name, doc in funcs:
                if hit or q in name.lower() or q in doc.lower():
                    print('%s:%d %s  %s' % (path, ln, name, doc[:80]))
        return
    with open(os.path.join(ROOT, 'INDICE.md'), 'w', encoding='utf-8') as o:
        o.write('# Índice del código (generado: python3 tools/indice.py)\n\n')
        for path, cls, n, head, funcs in data:
            o.write('## %s  `%s`  (%d líneas)\n%s\n' % (path, cls, n, head))
            for ln, name, doc in funcs:
                o.write('- %d `%s` %s\n' % (ln, name, doc[:90]))
            o.write('\n')


if __name__ == '__main__':
    main()
