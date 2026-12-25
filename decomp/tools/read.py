"""What tools/translate.py made of a stretch of code, shortened for reading.

  read.py MODULE FIRST [LAST]     from build/auto/MODULE.cpp (run translate.py MODULE first)
  read.py MODULE --list           the functions of a module: address, size, result, name

Declarations are left out, functions have their names, fixed-point multiplications and table lookups are written as such,
and a destructor that only repeats another one is one line. p->_1C is the word at 0x1C, p->u8_12 the byte at 0x12, as in drafts;
(object->*[pointer])(...) is a call through a pointer to a member function; copy<48> is a matrix.
"""
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from draft import World  # noqa: E402
from game import ROOT  # noqa: E402

AUTO = os.path.join(ROOT, 'build', 'auto')
MUL = re.compile(r'^ *(?:u32 )?(\w+) = mulhi\((.+), (.+)\) \+ 0 \+ carry\((.+) \* (.+), 0x800\);$')


def functions(module):
    """(address, header, text) of every function of a module."""
    text = open(os.path.join(AUTO, module + '.cpp'), encoding='utf-8').read()
    for x in re.split(r'\n(?=// [0-9A-F]{8} \[\d+\] \w+: )', text)[1:]:
        head, _, body = x.partition('\n')
        yield int(head[3:11], 16), head, body.rstrip('\n')


def fixed(ls):
    """FX_Mul where the two halves of a product are computed one by one."""
    for i, x in enumerate(ls):
        m = MUL.match(x)
        if not m:
            continue
        v, a, b = m.group(1), m.group(2), m.group(3)
        if (a, b) != (m.group(4), m.group(5)):
            continue
        whole = f'(s32)(join({a} * {b} + 0x800, {v}) >> 0xc)'
        for j in range(i + 1, len(ls)):
            if whole in ls[j]:
                ls[j] = ls[j].replace(whole, f'FX_Mul({a}, {b})')
                ls[i] = None
                break
            if re.search(rf'\b{v} = ', ls[j]):
                break
    ls = [x for x in ls if x is not None]
    for i, x in enumerate(ls):                                  # an angle's place in the table of sines and cosines
        m = re.match(r'^ *(?:s32 )?(\w+) = (?:\(u16\))?(.+) >> 4 << 1;$', x)
        if not m:
            continue
        v, used = re.escape(m.group(1)), 0
        for j in range(i + 1, len(ls)):
            y = re.sub(rf'\(s16\)field<u16>\(lbl_02080304 \+ \({v} \+ 1 << 1\), 0\)', f'FX_Cos({m.group(2)})', ls[j])
            y = re.sub(rf'\(s16\)field<u16>\(lbl_02080304 \+ \({v} << 1\), 0\)', f'FX_Sin({m.group(2)})', y)
            used += y != ls[j]
            ls[j] = y
            if re.search(rf'\b{v} = ', y):
                break
        if used and not any(re.search(rf'\b{v}\b', y) for y in ls[i + 1:]):
            ls[i] = None
    return [x for x in ls if x is not None]


def member_calls(ls):
    """(object->*pointer)(...) where a pointer to a member function is taken apart."""
    for i, x in enumerate(ls):
        m = re.match(r'^ *(?:u8\* |s32 )?(\w+) = (?:\(u8\*\)(\w+)|(\w+)) \+ \((\w+) >> 1\);$', x)
        if not m or i == 0:
            continue
        obj, adj = m.group(2) or m.group(3), m.group(4)
        k = next((k for k in range(i - 1, max(i - 5, -1), -1) if re.match(rf'^ *(?:s32 )?{adj} = ', ls[k])), None)
        j = next((j for j in range(i + 1, min(i + 4, len(ls))) if re.match(rf'^ *if \(\({adj} & 1\) != 0\) \w+ = ', ls[j])), None)
        if k is None or j is None or j + 1 >= len(ls):
            continue
        t = re.match(rf'^ *if \(\({adj} & 1\) != 0\) (\w+) = ', ls[j]).group(1)
        e = re.match(rf'^ *else {t} = (.*);$', ls[j + 1])
        c = next((c for c in range(j + 2, min(j + 8, len(ls))) if re.search(rf'call<\w+>\({t}, {m.group(1)}\b', ls[c])), None)
        if not e or c is None:
            continue
        ls[c] = re.sub(rf'call<\w+>\({t}, {m.group(1)}(?:, )?', f'({obj}->*[{e.group(1)}])(', ls[c])
        for q in (k, i, j, j + 1, *[q for q in range(i + 1, j) if re.match(rf'^ *(?:s32 )?{t} = {adj} & 1;$', ls[q])]):
            ls[q] = None
        return member_calls([y for y in ls if y is not None])
    return ls


