#!/usr/bin/env python3
"""Comprueba data/actor_registry.json sin abrir Godot (segundos, salida de una línea si todo va bien):
- cada `kind` de una entrada jugable/verificada lo atiende PortActors.spawn();
- cada ruta del ROM de los params (model, anim, tex, model_mirror) existe;
- el clip `play` existe en la animación `anim`.
Código de salida 1 si hay problemas."""
import json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from ndsrom import Rom
from rom import names, ROM

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))


def main():
    reg = json.load(open(os.path.join(ROOT, 'data/actor_registry.json')))
    src = open(os.path.join(ROOT, 'scripts/port/actors/actor_registry.gd'), encoding='utf-8').read()
    kinds = set(re.findall(r'^\t\t("[^\n]*?):\s*$', src, re.M))
    handled = set()
    for k in kinds:
        handled |= set(re.findall(r'"(\w+)"', k))
    rom = Rom(ROM) if os.path.exists(ROM) else None
    bad = []
    n = 0
    for t, e in reg.items():
        if not isinstance(e, dict) or e.get('status') not in ('jugable', 'verificado'):
            continue
        n += 1
        k = e.get('kind', '')
        if k and k not in handled:
            bad.append('%s: kind "%s" sin atender en PortActors.spawn' % (t, k))
        p = e.get('params', {})
        if rom:
            for key in ('model', 'anim', 'tex', 'model_mirror'):
                path = p.get(key)
                if path and path not in rom.files and '/' + path.lstrip('/') not in rom.files:
                    bad.append('%s: %s "%s" no está en la ROM' % (t, key, path))
            if p.get('anim') and p.get('play') and p['anim'] in rom.files:
                clips = {x.split(' ', 1)[1] for x in names(rom.get(p['anim']))}
                if p['play'] not in clips:
                    bad.append('%s: clip "%s" no está en %s (hay: %s)' % (t, p['play'], p['anim'], ', '.join(sorted(clips))))
    if bad:
        print('registro: %d problemas' % len(bad))
        print('\n'.join('  ' + b for b in bad))
        sys.exit(1)
    print('registro OK (%d entradas jugables)' % n)


if __name__ == '__main__':
    main()
