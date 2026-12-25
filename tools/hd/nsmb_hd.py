"""Makes the HD packs from the player's own games: what the port's start screen runs (pc/frontend/hd.cpp).

    nsmb-hd ROM ROMFS USER [--wii FILES] [--wii-textures FOLDER] [--logo PNG]...
    nsmb-hd --character ROM SOURCE USER

ROM: New Super Mario Bros. (USA) for the DS. ROMFS: the files of New Super Mario Bros. U Deluxe (a folder with Pack, Model, ...).
USER: the port's user folder; the packs go into its "elements", "models" and "scenes", with ".new" after their names: the port puts them in
their places. FILES: those of New Super Mario Bros. Wii (a folder with Object, Stage, ...), for what only that game has; without them that
stays the DS's. FOLDER: a texture pack of that game for the Dolphin emulator (Load/Textures/SMN...), for what it has larger; without one that
is Deluxe's. --logo: a large picture of the DS game's logo, for the title (the first one that is that logo is taken; without one it is drawn
from the DS's).

The second one makes a character to play as (tools/characters/make_character.py has what SOURCE can be) for USER's "characters", with ".new"
after its name too, and says "name NAME".

It says how far it is on its output: "progress 0.42", then "done", or "error: ..." and exit code 1. All else goes to stderr.
"""
import os
import signal
import sys
import threading
import time
import traceback
from concurrent.futures import ProcessPoolExecutor
from multiprocessing import freeze_support

os.environ.setdefault('OPENBLAS_NUM_THREADS', '1')         # (numpy's: memory for each of the processor's threads in every process here, 10 GB in all)
HERE = os.path.dirname(os.path.abspath(__file__))
if not getattr(sys, 'frozen', False):
    sys.path[:0] = [os.path.join(HERE, '..', p) for p in ('elements', 'models', 'textures', 'characters')]
import make  # noqa: E402
import make_character  # noqa: E402
import make_pack  # noqa: E402
import make_scenes  # noqa: E402

NAME = 'NSMBU Deluxe'
# When each part is ready, as a share of the time (measured).
PARTS = {'coins': .09, 'blocks': .33, 'things': .4, 'counters': .41, 'signs': .415, 'hud': .42, 'pipes': .44, 'flats': .8, 'ground': .81,
         'title': .82, 'elements': 1.0}


def models(rom, romfs, target, wii, textures):
    sys.stdout = sys.stderr
    make_pack.make(rom, romfs, target, wii, textures)


def scenes(romfs, target, textures):
    sys.stdout = sys.stderr
    make_scenes.make(romfs, target, textures=textures)


def character(rom, source, user):
    out, sys.stdout = sys.stdout, sys.stderr
    folder = os.path.join(user, 'characters')
    os.makedirs(folder, exist_ok=True)
    try:
        out.write('name %s\ndone\n' % make_character.make(rom, source, folder, '.new'))
    except Exception as e:
        traceback.print_exc()
        out.write('error: %s\n' % (' '.join(str(e).split()) or type(e).__name__))
        sys.exit(1)


def main():
    if sys.argv[1:2] == ['--character'] and len(sys.argv) == 5:
        return character(*sys.argv[2:])
    args, more = sys.argv[1:], {'--logo': [], '--wii': [], '--wii-textures': []}
    for option, values in more.items():
        while option in args:
            i = args.index(option)
            values.append(args[i + 1])
            del args[i:i + 2]
    logos, wii, textures = more['--logo'], *((more[k] or [None])[-1] for k in ('--wii', '--wii-textures'))
    if len(args) != 3:
        sys.exit(__doc__)
    rom, romfs, user = args
    if os.name != 'nt':                         # (the port ended: so do the processes made here)
        signal.signal(signal.SIGTERM, lambda *_: os.killpg(0, signal.SIGKILL))
    out, sys.stdout = sys.stdout, sys.stderr
    start = time.time()

    def say(line):
        out.write(line + '\n')
        out.flush()

    # The last part's share, the next one's, when it was ready, and how long the next one will take at this pace
    now = [(0.0, min(PARTS.values()), start, 10.0)]
    ended = threading.Event()

    def part(name):
        t, share = time.time(), PARTS[name]
        print('%.1f s: %s' % (t - start, name), file=sys.stderr, flush=True)
        after = min((s for s in PARTS.values() if s > share), default=1.0)
        now[0] = share, after, t, max((after - share) * (t - start) / share, .1)

    def tell():                                     # (between the parts, about how far it should be)
        said = -1
        while not ended.wait(.25):
            share, after, t, takes = now[0]
            k = min((time.time() - t) / takes, 1) * .95
            if int((share + (after - share) * k) * 100) > said:
                said = int((share + (after - share) * k) * 100)
                say('progress %.2f' % (said / 100))
    teller = threading.Thread(target=tell, daemon=True)
    teller.start()
    targets = [os.path.join(user, *p) for p in (('elements', NAME + '.nsmbhd'), ('models', NAME + '.nsmbmodels'), ('scenes', NAME + '.nsmbscenes'))]
    try:
        for t in targets:
            os.makedirs(os.path.dirname(t), exist_ok=True)
        with ProcessPoolExecutor(2) as ex:
            others = [ex.submit(models, rom, romfs, targets[1] + '.new', wii, textures), ex.submit(scenes, romfs, targets[2] + '.new', textures)]
            make.make(rom, romfs, targets[0] + '.new', logos, said=part, textures=textures)
            for o in others:
                o.result()
        ended.set()
        teller.join()
    except Exception as e:
        ended.set()
        teller.join()
        traceback.print_exc()
        for t in targets:
            for name in (t + '.new', t + '.new.new'):
                if os.path.exists(name):
                    os.remove(name)
        say('error: %s' % (' '.join(str(e).split()) or type(e).__name__))
        sys.exit(1)
    say('done')


if __name__ == '__main__':
    freeze_support()
    main()