def vectors(ls):
    out = []
    for x in ls:
        m = re.match(r'^( *)u32 (loc\w+)_\[\d+\]; ([\w:]+)& \2 = .*$', x)
        if m:
            x = f'{m.group(1)}{m.group(3)} {m.group(2)};'
        if re.match(r'^ *field<u8\*>\(&?\w+, (0x)?[0-9a-f]+\) = \(u8\*\)lbl_020391[EF]8;$|^ *field<u8\*>\(&?\w+, (0x)?[0-9a-f]+\) = \(u8\*\)lbl_02039208;$', x):
            continue                                            # the table of a Vec2, Vec3s or Vec3
        out.append(x)
    ls, i = out, 0
    while i < len(ls):
        m = re.match(r'^( *)(?:\w+\* )?(\w+) = (?:\(\w+\*\))?(&[\w>.\-]+);$', ls[i])
        if m and i + 1 < len(ls) and ls[i + 1].strip() == f'if ({m.group(3)} != NULL) {m.group(2)} += 4;':
            v, e = m.group(2), m.group(3)
            n = next((n for n in range(i + 2, len(ls)) if re.search(rf'\b{v}\b', ls[n])), None)
            if n is not None and len(re.findall(rf'\b{v}\b', '\n'.join(ls[i + 2:]))) == 1:
                ls[n] = re.sub(rf'(\(\w+\*\))?\b{v}\b', e, ls[n])      # &vector: what comes after its table
                del ls[i:i + 2]
                continue
        m = re.match(r'^( *)(.+)([.>])x = (.+)([.>])x;$', ls[i])
        if m and i + 1 < len(ls):
            pad, a, d, b, q = m.groups()
            n = 0
            for c in 'yz':
                if i + 1 + n < len(ls) and ls[i + 1 + n] == f'{pad}{a}{d}{c} = {b}{q}{c};':
                    n += 1
            if n:
                star = lambda v, s: v if s == '.' else '*' + v[:-1]
                ls[i:i + 1 + n] = [f'{pad}{star(a, d)} = {star(b, q)};']
        i += 1
    return ls


def copies(ls):
    """A matrix is copied in three parts, each through pointers that move on."""
    put = re.compile(r'^( *)copy<16>\((.+), ((?:\(void\*\))?(?:\([^()]+\)|[\w&:.>\[\]-]+))\);$')
    step = re.compile(r'^ *(?:[\w:]+\*? )?(\w+) = .*;$')
    i = 0
    while i < len(ls):
        m = put.match(ls[i])
        parts, j = [i], i + 1
        while m and j < len(ls) and len(parts) < 3 and j < i + 9:
            if put.match(ls[j]):
                parts.append(j)
            elif not step.match(ls[j]) or 'call<' in ls[j]:
                break
            j += 1
        if len(parts) == 3:
            to, by = (re.sub(r'^\(void\*\)', '', x) for x in m.group(2, 3))
            q = re.fullmatch(r'\(?(\w+)(?: - 0x10)?\)?', by)
            if q and by.startswith('('):
                back = next((x for x in reversed(ls[:i]) if re.match(rf'^ *(?:[\w:]+\*? )?{q.group(1)} = ', x)), None)
                v = back and re.fullmatch(r'.* = (?:\(\w+\*\))?(?:0x|lbl_0)([0-9a-fA-F]{7})(?: \+ (0x[0-9a-f]+))?;', back)
                by = f'lbl_{int(v.group(1), 16) + int(v.group(2) or "0", 16) - 0x10:08X}' if v else by
            ls[i] = f'{m.group(1)}copy<48>({to}, {by});'
            for k in range(parts[2], i, -1):
                v = step.match(ls[k])
                if k in parts or v and not any(re.search(rf'\b{v.group(1)}\b', x) for x in ls[parts[2] + 1:]):
                    del ls[k]
        i += 1
    return ls


