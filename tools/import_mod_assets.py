#!/usr/bin/env python3
"""Extrae de la copia del jugador de Mario vs Luigi y de MiiBumm's Mega Item Mod los recursos que usa el
port (flor de hielo y Super Hoja) a una carpeta propia. Nada de esto va en el proyecto: el juego la lee en
tiempo de ejecución (variable MOD_ASSETS, user://mod_assets o la carpeta mod_assets/ del proyecto, ignorada).

Uso: python3 import_mod_assets.py <carpeta MarioVsLuigi-Win64> <carpeta MMIM> <salida>
Requiere UnityPy (pip install UnityPy)."""
import glob, json, os, sys
import UnityPy

mvl, mmim, out = sys.argv[1:4]
os.makedirs(out, exist_ok=True)
open(os.path.join(out, ".gdignore"), "w").close()  # Godot no la importa: se lee en tiempo de ejecución


def save(img, name):
    img.convert("RGBA").save(os.path.join(out, name))


def tr(t):
    p, r = t.m_LocalPosition, t.m_LocalRotation
    return {"pos": [p.x, p.y, p.z], "rot": [r.x, r.y, r.z, r.w], "scale": t.m_LocalScale.x}


# --- Mario vs Luigi: flor de hielo ---
env = UnityPy.load(glob.glob(os.path.join(mvl, "*_Data", "data.unity3d"))[0])
want = {"IceFlower": "ice_flower.png", "reserve-ice": "reserve_ice.png", "reserve-mini": "reserve_mini.png",
        "reserve-propeller": "reserve_propeller.png", "reserve-Hammer": "reserve_hammer.png"}
for i in range(4):
    want["iceball_%d" % i] = "iceball_%d.png" % i
for i in (4, 5, 6):
    want["Iceball_%d" % i] = "iceball_bit_%d.png" % i
for o in env.objects:
    if o.type.name == "Sprite" and o.peek_name() in want:
        s = o.read()
        save(s.image, want.pop(s.m_Name))
    elif o.type.name == "Texture2D" and o.peek_name() in ("mario_tx_all_albedo", "mario_tx_all_iceflower_albedo", "mario_tx_cap_albedo", "mario_tx_cap_iceflower_albedo"):
        t = o.read()  # texturas de Mario normal y de hielo (para pasar sus píxeles al modelo de la DS)
        save(t.image, t.m_Name.replace("_albedo", "").replace("mario_tx_", "mvl_") + ".png")
    elif o.type.name == "Texture2D" and o.peek_name() in ("frozencube", "ice-break"):
        t = o.read()
        save(t.image, t.m_Name.replace("-", "_") + ".png")

# --- MMIM: Super Hoja (Mario mapache: orejas + cola, las piezas del propio Mario del mod) ---
import numpy as np


def mat4(t):
    p, r, sc = t.m_LocalPosition, t.m_LocalRotation, t.m_LocalScale
    x, y, z, w = r.x, r.y, r.z, r.w
    R = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                  [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                  [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])
    M = np.eye(4)
    M[:3, :3] = R @ np.diag([sc.x, sc.y, sc.z])
    M[:3, 3] = [p.x, p.y, p.z]
    return M


def chain_of(go):
    t = [c.read() for c in go.m_Components if c.read().object_reader.type.name == "Transform"][0]
    out = []
    while t is not None:
        out.append(t)
        t = t.m_Father.read() if t.m_Father and t.m_Father.path_id else None
    return out


def model_mat(chain):
    """Matriz del nodo en el espacio de `mario_model_mg` (sin su escala ×100)."""
    names = [t.m_GameObject.read().m_Name for t in chain]
    M = np.eye(4)
    for t in chain[:names.index("mario_model_mg")]:
        M = mat4(t) @ M
    return M, names


# Unity (mano izquierda, Z arriba bajo mario_model_mg) → modelo de la DS (Y arriba): (−x, z, −y) × 100.
C = np.array([[-1, 0, 0], [0, 0, 1], [0, -1, 0]], float) * 100.0


def bake(name, mesh, node_chain, bone, tex, skin=None):
    M, names = model_mat(node_chain)
    bi = names.index(bone)
    B, _ = model_mat(node_chain[bi:])
    if skin is not None:
        # Malla con huesos: sus vértices están en el espacio de enlace; se colocan con el primer hueso
        # (raíz de la cola): mundo = hueso · bindpose.
        bones, bind = skin
        bp = np.array([[bind[0].e00, bind[0].e01, bind[0].e02, bind[0].e03], [bind[0].e10, bind[0].e11, bind[0].e12, bind[0].e13],
                       [bind[0].e20, bind[0].e21, bind[0].e22, bind[0].e23], [0, 0, 0, 1]])
        M = model_mat(chain_of(bones[0].read().m_GameObject.read()))[0] @ bp
    # Del hueso en la pose del prefab a su pose de enlace (= reposo de la DS): exacto aunque el prefab
    # esté guardado en otra pose.
    G = UB[bone] @ np.linalg.inv(B)
    v, uv, f = [], [], []
    for line in mesh.export().splitlines():
        p = line.split()
        if p and p[0] == "v":
            # el OBJ de UnityPy ya invierte X: se deshace para usar las coordenadas de Unity
            pu = np.array([-float(p[1]), float(p[2]), float(p[3]), 1.0])
            v.append([round(float(x), 4) for x in C @ (G @ M @ pu)[:3]])
        elif p and p[0] == "vt":
            uv.append([float(x) for x in p[1:3]])
        elif p and p[0] == "f":
            f.append([int(x.split("/")[0]) - 1 for x in p[1:4]])
    piv = C @ (G @ M @ np.array([0.0, 0.0, 0.0, 1.0]))[:3]
    ax = C @ (G @ M @ np.array([0.0, 0.0, 1.0, 0.0]))[:3]
    ax = ax / (np.linalg.norm(ax) or 1.0)
    json.dump({"v": v, "uv": uv, "f": f, "bone": {"head": "face_1"}.get(bone, bone), "space": "model",
               "pivot": [round(float(x), 5) for x in piv], "axis": [round(float(x), 5) for x in ax]}, open(os.path.join(out, name + ".json"), "w"))
    save(tex.images[0] if hasattr(tex, "images") else tex.image, name + ".png")


env = UnityPy.load(*glob.glob(os.path.join(mmim, "*_Data", "*.assets")))
MMIM_PROPS = {"hammer_helmet", "hammer_shell", "builderhat", "builderbeltnohammer", "superhammer", "cloudhat", "cloudscarf",
              "boomerhelmet", "boomerang_helmet", "chestplate", "shell", "beewings", "blue_shell"}
# Poses de enlace de los huesos del Mario del mod (malla `mario_model_mg.001`), en el espacio de
# mario_model_mg con las mismas unidades que las poses del prefab.
UB = {}
for o in env.objects:
    if o.type.name == "SkinnedMeshRenderer" and not UB:
        try:
            r = o.read()
            go = r.m_GameObject.read()
            ch = chain_of(go)
            if go.m_Name != "mario_model_mg.001" or "PlayerMario" not in [t.m_GameObject.read().m_Name for t in ch]:
                continue
        except Exception:
            continue
        Wm = model_mat(ch)[0]
        for b, bp in zip(r.m_Bones, r.m_Mesh.read().m_BindPose):
            Bm = np.array([[bp.e00, bp.e01, bp.e02, bp.e03], [bp.e10, bp.e11, bp.e12, bp.e13], [bp.e20, bp.e21, bp.e22, bp.e23], [0, 0, 0, 1]])
            W = Wm @ np.linalg.inv(Bm)
            Rm = W[:3, :3] / np.linalg.norm(W[:3, :3], axis=0)
            U = np.eye(4)
            U[:3, :3] = Rm
            U[:3, 3] = W[:3, 3] * 100.0
            UB[b.read().m_GameObject.read().m_Name] = U
