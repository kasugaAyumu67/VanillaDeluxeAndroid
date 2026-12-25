#!/usr/bin/env python3
"""Describe un movimiento en tramos, para copiar los valores al port sin mirar la traza:
  quieto 60f | x-0.5×160f | arco vy-3.42 g0.1406 50f | y+1×32f ...
pts = [(f, x, y)] (cada 1 o 2 fotogramas)."""


def _v(pts):
    out = []
    for i in range(len(pts) - 1):
        df = pts[i + 1][0] - pts[i][0]
        if df <= 0:
            continue
        out.append((pts[i][0], df, (pts[i + 1][1] - pts[i][1]) / df, (pts[i + 1][2] - pts[i][2]) / df))
    return out


def describe(pts, maxlen=12):
    v = _v(pts)
    if not v:
        return 'sin datos'
    runs = []  # [tipo, f0, frames, datos]
    i = 0
    while i < len(v):
        f0, df, vx, vy = v[i]
        j = i + 1
        # tramo de velocidad constante
        while j < len(v) and abs(v[j][2] - vx) < 0.02 and abs(v[j][3] - vy) < 0.02:
            j += 1
        if j - i >= 2 or (vx == 0 and vy == 0):
            frames = sum(x[1] for x in v[i:j])
            if abs(vx) < 0.01 and abs(vy) < 0.01:
                runs.append('quieto %df' % frames)
            else:
                parts = []
                if abs(vx) >= 0.01:
                    parts.append('x%+.4g' % vx)
                if abs(vy) >= 0.01:
                    parts.append('y%+.4g' % vy)
                runs.append('%s×%df' % (' '.join(parts), frames))
            i = j
            continue
        # arco: aceleración vertical constante
        k = i + 1
        while k + 1 < len(v) and abs((v[k + 1][3] - v[k][3]) - (v[k][3] - v[k - 1][3] if k > i else 0)) < 0.02:
            k += 1
        if k - i >= 3:
            df2 = v[i][1]
            g = (v[i + 1][3] - v[i][3]) / df2
            # con "mover y luego sumar g": media de un tramo de df2 fotogramas = vy0 + g*(df2-1)/2
            vy0 = v[i][3] - g * (df2 - 1) / 2.0
            frames = sum(x[1] for x in v[i:k + 1])
            runs.append('arco vy%+.4g g%.4g x%+.3g %df' % (vy0, g, v[i][2], frames))
            i = k + 1
            continue
        runs.append('(%+.2f,%+.2f)' % (vx, vy))
        i += 1
    # comprimir repeticiones seguidas iguales
    out = []
    for r in runs:
        if out and out[-1][0] == r:
            out[-1][1] += 1
        else:
            out.append([r, 1])
    s = ' | '.join(r if n == 1 else '%s (×%d)' % (r, n) for r, n in out[:maxlen])
    return s + (' …' if len(out) > maxlen else '')
