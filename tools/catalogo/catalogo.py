#!/usr/bin/env python3
"""Catálogo unificado de recursos (ROM de NSMB DS, Mario vs Luigi, MMIM) y validador.

Lee lo ya extraído en mod_assets (mvl_mario.json, mmim_animator.json, mallas *.json, texturas, sfx) y
escribe data/catalogo.json: por forma de Mario, malla, textura, piezas y Animator; por clip, de qué fuente
viene, sus fotogramas, si deforma (escala desigual) y si coincide con el mismo clip de otra fuente; por
evento, el sonido. Después valida y lista los problemas (clips que faltan, homónimos distintos, escalas,
texturas que no cuadran con su UV...). Uso: tools/catalogo/catalogo.py [MOD_ASSETS] [salida.json]
"""
import json, os, sys, glob
import numpy as np

MA = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("MOD_ASSETS", "mod_assets")
OUT = sys.argv[2] if len(sys.argv) > 2 and not sys.argv[2].startswith("--") else "data/catalogo.json"
J = lambda n: json.load(open(os.path.join(MA, n))) if os.path.exists(os.path.join(MA, n)) else None
problems, notes = [], []

mv = J("mvl_mario.json") or {"models": {}, "anims": {}}
A = mv["anims"]
anim_mm = J("mmim_animator.json")


def short(k):
    s = k.split("|")[-1]
    for suf in ("_mario_model_mg", "_small_model"):
        if s.endswith(suf):
            s = s[: -len(suf)]
    return s


def rot_err(a, b):
    err = 0.0
    for bn in ("spin", "arm_l1", "arm_r2", "leg_l1", "face_1"):
        if bn in a and bn in b:
            ma = np.array(a[bn]).reshape(3, 4)[:, :3]; mb = np.array(b[bn]).reshape(3, 4)[:, :3]
            ra = ma / np.linalg.norm(ma, axis=0); rb = mb / np.linalg.norm(mb, axis=0)
            err = max(err, float(np.degrees(np.arccos(np.clip((np.trace(ra @ rb.T) - 1) / 2, -1, 1)))))
    return err


def anisotropy(clip):
    mx = 1.0
    for fr in clip:
        for m in fr.values():
            sv = np.linalg.svd(np.array(m).reshape(3, 4)[:, :3], compute_uv=False)
            mx = max(mx, float(sv.max() / max(sv.min(), 1e-6)))
    return mx


