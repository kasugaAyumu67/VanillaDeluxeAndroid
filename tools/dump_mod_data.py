#!/usr/bin/env python3
"""Vuelca datos de Mario vs Luigi y de MiiBumm's Mega Item Mod para medir su fidelidad.
Uso: python dump_mod_data.py <carpeta MvL> <carpeta MMIM> <salida>
Escribe, por cada mod (mvl / mmim):
  catalogo_<mod>.tsv          tipo, nombre y path_id de TODOS los objetos (para ver qué hay)
  scripts_<mod>/*.json        MonoBehaviours cuyo script es de poderes, proyectiles, jugador, enemigos... (valores reales)
  textasset_<mod>/*           TextAssets de configuración/base de datos (Quantum guarda ahí sus assets)
  imagenes_<mod>/*.png        sprites y texturas con nombres de poderes
No exporta sonidos (se tratan aparte). Requiere UnityPy."""
import glob, json, os, re, sys
import UnityPy

mvl, mmim, out = sys.argv[1:4]
KEY = re.compile(r"power|projectile|fire|ice|leaf|hammer|bee|cloud|gold|lightning|boomerang|gummy|magma|propeller|mini|mega|"
                 r"shell|star|mario|player|physics|koopa|goomba|enemy|item|block|coin|reserve|flower|mushroom|suit|galaxy|spin|tail|"
                 r"swim|wall|slide|ground|jump|walk|run|speed|settings|config|constants", re.I)
IMG = re.compile(r"power|fire|ice|leaf|hammer|bee|cloud|gold|lightning|boomerang|gummy|magma|propeller|mini|mega|shell|flower|mushroom|"
                 r"suit|galaxy|reserve|tanooki|tail|scarf|cap|mario_tx|particle|ball|star", re.I)
TXT = re.compile(r"db|asset|quantum|physics|setting|config|map|data|prototype|power", re.I)


def safe(n):
    return re.sub(r"[^A-Za-z0-9._-]+", "_", n)[:90] or "x"


def dump(name, root):
    os.makedirs(os.path.join(out, "scripts_" + name), exist_ok=True)
    os.makedirs(os.path.join(out, "textasset_" + name), exist_ok=True)
    os.makedirs(os.path.join(out, "imagenes_" + name), exist_ok=True)
    data_dir = [p for p in glob.glob(os.path.join(root, "*_Data")) if "BurstDebug" not in p][0]
    print("[%s] cargando %s ..." % (name, data_dir), flush=True)
    env = UnityPy.load(data_dir)
    rows, nscr, nimg, ntxt = [], 0, 0, 0
    for o in env.objects:
        t = o.type.name
        try:
            nm = o.peek_name() or ""
        except Exception:
            nm = ""
        cls = ""
        if t == "MonoBehaviour":
            try:
                d = o.read()
                cls = d.m_Script.read().m_ClassName if d.m_Script else ""
                nm = nm or getattr(d, "m_Name", "")
            except Exception as e:
                cls = "?" + type(e).__name__
        rows.append("%s\t%s\t%s\t%d" % (t, nm, cls, o.path_id))
        try:
            if t == "MonoBehaviour" and (KEY.search(cls) or KEY.search(nm)) and nscr < 4000:
                fn = os.path.join(out, "scripts_" + name, "%s__%s__%d.json" % (safe(cls), safe(nm), o.path_id))
                try:
                    tree = o.read_typetree()
                    with open(fn, "w", encoding="utf8") as f:
                        json.dump(tree, f, ensure_ascii=False, default=str, indent=1)
                except Exception as e:
                    raw = o.get_raw_data()
                    if len(raw) < 200000:
                        with open(fn.replace(".json", ".bin"), "wb") as f:
                            f.write(raw)
                nscr += 1
            elif t == "TextAsset" and TXT.search(nm) and ntxt < 200:
                d = o.read()
                b = d.m_Script if isinstance(d.m_Script, (bytes, bytearray)) else str(d.m_Script).encode("utf8", "surrogateescape")
                if len(b) < 20_000_000:
                    with open(os.path.join(out, "textasset_" + name, safe(nm) + "_%d.bin" % o.path_id), "wb") as f:
                        f.write(b)
                    ntxt += 1
            elif t in ("Sprite", "Texture2D") and IMG.search(nm) and nimg < 600:
                im = o.read().image
                if im.width * im.height <= 4096 * 4096:
                    im.convert("RGBA").save(os.path.join(out, "imagenes_" + name, safe(nm) + "_%d.png" % o.path_id))
                    nimg += 1
        except Exception as e:
            rows.append("#ERR\t%s\t%s\t%s" % (nm, t, e))
    with open(os.path.join(out, "catalogo_%s.tsv" % name), "w", encoding="utf8") as f:
        f.write("\n".join(rows))
    print("[%s] objetos %d, scripts %d, textassets %d, imagenes %d" % (name, len(rows), nscr, ntxt, nimg), flush=True)


os.makedirs(out, exist_ok=True)
dump("mvl", mvl)
dump("mmim", mmim)
open(os.path.join(out, "LISTO.txt"), "w").write("ok")