def short(w, module, addr, head, body, seen):
    game = w.game
    f = game.at.get((module, addr))
    name = w.pretty.get(f.name, f.name) if f else ''
    ls, names = [], {}
    for x in body.split('\n'):
        m = re.match(r'extern "C" .*?\b(\w+)(?:\(.*\)|\[\])?;(?:  // (.*))?$', x)
        if m and not x.startswith(' '):
            n = m.group(1)
            if m.group(2):
                names[n] = m.group(2)
            elif n.startswith('lbl_'):
                a = int(n[4:], 16)
                table = game.name_of(a - 8, module) or ''
                g = game.name_of(a, module) or (table if table.startswith('_ZTV') else None)
                if g and not g.startswith(('lbl_', 'fn_')):
                    g = w.pretty.get(g, g)
                    names[n] = g.replace('vtable for ', 'vtable:').replace(' ', '')
            continue
        if x.startswith('// ') and not ls:
            continue
        ls.append(x)
    ls = copies(member_calls(vectors(fixed(ls))))
    text = '\n'.join(ls)
    for a in set(re.findall(r'\blbl_([0-9A-F]{8})\b', text)):             # what a copy comes from
        g = game.name_of(int(a, 16), module)
        if g and g.startswith('_Z'):
            names.setdefault('lbl_' + a, w.pretty.get(g, g))
    for n, g in names.items():
        if not n.startswith('lbl_02080304'):
            text = re.sub(rf'\b{n}\b', lambda m: g, text)
    text = re.sub(r'^extern "C" (.*?) auto_[0-9A-F]{8}\(', lambda m: f'{m.group(1)} (', text)
    text = re.sub(r'\(u8\*\)(vtable:)', r'\1', text)
    text = re.sub(r'\(s8\)field<u8>\((?:\(u32\))?(\w+), (?:0x)?([0-9a-f]+)\)', r'\1->s8_\2', text)          # as in drafts
    text = re.sub(r'\(s16\)field<u16>\((?:\(u32\))?(\w+), (?:0x)?([0-9a-f]+)\)', r'\1->s16_\2', text)
    text = re.sub(r'field<(?:[us]32|\w+\*)>\((?:\(u32\))?(\w+), (?:0x)?([0-9a-f]+)\)', r'\1->_\2', text)
    text = re.sub(r'field<(\w+)>\((?:\(u32\))?(\w+), (?:0x)?([0-9a-f]+)\)', r'\2->\1_\3', text)
    grade = re.sub(r', 100% reached|: \d+\+\d+ runs', '', head.split('] ', 1)[1])
    out = f'// {head[3:11]} [{head.split("[")[1].split("]")[0]}] {name}' + ('' if grade.startswith('equivalent') and '[' not in grade else f'  -- {grade}')
    if re.search(r'D[012]Ev$', f.name if f else ''):
        key = re.sub(r'\n    (delete|operator delete|fn_0204CC7C)\(self\);', '', text)
        if key in seen:
            return out + f'  (as {seen[key]})'
        seen[key] = head[3:11]
    return out + '\n' + text


def main():
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    if not a:
        return print(__doc__)
    w = World()
    game = w.game
    if '--list' in sys.argv:
        for x, (size, grade, _) in json.load(open(os.path.join(AUTO, a[0] + '.json'))).items():
            f = game.at.get((a[0], int(x, 16)))
            print(x, f'{size:5}', f'{grade:10}', w.pretty.get(f.name, f.name) if f else '')
        return
    first = int(a[1], 16) if len(a) > 1 else 0
    last = int(a[2], 16) if len(a) > 2 else first if len(a) > 1 else 0xFFFFFFFF
    seen = {}
    for addr, head, body in functions(a[0]):
        if first <= addr <= last:
            print(short(w, a[0], addr, head, body, seen))


if __name__ == '__main__':
    sys.stdout.reconfigure(encoding='utf-8')
    main()