# ---------- clips ----------
clips = {}
pairs = (("mmim", "large"), ("mmim_small", "small"))
for grp, mvgrp in pairs:
    for k, c in A.get(grp, {}).items():
        if not isinstance(c, list) or not c:
            continue
        e = {"fuente": "MMIM", "grupo": grp, "fotogramas": len(c), "deforma": round(anisotropy(c), 2)}
        sn = short(k)
        twin = A.get(mvgrp, {}).get(sn)
        if isinstance(twin, list) and twin:
            n = min(len(c), len(twin))
            err = max(rot_err(c[min(i, len(c) - 1)], twin[min(i, len(twin) - 1)]) for i in (0, n // 2, n - 1))
            e["mvl"] = sn
            e["dif_mvl_grados"] = round(err, 1)
            # Los del pequeño salen por referencia (AnimatorOverrideController `SmallMario`): sus diferencias
            # son variantes propias del MMIM. Los del grande se buscaban por nombre.
            if grp == "mmim" and (err > 30 or abs(len(c) - len(twin)) > 10):
                problems.append(f"clip {k}: distinto del homónimo de MvL `{sn}` ({len(c)} f vs {len(twin)} f, {err:.0f}°): "
                                "posible clip equivocado (el importador lo busca por nombre)")
        clips[k] = e
for grp in ("large", "small"):
    for k, c in A.get(grp, {}).items():
        if isinstance(c, list) and c:
            clips[f"mvl:{grp}:{k}"] = {"fuente": "MvL", "grupo": grp, "fotogramas": len(c), "deforma": round(anisotropy(c), 2)}

# ---------- Animator del MMIM: cada estado tiene su clip ----------
estados = {}
if anim_mm:
    for li, L in enumerate(anim_mm["controller"]["layers"]):
        for s in L["states"]:
            for node in s.get("tree", []):
                cl = node.get("clip")
                if not cl:
                    continue
                key = "mmim:" + cl
                ok_l = key in A.get("mmim", {})
                ok_s = any(k.endswith("|" + cl.split("|")[-1]) or k == "mmim:small_model|" + cl for k in A.get("mmim_small", {}))
                estados[f"{li}:{s['name']}"] = {"clip": cl, "grande": ok_l, "pequeño": ok_s, "velocidad": s.get("speed")}
                if li == 0 and not ok_l:
                    problems.append(f"estado `{s['name']}` del Animator del MMIM: falta el clip `{cl}` (grande)")
else:
    problems.append("falta mmim_animator.json")

# ---------- mallas: escala y huesos comunes ----------
mallas = {}
ref_bones = None
for name in ("mmim_large.json", "mmim_small.json"):
    d = J(name)
    if not d:
        problems.append(f"falta {name}")
        continue
    v = np.array(d["v"]); h = float(v[:, 1].max() - v[:, 1].min())
    mallas[name] = {"vertices": len(v), "alto": round(h, 2), "huesos": d["bones"], "materiales": d.get("mats")}
    ref_bones = ref_bones or d["bones"]
    if set(d["bones"]) != set(ref_bones):
        problems.append(f"{name}: huesos distintos de los del cuerpo grande")
for size, m in mv.get("models", {}).items():
    b = m.get("body")
    if b:
        v = np.array(b["v"]); mallas[f"mvl:{size}"] = {"vertices": len(v), "alto": round(float(v[:, 1].max() - v[:, 1].min()), 2), "huesos": b["bones"]}
        if ref_bones and set(b["bones"]) != set(ref_bones):
            problems.append(f"malla MvL {size}: huesos distintos de los del MMIM")
if "mmim_large.json" in mallas and "mvl:large" in mallas:
    r = mallas["mmim_large.json"]["alto"] / max(mallas["mvl:large"]["alto"], 1e-6)
    notes.append(f"alto MMIM grande (con cabeza) / cuerpo MvL grande (sin cabeza) = {r:.2f}")
    if not 1.3 < r < 1.8:
        problems.append(f"escala del cuerpo grande del MMIM sospechosa (×{r:.2f} respecto a MvL)")

# ---------- texturas: los trajes comparten la UV del cuerpo ----------
from PIL import Image
tex = {}
for f in sorted(glob.glob(os.path.join(MA, "*.png"))):
    try:
        tex[os.path.basename(f)] = Image.open(f).size
    except Exception:
        problems.append(f"textura ilegible: {os.path.basename(f)}")
cuerpo = [t for t in tex if t.startswith("mmim_body_") or t.startswith("mvl_all")]
sizes = {tex[t] for t in cuerpo}
if len(sizes) > 1:
    problems.append(f"las texturas de cuerpo no tienen todas el mismo tamaño: { {t: tex[t] for t in cuerpo} }")

# ---------- formas de Mario (lo que usa el juego) ----------
formas = {  # "clave" = constante de PortMarioView
    "pequeño": {"malla": "mmim_small.json", "textura": "mmim_small_mat_mario_small_body_0.png", "animator": "MMIM"},
    "grande": {"malla": "mmim_large.json", "textura": "mmim_body_0.png", "animator": "MMIM"},
    "fuego": {"malla": "mmim_large.json", "textura": "mmim_body_1.png", "animator": "MMIM"},
    "hielo": {"malla": "mmim_large.json", "textura": "mvl_all_iceflower.png", "animator": "MMIM", "nota": "textura de MvL (el MMIM no tiene flor de hielo)"},
    "hoja": {"malla": "tanooki.json", "textura": "mmim_tanooki.png", "animator": "MMIM", "piezas": ["tail.json", "handA_l.json", "handA_r.json"]},
    "caparazón": {"malla": "mmim_large.json", "textura": "mmim_body_0.png", "animator": "MMIM", "piezas": ["mmim_blue_shell.json"]},
    "martillo": {"malla": "mmim_large.json", "textura": "mmim_body_6.png", "animator": "MMIM", "piezas": ["mmim_hammer_helmet.json", "mmim_hammer_shell.json"]},
    "hélice": {"malla": "mmim_large.json", "textura": "mmim_body_2.png", "animator": "MMIM", "piezas": ["mmim_polygon0_001.json", "mmim_polygon3_001.json"]},
    "mini": {"malla": "mmim_small.json", "textura": "mmim_small_mat_mario_small_body_0.png", "animator": "MMIM"},
}
for n, f in formas.items():
    for k in ["malla"] + f.get("piezas", []):
        fn = f[k] if k == "malla" else k
        if not os.path.exists(os.path.join(MA, fn)):
            problems.append(f"forma {n}: falta {fn}")
    if f["textura"] not in tex:
        problems.append(f"forma {n}: falta la textura {f['textura']}")

# ---------- sonidos: evento → sonido del MMIM (wav) con alternativa del ROM, o solo ROM ----------
sfx = sorted(os.path.basename(p)[:-4] for p in glob.glob(os.path.join(MA, "sfx", "*.wav")))
sonidos = {
    "coger_poder": {"mmim": "penguincollect", "rom": "SE_PLY_CHANGE_BIG"},
    "reserva_usar": {"mmim": "powerup_reserve_use", "rom": "SE_SYS_STOCK_ITEM_USE"},
    "reserva_guardar": {"mmim": "powerup_reserve_store", "rom": "SE_SYS_STOCK_ITEM"},
    "mini_salto": {"mmim": "minimushroom_jump", "rom": "SE_PLY_JUMP"},
    "hoja_planeo": {"mmim": "tanookifloat"},
    "hoja_coletazo": {"mmim": "tanookiswipe", "rom": "SE_PLY_SPIN_JUMP_M"},
    "caparazon_patada": {"mmim": "shell_kick", "rom": "SE_EMY_KAME_HIT_1"},
    "caparazon_azul_entrar": {"mmim": "blueshell_enter", "rom": "SE_PLY_CHANGE_SMALL"},
    "helice_inicio": {"mmim": "propellermushroom_start", "rom": "SE_PLY_SPIN_JUMP_M"},
    "helice_giro": {"mmim": "propellermushroom_spin"},
    "lanzar_fuego": {"mmim": "fireball_shoot", "rom": "SE_PLY_THROW_FIRE"},
    "lanzar_hielo": {"mmim": "iceball_shoot", "rom": "SE_PLY_THROW_FIRE"},
    "bola_hielo_romper": {"mmim": "iceball_break", "rom": "SE_OBJ_FIREBALL_DISAPP"},
    "congelar": {"mmim": "freeze", "rom": "SE_PLY_ICE_SLIP"},
    "hielo_romper": {"mmim": "freeze_shatter", "rom": "SE_OBJ_BLOCK_BREAK"},
    "hielo_derretir": {"mmim": "freeze_melt"},
    "nadar_brazada": {"rom": "SE_PLY_SWIM"},
    "agua_entrar_salir": {"rom": "SE_PLY_LAND_WATER"},
    "agua_entrar_salir_mini": {"rom": "SE_PLY_LAND_WATER_M"},
    "estrella_musica": {"bgm": "BGM_MUTEKI"},
    # Giro en el aire al estilo NSMB Wii: su sonido original (SE_PLY_SPIN_ONCE del brsar del Wii), con la
    # prioridad del efecto de giro de la DS (y ese mismo si no están los archivos del Wii).
    "giro_aire": {"wii": "SE_PLY_SPIN_ONCE", "rom": "SE_PLY_SPIN_JUMP_M"},
}
avisos = []
for ev, src in sonidos.items():
    if "mmim" in src and src["mmim"] not in sfx:
        avisos.append(f"sonido {ev}: no está {src['mmim']}.wav en estos recursos" + (f" (suena {src['rom']} del ROM)" if "rom" in src else " (no suena)"))

# ---------- sustituciones de clips (los aplica el juego al cargar) ----------
sustituciones = {
    # El importador antiguo buscaba por nombre y cogió un `jump2` homónimo (61 f) que no es el del estado
    # `falling`; el real es el original de NSMB que el MMIM comparte con MvL.
    "mmim:mario_model_mg|jump2_mario_model_mg": {"por": "large:jump2", "si_fotogramas_mayor_que": 20},
}
problems = [p for p in problems if not any(k in p for k in sustituciones)]

cat = {"formas": formas, "clips": clips, "estados_animator": estados, "mallas": mallas, "texturas": tex,
       "sonidos": sonidos, "sustituciones": sustituciones, "sfx_mmim": sfx, "problemas": problems, "avisos": avisos, "notas": notes}
os.makedirs(os.path.dirname(OUT) or ".", exist_ok=True)
json.dump(cat, open(OUT, "w"), ensure_ascii=False, indent=1)
print(f"catálogo: {len(formas)} formas, {len(clips)} clips, {len(estados)} estados, {len(tex)} texturas, {len(sfx)} sonidos del MMIM")
for n in notes:
    print("nota:", n)
for a in avisos:
    print("aviso:", a)
print(f"problemas: {len(problems)}")
for p in problems:
    print(" -", p)
if "--check" in sys.argv:
    sys.exit(1 if problems else 0)