done = set()
for o in env.objects:
    tn = o.type.name
    if tn == "Texture2DArray" and o.peek_name() in ("tanooki", "mario_big") and o.peek_name() not in done:
        done.add(o.peek_name())  # textura del traje de tanuki y la normal de Mario (mismo esquema)
        ims_ = o.read().images
        save(ims_[0], "mmim_" + o.peek_name() + ".png")
        if o.peek_name() == "mario_big":
            # Una textura por grupo de 4 capas (albedo + máscaras); el grupo lo elige el shader con
            # PowerupState (PlayerAnimationController.UpdateAnimatorStates del MMIM):
            # 1 fuego, 2 hélice, 3 nube, 4 oro, 5 hoja invencible, 6 traje martillo, 7 rayo, 8 súper martillo, 9 bumerán.
            for g_ in range(len(ims_) // 4):
                save(ims_[g_ * 4], "mmim_body_%d.png" % g_)
    elif tn == "Texture2D" and o.peek_name() in ("smb3leaf", "tailslash") and o.peek_name() not in done:
        t = o.read()
        done.add(t.m_Name)
        img = t.image.convert("RGBA")
        if t.m_Name == "smb3leaf":  # dos fotogramas de 16×18
            for k in range(2):
                save(img.crop((16 * k, 0, 16 * k + 16, 18)), "leaf_%d.png" % k)
        else:
            save(img, "tailslash.png")
    elif tn == "Sprite" and o.peek_name() == "reserve_leaf" and "reserve_leaf" not in done:
        done.add("reserve_leaf")
        save(o.read().image, "reserve_leaf.png")
    elif tn == "Sprite" and o.peek_name() in ("leaffall_0", "leaffall_1", "leaffall_2") and o.peek_name() not in done:
        done.add(o.peek_name())  # hoja del nivel al estilo NSMB (con ojos), 3 fotogramas de balanceo
        save(o.read().image, o.peek_name() + ".png")
    elif tn in ("SkinnedMeshRenderer", "MeshRenderer"):
        r = o.read()
        try:
            go = r.m_GameObject.read()
            chain = chain_of(go)
            names = [t.m_GameObject.read().m_Name for t in chain]
            mats = [m.read() for m in r.m_Materials]
        except Exception:
            continue
        if "PlayerMario" not in names or "LargeMario" not in names and "mario_model_mg" not in names:
            continue
        mname = mats[0].m_Name if mats else ""
        texs = [v.m_Texture.read() for k, v in mats[0].m_SavedProperties.m_TexEnvs if v.m_Texture] if mats else []
        if not texs:
            continue
        if tn == "MeshRenderer" and len(names) > 2 and names[1] == "tanookihands":
            # Guantes del traje de tanuki (su malla no trae manos): A y B en cada muñeca.
            side = "l" if names[2] == "wrist_l1" else "r"
            key = "hand%s_%s" % (go.m_Name[-1], side)
            if key not in done:
                done.add(key)
                mf = [c.read() for c in go.m_Components if c.read().object_reader.type.name == "MeshFilter"][0]
                bake(key, mf.m_Mesh.read(), chain, names[2], texs[0])
        elif tn == "MeshRenderer" and (go.m_Name in MMIM_PROPS or "PropellerHat" in names) and "mmim_" + go.m_Name not in done:
            # Objetos de cada poder del MMIM (PlayerAnimationController los activa según el estado),
            # rígidos sobre el hueso más cercano del esqueleto.
            done.add("mmim_" + go.m_Name)
            bone_ = next((n_ for n_ in names[1:] if n_ in UB), None)
            mfs = [c.read() for c in go.m_Components if c.type.name == "MeshFilter"]
            if bone_ and mfs:
                key = "mmim_" + go.m_Name.replace(".", "_").replace(" ", "_")
                envs_ = {k_: v_.m_Texture for k_, v_ in mats[0].m_SavedProperties.m_TexEnvs if v_.m_Texture}
                tk_ = next((k_ for k_ in ("_Textures", "_MainTex", "_BaseMap") if k_ in envs_), None)
                tex_ = envs_[tk_].read() if tk_ else texs[0]
                bake(key, mfs[0].m_Mesh.read(), chain, bone_, tex_)
                print("objeto del MMIM:", key, "sobre", bone_, "textura", tex_.m_Name)
        elif go.m_Name == "scarf" and "scarf" not in done:
            done.add("scarf")  # pañuelo rojo del cuello de Mario
            if tn == "SkinnedMeshRenderer":
                mesh = r.m_Mesh.read()
                bake("scarf", mesh, chain, "spin", texs[0], (r.m_Bones, mesh.m_BindPose))
            else:
                mf = [c.read() for c in go.m_Components if c.read().object_reader.type.name == "MeshFilter"][0]
                bake("scarf", mf.m_Mesh.read(), chain, "spin", texs[0])
        elif tn == "SkinnedMeshRenderer" and mname == "tail" and "tail" not in done:
            done.add("tail")
            mesh = r.m_Mesh.read()
            bake("tail", mesh, chain, "spin", texs[0], (r.m_Bones, mesh.m_BindPose))
print("listo:", sorted(os.listdir(out)))


# --- Cola de MMIM animada: sus clips (tailwait, tailattack, tailfly) aplicados a su esqueleto y piel,
# guardados como posiciones de vértices por fotograma (60 por segundo) en el espacio de la DS. ---
import struct, zlib
from UnityPy.helpers.MeshHelper import MeshHandler


def quat_mat(x, y, z, w):
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def trs(p, q, s):
    M = np.eye(4)
    M[:3, :3] = quat_mat(*q) @ np.diag(s)
    M[:3, 3] = p
    return M


def clip_curves(clip):
    """Curvas del clip (streamed + dense + constantes) → función f(t) -> lista de valores."""
    mc = clip.m_MuscleClip.m_Clip.data
    raw = struct.pack("<%dI" % len(mc.m_StreamedClip.data), *mc.m_StreamedClip.data)
    ns = mc.m_StreamedClip.curveCount
    keys = {i: [] for i in range(ns)}  # índice -> [(t0, coefs)]
    o = 0
    while o + 8 <= len(raw):
        t, n = struct.unpack_from("<fI", raw, o)
        o += 8
        for _ in range(n):
            idx, a, b, c, d = struct.unpack_from("<I4f", raw, o)
            o += 20
            if idx in keys:
                keys[idx].append((t, (a, b, c, d)))
    dense = mc.m_DenseClip
    nd = dense.m_CurveCount
    const = list(mc.m_ConstantClip.data)

    def at(t):
        vals = []
        for i in range(ns):
            ks = keys[i]
            k = ks[0]
            for kk in ks:
                if kk[0] <= t:
                    k = kk
            dt = t - k[0]
            a, b, c, d = k[1]
            vals.append(((a * dt + b) * dt + c) * dt + d)
        if nd:
            fi = min(int((t - dense.m_BeginTime) * dense.m_SampleRate), dense.m_FrameCount - 1)
            vals += list(dense.m_SampleArray[fi * nd:(fi + 1) * nd])
        return vals + const
    return at


tail_r = None
clips = {}
for o in env.objects:
    if o.type.name == "AnimationClip" and o.peek_name() in ("tailwait", "tailattack", "tailfly") and o.peek_name() not in clips:
        clips[o.peek_name()] = o.read()
    elif o.type.name == "SkinnedMeshRenderer" and tail_r is None:
        r = o.read()
        try:
            names = [t.m_GameObject.read().m_Name for t in chain_of(r.m_GameObject.read())]
            if "PlayerMario" in names and r.m_Materials[0].read().m_Name == "tail":
                tail_r = r
        except Exception:
            pass
def bake_tail(tail_r, out_dir=None, out_name="tail"):
    out_dir = out_dir or out
    node_chain = chain_of(tail_r.m_GameObject.read())[1:]  # nodo padre con el Animator (raíz de las rutas)
    root_t = node_chain[0]
    Wroot, names = model_mat(node_chain)
    Gspin = UB["spin"] @ np.linalg.inv(model_mat(node_chain[names.index("spin"):])[0])
    # Árbol de transforms bajo el nodo raíz: ruta -> (transform, ruta del padre)
    tree = {}

    def walk(t, pre, parent):
        for k in t.m_Children:
            kt = k.read()
            p = pre + kt.m_GameObject.read().m_Name
            tree[p] = (kt, parent)
            walk(kt, p + "/", p)
    walk(root_t, "", None)
    hash2path = {zlib.crc32(p.encode()): p for p in tree}
    mesh = tail_r.m_Mesh.read()
    h = MeshHandler(mesh)
    h.process()
    verts = [np.array(list(v[:3]) + [1.0]) for v in h.m_Vertices]
    bw, bi = h.m_BoneWeights, h.m_BoneIndices
    bone_paths = []
    for b in tail_r.m_Bones:
        bt = b.read()
        bone_paths.append([p for p, (t, _) in tree.items() if t.object_reader.path_id == bt.object_reader.path_id][0])
    binds = [np.array([[m.e00, m.e01, m.e02, m.e03], [m.e10, m.e11, m.e12, m.e13], [m.e20, m.e21, m.e22, m.e23], [0, 0, 0, 1]]) for m in mesh.m_BindPose]

    def local_of(t):
        p, q, s = t.m_LocalPosition, t.m_LocalRotation, t.m_LocalScale
        return [p.x, p.y, p.z], [q.x, q.y, q.z, q.w], [s.x, s.y, s.z]

    def frame_verts(overrides):
        cache = {}

        def world(p):
            if p in cache:
                return cache[p]
            t, parent = tree[p]
            pos, q, s = overrides.get(p, local_of(t))
            M = trs(pos, q, s)
            cache[p] = (world(parent) if parent else Wroot) @ M
            return cache[p]
        skin = [world(bp) @ binds[i] for i, bp in enumerate(bone_paths)]
        out = []
        for vi, v in enumerate(verts):
            acc = np.zeros(4)
            ws = bw[vi] if bw else [1.0]
            ids = bi[vi] if bi else [0]
            for w, j in zip(ws, ids):
                if w > 0:
                    acc += w * (skin[int(j)] @ v)
            out.append([round(float(x), 4) for x in C @ (Gspin @ acc)[:3]])
        return out
    anims = {}
    for cname, clip in TAIL_CLIPS.items():
        at = clip_curves(clip)
        binds_ = clip.m_ClipBindingConstant.genericBindings
        frames = []
        n = max(1, int(round(clip.m_MuscleClip.m_StopTime * 60)))
        for fi in range(n):
            vals = at(fi / 60.0)
            ov = {}
            k = 0
            for b in binds_:
                cnt = {1: 3, 2: 4, 3: 3, 4: 3}.get(b.attribute, 1)
                p = hash2path.get(b.path)
                if p is not None and b.typeID == 4:
                    cur = ov.get(p) or [list(x) for x in local_of(tree[p][0])]
                    seg = vals[k:k + cnt]
                    if b.attribute == 1:
                        cur[0] = seg
                    elif b.attribute == 2:
                        cur[1] = seg
                    elif b.attribute == 3:
                        cur[2] = seg
                    ov[p] = cur
                k += cnt
            frames.append(frame_verts(ov))
        anims[cname] = frames
    tris = h.get_triangles()[0] if hasattr(h, "get_triangles") else []
    uv = [list(u[:2]) for u in h.m_UV0]
    flat = [list(t) for t in tris] if tris and not isinstance(tris[0], int) else [tris[i:i + 3] for i in range(0, len(tris), 3)]
    # Malla en otras unidades (la cola de zorro de Luigi viene ×100): se escala alrededor de `spin`.
    ps = C @ UB["spin"][:3, 3]
    allp = [p for fr in anims.values() for vv in fr for p in vv] or frame_verts({})
    ext = float(np.ptp(np.array(allp), axis=0).max())
    if ext > 60.0:
        k_ = 0.01
        anims = {kk: [[[round(float(ps[i] + (v[i] - ps[i]) * k_), 4) for i in range(3)] for v in fr] for fr in frs] for kk, frs in anims.items()}
        print("cola", out_name, "escalada ×0,01 (tamaño", ext, ")")
    v0 = anims.get("tailwait", [None])[0]
    if v0 is None:
        v0 = frame_verts({})
        if ext > 60.0:
            v0 = [[round(float(ps[i] + (v[i] - ps[i]) * 0.01), 4) for i in range(3)] for v in v0]
    json.dump({"bone": "spin", "space": "model", "uv": uv, "f": flat, "v": v0, "anims": anims},
              open(os.path.join(out_dir, out_name + ".json"), "w"))
    print("cola animada:", out_name, {k: len(v) for k, v in anims.items()})


TAIL_CLIPS = dict(clips)
if tail_r is not None:
    bake_tail(tail_r)



# --- Traje de tanuki de MMIM: su código cambia la malla del cuerpo por `mario_model` (tanookiMesh) con el
# material `mat_mario_tanooki` (textura `tanooki`). Misma piel y huesos que el Mario normal del mod. ---
tan = None
body_smr = None
for o in env.objects:
    if o.type.name == "Mesh" and o.peek_name() == "mario_model" and tan is None:
        m_ = o.read()
        if len(m_.m_BindPose) == 16:  # la de Mario (16 huesos); hay otra homónima de otro personaje
            tan = m_
    elif o.type.name == "SkinnedMeshRenderer" and body_smr is None:
        try:
            r = o.read()
            go = r.m_GameObject.read()
            ch = chain_of(go)
            if go.m_Name == "mario_model_mg.001" and "PlayerMario" in [t.m_GameObject.read().m_Name for t in ch]:
                body_smr = (r, ch)
        except Exception:
            pass
if tan is not None and body_smr is not None:
    r, ch = body_smr
    h = MeshHandler(tan)
    h.process()
    Wm = model_mat(ch)[0]
    C2 = C * 100.0
    bones = [{"head": "face_1"}.get(b.read().m_GameObject.read().m_Name, b.read().m_GameObject.read().m_Name) for b in r.m_Bones]
    json.dump({"v": [[round(float(x), 4) for x in C2 @ (Wm @ np.array(list(p[:3]) + [1.0]))[:3]] for p in h.m_Vertices],
               "uv": [list(u[:2]) for u in h.m_UV0], "w": [list(x) for x in h.m_BoneWeights], "i": [list(x) for x in h.m_BoneIndices],
               "bones": bones, "subs": [[list(t) for t in sm] for sm in h.get_triangles()]},
              open(os.path.join(out, "tanooki.json"), "w"))
    print("traje de tanuki:", len(h.m_Vertices), "vértices,", [len(x) for x in h.get_triangles()], "triángulos")


# --- Mario grande y pequeño PROPIOS del MMIM (mallas `mario_model_mg.001` y `small_model.001` con sus
# submallas y texturas): se guardan como mmim_large.json / mmim_small.json con el mismo formato que el
# traje de tanuki (+ "mats": [material, textura]) y sus texturas en mmim_*.png. ---
def export_mmim_body(go_name, node, key, sc=1.0):
    for o_ in env.objects:
        if o_.type.name != "SkinnedMeshRenderer":
            continue
        try:
            r_ = o_.read()
            go_ = r_.m_GameObject.read()
            ch_ = chain_of(go_)
            nm_ = [t.m_GameObject.read().m_Name for t in ch_]
            if go_.m_Name != go_name or "PlayerMario" not in nm_ or len(r_.m_Bones) != 16:
                continue
        except Exception:
            continue
        mesh_ = r_.m_Mesh.read()
        h_ = MeshHandler(mesh_)
        h_.process()
        M_ = np.eye(4)
        for t in ch_[:nm_.index(node)]:
            M_ = mat4(t) @ M_
        bn_ = [{"head": "face_1"}.get(b.read().m_GameObject.read().m_Name, b.read().m_GameObject.read().m_Name) for b in r_.m_Bones]
        mats_ = []
        for m_ in r_.m_Materials:
            mt_ = m_.read()
            envs_ = {k_: v_.m_Texture for k_, v_ in mt_.m_SavedProperties.m_TexEnvs if v_.m_Texture}
            tk_ = next((k_ for k_ in ("_Textures", "EyeTextures", "_MainTex") if k_ in envs_), None)
            tx_ = envs_[tk_].read() if tk_ else None
            mats_.append([mt_.m_Name, tx_.m_Name if tx_ else ""])
            if tx_ is not None:
                ims2_ = tx_.images if hasattr(tx_, "images") else [tx_.image]
                for li_, im_ in enumerate(ims2_[:8]):
                    save(im_, "mmim_%s_%s_%d.png" % (key, mt_.m_Name, li_))
        json.dump({"v": [[round(float(x), 4) for x in (C * 100.0 * sc) @ (M_ @ np.array(list(p[:3]) + [1.0]))[:3]] for p in h_.m_Vertices],
                   "uv": [list(u[:2]) for u in h_.m_UV0], "w": [list(x) for x in h_.m_BoneWeights], "i": [list(x) for x in h_.m_BoneIndices],
                   "bones": bn_, "subs": [[list(t) for t in sm] for sm in h_.get_triangles()], "mats": mats_},
                  open(os.path.join(out, "mmim_%s.json" % key), "w"))
        print("cuerpo del MMIM", key, len(h_.m_Vertices), "vértices", mats_, bn_)
        return


export_mmim_body("mario_model_mg.001", "mario_model_mg", "large")
export_mmim_body("small_model.001", "small_model", "small", 0.01)  # el nodo small_model no trae la escala 0,01
# Traje de pingüino del MMIM (PlayerMario/Models/PenguinMario/mario_model_mg/PenguinMario): misma
# estructura que el cuerpo grande (16 huesos); textura `pengmar` (4 capas) → mmim_penguin_*.png.
export_mmim_body("PenguinMario", "mario_model_mg", "penguin")

# --- Mario de Mario vs Luigi como modelo base: mallas (grande y pequeño, cabezas con y sin gorra),
# texturas y animaciones. Las animaciones se guardan como cambio respecto a la pose de enlace en el
# espacio del modelo de la DS; el juego las pasa a su esqueleto (las que no trae MvL salen de la ROM). ---
import math
mvl_env = UnityPy.load(glob.glob(os.path.join(mvl, "*_Data", "data.unity3d"))[0])


def tr_of(go):
    for c in go.m_Components:
        try:
            x = c.read()
        except Exception:
            continue
        if x.object_reader.type.name == "Transform":
            return x


def chain_t(t):
    out = []
    while t is not None:
        out.append(t)
        t = t.m_Father.read() if t.m_Father and t.m_Father.path_id else None
    return out


MODEL_NODES = ("LargeMario", "SmallMario")


def model_rel(chain):
    """Matriz del nodo respecto al nodo del modelo (LargeMario / SmallMario)."""
    names = [t.m_GameObject.read().m_Name for t in chain]
    end = [k for k, n in enumerate(names) if n in MODEL_NODES][0]
    M = np.eye(4)
    for t in chain[:end]:
        M = mat4(t) @ M
    return M


K = np.eye(4)
K[:3, :3] = C  # (−x, z, −y) × 100: unidades del modelo de la DS
Kinv = np.linalg.inv(K)
BONE = {"head": "face_1"}
TEX = {"mario_tx_all_albedo": "mvl_all.png", "mario_tx_all_fireflower_albedo": "mvl_all_fireflower.png",
       "mario_tx_all_iceflower_albedo": "mvl_all_iceflower.png", "mario_eyes": "mvl_eyes.png",
       "mario_eyes_nocap": "mvl_eyes_nocap.png", "mario_tx_head_albedo": "mvl_head.png",
       "mario_tx_cap_albedo": "mvl_cap.png", "mario_tx_cap_fireflower_albedo": "mvl_cap_fireflower.png",
       "mario_tx_cap_iceflower_albedo": "mvl_cap_iceflower.png", "blue_shell_tx_albedo": "blue_shell.png",
       "mario_tx_all_hammersuit_albedo": "mvl_all_hammersuit.png", "mario_tx_all_propellersuit_albedo": "mvl_all_propellersuit.png",
       "hammersuit_tx_helmet_albedo": "hammer_helmet.png", "hammersuit_tx_shell_albedo": "hammer_shell.png",
       "mario_tx_propellerhat_albedo": "propeller_hat.png"}
for o in mvl_env.objects:
    if o.type.name == "Texture2D" and o.peek_name() in TEX and not os.path.exists(os.path.join(out, TEX[o.peek_name()])):
        save(o.read().image, TEX[o.peek_name()])

models = {"large": {}, "small": {}}
root_go = {}
for o in mvl_env.objects:
    if o.type.name == "SkinnedMeshRenderer":
        try:
            r = o.read()
            go = r.m_GameObject.read()
            ch = chain_t(tr_of(go))
            names = [t.m_GameObject.read().m_Name for t in ch]
        except Exception:
            continue
        if "PlayerMario" not in names or go.m_Name not in ("body", "head_cap", "head_nocap"):
            continue
        size = "large" if "LargeMario" in names else ("small" if "SmallMario" in names else None)
        if size is None or go.m_Name in models[size]:
            continue
        mesh = r.m_Mesh.read()
        h = MeshHandler(mesh)
        h.process()
        # El nodo `body` (escala ×100, girado) hace de `mario_model_mg`: todo se mide en su espacio.
        body_t = [t for t in tr_of([c for c in ch if c.m_GameObject.read().m_Name in MODEL_NODES][0].m_GameObject.read()).m_Children]
        Tb = None
        for kk in body_t:
            kt = kk.read()
            if kt.m_GameObject.read().m_Name == "body":
                Tb = mat4(kt)
        Fi = np.linalg.inv(Tb)
        Wn = Fi @ model_rel(ch)
        bones = [b.read() for b in r.m_Bones]
        bnames = [BONE.get(b.m_GameObject.read().m_Name, b.m_GameObject.read().m_Name) for b in bones]
        bind = {}
        for b, bn, bp in zip(bones, bnames, mesh.m_BindPose):
            B = np.array([[bp.e00, bp.e01, bp.e02, bp.e03], [bp.e10, bp.e11, bp.e12, bp.e13], [bp.e20, bp.e21, bp.e22, bp.e23], [0, 0, 0, 1]])
            bind[bn] = (Wn @ np.linalg.inv(B), b, Fi)
        v = [[round(float(x), 4) for x in (K @ (Wn @ np.array(list(p[:3]) + [1.0])))[:3]] for p in h.m_Vertices]
        texs = []
        for m in r.m_Materials:
            mt = m.read()
            tn = [vv.m_Texture.read().m_Name for k, vv in mt.m_SavedProperties.m_TexEnvs if vv.m_Texture]
            texs.append([mt.m_Name, tn[0] if tn else ""])
        models[size][go.m_Name] = {"v": v, "uv": [list(u[:2]) for u in h.m_UV0], "w": [list(x) for x in h.m_BoneWeights],
                                   "i": [list(x) for x in h.m_BoneIndices], "bones": bnames,
                                   "subs": [[list(t) for t in sm] for sm in h.get_triangles()], "mats": texs, "_bind": bind}
        if size not in root_go:
            root_go[size] = [t for t in ch if t.m_GameObject.read().m_Name in MODEL_NODES][0]

# Piezas rígidas de MvL sobre un hueso: gorra en la mano (meta), caparazón azul (hueso `spin`), y las del
# Traje de Martillo (casco en la cabeza, caparazón en la espalda) y la hélice (sombrero con hélice en la cabeza).
# (nombre del objeto, hueso del prefab, clave del hueso de enlace, archivo, ascendiente obligatorio, ascendiente prohibido)
for go_name, bone_name, bind_key, out_name, need, deny in (
        ("cap_in_hand", "wrist_r1", "wrist_r1", "mvl_cap_in_hand", None, None),
        ("blue_shell", "spin", "spin", "mvl_blue_shell", None, None),
        ("HammerHelmet", "head", "face_1", "mvl_hammer_helmet", None, None),
        ("HammerShell", "spin", "spin", "mvl_hammer_shell", None, None),
        ("HammerTuckShell", "spin", "spin", "mvl_hammer_tuck", None, None),
        ("Propeller", "head", "face_1", "mvl_propeller", "PropellerHat", None),
        ("polygon0", "head", "face_1", "mvl_propeller_hat", "PropellerHat", None)):
    if "body" not in models["large"]:
        break
    for o in mvl_env.objects:
        if o.type.name != "MeshRenderer":
            continue
        try:
            r = o.read()
            go = r.m_GameObject.read()
            if go.m_Name != go_name:
                continue
            ch = chain_t(tr_of(go))
            nm = [t.m_GameObject.read().m_Name for t in ch]
            if "LargeMario" not in nm and "mario_model_mg" not in nm:
                continue
            if need and need not in nm:
                continue
            if deny and deny in nm:
                continue
            if any("InHand" in n_ for n_ in nm):
                continue
        except Exception:
            continue
        Ubw, bw_t, Fi = models["large"]["body"]["_bind"][bind_key]
        wi = nm.index(bone_name)
        Wp_w = Fi @ model_rel(ch[wi:])
        G = Ubw @ np.linalg.inv(Wp_w)
        Mc = Fi @ model_rel(ch)
        mf = [c.read() for c in go.m_Components if c.type.name == "MeshFilter"][0]
        h = MeshHandler(mf.m_Mesh.read())
        h.process()
        json.dump({"v": [[round(float(x), 4) for x in (K @ (G @ Mc @ np.array(list(p_[:3]) + [1.0])))[:3]] for p_ in h.m_Vertices],
                   "uv": [list(u[:2]) for u in h.m_UV0], "f": [list(t) for sm in h.get_triangles() for t in sm],
                   "bone": bind_key, "space": "model",
                   # Eje Z local del objeto y su origen (PropellerSpinner gira las aspas sobre su Z local).
                   "pivot": [round(float(x), 5) for x in (K @ (G @ Mc @ np.array([0.0, 0.0, 0.0, 1.0])))[:3]],
                   "axis": [round(float(x), 5) for x in (lambda v: v / np.linalg.norm(v))((K @ (G @ Mc @ np.array([0.0, 0.0, 1.0, 0.0])))[:3])]},
                  open(os.path.join(out, out_name + ".json"), "w"))
        print(out_name, len(h.m_Vertices), "vértices")
        break


# Martillo lanzado (proyectil): malla 3D del prefab `Hammer` (objeto `default`), centrada en su caja.
for o in mvl_env.objects:
    if o.type.name != "GameObject":
        continue
    go = o.read()
    if go.m_Name != "default":
        continue
    t = tr_of(go)
    chain = [x.m_GameObject.read().m_Name for x in chain_t(t)]
    if chain != ["default", "Hammer", "Graphics", "Hammer"]:
        continue
    mf = [c.read() for c in go.m_Components if c.type.name == "MeshFilter"][0]
    h = MeshHandler(mf.m_Mesh.read())
    h.process()
    # Vértices en el espacio del nodo `Hammer` (al que anima HammerSwing): su escala y el nodo `default`;
    # el giro de `Hammer` lo pone el clip en el juego. `graphics`: matriz de `Graphics` en la raíz.
    hm = t.m_Father.read()
    sc = hm.m_LocalScale
    Ml = np.diag([sc.x, sc.y, sc.z, 1.0]) @ mat4(t)
    V = np.array([(Ml @ np.array(list(p_[:3]) + [1.0]))[:3] for p_ in h.m_Vertices])
    G = mat4(hm.m_Father.read())
    hp = hm.m_LocalPosition
    json.dump({"v": [[round(float(a), 5) for a in v] for v in V], "uv": [list(u[:2]) for u in h.m_UV0],
               "f": [list(t_) for sm in h.get_triangles() for t_ in sm], "graphics": [[round(float(x), 6) for x in row] for row in G],
               "pos": [hp.x, hp.y, hp.z]}, open(os.path.join(out, "hammer_mesh.json"), "w"))
    for o2 in mvl_env.objects:
        if o2.type.name == "Texture2D" and o2.peek_name() == "hammer":
            save(o2.read().image, "hammer_tex.png")
            break
    print("martillo lanzado:", len(V), "vértices")
    break

# Árbol de transforms bajo LargeMario / SmallMario (raíz del Animator: rutas de las curvas).
tree = {}


def walk2(t, pre, parent):
    for k in t.m_Children:
        kt = k.read()
        p = pre + kt.m_GameObject.read().m_Name
        tree[p] = (kt, parent)
        walk2(kt, p + "/", p)
def make_tree(size):
    global tree, hash2path
    tree = {}
    walk2(root_go[size], "", None)
    hash2path = {zlib.crc32(p.encode()): p for p in tree}


def _qmul(a, b):
    ax, ay, az, aw = a
    bx, by, bz, bw = b
    return [aw * bx + ax * bw + ay * bz - az * by, aw * by - ax * bz + ay * bw + az * bx,
            aw * bz + ax * by - ay * bx + az * bw, aw * bw - ax * bx - ay * by - az * bz]


EULER_ORDER = os.environ.get("EULER_ORDER", "XYZ")  # medido: con ZXY la pose de reposo de MvL sale con las piernas dobladas


def euler_q(x, y, z, order=None):
    """Curvas de Euler de Unity (grados). Orden de aplicación de los ejes (primero → último): los clips
    importados del FBX (nombre con «|») van en XYZ; los hechos en el editor de Unity, en ZXY."""
    q = {"X": [math.sin(math.radians(x) / 2), 0, 0, math.cos(math.radians(x) / 2)],
         "Y": [0, math.sin(math.radians(y) / 2), 0, math.cos(math.radians(y) / 2)],
         "Z": [0, 0, math.sin(math.radians(z) / 2), math.cos(math.radians(z) / 2)]}
    r = [0, 0, 0, 1]
    for ax in (order or EULER_ORDER):  # el primero se aplica primero: queda a la derecha
        r = _qmul(q[ax], r)
    return r


ctrl = None
for o in mvl_env.objects:
    if o.type.name == "AnimatorController" and o.peek_name() == "LargeMario":
        ctrl = o.read()
clips = {"large": {}, "small": {}}


def clip_key(n):
    """Nombre corto con que se guarda un clip (el del FBX sin prefijo/sufijo; el resto tal cual)."""
    for pre, suf in (("mario_model_mg|", "_mario_model_mg"), ("small_model|", "_small_model")):
        if n.startswith(pre):
            return n.split("|", 1)[1].replace(suf, "").replace(".001", "")
    return n


# Todos los clips del Animator LargeMario (los que usan sus estados), y los del override SmallMario.
clip_info = {"large": {}, "small": {}}
small_over = {}
for o in mvl_env.objects:
    if o.type.name == "AnimatorOverrideController" and o.peek_name() == "SmallMario":
        for pr in o.read().m_Clips:
            if pr.m_OriginalClip and pr.m_OverrideClip:
                small_over[pr.m_OriginalClip.read().m_Name] = pr.m_OverrideClip.read()
for p in ctrl.m_AnimationClips:
    c = p.read()
    for size, cc in (("large", c), ("small", small_over.get(c.m_Name, c))):
        k = clip_key(cc.m_Name)
        clips[size].setdefault(k, cc)
        mcl = cc.m_MuscleClip
        clip_info[size][c.m_Name] = {"key": k, "loop": bool(mcl.m_LoopTime), "length": float(mcl.m_StopTime - mcl.m_StartTime)}

anims = {"large": {}, "small": {}}
for size, mdl in models.items():
    if "body" not in mdl or size not in root_go:
        continue
    make_tree(size)
    bind = dict(mdl["body"]["_bind"])
    for part in ("head_cap", "head_nocap"):
        if part in mdl:
            for k2, v2 in mdl[part]["_bind"].items():
                bind.setdefault(k2, v2)
    pre = ""
    bone_path = {}
    for bn, (Ub, bt, Fi) in bind.items():
        bone_path[bn] = [p for p, (t, _) in tree.items() if t.object_reader.path_id == bt.object_reader.path_id][0]
    for cname, clip in clips[size].items():
        at = clip_curves(clip)
        nfr = max(1, int(round(clip.m_MuscleClip.m_StopTime * 60)) + 1)
        frames = []
        for fi in range(nfr):
            vals = at(min(fi / 60.0, clip.m_MuscleClip.m_StopTime))
            ov = {}
            k = 0
            for b in clip.m_ClipBindingConstant.genericBindings:
                cnt = {1: 3, 2: 4, 3: 3, 4: 3}.get(b.attribute, 1)
                p = hash2path.get(b.path)
                if p is not None and b.typeID == 4 and p.startswith(pre):
                    t0 = tree[p][0]
                    cur = ov.get(p) or [[t0.m_LocalPosition.x, t0.m_LocalPosition.y, t0.m_LocalPosition.z],
                                        [t0.m_LocalRotation.x, t0.m_LocalRotation.y, t0.m_LocalRotation.z, t0.m_LocalRotation.w],
                                        [t0.m_LocalScale.x, t0.m_LocalScale.y, t0.m_LocalScale.z]]
                    seg = vals[k:k + cnt]
                    if b.attribute == 1:
                        cur[0] = seg
                    elif b.attribute == 2:
                        cur[1] = seg
                    elif b.attribute == 3:
                        cur[2] = seg
                    elif b.attribute == 4:
                        cur[1] = euler_q(*seg, order=("XYZ" if "|" in clip.m_Name else "ZXY"))
                    ov[p] = cur
                k += cnt
            cache = {}

            def world(p):
                if p in cache:
                    return cache[p]
                t, parent = tree[p]
                if t.m_GameObject.read().m_Name in MODEL_NODES:
                    cache[p] = Fi
                    return cache[p]
                pos, q, sc = ov.get(p) or [[t.m_LocalPosition.x, t.m_LocalPosition.y, t.m_LocalPosition.z],
                                          [t.m_LocalRotation.x, t.m_LocalRotation.y, t.m_LocalRotation.z, t.m_LocalRotation.w],
                                          [t.m_LocalScale.x, t.m_LocalScale.y, t.m_LocalScale.z]]
                M = trs(pos, q, sc)
                cache[p] = (world(parent) if parent else Fi) @ M
                return cache[p]
            fr = {}
            for bn, (Ub, bt, _f) in bind.items():
                D = K @ (world(bone_path[bn]) @ np.linalg.inv(Ub)) @ Kinv
                fr[bn] = [round(float(x), 5) for x in D[:3, :].flatten()]
            frames.append(fr)
        anims[size][cname] = frames

# --- Animaciones de Mario de MMIM para el traje de tanuki (coletazo, vuelo/planeo, giro), con el mismo
# método: cambio respecto a la pose de enlace, en el espacio del modelo de la DS. ---
def _d(x):
    """OffsetPtr (UnityPy nuevo) o el objeto directo (UnityPy antiguo)."""
    return getattr(x, "data", x)


def ctrl_dump(c):
    tos = dict(c.m_TOS)
    C = c.m_Controller
    nm = lambda i: tos.get(i, str(i))
    cl = [pp.read().m_Name for pp in c.m_AnimationClips]
    dv = _d(C.m_DefaultValues)
    params = []
    for v in _d(C.m_Values).m_ValueArray:
        T = {1: "float", 3: "int", 4: "bool", 9: "trigger"}.get(v.m_Type, str(v.m_Type))
        d = dv.m_FloatValues[v.m_Index] if v.m_Type == 1 else (dv.m_IntValues[v.m_Index] if v.m_Type == 3 else bool(dv.m_BoolValues[v.m_Index]))
        params.append({"name": nm(v.m_ID), "type": T, "default": d})

    def trans(t):
        t = _d(t)
        return {"to": t.m_DestinationState, "dur": t.m_TransitionDuration, "offset": t.m_TransitionOffset, "exit": t.m_ExitTime,
                "has_exit": bool(t.m_HasExitTime), "fixed": bool(t.m_HasFixedDuration), "interrupt": t.m_InterruptionSource,
                "ordered": bool(t.m_OrderedInterruption), "self": bool(t.m_CanTransitionToSelf),
                "conds": [{"p": nm(_d(q).m_EventID), "mode": _d(q).m_ConditionMode, "th": _d(q).m_EventThreshold} for q in t.m_ConditionConstantArray]}
    layers = []
    for L in C.m_LayerArray:
        L = _d(L)
        sm = _d(C.m_StateMachineArray[L.m_StateMachineIndex])
        ms = 1 if nm(L.m_Binding) == "Additional Object Toggles" else 0
        states = []
        for st in sm.m_StateConstantArray:
            st = _d(st)
            nodes = []
            if ms < len(st.m_BlendTreeConstantArray):
                for n in _d(st.m_BlendTreeConstantArray[ms]).m_NodeArray:
                    n = _d(n)
                    th = list(_d(n.m_Blend1dData).m_ChildThresholdArray) if n.m_Blend1dData and n.m_BlendType == 0 else []
                    nodes.append({"type": n.m_BlendType, "param": nm(n.m_BlendEventID), "children": list(n.m_ChildIndices), "thresholds": th,
                                  "clip": cl[n.m_ClipID] if 0 <= n.m_ClipID < len(cl) else None, "cycle": n.m_CycleOffset})
            states.append({"name": nm(st.m_NameID), "speed": st.m_Speed, "speed_param": nm(st.m_SpeedParamID) if st.m_SpeedParamID else None,
                           "cycle": st.m_CycleOffset, "trans": [trans(t) for t in st.m_TransitionConstantArray], "tree": nodes})
        sels = [{"entry": bool(_d(x).m_IsEntry), "trans": [{"to": _d(q).m_Destination, "conds": [{"p": nm(_d(cc).m_EventID), "mode": _d(cc).m_ConditionMode,
                 "th": _d(cc).m_EventThreshold} for cc in _d(q).m_ConditionConstantArray]} for q in _d(x).m_TransitionConstantArray]} for x in sm.m_SelectorStateConstantArray]
        layers.append({"selectors": sels, "name": nm(L.m_Binding), "sm": L.m_StateMachineIndex, "blend": L.m_LayerBlendingMode, "weight": L.m_DefaultWeight,
                       "default": sm.m_DefaultState, "any": [trans(t) for t in sm.m_AnyStateTransitionConstantArray], "states": states})
    return {"params": params, "layers": layers}


def mmim_anims(env_, wanted, full=False, smr_name="mario_model_mg.001", node="mario_model_mg"):
    smr = None
    for o in env_.objects:
        if o.type.name == "SkinnedMeshRenderer":
            try:
                r = o.read()
                go = r.m_GameObject.read()
                ch = chain_t(tr_of(go))
                nm = [t.m_GameObject.read().m_Name for t in ch]
                if go.m_Name == smr_name and "PlayerMario" in nm and len(r.m_Bones) == 16:
                    smr = (r, ch, nm)
                    break
            except Exception:
                continue
    r, ch, nm = smr
    mmg = ch[nm.index(node)]
    Fi_ = np.linalg.inv(mat4(mmg))  # dentro de mario_model_mg (con su escala), como el nodo `body` de MvL
    bind_ = {}
    for b, bp in zip(r.m_Bones, r.m_Mesh.read().m_BindPose):
        B = np.array([[bp.e00, bp.e01, bp.e02, bp.e03], [bp.e10, bp.e11, bp.e12, bp.e13], [bp.e20, bp.e21, bp.e22, bp.e23], [0, 0, 0, 1]])
        Ub = mat4(ch[0]) @ np.linalg.inv(B)
        sc_ = float(np.linalg.norm(Ub[:3, 0]))              # escala del nodo de la malla (×0,01 en la grande):
        Ub[:3, :3] /= np.linalg.norm(Ub[:3, :3], axis=0)  # se quita para estar en las unidades de los huesos
        Ub[:3, 3] /= sc_
        bind_[BONE.get(b.read().m_GameObject.read().m_Name, b.read().m_GameObject.read().m_Name)] = (Ub, b.read())
    # Primero los clips que referencia el propio Animator (hay clips homónimos en los assets; p. ej. un
    # `jump2` de 61 f que no es el del estado `falling`); después, por nombre, los que falten.
    clips_ = {k: v for k, v in MM_CLIPS.items() if k in wanted}
    for o in env_.objects:
        if o.type.name == "AnimationClip" and o.peek_name() in wanted and o.peek_name() not in clips_:
            clips_[o.peek_name()] = o.read()
    # Raíz del Animator: el antepasado desde el que las rutas de las curvas cuadran.
    hashes = set()
    for c in clips_.values():
        hashes |= {b.path for b in c.m_ClipBindingConstant.genericBindings}
    root = None
    for anc in ch[1:]:
        tr_ = {}
        walk_into(anc, "", None, tr_)
        if sum(1 for p in tr_ if zlib.crc32(p.encode()) in hashes) > 8:
            root, tree_ = anc, tr_
            break
    h2p = {zlib.crc32(p.encode()): p for p in tree_}
    bpath = {bn: [p for p, (t, _) in tree_.items() if t.object_reader.path_id == bt.object_reader.path_id][0] for bn, (Ub, bt) in bind_.items()}
    res = {}
    for cname, clip in clips_.items():
        at = clip_curves(clip)
        nfr = max(1, int(round(clip.m_MuscleClip.m_StopTime * 60)) + 1)
        frames = []
        for fi in range(nfr):
            vals = at(min(fi / 60.0, clip.m_MuscleClip.m_StopTime))
            ov, k = {}, 0
            for b in clip.m_ClipBindingConstant.genericBindings:
                cnt = {1: 3, 2: 4, 3: 3, 4: 3}.get(b.attribute, 1)
                p = h2p.get(b.path)
                if p is not None and b.typeID == 4:
                    t0 = tree_[p][0]
                    cur = ov.get(p) or [[t0.m_LocalPosition.x, t0.m_LocalPosition.y, t0.m_LocalPosition.z],
                                        [t0.m_LocalRotation.x, t0.m_LocalRotation.y, t0.m_LocalRotation.z, t0.m_LocalRotation.w],
                                        [t0.m_LocalScale.x, t0.m_LocalScale.y, t0.m_LocalScale.z]]
                    seg = vals[k:k + cnt]
                    if b.attribute == 1:
                        cur[0] = seg
                    elif b.attribute == 2:
                        cur[1] = seg
                    elif b.attribute == 3:
                        cur[2] = seg
                    elif b.attribute == 4:
                        cur[1] = euler_q(*seg, order=("XYZ" if "|" in clip.m_Name else "ZXY"))
                    ov[p] = cur
                k += cnt
            cache = {}

            def world(p):
                if p in cache:
                    return cache[p]
                t, parent = tree_[p]
                if t.object_reader.path_id == mmg.object_reader.path_id:
                    # Si el clip mueve el propio mario_model_mg (giro del coletazo), se aplica ese cambio.
                    cache[p] = np.linalg.inv(mat4(mmg)) @ trs(*ov[p]) if p in ov else np.eye(4)
                    return cache[p]
                pos, q, sc = ov.get(p) or [[t.m_LocalPosition.x, t.m_LocalPosition.y, t.m_LocalPosition.z],
                                          [t.m_LocalRotation.x, t.m_LocalRotation.y, t.m_LocalRotation.z, t.m_LocalRotation.w],
                                          [t.m_LocalScale.x, t.m_LocalScale.y, t.m_LocalScale.z]]
                cache[p] = (world(parent) if parent else np.eye(4)) @ trs(pos, q, sc)
                return cache[p]
            fr = {}
            for bn, (Ub, bt) in bind_.items():
                D = K @ (world(bpath[bn]) @ np.linalg.inv(Ub)) @ Kinv
                fr[bn] = [round(float(x), 5) for x in D[:3, :].flatten()]
            frames.append(fr)
        res[cname if full else cname.split("|")[-1]] = frames
    return res


MM_CLIPS = {}


def walk_into(t, pre, parent, acc):
    for k in t.m_Children:
        kt = k.read()
        p = pre + kt.m_GameObject.read().m_Name
        acc[p] = (kt, parent)
        walk_into(kt, p + "/", p, acc)


try:
    # Los que usa su Animator: coletazo = `3dLand-tail_attack` (×1,5), planeo = `tanookifly` (×1,3).
    extra = mmim_anims(env, {"3dLand-tail_attack", "mario_model_mg|tanookifly", "mario_model_mg|spin_attack"})
    # `3dLand-tail_attack` solo gira mario_model_mg (vuelta completa); el resto del cuerpo sigue con su
    # animación. Se guarda ese giro (grados por fotograma a 60 por segundo).
    spin = extra.pop("3dLand-tail_attack", None)
    if spin:
        yaw = []
        for fr in spin:
            M = np.array(fr["skl_root"]).reshape(3, 4)[:, :3]
            fwd = M @ np.array([0.0, 0.0, 1.0])
            yaw.append(math.degrees(math.atan2(fwd[0], fwd[2])))
        for k in range(1, len(yaw)):  # sin saltos de ±360
            while yaw[k] - yaw[k - 1] > 180:
                yaw[k] -= 360
            while yaw[k] - yaw[k - 1] < -180:
                yaw[k] += 360
        anims["tail_spin_yaw"] = [round(y, 2) for y in yaw]
    anims["large"].update(extra)
    print("animaciones de MMIM:", {k: len(v) for k, v in extra.items()})
    # Martillo lanzado del MMIM: prefab `Hammer` (raíz escala 2,75 que gira con HammerSwing/HammerSwingL,
    # hijo `hammer` con la malla). Vértices en el espacio de la raíz (con su escala); giro por fotograma.
    try:
        for o in env.objects:
            if o.type.name != "GameObject" or o.peek_name() != "Hammer":
                continue
            g = o.read()
            if "Rigidbody2D" not in [c.type.name for c in g.m_Components]:
                continue
            rt = tr_of(g)
            child = [k.read() for k in rt.m_Children if k.read().m_GameObject.read().m_Name == "hammer"][0]
            cg = child.m_GameObject.read()
            mf = [c.read() for c in cg.m_Components if c.type.name == "MeshFilter"][0]
            mr = [c.read() for c in cg.m_Components if c.type.name == "MeshRenderer"][0]
            h = MeshHandler(mf.m_Mesh.read())
            h.process()
            sc = rt.m_LocalScale
            Mh = np.diag([sc.x, sc.y, sc.z, 1.0]) @ mat4(child)
            V = [[round(float(x), 5) for x in (Mh @ np.array(list(p_[:3]) + [1.0]))[:3]] for p_ in h.m_Vertices]
            mt = mr.m_Materials[0].read()
            envs_ = {k_: v_.m_Texture for k_, v_ in mt.m_SavedProperties.m_TexEnvs if v_.m_Texture}
            tk_ = next((k_ for k_ in ("_Textures", "_MainTex", "_BaseMap") if k_ in envs_), next(iter(envs_), None))
            if tk_:
                tx_ = envs_[tk_].read()
                save(tx_.images[0] if hasattr(tx_, "images") else tx_.image, "mmim_hammer_tex.png")
            swing = {}
            for o2 in env.objects:
                if o2.type.name == "AnimationClip" and o2.peek_name() in ("HammerSwing", "HammerSwingL") and o2.peek_name() not in swing:
                    c2 = o2.read()
                    at = clip_curves(c2)
                    n2 = int(round(c2.m_MuscleClip.m_StopTime * 60)) + 1
                    swing[c2.m_Name] = [[round(float(x), 3) for x in at(min(fi / 60.0, c2.m_MuscleClip.m_StopTime))[:3]] for fi in range(n2)]
            json.dump({"v": V, "uv": [list(u[:2]) for u in h.m_UV0], "f": [list(t_) for sm in h.get_triangles() for t_ in sm], "swing": swing},
                      open(os.path.join(out, "mmim_hammer_mesh.json"), "w"))
            print("martillo del MMIM:", len(V), "vértices; giro", {k: (v[0], v[len(v) // 4]) for k, v in swing.items()})
            break
    except Exception as e:
        print("sin martillo del MMIM:", e)
    # Animator `LargeMario` del MMIM tal cual, y todos los clips que usan sus estados (capa base).
    mctrl = None
    msmall = {}
    for o in env.objects:
        if o.type.name == "AnimatorController" and o.peek_name() == "LargeMario" and mctrl is None:
            mctrl = o.read()
        elif o.type.name == "AnimatorOverrideController" and o.peek_name() == "SmallMario" and not msmall:
            for pr in o.read().m_Clips:
                if pr.m_OriginalClip and pr.m_OverrideClip:
                    msmall[pr.m_OriginalClip.read().m_Name] = pr.m_OverrideClip.read()
    if mctrl is not None:
        for pp in mctrl.m_AnimationClips:
            try:
                c_ = pp.read()
                MM_CLIPS.setdefault(c_.m_Name, c_)
            except Exception:
                pass
        mcd = ctrl_dump(mctrl)
        used = set()
        for st_ in mcd["layers"][0]["states"]:
            for n_ in st_["tree"]:
                if n_["clip"]:
                    used.add(n_["clip"])
        mbaked = mmim_anims(env, used, full=True)
        minfo = {"large": {}, "small": {}}
        for pp in mctrl.m_AnimationClips:
            c_ = pp.read()
            mc_ = c_.m_MuscleClip
            minfo["large"][c_.m_Name] = {"key": "mmim:" + c_.m_Name, "loop": bool(mc_.m_LoopTime), "length": float(mc_.m_StopTime - mc_.m_StartTime)}
            sc_ = msmall.get(c_.m_Name, c_)
            ms_ = sc_.m_MuscleClip
            # Mario pequeño del MMIM: sus clips son los del FBX pequeño (small_model|…), los mismos que se
            # hornean de MvL para el esqueleto pequeño.
            minfo["small"][c_.m_Name] = {"key": "mmim:" + sc_.m_Name, "loop": bool(ms_.m_LoopTime), "length": float(ms_.m_StopTime - ms_.m_StartTime)}
        anims["mmim"] = {"mmim:" + k: v for k, v in mbaked.items()}
        # Mario pequeño del MMIM: sus propios clips (override SmallMario) sobre su malla `small_model.001`.
        used_s = {msmall[c].m_Name for c in used if c in msmall}
        try:
            sb = mmim_anims(env, used_s, full=True, smr_name="small_model.001", node="small_model")
            anims["mmim_small"] = {"mmim:" + k: v for k, v in sb.items()}
            print("clips pequeños del MMIM:", len(sb))
        except Exception as e:
            print("sin clips pequeños del MMIM:", e)
        json.dump({"controller": mcd, "clips": minfo, "toggles": {}, "toggle_defaults": {}}, open(os.path.join(out, "mmim_animator.json"), "w"))
        print("Animator del MMIM:", len(mcd["layers"][0]["states"]), "estados,", len(mbaked), "clips horneados")
except Exception as e:
    print("sin animaciones de MMIM:", e)

for size in models:
    for part in models[size].values():
        part.pop("_bind", None)
json.dump({"models": models, "anims": anims}, open(os.path.join(out, "mvl_mario.json"), "w"))

# --- Animator `LargeMario` de MvL tal cual (capa base y capa "Additional Object Toggles"): estados,
# transiciones, condiciones, velocidades y parámetros. El juego lo interpreta en unity_animator.gd. ---
# Clips de la capa de objetos (m_IsActive de casco, caparazones, gorra...): valor por fotograma (60/s) y ruta.
toggles = {}
for cn in ("crouch_hammersuit_timings", "taunt_cap_timings"):
    cc = clips["large"].get(cn)
    if cc is None:
        continue
    make_tree("large")
    at = clip_curves(cc)
    nfr = max(1, int(round(cc.m_MuscleClip.m_StopTime * 60)) + 1)
    bnd = cc.m_ClipBindingConstant.genericBindings
    tracks = {}
    for fi in range(nfr):
        vals = at(min(fi / 60.0, cc.m_MuscleClip.m_StopTime))
        for k, b in enumerate(bnd):
            path = hash2path.get(b.path, str(b.path))
            tracks.setdefault(path.split("/")[-1], []).append(round(float(vals[k]), 3) if k < len(vals) else None)
    toggles[cn] = tracks
tog_def = {}
for tn_ in sorted({k for v in toggles.values() for k in v}):
    for o in mvl_env.objects:
        if o.type.name == "GameObject" and o.peek_name() == tn_:
            g = o.read()
            nm_ = [x.m_GameObject.read().m_Name for x in chain_t(tr_of(g))]
            if "LargeMario" in nm_ and not any("Luigi" in x for x in nm_):
                tog_def[tn_] = bool(g.m_IsActive)
                break
try:
    _cd = ctrl_dump(ctrl)
except Exception as e:
    import traceback
    traceback.print_exc()
    print("ERROR: no se pudo leer el Animator de MvL; sin él los poderes de MvL no tienen sus animaciones:", e)
    _cd = None
if _cd is not None:
  json.dump({"controller": _cd, "clips": clip_info, "toggles": toggles, "toggle_defaults": tog_def}, open(os.path.join(out, "mvl_animator.json"), "w"))
if _cd is not None:
    print("Animator de MvL:", len(_cd["layers"][0]["states"]), "estados; objetos:", {k: list(v) for k, v in toggles.items()})


# Caparazón azul en el nivel: sprite `Shell` de la hoja de objetos de MvL.
for o in mvl_env.objects:
    if o.type.name == "Sprite" and o.peek_name() == "Shell":
        try:
            sp = o.read()
            if sp.m_RD.texture.read().m_Name == "powerups":
                save(sp.image, "blue_shell_item.png")
                break
        except Exception:
            pass

# Objetos de Mario vs Luigi: mini champiñón, traje de martillo y champiñón de hélice (hoja `powerups`).
_items = {"MiniMushroom": "mini_mushroom.png", "HammerSuit": "hammer_suit.png"}
for _i in range(8):
    _items["propellermushroom_%d" % _i] = "propeller_%d.png" % _i
for o in mvl_env.objects:
    if o.type.name == "Sprite" and o.peek_name() in _items:
        try:
            sp = o.read()
            if sp.m_Name in _items and (sp.m_Name.startswith("propeller") or sp.m_RD.texture.read().m_Name == "powerups"):
                save(sp.image, _items.pop(sp.m_Name))
        except Exception as e:
            print("sin sprite de objeto:", e)
print("objetos MvL sin importar:", sorted(_items.values()))

# Sonidos. Primero con UnityPy (a.samples usa fmod_toolkit, que viene con UnityPy y funciona en Windows);
# si no, FSB5 Vorbis con libvorbis del sistema (ver fsbvorbis.py).
WANT = {mvl: ["iceball_shoot", "iceball_break", "freeze", "freeze_shatter", "freeze_melt", "blueshell_enter",
              "shell_kick", "ice_skidding", "powerup", "powerup_reserve_store", "powerup_reserve_use", "hammer_throw",
              "hammersuit_bounce", "propellermushroom_start", "propellermushroom_spin", "propellermushroom_drill",
              "propellermushroom_kick", "drill", "minimushroom_collect", "minimushroom_jump", "minimushroom_groundpound",
              "minimushroom_waterwalk", "block_powerup"],
        mmim: ["tanookiswipe", "tanookifloat", "drill", "propellermushroom_drill", "propellermushroom_kick", "propellermushroom_spin",
               "propellermushroom_start", "minimushroom_collect", "minimushroom_groundpound", "minimushroom_jump", "powerup",
               "powerup_reserve_store", "powerup_reserve_use", "hammersuit_bounce", "block_powerup",
               "fireball_shoot", "iceball_shoot", "iceball_break", "propellercollect", "penguincollect",
               "powerupcollectwii", "goldcollect", "goldfireball", "goldballhit", "beefly", "gummyball_shoot",
               "lightningball_shoot", "lightningball_break", "lightningball_charge", "thunder_struck",
               "tanookichange", "galaxyspin", "twirl"]}
# El MMIM es la referencia: sus versiones de los sonidos compartidos van primero (se queda la primera que se extrae).
WANT = {mmim: WANT[mmim], mvl: WANT[mvl]}
os.makedirs(os.path.join(out, "sfx"), exist_ok=True)
got = []
try:
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    try:
        import fsbvorbis
        from UnityPy.helpers.ResourceReader import get_resource_data
    except Exception as e:
        fsbvorbis = None
        print("sin libvorbis (se usa fmod de UnityPy):", e)
    for game, names in WANT.items():
        senv = UnityPy.load(glob.glob(os.path.join(game, "*_Data"))[0])
        for o in senv.objects:
            if o.type.name != "AudioClip":
                continue
            a = o.read()
            if a.m_Name not in names or a.m_Name in got:
                continue
            try:
                samples = a.samples  # {nombre: bytes WAV}
                if samples:
                    data = next(iter(samples.values()))
                    open(os.path.join(out, "sfx", a.m_Name + ".wav"), "wb").write(bytes(data))
                    got.append(a.m_Name)
                    continue
            except Exception as e:
                print("sonido", a.m_Name, "con fmod no:", e)
            if fsbvorbis is None:
                continue
            try:
                r = a.m_Resource
                raw = get_resource_data(r.m_Source, a.object_reader.assets_file, r.m_Offset, r.m_Size)
                rate, ch, pcm = fsbvorbis.fsb_to_wavs(bytes(raw))[0]
                fsbvorbis.save(os.path.join(out, "sfx", a.m_Name + ".wav"), rate, ch, pcm)
                got.append(a.m_Name)
            except Exception as e:
                print("sonido", a.m_Name, "no:", e)
    print("sonidos:", got)
except Exception as e:
    print("sin sonidos:", e)
print("Mario de MvL:", {s: list(m) for s, m in models.items()}, {k: len(v) for k, v in anims.items()}, "animaciones")


# --- Luigi del MMIM y de MvL: las mismas piezas que Mario, en mod_assets/luigi/ y con los nombres de
# Mario (materiales y archivos), para que el juego use el mismo código. Además, luigi_explorar.txt con
# todo lo que tenga "Luigi" en los dos juegos, para revisar qué se ha encontrado. ---
lout = os.path.join(out, "luigi")
import shutil
shutil.rmtree(lout, ignore_errors=True)
os.makedirs(lout, exist_ok=True)


def to_mario(s):
    if s == "mat_eye":
        return "mat_mario_eyes"
    return s.replace("Luigi", "Mario").replace("luigi", "mario")


def is_luigi(n):
    n = n.lower()
    return "luigi" in n and "waluigi" not in n


def has_luigi(names):
    return any(is_luigi(n) for n in names)   # sin Waluigi


report = []
for label, e_ in (("MMIM", env), ("MvL", mvl_env)):
    for o in e_.objects:
        tn = o.type.name
        try:
            if tn in ("SkinnedMeshRenderer", "MeshRenderer"):
                r = o.read()
                go = r.m_GameObject.read()
                nm = [t.m_GameObject.read().m_Name for t in chain_of(go)]
                if not has_luigi(nm):
                    continue
                mats = []
                for m in r.m_Materials:
                    mt = m.read()
                    mats.append((mt.m_Name, {k: v.m_Texture.read().m_Name for k, v in mt.m_SavedProperties.m_TexEnvs if v.m_Texture}))
                mesh = None
                if tn == "SkinnedMeshRenderer":
                    mesh = (r.m_Mesh.read().m_Name, len(r.m_Bones))
                report.append("%s %s %s mesh=%s mats=%s" % (label, tn, "/".join(reversed(nm)), mesh, mats))
            elif tn in ("Texture2D", "Texture2DArray", "Mesh", "AnimatorOverrideController", "AnimatorController", "GameObject") \
                    and is_luigi(o.peek_name()):
                report.append("%s %s %s" % (label, tn, o.peek_name()))
        except Exception as ex:
            report.append("%s %s error %s" % (label, tn, ex))
open(os.path.join(out, "luigi_explorar.txt"), "w", encoding="utf-8").write("\n".join(report))
import builtins
_print0 = builtins.print
_log = open(os.path.join(out, "luigi_log.txt"), "w", encoding="utf-8")


def print(*a, **k):   # lo de Luigi también queda en luigi_log.txt
    _print0(*a, **k)
    _log.write(" ".join(str(x) for x in a) + "\n")
    _log.flush()
print("Luigi: %d entradas en luigi_explorar.txt" % len(report))


# Cuerpos del MMIM (grande y pequeño): como export_mmim_body, pero los de PlayerLuigi
# (Models/LargeLuigi/mario_model_mg.001 y Models/SmallLuigi/small_model.001).
def export_luigi_body(go_name, model_node, key, sc=1.0):
    for o_ in env.objects:
        if o_.type.name != "SkinnedMeshRenderer":
            continue
        try:
            r_ = o_.read()
            go_ = r_.m_GameObject.read()
            if go_.m_Name != go_name:
                continue
            ch_ = chain_of(go_)
            nm_ = [t.m_GameObject.read().m_Name for t in ch_]
            if model_node not in nm_ or "PlayerLuigi" not in nm_:
                continue
            mesh_ = r_.m_Mesh.read()
        except Exception:
            continue
        h_ = MeshHandler(mesh_)
        h_.process()
        # Vértices como los de Mario: en el espacio del nodo del esqueleto (mario_model_mg / small_model).
        # La malla de Luigi cuelga de LargeLuigi/SmallLuigi junto a ese nodo (no dentro): espacio de la
        # malla → modelo → inversa del nodo del esqueleto. Si no está ese nodo, por los huesos.
        mi_ = nm_.index(model_node)
        M_s = np.eye(4)
        for t in ch_[:mi_]:
            M_s = mat4(t) @ M_s
        sib = None
        for kk in ch_[mi_].m_Children:
            kt = kk.read()
            if kt.m_GameObject.read().m_Name in ("mario_model_mg", "small_model"):
                sib = kt
        bmats = None
        jw = {}   # articulación de cada hueso (pose del prefab, la misma de los vértices)
        sib = None  # por huesos: el nodo hermano dejaba al pequeño girado 90°
        if sib is not None:
            M_ = np.linalg.inv(mat4(sib)) @ M_s
        else:
            bmats = []
            for bt, bp in zip([b.read() for b in r_.m_Bones], mesh_.m_BindPose):
                bch = chain_t(bt)
                bnm = [t.m_GameObject.read().m_Name for t in bch]
                anchor = next((n for n in bnm if n in ("mario_model_mg", "small_model")), None)
                Mb = np.eye(4)
                if anchor:
                    for t in bch[:bnm.index(anchor)]:
                        Mb = mat4(t) @ Mb
                Bm = np.array([[bp.e00, bp.e01, bp.e02, bp.e03], [bp.e10, bp.e11, bp.e12, bp.e13], [bp.e20, bp.e21, bp.e22, bp.e23], [0, 0, 0, 1]])
                bmats.append((bt.m_GameObject.read().m_Name, Mb, Bm))
            # Pose de enlace (no la del prefab: el grande tiene los brazos bajados): toda la malla con la
            # matriz de la raíz, y las articulaciones con la inversa de cada bindpose.
            rn, Mr, Br = next((x for x in bmats if x[0] == "mario_all_root"), bmats[0])
            M_ = Mr @ Br
            for nb, _mb, Bm in bmats:
                jw[nb] = (M_ @ np.linalg.inv(Bm))[:3, 3].copy()
            bmats = None
        print("Luigi", key, "nodo del esqueleto:", sib.m_GameObject.read().m_Name if sib is not None else "ninguno (por huesos)")
        # huesos extra de su esqueleto (…_end, …_end_end): al hueso de la DS del que salen
        def _bname(n):
            while n.endswith("_end"):
                n = n[:-4]
            return {"head": "face_1"}.get(n, n)
        raw_ = [b.read().m_GameObject.read().m_Name for b in r_.m_Bones]
        bn_ = [_bname(n) for n in raw_]
        # Articulaciones de Luigi (en el espacio de sus vértices): el juego coloca cada trozo en la
        # articulación de su esqueleto (Luigi es más alto: sin esto doblaba por sitios raros).
        def _src(n):
            while n.endswith("_end") and n[:-4] in jw:
                n = n[:-4]
            return n
        joints_ = [[round(float(x), 4) for x in (C * 100.0 * sc) @ jw[_src(n)]] if _src(n) in jw else None for n in raw_]
        mats_ = []
        for m_ in r_.m_Materials:
            mt_ = m_.read()
            envs_ = {k_: v_.m_Texture for k_, v_ in mt_.m_SavedProperties.m_TexEnvs if v_.m_Texture}
            tk_ = next((k_ for k_ in ("_Textures", "EyeTextures", "_MainTex") if k_ in envs_), None)
            tx_ = envs_[tk_].read() if tk_ else None
            mname = to_mario(mt_.m_Name)
            mats_.append([mname, to_mario(tx_.m_Name) if tx_ else ""])
            if tx_ is not None:
                ims2_ = tx_.images if hasattr(tx_, "images") else [tx_.image]
                for li_, im_ in enumerate(ims2_[:8]):
                    im_.convert("RGBA").save(os.path.join(lout, "mmim_%s_%s_%d.png" % (key, mname, li_)))
        allv = []
        for p, wi, ii in zip(h_.m_Vertices, h_.m_BoneWeights, h_.m_BoneIndices):
            if bmats is None:
                P = (M_ @ np.array(list(p[:3]) + [1.0]))[:3]
            else:
                P = np.zeros(3)
                for w_, j_ in zip(wi, ii):
                    if w_ > 0:
                        P += w_ * (bmats[int(j_)] @ np.array(list(p[:3]) + [1.0]))[:3]
            allv.append((C * 100.0 * sc) @ P)
        json.dump({"v": [[round(float(x), 4) for x in v] for v in allv],
                   "uv": [list(u[:2]) for u in h_.m_UV0], "w": [list(x) for x in h_.m_BoneWeights], "i": [list(x) for x in h_.m_BoneIndices],
                   "bones": bn_, "joints": joints_, "subs": [[list(t) for t in sm] for sm in h_.get_triangles()], "mats": mats_,
                   "source": "/".join(reversed(nm_))},
                  open(os.path.join(lout, "mmim_%s.json" % key), "w"))
        V = np.array(allv)
        print("Luigi", key, "articulaciones:", {n: j for n, j in zip(raw_, joints_)})
        print("Luigi del MMIM", key, "/".join(reversed(nm_)), mesh_.m_Name, len(V), "vértices, huesos", len(bn_),
              "caja", V.min(0).round(2).tolist(), V.max(0).round(2).tolist(), mats_)
        return True
    print("Luigi del MMIM", key, ": no encontrado")
    return False


# Casco de hélice de Luigi (propellerluigi/luigiprophelmet): como el PropellerHat de Mario
# (mmim_polygon0_001), rígido sobre la cabeza; las aspas son las mismas que las de Mario.
def export_luigi_prop(gname="luigiprophelmet", oname="mmim_polygon0_001", bone="head"):
    for o_ in env.objects:
        if o_.type.name != "MeshRenderer":
            continue
        try:
            r_ = o_.read()
            go_ = r_.m_GameObject.read()
            if go_.m_Name != gname:
                continue
            ch_ = chain_of(go_)
            nm_ = [t.m_GameObject.read().m_Name for t in ch_]
            if "PlayerLuigi" not in nm_ or "mario_model_mg" not in nm_:
                continue
            mt_ = r_.m_Materials[0].read()
            envs_ = {k_: v_.m_Texture for k_, v_ in mt_.m_SavedProperties.m_TexEnvs if v_.m_Texture}
            print("Luigi hélice: texturas", {k_: v_.read().m_Name for k_, v_ in envs_.items()})
            tk_ = next((k_ for k_ in ("_Textures", "_MainTex", "_BaseMap") if k_ in envs_), None)
            if tk_ is None:
                tk_ = next(k_ for k_ in envs_ if "eye" not in envs_[k_].read().m_Name.lower())
            mfs = [c.read() for c in go_.m_Components if c.type.name == "MeshFilter"]
            bake("_luigi_prop", mfs[0].m_Mesh.read(), ch_, bone, envs_[tk_].read())
            for ext in (".json", ".png"):
                shutil.move(os.path.join(out, "_luigi_prop" + ext), os.path.join(lout, oname + ext))
            print("Luigi hélice:", gname, "/".join(reversed(nm_)), "textura", envs_[tk_].read().m_Name)
            return
        except Exception as ex:
            print("Luigi hélice: error", ex)
    print("Luigi hélice: no encontrado")


# Luigi con la Super Hoja se vuelve kitsune en el MMIM: gorro, orejas y cola de zorro (y las blancas
# de la hoja invencible). Se guardan todas las texturas de sus materiales para revisarlas.
def export_luigi_kitsune():
    for o_ in env.objects:
        if o_.type.name not in ("MeshRenderer", "SkinnedMeshRenderer"):
            continue
        try:
            r_ = o_.read()
            go_ = r_.m_GameObject.read()
            ch_ = chain_of(go_)
            nm_ = [t.m_GameObject.read().m_Name for t in ch_]
            if "PlayerLuigi" not in nm_ or not any(w in "/".join(nm_).lower() for w in ("fox", "kitsune", "whitehat", "tanooki")):
                continue
            mt_ = r_.m_Materials[0].read()
            envs_ = {k_: v_.m_Texture.read() for k_, v_ in mt_.m_SavedProperties.m_TexEnvs if v_.m_Texture}
            print("Luigi kitsune:", o_.type.name, "/".join(reversed(nm_)), mt_.m_Name, {k_: v_.m_Name for k_, v_ in envs_.items()})
            for k_, tx_ in envs_.items():
                ims_ = tx_.images if hasattr(tx_, "images") else [tx_.image]
                for li_, im_ in enumerate(ims_[:4]):
                    im_.convert("RGBA").save(os.path.join(lout, "kdbg_%s_%s_%d.png" % (go_.m_Name.replace(" ", "_"), tx_.m_Name.replace(" ", "_"), li_)))
            if o_.type.name == "SkinnedMeshRenderer" and go_.m_Name == "foxtail":
                key = "kitsune_tail_w" if "whitetail" in nm_ else "kitsune_tail"
                bake_tail(r_, lout, key)
                tx_ = next(iter(envs_.values()))
                (tx_.images[0] if hasattr(tx_, "images") else tx_.image).convert("RGBA").save(os.path.join(lout, key + ".png"))
        except Exception as ex:
            print("Luigi kitsune: error", ex)


# Traje de Luigi con la Super Hoja: como Mario (tanookiMesh = otra malla `mario_model` entera), el
# MMIM cambia la malla del cuerpo. Se buscan las mallas enteras que no son la de Mario (16 huesos)
# y las texturas de tanuki/kitsune/zorro; todo se anota en luigi_log.txt.
def export_luigi_suit():
    lsmr = None
    for o_ in env.objects:
        if o_.type.name == "SkinnedMeshRenderer":
            try:
                r_ = o_.read()
                go_ = r_.m_GameObject.read()
                nm_ = [t.m_GameObject.read().m_Name for t in chain_of(go_)]
                if go_.m_Name == "mario_model_mg.001" and "LargeLuigi" in nm_:
                    lsmr = r_
            except Exception:
                pass
    for o_ in env.objects:
        tn_ = o_.type.name
        try:
            nm = o_.peek_name()
        except Exception:
            continue
        low = (nm or "").lower()
        if tn_ in ("Texture2D", "Texture2DArray", "Material") and any(w in low for w in ("tanooki", "kitsune", "fox", "dw01", "luigi")):
            try:
                ob = o_.read()
                if tn_ == "Material":
                    envs_ = {k_: v_.m_Texture.read().m_Name for k_, v_ in ob.m_SavedProperties.m_TexEnvs if v_.m_Texture}
                    print("Luigi traje: material", nm, envs_)
                    if nm == "mat_luigi_kitsune":
                        # traje kitsune de Luigi: misma malla y UV que su cuerpo (textura `kitsune`, 128×64)
                        tk = dict(ob.m_SavedProperties.m_TexEnvs)["_Textures"].m_Texture.read()
                        (tk.images[0] if hasattr(tk, "images") else tk.image).convert("RGBA").save(os.path.join(lout, "kitsune_body.png"))
                        print("Luigi traje: kitsune_body.png guardado")
                else:
                    ims_ = ob.images if hasattr(ob, "images") else [ob.image]
                    for li_, im_ in enumerate(ims_[:2]):
                        im_.convert("RGBA").save(os.path.join(lout, "sdbg_%s_%d.png" % (nm.replace(" ", "_"), li_)))
                    print("Luigi traje: textura", tn_, nm, ims_[0].size)
            except Exception as ex:
                print("Luigi traje: error", nm, ex)
        if tn_ == "Mesh" and low in ("mario_model", "luigi_model", "kitsune", "luigi_tanooki", "tanookiluigi", "kitsuneluigi", "luigikitsune") or (tn_ == "Mesh" and any(w in low for w in ("tanooki", "kitsune", "fox"))):
            try:
                m_ = o_.read()
                nb = len(m_.m_BindPose)
                print("Luigi traje: malla", nm, "huesos", nb)
                if nb == 16 and low == "mario_model":
                    continue   # la de Mario
                if lsmr is None or nb != len(lsmr.m_Bones):
                    continue
                h_ = MeshHandler(m_)
                h_.process()
                # Pose de enlace en el espacio de la raíz de Luigi grande (como export_luigi_body).
                bts = [b.read() for b in lsmr.m_Bones]
                names_ = [b.m_GameObject.read().m_Name for b in bts]
                ri = names_.index("mario_all_root") if "mario_all_root" in names_ else 0
                bch = chain_t(bts[ri])
                bnm = [t.m_GameObject.read().m_Name for t in bch]
                Mb = np.eye(4)
                for t in bch[:bnm.index("mario_model_mg")]:
                    Mb = mat4(t) @ Mb
                bp = m_.m_BindPose[ri]
                Br = np.array([[bp.e00, bp.e01, bp.e02, bp.e03], [bp.e10, bp.e11, bp.e12, bp.e13], [bp.e20, bp.e21, bp.e22, bp.e23], [0, 0, 0, 1]])
                M_ = Mb @ Br
                sc = 0.01
                def _bn(n):
                    while n.endswith("_end"):
                        n = n[:-4]
                    return {"head": "face_1"}.get(n, n)
                def _src(n):
                    while n.endswith("_end") and n[:-4] in names_:
                        n = n[:-4]
                    return n
                jw = {}
                for k_, n in enumerate(names_):
                    b2 = m_.m_BindPose[k_]
                    B2 = np.array([[b2.e00, b2.e01, b2.e02, b2.e03], [b2.e10, b2.e11, b2.e12, b2.e13], [b2.e20, b2.e21, b2.e22, b2.e23], [0, 0, 0, 1]])
                    jw[n] = (M_ @ np.linalg.inv(B2))[:3, 3]
                V = [(C * 100.0 * sc) @ (M_ @ np.array(list(p[:3]) + [1.0]))[:3] for p in h_.m_Vertices]
                key = "kitsune_body" if not os.path.exists(os.path.join(lout, "kitsune_body.json")) else "kitsune_body_%s" % low
                json.dump({"v": [[round(float(x), 4) for x in v] for v in V], "uv": [list(u[:2]) for u in h_.m_UV0],
                           "w": [list(x) for x in h_.m_BoneWeights], "i": [list(x) for x in h_.m_BoneIndices],
                           "bones": [_bn(n) for n in names_],
                           "joints": [[round(float(x), 4) for x in (C * 100.0 * sc) @ jw[_src(n)]] for n in names_],
                           "subs": [[list(t) for t in sm] for sm in h_.get_triangles()], "source": nm},
                          open(os.path.join(lout, key + ".json"), "w"))
                Va = np.array(V)
                print("Luigi traje: guardado", key, Va.min(0).round(1).tolist(), Va.max(0).round(1).tolist())
            except Exception as ex:
                print("Luigi traje: error malla", nm, ex)


try:
    export_luigi_suit()
except Exception as ex:
    print("Luigi traje: error", ex)
try:
    export_luigi_prop()
    export_luigi_prop("scarf", "scarf", "spin")   # pañuelo de Luigi (scarfluigi) del traje de tanuki
    # Casco y caparazón del traje de martillo colocados sobre la cabeza/espalda de Luigi (más alto que Mario).
    export_luigi_prop("hammer_helmet", "mmim_hammer_helmet", "head")
    export_luigi_prop("hammer_shell", "mmim_hammer_shell", "spin")
    export_luigi_prop("kitsunehat", "kitsune_hat", "head")
    export_luigi_prop("foxears", "kitsune_ears", "head")
    export_luigi_prop("whitehat", "kitsune_hat_w", "head")
    export_luigi_prop("foxears (1)", "kitsune_ears_w", "head")
    export_luigi_kitsune()
except Exception as ex:
    print("Luigi hélice: error", ex)
try:
    export_luigi_body("mario_model_mg.001", "LargeLuigi", "large", 0.01)   # sus huesos traen la escala ×100
    export_luigi_body("small_model.001", "SmallLuigi", "small", 0.01)
except Exception as ex:
    import traceback
    traceback.print_exc()
    print("Luigi del MMIM: error", ex)
# Textura de Luigi en capas (luigi_big) por si su material no la trae.
for o in env.objects:
    if o.type.name == "Texture2DArray" and o.peek_name() == "luigi_big" and not os.path.exists(os.path.join(lout, "mmim_body_0.png")):
        ims_ = o.read().images
        for g_ in range(len(ims_) // 4):
            ims_[g_ * 4].convert("RGBA").save(os.path.join(lout, "mmim_body_%d.png" % g_))
        break

# Luigi de MvL: mallas (cuerpo y cabezas, grande y pequeño) y texturas, con los nombres de Mario.
try:
    lmodels = {"large": {}, "small": {}}
    for o in mvl_env.objects:
        if o.type.name != "SkinnedMeshRenderer":
            continue
        try:
            r = o.read()
            go = r.m_GameObject.read()
            ch = chain_t(tr_of(go))
            names = [t.m_GameObject.read().m_Name for t in ch]
        except Exception:
            continue
        if not has_luigi(names) or go.m_Name not in ("body", "head_cap", "head_nocap"):
            continue
        # En MvL los modelos de Luigi son luigi_big_exported / luigi_small (no Large…/Small…).
        MN = ("Large", "Small", "luigi_big", "luigi_small")
        size = "large" if any(n.startswith(("Large", "luigi_big")) for n in names) else ("small" if any(n.startswith(("Small", "luigi_small")) for n in names) else None)
        if size is None or go.m_Name in lmodels[size]:
            continue
        model_node = [c for c in ch if c.m_GameObject.read().m_Name.startswith(MN)][0]
        body_t = [t for t in tr_of(model_node.m_GameObject.read()).m_Children]
        Tb = None
        for kk in body_t:
            kt = kk.read()
            if kt.m_GameObject.read().m_Name == "body":
                Tb = mat4(kt)
        if Tb is None:
            continue
        end = [k for k, n in enumerate(names) if n.startswith(MN)][0]
        Mr = np.eye(4)
        for t in ch[:end]:
            Mr = mat4(t) @ Mr
        Wn = np.linalg.inv(Tb) @ Mr
        mesh = r.m_Mesh.read()
        h = MeshHandler(mesh)
        h.process()
        texs = []
        for m in r.m_Materials:
            mt = m.read()
            tn_ = [vv.m_Texture.read().m_Name for k, vv in mt.m_SavedProperties.m_TexEnvs if vv.m_Texture]
            texs.append([to_mario(mt.m_Name), to_mario(tn_[0]) if tn_ else ""])
        lmodels[size][go.m_Name] = {"v": [[round(float(x), 4) for x in (K @ (Wn @ np.array(list(p[:3]) + [1.0])))[:3]] for p in h.m_Vertices],
                                    "uv": [list(u[:2]) for u in h.m_UV0], "w": [list(x) for x in h.m_BoneWeights],
                                    "i": [list(x) for x in h.m_BoneIndices],
                                    "bones": [BONE.get(b.read().m_GameObject.read().m_Name, b.read().m_GameObject.read().m_Name) for b in r.m_Bones],
                                    "subs": [[list(t) for t in sm] for sm in h.get_triangles()], "mats": texs}
    json.dump({"models": lmodels}, open(os.path.join(lout, "mvl_models.json"), "w"))
    print("Luigi de MvL:", {s: list(m) for s, m in lmodels.items()})
    for o in mvl_env.objects:
        if o.type.name == "Texture2D" and "luigi" in o.peek_name().lower() and "aluigi" not in o.peek_name().lower():
            mn = to_mario(o.peek_name())
            if mn in TEX:
                save_to = os.path.join(lout, TEX[mn])
                if not os.path.exists(save_to):
                    o.read().image.convert("RGBA").save(save_to)
    print("texturas de Luigi de MvL:", sorted(f for f in os.listdir(lout) if f.startswith("mvl_")))
except Exception as ex:
    print("Luigi de MvL: error", ex)
