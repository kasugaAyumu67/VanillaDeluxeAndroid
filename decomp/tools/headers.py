"""What the headers declare: class layouts, virtual tables, signatures and variables, as clang sees them.

Ours (include/) come first; what isn't there yet is taken from the modding community's headers in reference/, if they
are there, with stand-ins for the SDK's types (tools/stubs).
"""
import concurrent.futures as cf
import glob
import json
import os
import re
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, 'build', 'headers')
STUBS = os.path.join(ROOT, 'tools', 'stubs')
REFERENCE = os.path.join(ROOT, 'reference', 'NSMB-Code-Reference', 'include')
CLANGXX = os.environ.get('CLANGXX', r'C:\msys64\clang64\bin\clang++.exe')


def clang(source, includes, std, *more):
    cmd = [CLANGXX, '--target=armv5te-none-eabi', f'-std={std}', '-fsyntax-only', '-ferror-limit=0', '-w',
           *('-I' + i for i in includes), *more, '-x', 'c++', '-']
    return subprocess.run(cmd, input=source.encode(), stdout=subprocess.PIPE, stderr=subprocess.DEVNULL).stdout


def scan(name, source, includes, std):
    cache = os.path.join(CACHE, name + '.json')
    files = [f for i in includes for f in glob.glob(os.path.join(i, '**', '*.h*'), recursive=True)] + [__file__]
    if os.path.exists(cache) and os.path.getmtime(cache) > max(map(os.path.getmtime, files)):
        return json.load(open(cache))
    with cf.ThreadPoolExecutor(2) as pool:
        lay = pool.submit(clang, source, includes, std, '-Xclang', '-fdump-record-layouts-complete')
        ast = pool.submit(clang, source, includes, std, '-Xclang', '-ast-dump=json')
        lay, ast = lay.result().decode(), json.loads(ast.result())
    known = {'records': {}, 'enums': {}, 'typedefs': {}, 'functions': {}, 'variables': {}, 'virtuals': {}}
    line = re.compile(r' *([\d:-]*) \|( +)(.*)')
    for part in lay.split('*** Dumping AST Record Layout')[1:]:
        lines = [m for m in map(line.match, part.splitlines()) if m]
        if not lines:
            continue
        rec = re.sub(r'^(class|struct|union) | \(empty\)$', '', lines[0].group(3))
        size = next((int(m.group(1)) for m in re.finditer(r'sizeof=(\d+)', part)), 0)
        if 'anonymous' in rec or rec.startswith('std::') or '(unnamed' in rec:
            continue
        fields, skip = [], 99
        for m in lines[1:]:
            depth, text, at = len(m.group(2)), m.group(3), m.group(1).split(':')[0]
            if not at:
                break
            if depth > skip:
                continue
            skip = 99
            if text.endswith('base)') or text.endswith(') ') or (text.endswith(')') and 'anonymous' in text):
                continue                        # what's inside is listed as well
            if text.endswith('vtable pointer)'):
                fields.append((int(at), 'vtable', 'vtable'))
                continue
            t, _, n = text.rpartition(' ')
            if re.match(r'(class|struct|union) ', t):
                skip = depth
            fields.append((int(at), re.sub(r'^(class|struct|union) ', '', t), n))
        known['records'].setdefault(rec.replace(' ', ''), (size, fields))

    def walk(n, scope, inclass):
        k, name = n.get('kind', ''), n.get('name', '')
        q = '::'.join(scope + [name])
        kids = n.get('inner', [])
        if k in ('NamespaceDecl', 'LinkageSpecDecl', 'TranslationUnitDecl'):
            if name in ('std', '__1'):
                return
            for c in kids:
                walk(c, scope + ([name] if name else []), False)
        elif k in ('CXXRecordDecl', 'ClassTemplateSpecializationDecl') and name:
            if n.get('completeDefinition'):
                v = []
                for c in kids:
                    if c.get('kind') in ('CXXMethodDecl', 'CXXDestructorDecl'):
                        t = c['type']['qualType']
                        key = '~' if c['kind'][3] == 'D' else c['name'] + t[t.index('('):]
                        v.append((key, bool(c.get('virtual')), c.get('mangledName', '')))
                known['virtuals'][q] = ([b['type']['qualType'] for b in n.get('bases', [])], v)
            for c in kids:
                walk(c, scope + [name], True)
        elif k in ('CXXMethodDecl', 'CXXConstructorDecl', 'CXXDestructorDecl', 'FunctionDecl') and 'mangledName' in n:
            t = n['type'].get('qualType', '')
            ps = [(p.get('name', ''), p['type']['qualType'], p['type'].get('desugaredQualType', '')) for p in kids if p.get('kind') == 'ParmVarDecl']
            this = inclass and n.get('storageClass') != 'static' and name not in ('operator new', 'operator delete')
            special = k in ('CXXConstructorDecl', 'CXXDestructorDecl')
            names = [n['mangledName']]
            if special:
                names = [re.sub(r'([CD])[0-3]E', lambda m: f'{m.group(1)}{i}E', n['mangledName'], count=1) for i in '012']
            for m in names:
                known['functions'].setdefault(m, (q, '::'.join(scope) if this else '', 'void' if special else t[:t.index('(')].strip(), ps, '...' in t))
        elif k == 'VarDecl' and 'mangledName' in n:
            known['variables'].setdefault(n['mangledName'], (q, n['type']['qualType'], '::'.join(scope)))
        elif k == 'EnumDecl' and name:
            v, out = -1, []
            for c in kids:
                if c.get('kind') == 'EnumConstantDecl':
                    v += 1
                    got = [x['value'] for x in c.get('inner', []) if 'value' in x]
                    v = int(got[0]) if got else v
                    out.append((c['name'], v))
            u = n.get('fixedUnderlyingType', {})
            known['enums'][q] = (u.get('desugaredQualType') or u.get('qualType', 'int'), out)
        elif k in ('TypedefDecl', 'TypeAliasDecl'):
            known['typedefs'].setdefault(q, n['type']['qualType'])
    walk(ast, [], False)
    os.makedirs(CACHE, exist_ok=True)
    with open(f'{cache}.{os.getpid()}', 'w') as f:               # others may be reading it
        json.dump(known, f)
    os.replace(f.name, cache)
    return known


