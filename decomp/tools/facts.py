"""What is known about a class or a namespace: its layout, enumerations, functions with addresses, and variables.

  facts.py NAME...        e.g. facts.py Fader Scene Game      (add --ours to see only what include/ says)
  facts.py --at MODULE ADDRESS...     the names and declarations of what is at an address

Ours (include/) come first; the rest is looked up in the modding community's headers. Those are a source of names, offsets
and types, not of text: write our own declarations, with what the code shows.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from draft import World  # noqa: E402
from game import Game  # noqa: E402
from headers import Headers  # noqa: E402


def signature(h, name):
    s = h.signature([name])
    if not s:
        return None
    this, ret, ps, dots = s
    q = h.k['functions'][name][0].split('::')[-1]
    return f'{"" if q == this.split("::")[-1] or "~" in q else ret + " "}{q}({", ".join(f"{t} {n}" for n, t in ps)}{", ..." if dots else ""})' + ('' if this else ' static')


def where(game):
    out = {}
    for m, a, n in game.symbols:
        out.setdefault(n, []).append((m, a))
    return out


def about(h, at, name):
    known = False
    rec = h.k['records'].get(name)
    if rec:
        known = True
        bases = h.k['virtuals'].get(name, ([], []))[0]
        print(f'class {name}' + (f' : {", ".join(bases)}' if bases else '') + f'   size {rec[0]:#x}')
        base = h.find(re.sub(r'^(class|struct) ', '', bases[0]), name)[1] if bases else None
        inner = h.k['records'].get(base, (0, []))[0] if base else 0
        start = max([o + h.sizeof(t) for o, t, _ in h.fields(base)], default=0) if base else 0
        for o, t, n in h.fields(name):
            if o >= start and not (o == 0 and base and t.endswith('vtable*')):
                print(f'  {o:03X} {t} {n}' if '[' not in t else f'  {o:03X} {t[:t.index("[")]} {n}{t[t.index("["):]}')
        slots = h.slots(name)
        if slots:
            old = [s[1] for s in h.slots(base)] if base else []
            new = [(i, n, m) for i, (n, m) in enumerate(slots) if i >= len(old) or old[i] != m]
            print('  virtual: ' + '; '.join(f'{i * 4:#x} {n}' + ('' if i >= len(old) else ' (overrides)') for i, n, m in new))
    for q, (t, vs) in h.k['enums'].items():
        if q == name or q.startswith(name + '::') and '::' not in q[len(name) + 2:]:
            known = True
            print(f'  enum {q} : {t} ({h.sizeof(q)} bytes) {{ ' + ', '.join(f'{n.split("::")[-1]} = {v:#x}' if v > 9 else f'{n.split("::")[-1]} = {v}' for n, v in vs) + ' }')
    for q in h.k['records']:
        if q.startswith(name + '::') and '::' not in q[len(name) + 2:]:
            print(f'  has {q}, size {h.k["records"][q][0]:#x}')
    for q, t in h.k['typedefs'].items():
        if q.startswith(name + '::') and '::' not in q[len(name) + 2:]:
            known = True
            print(f'  typedef {t} {q.split("::")[-1]}')
    fs = []
    for m, (q, this, ret, ps, dots) in h.k['functions'].items():
        if '::'.join(q.split('::')[:-1]) == name:
            fs += [(mod, a, m) for mod, a in at.get(m, [])] or ([('', 0, m)] if not re.search(r'[CD][012]E|aSE', m) else [])
    done = set()
    for mod, a, m in sorted(fs, key=lambda x: (x[0] or '~', x[1])):
        known = True
        if (mod, a) in done and a:
            continue
        done.add((mod, a))
        kind = re.search(r'([CD][012])E', m)
        print(f'  {mod or "inline":<6} {f"{a:08X}" if a else "        "} {signature(h, m)}' + (f'  {kind.group(1)}' if kind else ''))
    vs = [(at.get(m, [('', 0)])[0], q, h.type(t, s)) for m, (q, t, s) in h.k['variables'].items() if '::'.join(q.split('::')[:-1]) == name]
    for (mod, a), q, t in sorted(vs, key=lambda x: x[0][1]):
        known = True
        print(f'  {mod or "-":<6} {f"{a:08X}" if a else "        "} {t} {q.split("::")[-1]}   (variable)')
    if not known:
        print(f'{name}: nothing known')


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if not a:
        return print(__doc__)
    if '--at' in sys.argv:
        w = World()
        for x in a[1:]:
            v = int(x, 16)
            f = w.function(v, a[0])
            d = None if f else w.data(v, a[0])
            print(f'{v:08X}', (f'{f.module} {w.pretty.get(f.name, f.name)} [{f.size}] {w.signature(f) or ""}' if f else f'{w.game.name_of(v, a[0])} {d or ""}'))
        return
    h, at = Headers(), where(Game())
    for n in a:
        about(h, at, n)
        print()


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()
