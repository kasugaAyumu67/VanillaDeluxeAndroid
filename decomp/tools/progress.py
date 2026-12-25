"""How much is decompiled, by module: from config/progress.tsv, which a full check.py run writes."""
import collections
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from game import ROOT, Game  # noqa: E402

DONE = ('equivalent', 'mocked', 'partial', 'untested')


def main():
    game = Game()
    total, done, grades = collections.Counter(), collections.Counter(), collections.Counter()
    count, ready = collections.Counter(), collections.Counter()
    for f in game.functions:
        total[f.module] += f.size
        count[f.module] += 1
    seen = set()
    for line in open(os.path.join(ROOT, 'config', 'progress.tsv'), encoding='utf-8'):
        m, addr, size, grade = line.split()
        seen.add((m, int(addr, 16)))
        grades[grade] += 1
        if grade in DONE:
            done[m] += int(size)
            ready[m] += 1
    for m in total:
        if done[m]:
            print(f'{m:<6} {ready[m]:5} of {count[m]:5} functions, {done[m]:7} of {total[m]:7} bytes, {done[m] / total[m]:6.2%}')
    a, b = sum(done.values()), sum(total.values())
    print(f'all    {sum(ready.values()):5} of {sum(count.values()):5} functions, {a:7} of {b:7} bytes, {a / b:6.2%}')
    print(', '.join(f'{n} {g}' for g, n in grades.most_common()))
    from check import initializers
    start = {(m, x & ~1) for m in total for x in initializers(m)}
    left = [f for f in game.functions if (f.module, f.addr) not in seen]
    made = [f for f in left if (f.module, f.addr) in start]
    print(f'not in src/: {len(made)} static initializers ({sum(f.size for f in made)} bytes), which the compiler makes, and '
          f'{len(left) - len(made)} others ({sum(f.size for f in left) - sum(f.size for f in made)} bytes)')


if __name__ == '__main__':
    main()