SCALARS = {'void': 'void', 'bool': 'bool', '_Bool': 'bool', 'char': 'char', 'signed char': 's8', 'unsigned char': 'u8', 'short': 's16',
           'unsigned short': 'u16', 'int': 's32', 'unsigned int': 'u32', 'long': 's32', 'unsigned long': 'u32', 'long long': 's64',
           'unsigned long long': 'u64', 'float': 'f32', 'double': 'f64', 'wchar_t': 'u16', 'size_t': 'u32', 'fx32': 'fx32', 'fx16': 'fx16'}
SIZES = {'void': 0, 'bool': 1, 'char': 1, 's8': 1, 'u8': 1, 's16': 2, 'u16': 2, 's32': 4, 'u32': 4, 's64': 8, 'u64': 8, 'f32': 4, 'f64': 8,
         'fx32': 4, 'fx16': 2, 'MemberFunction': 8, 'code': 0, '?': 4}


class Headers:
    """Types are written NAME, *s and [n]s; ? is a type that isn't known."""

    def __init__(self, mine=True):
        ours = os.path.join(ROOT, 'include')
        mine = mine and ''.join(f'#include "{os.path.relpath(p, ours)}"\n'.replace('\\', '/') for p in sorted(glob.glob(os.path.join(ours, '*', '*.hpp'))))
        sources = [scan('ours', mine, [ours], 'gnu++98')] if mine else []
        if os.path.isdir(REFERENCE):
            sources.append(scan('reference', '#include <nsmb.hpp>\n', [STUBS, REFERENCE], 'c++20'))
        self.k = {}
        for s in reversed(sources):
            for kind, d in s.items():
                self.k.setdefault(kind, {}).update(d)
        self.slot_cache, self.fields_cache = {}, {}

    def find(self, name, scope):
        parts = scope.split('::') if scope else []
        for i in range(len(parts), -1, -1):
            q = '::'.join(parts[:i] + [name])
            for kind in ('records', 'enums', 'typedefs'):
                if q in self.k[kind]:
                    return kind, q
        return None, name

    def type(self, t, scope='', deep=0):
        t = re.sub(r'\b(const|volatile|struct|class|enum|union|typename)\b', '', t).strip()
        dims, m = '', re.fullmatch(r'(.*?)((?:\[\d*\])+)', t)
        if m:
            t, dims = m.group(1).strip(), m.group(2)
        if '::*)' in t:
            return 'MemberFunction' + dims
        if '(' in t:
            return 'code' + ('*' if '(*' in t else '') + dims
        stars = '*' * sum(c in '*&' for c in t)
        t = re.sub(r' +', ' ', re.sub(r'[*&]', '', t).strip())
        if t in SCALARS:
            return SCALARS[t] + stars + dims
        kind, q = self.find(t.replace(' ', ''), scope)
        if kind == 'typedefs' and deep < 20:
            m = re.fullmatch(r'([^\[]*)(\[.*)?', self.type(self.k['typedefs'][q], '::'.join(q.split('::')[:-1]), deep + 1))
            return m.group(1) + stars + dims + (m.group(2) or '')
        return (q if kind else 'void' if stars else '?') + stars + dims

    def sizeof(self, t):
        m = re.fullmatch(r'([^*\[]*)(\**)((?:\[\d*\])*)', t)
        if not m:
            return 0
        n, stars, dims = m.groups()
        if stars:
            s = 4
        elif n in SIZES:
            s = SIZES[n]
        elif n in self.k['records']:
            s = self.k['records'][n][0]
        elif n in self.k['enums']:
            s = SIZES[SCALARS.get(self.k['enums'][n][0].replace('const ', ''), 's32')]
        else:
            s = 0
        for d in re.findall(r'\d+', dims):
            s *= int(d)
        return s

    def fields(self, rec):
        if rec not in self.fields_cache:
            _, fs = self.k['records'].get(rec, (0, []))
            self.fields_cache[rec] = [(at, rec + '::vtable*' if t == 'vtable' else self.type(t, rec), n) for at, t, n in fs]
        return self.fields_cache[rec]

    def path(self, t, off, size=0):
        """The field at an offset in a type: ('.a.b[2]', its type), as deep as the size asks."""
        out = ''
        for _ in range(12):
            if off == 0 and (self.sizeof(t) == size or not size and out) and '[' not in t:
                return out, t
            m = re.fullmatch(r'(.*?)\[(\d+)\](.*)', t)
            if m:
                t = m.group(1) + m.group(3)
                n = self.sizeof(t)
                if not n:
                    return None
                out += f'[{off // n}]'
                off %= n
                continue
            for at, ft, name in self.fields(t):
                if at <= off < at + max(self.sizeof(ft), 1):
                    out += '.' + name
                    t, off = ft, off - at
                    break
            else:
                return (out, t) if off == 0 and out else None
        return None

    def slots(self, cls, deep=0):
        """A class's virtual functions in table order: [(name, mangled name)]."""
        if cls in self.slot_cache:
            return self.slot_cache[cls]
        if cls not in self.k['virtuals'] or deep > 20:
            return []
        bases, methods = self.k['virtuals'][cls]
        keys = []
        for b in bases[:1]:
            _, b = self.find(re.sub(r'^(class|struct) ', '', b), cls)
            keys = list(self.slots(b, deep + 1))
        out = list(keys)
        for key, virtual, mangled in methods:
            at = next((i for i, s in enumerate(out) if s[0] == key), None)
            if at is not None:
                out[at] = (key, mangled)
                if key == '~':
                    out[at + 1] = ('~delete', mangled)
            elif virtual:
                out.append((key, mangled))
                if key == '~':
                    out.append(('~delete', mangled))
        self.slot_cache[cls] = out
        return out

    def signature(self, names):
        """(this's class, return type, [(name, type)]) of a function by its mangled names, or None."""
        for n in names:
            s = self.k['functions'].get(n)
            if s:
                q, this, ret, ps, dots = s
                scope = '::'.join(q.split('::')[:-1])
                out = []
                for i, (pn, t, full) in enumerate(ps):
                    w = self.type(t, scope)
                    if w[0] == '?' and full:
                        w = self.type(full, scope)
                    out.append((pn or f'a{i + bool(this)}', re.sub(r'\[\d*\]', '*', w, count=1)))
                return this, self.type(ret, scope), out, dots
        return None

    def variable(self, name):
        v = self.k['variables'].get(name)
        return self.type(v[1], v[2]) if v else None


if __name__ == '__main__':
    h = Headers()
    print({k: len(v) for k, v in h.k.items()})
    print(h.path('Actor', 0x64, 4), h.path('Actor', 0x3C, 2), [s[0] for s in h.slots('Actor')], h.signature(['_ZN4Base5spawnEtP9SceneNodemNS_10ObjectTypeE']))
