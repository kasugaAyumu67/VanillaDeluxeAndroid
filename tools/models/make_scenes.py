#!/usr/bin/env python3
"""Makes the pack of backgrounds (render/scenery.h) out of the player's own copy of New Super Mario Bros. U Deluxe:

    make_scenes.py ROMFS OUT.nsmbscenes

Which of its scenes is behind which level is in PLACES, how each is looked at in SCENES."""
import os
import struct
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bfres  # noqa: E402
import dolphin  # noqa: E402
from make_pack import FORMATS  # noqa: E402
from scene_looks import LOOKS  # noqa: E402
from scenes import Opening, Scene, build  # noqa: E402

VERSION = 2

# The camera is 714 units in front of the level, as high as `y`, 126 is the middle of its picture at a level's lower end, and sees 20
# degrees from top to bottom. A unit is one of the DS's pixels.
# x: from where to where it can go along the level at 21:9 without an end in sight; the level's way is made shorter if it is longer.
# up: how the picture follows a level upward: (how far it moves down for each pixel, the most it does), in halves of its height.
# tall: the camera goes up itself, to this height at most.
# lift: how much higher the picture is; wide: wider pictures than this are seen from closer (Deluxe's are made for up to 2.4); empty: the
# color where nothing is; without: materials that aren't drawn.
DEFAULT = dict(x=(-5000, 5000), y=126, up=(0.0016, 0.4), tall=0, lift=0.0, wide=2.4, empty=(0, 0, 0), without=())
SCENES = {
    'Isiyama_2': dict(x=(-8000, 6000), up=(0.0016, 0.9), empty=(0, .1, .3)),
    'Isiyama_3': dict(x=(-8000, 8000), up=(0.0016, 0.9), empty=(0, .1, .3)),
    'KumoUe_Yama': dict(x=(-5400, 5400), up=(0.0016, 1.1), empty=(.8, .85, 1)),
    'KumoUe_Boss': dict(x=(-5400, 5400), up=(0.0016, 1.1), empty=(.7, .6, .85)),
    'Kumonaka_Yama': dict(x=(-5900, 5900), up=(0.0006, 0.6), empty=(.3, .6, 1)),
    'Kumonaka_Sabaku': dict(x=(-5900, 5900), up=(0.0006, 0.6), empty=(.9, .7, .2)),
    'Sabaku': dict(x=(-5400, 5400), up=(0.0016, 1.1), empty=(1, .8, .4)),
    'Sabaku_2': dict(x=(-3900, 4200), up=(0.0016, 1.1), empty=(1, .8, .4)),
    'Kaigan': dict(x=(-5700, 6400), up=(0.0014, 0.7), empty=(.3, .7, 1)),
    'Kaigan_2': dict(x=(-6400, 5700), up=(0.0014, 1.1), empty=(.4, .5, .6)),
    'Kaigan_Ue': dict(x=(-5900, 6400), up=(0.0014, 0.7), empty=(.3, .7, 1)),
    'Suityu': dict(x=(-3900, 3900), up=(0.0006, 0.3), empty=(0, .1, .15)),
    'Suityu_Tate': dict(x=(-3900, 3900), up=(0.0006, 0.3), empty=(0, .1, .15)),
    'Setugen': dict(x=(-5400, 5400), up=(0.0016, 0.9), empty=(.1, .2, .4)),
    'Setugen_2': dict(x=(-9000, 9000), up=(0.0016, 0.75), empty=(0, .2, .3)),
    'Mori': dict(x=(-4900, 4900), up=(0.0012, 0.6), empty=(.02, .1, .02)),
    'Mori_2': dict(x=(-3900, 2900), up=(0.0012, 0.9), empty=(0, .02, .05)),
    'Iwaba': dict(x=(-3700, 3700), up=(0.0010, 1.0), empty=(.9, .95, 1)),
    'Iwaba_2': dict(x=(-6200, 7400), up=(0.0010, 1.0), empty=(.6, .75, .9)),
    'Iwaba_3': dict(x=(-8000, 8000), up=(0.0010, 1.0), empty=(.6, .75, .9)),
    'Yougan_Ue': dict(x=(-4000, 4000), up=(0.0014, 0.8), empty=(.1, .03, 0)),
    'Yougan_Naname': dict(x=(-6000, 6000), up=(0.0014, 0.8), lift=0.35, empty=(0, 0, .04)),
    'Siro': dict(x=(-8800, 8800), up=(0.0010, 0.6)),
    'Siro_2': dict(x=(-5900, 5700), up=(0.0010, 0.6)),
    'Siro_3': dict(x=(-3700, 3900), up=(0.0010, 0.6)),
    'Siro_Kougen': dict(x=(-6200, 4700), up=(0.0010, 0.6), empty=(.8, .8, .95)),
    'Siro_Setugen': dict(x=(-7600, 7600), up=(0.0010, 0.6)),
    'Shiro': dict(x=(-8800, 8800), up=(0.0010, 0.6)),
    'Kuppa': dict(x=(-2700, 4200), up=(0.0010, 0.6)),
    'Kuppa_Boss': dict(x=(-1900, 1400), up=(0.0010, 0.6)),
    'Tika': dict(x=(-7200, 6200), up=(0.0003, 0.3)),
    'Tika_3': dict(x=(-7200, 6200), up=(0.0003, 0.3)),
    'Tika_2': dict(x=(-5900, 5700), up=(0.0003, 0.5), empty=(.6, .3, .1)),
    'Tika_sabaku': dict(x=(-7200, 6200), up=(0.0003, 0.5)),
    'Obake': dict(x=(-2400, 2200), up=(0.0010, 0.6)),
    'Obake_tate': dict(x=(-150, 150), tall=6000),
    'Obake_Soto': dict(x=(-700, 2700), up=(0.0010, 0.4), empty=(.05, 0, .15)),
    'Obake_Soto_2': dict(x=(-700, 2000), up=(0.0010, 0.4), empty=(.25, .5, .55)),
    'Toride': dict(x=(-240, 240), tall=6000),
    'Toride_2': dict(x=(-240, 240), tall=6000),
    'Toride_Sabaku': dict(x=(-40, 40), tall=6000),
    'Toride_Setugen': dict(x=(-40, 40), tall=6000),
    'Toride_Iwaba': dict(x=(-240, 240), tall=6000),
    'Toride_Boss': dict(x=(0, 0), up=(0, 0), wide=1.8),
    'Toride_Boss_2': dict(x=(0, 0), up=(0, 0), wide=1.8),
    'Toride_Boss_3': dict(x=(0, 0), up=(0, 0), wide=1.8),
    'Toride_Boss_5': dict(x=(0, 0), up=(0, 0), wide=1.8),
    'Kinopio': dict(x=(0, 0), up=(0, 0), empty=(.62, .28, .08)),
    # (the title's: `up` is 100 and what the picture shakes)
    'Opening': dict(x=(-300, 300), up=(1 / 96, 9), lift=100 / 96, wide=3.6, empty=(.3, .65, .87)),
}

