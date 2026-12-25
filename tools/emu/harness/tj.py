#!/usr/bin/env python3
"""Triple salto: para varias ventanas k (fotogramas tras aterrizar) genera entradas, las repite en el ORIGINAL
(arnés) y en el PORT (Godot) y compara posición y velocidad vertical fotograma a fotograma."""
import subprocess, sys, os
ROM = "/mnt/user-data/uploads/New Super Mario Bros. (USA)/0434 - New Super Mario Bros. (USA).nds"
H = "/home/claude/tools_dl/harness"; P = "/home/claude/vd/VanillaDeluxeGodot/pruebas_melonds"
s32 = lambda v: v - (1 << 32) if v & 0x80000000 else v
def orig(events, n, out):
    inp = out + ".in"
    open(inp, "w").write("\n".join("%d %s %s" % e for e in sorted(events)) + "\n")
    subprocess.run(["python3", "-I", H + "/replay_orig.py", ROM, inp, str(n), out], capture_output=True)
    R = [[int(x, 16) for x in l.split()[1:]] for l in open(out)]
    return [(s32(r[0]) / 4096, -s32(r[1]) / 4096, s32(r[9]) / 4096) for r in R]
def land(tr, start):
    for i in range(start + 5, len(tr)):
        if tr[i][2] == 0 and tr[i - 1][2] < 0: return i
def jump_events(t0, hold=30): return [(t0, "press", "A"), (t0 + hold, "release", "A")]
if __name__ == "__main__":
    ks = [int(x) for x in sys.argv[1:]] or [5, 7, 8, 10]
    N = 330
    for k in ks:
        ev = [(0, "press", "RIGHT"), (0, "press", "Y")]
        T0=int(os.environ.get('T0','20')); HOLD=int(os.environ.get('HOLD','6'))
        ev += jump_events(T0, HOLD)                       # salto 1
        tr = orig(ev, N, "/tmp/tj_a.txt"); l1 = land(tr, T0)
        ev += jump_events(l1 + 3, HOLD)                   # salto 2 (doble) 3 fotogramas tras aterrizar
        tr = orig(ev, N, "/tmp/tj_b.txt"); l2 = land(tr, l1 + 3)
        ev += jump_events(l2 + k, HOLD)                   # salto 3 con ventana k
        tr = orig(ev, N, "/tmp/tj_c.txt")
        open("/tmp/tj_%d.in" % k, "w").write("\n".join("%d %s %s" % e for e in sorted(ev)) + "\n")
        vmax = min(r[2] for r in tr[l2 + k:l2 + k + 40]); print("k", k, "aterrizajes", l1, l2, "vy minima 3er salto", vmax)
        env = dict(os.environ, INP="/tmp/tj_%d.in" % k, START_TIME="396.2265625", MOD_ASSETS="/mnt/user-data/uploads/New Super Mario Bros. (USA)/generar_mod_assets/mod_assets")
        subprocess.run(["bash", P + "/run_full.sh", str(N)], env=env, capture_output=True)
        Pp = [l.split() for l in open(P + "/port_xy.txt")]
        bad = [i for i in range(1, min(len(Pp), len(tr))) if abs(float(Pp[i][1]) - tr[i][0]) > 0.3 or abs(float(Pp[i][2]) - tr[i][1]) > 0.3]
        print("   puerto vs original: primer fotograma distinto", bad[:1], "de", min(len(Pp), len(tr)))
