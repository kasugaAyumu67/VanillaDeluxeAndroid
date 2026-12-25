"""The DS's small 2D sprites in the levels (fireballs, sparkles, splinters, the falling donut block) for make.py: with the pictures that
New Super Mario Bros. U Deluxe has for its effects, where it has any.

A view of a level can have one of four sets of palettes, so each sprite is made once for each, from the DS's in those colors.
"""
import numpy as np
from PIL import Image, ImageDraw

import crisp
import effects
import ground_things as things

S = 8
OBJECTS = ['I_enemy%s_ncl.bin' % t for t in ('', '_B', '_R', '_W')]
BLOCKS = ['d_2d_A_J_jyotyu%s_ncl.bin' % t for t in ('', '_B', '_R', '_W')]


def place(new, old, grow=0.0):
    """The new picture's visible part where the DS's is; grow: DS pixels more on each side (for soft edges)."""
    x0, y0, x1, y1 = effects.box_of(new)
    new, (h, w) = new[y0:y1, x0:x1], old.shape[:2]
    a, b, c, e = effects.box_of(old)
    a, b, c, e = (int(round(v * S)) for v in (max(a - grow, 0), max(b - grow, 0), min(c + grow, w), min(e + grow, h)))
    out = np.zeros((h * S, w * S, 4), np.float32)
    out[b:e, a:c] = things.resize(new, c - a, e - b)
    return out


def ball(step, own=True, grow=.4):
    """Deluxe's fireball, a quarter further each step; own: in its own colors, or in the DS's."""
    def make(old, d, e):
        a = place(np.rot90(e('rp_fireballcore00'), -step), old, grow)
        return a if own else effects.tinted(a, old)
    return make


def effect(name, box=None, how=None):
    def make(old, d, e):
        a = e(name, box)
        return effects.tinted(place(how(a) if how else a, old), old)
    return make


def stars(old, d, e):
    return things.resize(effects.sparkles(old), old.shape[1] * S, old.shape[0] * S)


def redrawn(old, d, e):
    return things.resize(crisp.enlarge(old, 8, .8), old.shape[1] * S, old.shape[0] * S)


def dots(old, d, e):
    h, w = old.shape[:2]
    y, x = (np.mgrid[0:h * S, 0:w * S] + .5) / S
    out = np.zeros((h * S, w * S, 4), np.float32)
    for py, px in np.argwhere(old[..., 3] > 0):
        show = np.clip((.62 - np.hypot(x - px - .5, y - py - .5)) * S, 0, 1) * 255
        out[show > out[..., 3], :3] = old[py, px, :3]
        out[..., 3] = np.maximum(out[..., 3], show)
    return out


def arrow(turn):
    """Two heads, one behind the other, that point up; turn: degrees to the right."""
    def make(old, d, e):
        k = 4
        colors = old[old[..., 3] > 0][:, :3].astype(int)
        light, dark = (tuple(int(v) for v in colors[f(colors.sum(1))]) for f in (np.argmax, np.argmin))
        shape = [(0, -13), (8.4, -.6), (3.4, -.6), (7.8, 10.4), (-7.8, 10.4), (-3.4, -.6), (-8.4, -.6)]
        a, (cx, cy) = np.radians(turn), [(v0 + v1) / 2 for v0, v1 in zip(effects.box_of(old)[:2], effects.box_of(old)[2:])]
        middle = np.float32([0, -1.7])
        spin = np.float32([[np.cos(a), np.sin(a)], [-np.sin(a), np.cos(a)]])
        at = (np.float32(shape) - middle) @ spin
        at += np.float32([cx, cy]) - (at.min(0) + at.max(0)) / 2
        line = [tuple(p) for p in at * S * k]
        im = Image.new('RGBA', (32 * S * k, 32 * S * k), dark + (0,))
        draw, wide = ImageDraw.Draw(im), int(3.2 * S * k)
        draw.line(line + line[:2], dark + (255,), wide, 'curve')
        for x, y in line:
            draw.ellipse((x - wide / 2, y - wide / 2, x + wide / 2, y + wide / 2), dark + (255,))
        draw.polygon(line, light + (255,))
        return things.resize(np.asarray(im, np.float32), 32 * S, 32 * S)
    return make


def bubble(old, d, e):
    a = place(e('rp_waterdrop_ia00'), old, .5)
    a[..., :3] = 215 + a[..., :3] * (40 / 255)
    return a


def donut(old, d, e):
    return d.draw('obj_chikuwa_block', 'obj_chikuwa_block', (128, 128), 8, (0, 0, 0)).astype(np.float32)