# The castle's units to the DS's pixels, and where it is then: its middle at 0, its foot where the DS's is, its front as far away as
# makes a unit one of the DS's pixels.
OPENING = .32, (-150.5, 74.6, 170)

# Behind which levels: the DS's background (StageScreen::screenID), world, level (0: any), the scene. The first that fits counts.
# Those that aren't here stay the DS's: the inside of pipes (30) and the rooms with the first game's pictures (21, 70, 74).
PLACES = [
    (8, 0, 0, 'Isiyama_3'), (0, 1, 6, 'Isiyama_3'), (0, 0, 0, 'Isiyama_2'), (27, 0, 0, 'Isiyama_2'),
    (12, 1, 0, 'Isiyama_2'), (12, 0, 0, 'KumoUe_Yama'), (33, 0, 0, 'KumoUe_Yama'), (34, 0, 0, 'Isiyama_3'),
    (75, 0, 0, 'Isiyama_3'),
    (1, 2, 0, 'Siro_2'), (1, 3, 0, 'Siro_2'), (1, 4, 0, 'Siro_3'), (1, 5, 0, 'Siro_Setugen'), (1, 6, 0, 'Siro_2'), (1, 7, 0, 'Siro_Kougen'),
    (1, 0, 0, 'Siro'),
    (49, 5, 0, 'Siro_Setugen'), (49, 0, 0, 'Siro_2'), (58, 0, 0, 'Shiro'),
    (32, 0, 0, 'Toride_Boss'), (39, 2, 0, 'Toride_Sabaku'), (39, 3, 0, 'Toride_2'), (39, 5, 0, 'Toride_Setugen'), (39, 6, 0, 'Toride_Iwaba'),
    (39, 8, 0, 'Toride_Sabaku'), (39, 0, 0, 'Toride'), (29, 0, 0, 'Toride_2'),
    (47, 2, 0, 'Toride_Boss_3'), (47, 5, 0, 'Toride_Boss_2'), (47, 6, 0, 'Toride_Boss_5'), (47, 8, 0, 'Toride_Boss_3'), (47, 0, 0, 'Toride_Boss'),
    (63, 0, 0, 'Siro_3'),
    (3, 8, 0, 'Tika_2'), (3, 0, 0, 'Tika'), (35, 2, 0, 'Tika_sabaku'), (35, 0, 0, 'Tika_3'), (36, 0, 0, 'Tika_2'),
    (7, 0, 0, 'Tika_2'), (31, 0, 0, 'Tika_2'),
    (4, 0, 0, 'Kumonaka_Yama'), (59, 0, 0, 'Kumonaka_Sabaku'), (61, 0, 0, 'KumoUe_Boss'),
    (5, 4, 0, 'Suityu_Tate'), (5, 8, 0, 'Suityu_Tate'), (5, 0, 0, 'Suityu'),
    (6, 0, 0, 'Sabaku'), (65, 0, 0, 'Sabaku'), (52, 0, 0, 'Sabaku'), (2, 0, 0, 'Sabaku_2'), (20, 0, 0, 'Sabaku_2'), (53, 0, 0, 'Sabaku_2'),
    (9, 0, 0, 'Kaigan'), (10, 0, 0, 'Kaigan'), (48, 0, 0, 'Kaigan_2'), (50, 0, 0, 'Kaigan_Ue'), (51, 0, 0, 'Mori'), (19, 0, 0, 'Mori'),
    (11, 4, 4, 'Mori_2'), (11, 4, 7, 'Mori_2'), (11, 0, 0, 'Mori'),
    (17, 0, 0, 'Setugen'), (26, 0, 0, 'Setugen'), (18, 0, 0, 'Setugen_2'), (28, 0, 0, 'Setugen_2'),
    (25, 6, 6, 'Iwaba_3'), (25, 6, 8, 'Iwaba_2'), (25, 0, 0, 'Iwaba'), (54, 0, 0, 'Iwaba_2'), (60, 0, 0, 'Iwaba_3'), (62, 0, 0, 'Iwaba'),
    (23, 0, 0, 'Obake'), (40, 4, 0, 'Obake_Soto_2'), (40, 0, 0, 'Obake_Soto'),
    (37, 0, 0, 'Obake_Soto'), (38, 0, 0, 'Yougan_Naname'), (15, 0, 0, 'Yougan_Ue'), (56, 8, 5, 'Yougan_Naname'), (56, 0, 0, 'Yougan_Ue'),
    (41, 0, 0, 'Kuppa'), (45, 0, 0, 'Kuppa'), (55, 0, 0, 'Kuppa_Boss'),
    (1000, 0, 0, 'Opening'),                                     # the title page and the intro (pc/screen/level.cpp)
    (42, 0, 0, 'Kinopio'), (43, 0, 0, 'Kinopio'), (44, 0, 0, 'Kinopio'), (46, 0, 0, 'Kinopio'),
]


