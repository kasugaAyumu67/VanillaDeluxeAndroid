"""The sheet of the pictures a level's HUD is put together from (pc/screen/hud.cpp), made as New Super Mario Bros. U Deluxe's: its
GameScene and PaZanki_02 layouts say which pictures and fonts, how large, and that each has a black copy of itself 2 units lower.

A cell is 64 units wide and high, a unit being 1/720 of the screen's height, and what it shows is in its middle: of a digit the
width that the font gives it, not what is seen of it.
"""
import numpy as np
from PIL import Image

K = 4                                   # pixels to a unit
CELL = 64 * K
ACROSS, DOWN = 8, 4
# The cells, in the order of pc/screen/hud.cpp: SheetCell.
WHITE, GOLD, TIMES, MARIO, LUIGI, COIN, CLOCK, STAR_COIN, STAR_PLACE, FLAG, LUIGI_FLAG, BOSS, SLASH, STAR = 0, 10, *range(20, 32)
SHADOW = 2                              # units


def larger(a, w, h):
    a = np.atleast_3d(a).astype(np.float32)
    return np.dstack([np.asarray(Image.fromarray(a[..., i]).resize((w, h), Image.BICUBIC)) for i in range(a.shape[2])])


def edge(a, soft):
    """An edge that was made larger, as sharp as one drawn at this size: soft is what it is wide now, in pixels."""
    return np.clip((a - .5) * soft + .5, 0, 1)


def blur(a, n):
    for axis in (0, 1):
        a = sum(np.roll(a, i, axis) for i in range(-n, n + 1)) / (2 * n + 1)
    return a


def letter(font, c, sx, sy, tint=None, least=.94):
    """A character of a font, sx by sy units to its pixel: white, at its darkest as light as least; tint: the color at its foot."""
    light, show = font.cell(c)
    w, h = round(font.w * sx * K), round(font.h * sy * K)
    inner = np.clip((light - .12) / .25, 0, 1)
    body = blur(light * inner, 3) / np.maximum(blur(inner, 3), 1e-3)
    body = np.where(inner > .9, light, body)
    show, inner, body = (larger(x, w, h)[..., 0] for x in (show, inner, body))
    body = np.clip((body - .45) / .5, 0, 1) * (1 - least) + least
    color = np.repeat(body[..., None], 3, -1)
    if tint:
        v = np.linspace(0, 1, h)[:, None, None] ** 2.8
        color = color * (1 - v + v * np.array(tint, np.float32) / 255)
    return np.dstack([color * edge(inner, 2.2)[..., None], edge(show, 2.2)])


def icon(a, units, flat=False):
    """A picture of the game's, as wide as units; flat: of black and white alone."""
    a = a.astype(np.float32) / 255
    room = a.shape[1] - a.shape[0]
    a = np.pad(a, ((room // 2, room - room // 2), (0, 0), (0, 0)))
    n = round(units * K)
    k = max(n / a.shape[0], 1)
    alpha = larger(a[..., 3], n, n)[..., 0]
    if flat:
        a[..., :3] = a[..., :3].min(-1, keepdims=True) ** .7
    color = larger(a[..., :3] * a[..., 3:], n, n) / np.maximum(alpha, 1e-3)[..., None]
    return np.dstack([edge(color, k * 1.3) if flat else np.clip(color, 0, 1), edge(alpha, k * 1.3)])


def seen(a):
    """Without the empty rows and columns around it."""
    ys, xs = np.nonzero(a[..., 3] > 8)
    return a[ys.min():ys.max() + 1, xs.min():xs.max() + 1]


def cell(a, shadow=True, dx=0.0):
    """In the middle of a cell, premultiplied, over its shadow."""
    out = np.zeros((CELL, CELL, 4), np.float32)
    h, w = a.shape[:2]
    y, x = (CELL - h) // 2, round((CELL - w) / 2 + dx * K)
    seen = np.zeros((CELL, CELL, 4), np.float32)
    y0, x0 = max(y, 0), max(x, 0)
    part = a[y0 - y:CELL - y, x0 - x:CELL - x]
    seen[y0:y0 + part.shape[0], x0:x0 + part.shape[1]] = np.dstack([part[..., :3] * part[..., 3:], part[..., 3]])
    if shadow:
        out[SHADOW * K:, :, 3] = seen[:-SHADOW * K, :, 3]
    return seen + out * (1 - seen[..., 3:])


def sheet(d):
    """d: deluxe.Deluxe. The sheet as RGBA, premultiplied, in 8 bits."""
    number, outline = d.font('MarioNumberFont'), d.font('MarioFontOutline_86')
    cells = {}
    # (the numbers' cells: 92 pixels wide, drawn 14 before where the digit begins, which takes 64)
    middle = -14 + 92 / 2 - 64 / 2
    for i in range(10):
        cells[WHITE + i] = cell(letter(number, str(i), .4, .4), dx=middle * .4)
        cells[GOLD + i] = cell(letter(number, str(i), .36, .9 * 42 / 104, (255, 225, 0)), dx=middle * .36)
    times = letter(outline, '\u00d7', .4, .4, least=1)
    xs = np.nonzero(times[..., 3].max(0) > .1)[0]
    cells[TIMES] = cell(times, dx=(times.shape[1] - xs[0] - xs[-1] - 1) / 2 / K)
    cells[MARIO] = cell(icon(d.icon('PaZanki_02', 'CharaIconSMario_00'), 62))
    cells[LUIGI] = cell(icon(d.icon('PaZanki_03', 'CharaIconSLuigi_00'), 62))
    cells[SLASH] = cell(letter(number, '/', .36, .9 * 42 / 104, (255, 225, 0)), dx=middle * .36)
    cells[STAR] = cell(icon(seen(d.icon('PanelMiniGame', 'Star_00')), 46))
    cells[COIN] = cell(icon(d.icon('GameScene', 'CoinIcon_00'), 42))
    cells[CLOCK] = cell(icon(d.icon('GameScene', 'TimerIcon_34x34'), 36, True))
    cells[STAR_COIN] = cell(icon(d.icon('GameScene', 'StarCoinIcon_00'), 46))
    cells[STAR_PLACE] = cell(icon(d.icon('GameScene', 'StarCoinBase_64x64'), 44.8, True), False)
    cells[FLAG] = cell(icon(d.icon('CourseSelectScene', 'MiddleFlagMario_00'), 62))
    cells[LUIGI_FLAG] = cell(icon(d.icon('CourseSelectScene', 'MiddleFlagLuigi_00'), 62))
    cells[BOSS] = cell(icon(d.icon('PanelMiniGame', 'Koopa_00'), 62))
    out = np.zeros((DOWN * CELL, ACROSS * CELL, 4), np.float32)
    for n, a in cells.items():
        y, x = n // ACROSS * CELL, n % ACROSS * CELL
        out[y:y + CELL, x:x + CELL] = a
    return np.clip(out * 255 + .5, 0, 255).astype(np.uint8)