def stood_on(old, d, e):
    """It turns red."""
    a = donut(old, d, e)
    light = a[..., :3].max(-1, keepdims=True) / 255
    low = a[..., 2:3] / 255
    a[..., :3] = light ** 1.5 * np.float32([255, 34, 22]) + low * np.float32([0, 140, 130])
    return np.clip(a, 0, 255)


def icon(layout, name):
    return lambda old, d, e: place(d.icon(layout, name).astype(np.float32), old)


def table():
    """(file, first cell, size, how many colors, palettes, how it is made)"""
    small, big = (16, 16), (32, 32)
    object_, second = [(p, 0) for p in OBJECTS], [(p, 16) for p in OBJECTS]
    blocks, items = [(p, 0) for p in BLOCKS], [(p, 16) for p in BLOCKS]
    game = [('UI_O_1P_game_in_o_ud_ncl.bin', 0)], [('UI_O_1P_game_in_o_ud_ncl.bin', 1)]
    out = [('I_fireball_ncg.bin', i * 4, small, 256, object_, ball(i)) for i in range(4)]
    out += [('I_fireball_ncg.bin', 16 + i * 2, (8, 8), 256, object_, ball(i, False, .2)) for i in range(4)]
    out += [('I_bubble256_ncg.bin', i * 4, small, 256, object_, ball(i, False)) for i in range(5)]
    out += [('I_awa_ncg.bin', 0, small, 256, object_, bubble), ('A_tikuwa_block_ncg.bin', 0, small, 256, blocks, stood_on)]
    out += [('I_kazandan_hahen_ncg.bin', i * 4, small, 256, object_, effect('temp_yoganrock', (.5 * i, 0, .5 + .5 * i, 1))) for i in range(2)]
    out += [('I_dokan_hahen_ncg.bin', i * 4, small, 256, second, redrawn) for i in range(2)]
    out += [('I_dokan_yajirushi_ncg.bin', i * 16, big, 256, second, arrow(turn)) for i, turn in enumerate((0, 90, 45))]
    out += [('I_obj_kira_ncg.bin', i * 4, small, 256, blocks, stars) for i in range(6)]
    out += [('I_obj_kira_l_ncg.bin', i * 4, small, 256, blocks, stars) for i in range(5)]
    for i in range(19):
        size = small if i in (4, 9, 12, 13, 16, 17, 18) else (8, 8)
        out.append(('I_kirakira_ncg.bin', i * 4, size, 16, game[0] if i > 15 else game[1], dots if i == 18 else redrawn if i > 15 else stars))
    out += [('I_star_red_ncg.bin', 0, big, 256, [('I_enemy256_ncl.bin', 16)], icon('PaItemStockBtnDL', 'Star_00')),
            ('I_minigame_item_ncg.bin', 0, big, 256, items, icon('ResultMiniGame', '1UPKinoko_00')),
            ('I_minigame_item_ncg.bin', 16, big, 256, blocks + items, redrawn)]
    return out


def make(elements):
    """Puts them all into make.py's Maker."""
    import common
    e = effects.Effects(elements.d)
    for name, cell, size, colors, palettes, how in table():
        px = elements.sprite_px(name, cell, size[0], size[1], colors == 16)
        for file, row in palettes:
            pal = elements.palette(file, row, colors)
            old = np.dstack([common.rgb(pal[px]), np.where(px > 0, 255, 0)]).astype(np.float32)
            elements.sprite((name, cell), size, ((file, row),), lambda box: [how(old, elements.d, e)], colors == 16)


if __name__ == '__main__':                      # sprites.py ROM ROMFS OUT.png: the DS's and the new ones beside each other
    import sys
    import make as maker
    m = maker.Maker(sys.argv[1], sys.argv[2], coins=False)
    make(m)
    out = Image.new('RGB', (12 * 186, -(-len(m.shown) // 12) * 94), (70, 76, 110))
    for i, (old, seen, new, name) in enumerate(m.shown):
        a = Image.fromarray(np.dstack([old, seen * 255]).astype(np.uint8))
        b = Image.fromarray(np.clip(new, 0, 255).astype(np.uint8))
        for k, p in enumerate((a.resize((a.width * 88 // max(a.size), a.height * 88 // max(a.size)), 0),
                               b.resize((b.width * 88 // max(b.size), b.height * 88 // max(b.size)), Image.LANCZOS))):
            out.paste(p, (i % 12 * 186 + k * 90, i // 12 * 94), p)
    out.save(sys.argv[3])
    print(len(m.shown), out.size)