def text(s):
    b = s.encode()
    return struct.pack('<I', len(b)) + b + bytes(-len(b) % 4)


def picture(t):
    if t.format in FORMATS:
        out = struct.pack('<4I4B', FORMATS[t.format], t.width, t.height, len(t.mips), *t.channels)
        return out + b''.join(struct.pack('<I', len(m)) + m + bytes(-len(m) % 4) for m in t.mips)
    raise ValueError('a picture of a format that is not known: ' + t.format)


def scene(game, name, looks):
    """One scene's part of the pack."""
    o = dict(DEFAULT, **SCENES[name])
    s = Opening(game, *OPENING) if name == 'Opening' else Scene(game, 'dv_' + name)
    b = build(s)
    kept = [p for p in b['parts'] if b['materials'][p['material']]['name'] not in o['without']]
    out = [struct.pack('<4f2f2f3f', *o['x'], o['y'], o['tall'], *o['up'], o['lift'], o['wide'], *o['empty'])]
    fogs = [s.fogs.get(i, (False, 0, 1, (0, 0, 0))) for i in range(2)]
    for on, start, end, color in fogs:
        out.append(struct.pack('<I2f3f', on, start, 1 / max(end - start, 1), *color))
    out.append(struct.pack('<7I', len(b['textures']), len(b['materials']), len(b['tracks']), len(b['joints']), len(kept), len(b['corners']),
                           len(b['index'])))
    out += [picture(s.file.textures[t]) for t in b['textures']]
    for m in b['materials']:
        look = m['look'] if m['look'] is not None else -1
        if look >= 0:
            look = looks.setdefault(look, len(looks))
        wraps = [x for w in m['wraps'] for x in w]
        faces = {'both': 0, 'front': 1, 'back': 2}.get(m['face'], 0)
        out.append(struct.pack('<i6i12B4I', look, *m['textures'], *wraps, m['blend'], m['write'], faces, m['test']))
        out.append(m['numbers'].astype('<f4').tobytes())
    for material, number, frames, y in b['tracks']:
        out.append(struct.pack('<4I', material, number, frames, len(y)) + y.tobytes())
    for frames, y in b['joints']:
        out.append(struct.pack('<2I', frames, len(y)) + y.astype('<f4').tobytes())
    for p in kept:
        out.append(struct.pack('<Ii3I', p['material'], p['joint'], p['joints'], p['first'], p['count']))
    out += [b['corners'].tobytes(), b['index'].tobytes()]
    return b''.join(out)


def make(romfs, target, say=print, textures=None):
    """textures: a folder with a pack for Dolphin (dolphin.py), or None."""
    game = bfres.Game(romfs, dolphin.Pack(textures))
    names = list(dict.fromkeys(p[3] for p in PLACES))
    looks, parts = {}, []
    for n in names:
        parts.append(scene(game, n, looks))
    head = struct.pack('<4I', VERSION, len(looks), len(PLACES), len(names))
    for look in looks:
        pictures, rgb, a, cut, fog = LOOKS[look]
        head += struct.pack('<2I', cut, fog) + text('%s rgb = %s; a = %s;' % (pictures + ';' if pictures else '', rgb, a))
    for back, world, level, n in PLACES:
        head += struct.pack('<4I', back, world, level, names.index(n))
    at = 8 + len(head) + 40 * len(names)
    for n, p in zip(names, parts):
        head += n.encode().ljust(32, b'\0') + struct.pack('<2I', at, len(p))
        at += len(p)
    os.makedirs(os.path.dirname(os.path.abspath(target)), exist_ok=True)
    with open(target + '.new', 'wb') as f:
        f.write(b'NSMBSCEN' + head)
        for p in parts:
            f.write(p)
    os.replace(target + '.new', target)
    say('%d backgrounds, %d ways to color them, %.1f MB' % (len(names), len(looks), at / 1e6))


if __name__ == '__main__':
    make(*sys.argv[1:3], textures=(sys.argv[3:] or [None])[0])
