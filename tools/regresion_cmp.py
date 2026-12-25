#!/usr/bin/env python3
"""Compara la secuencia de estados del Animator del MMIM de cada caso con la línea base.

Uso: regresion_cmp.py <carpeta de logs> <carpeta baseline> [--base] caso...
Lee <logs>/<caso>.log (salida de port_tests/regresion.tscn con ANIMLOG=1), saca los cambios de estado
de las líneas `MMIM <frame> <estado> <clip> <t> w=<peso>` y los compara con <baseline>/<caso>.txt.
Con --base reescribe la línea base. Sale con código 1 si algún caso falla."""
import os
import re
import sys

LINE = re.compile(r'^MMIM (\d+) (.*?) (mmim:\S*|) ?\S+ w=')


def secuencia(path):
    out, prev = [], None
    for l in open(path, errors="ignore"):
        m = LINE.match(l)
        if m:
            st = m.group(2).strip()
            if st != prev:
                out.append(st)
                prev = st
    return out


def comprimir(seq):
    """Junta las alternancias repetidas (a|b|a|b|…) en `[a|b]*`, para que un bucle no llene el informe."""
    out, i = [], 0
    while i < len(seq):
        if i + 3 < len(seq) and seq[i] == seq[i + 2] and seq[i + 1] == seq[i + 3]:
            a, b = seq[i], seq[i + 1]
            j = i
            while j + 1 < len(seq) and seq[j] == a and seq[j + 1] == b:
                j += 2
            out.append("[%s|%s]*" % (a, b))
            i = j
        else:
            out.append(seq[i])
            i += 1
    return out


def main():
    args = sys.argv[1:]
    base_mode = "--base" in args
    args = [a for a in args if a != "--base"]
    logs, base, casos = args[0], args[1], args[2:]
    os.makedirs(base, exist_ok=True)
    fallos = 0
    for c in casos:
        log = os.path.join(logs, c + ".log")
        txt = open(log, errors="ignore").read() if os.path.exists(log) else ""
        errs = txt.count("SCRIPT ERROR")
        fin = ("FIN " + c) in txt
        seq = comprimir(secuencia(log)) if txt else []
        bucles = [s for s in seq if s.startswith("[")]
        bf = os.path.join(base, c + ".txt")
        if base_mode:
            open(bf, "w").write("\n".join(seq) + "\n")
            print("%-10s BASE   %d estados%s" % (c, len(seq), ("  bucle: " + ", ".join(bucles)) if bucles else ""))
            continue
        ref = open(bf).read().split("\n")[:-1] if os.path.exists(bf) else None
        motivos = []
        if errs:
            motivos.append("%d SCRIPT ERROR" % errs)
        if not fin:
            motivos.append("no terminó (cuelgue o tiempo agotado)")
        if ref is None:
            motivos.append("sin línea base")
        elif seq != ref:
            falta = [s for s in dict.fromkeys(ref) if s not in seq]
            sobra = [s for s in dict.fromkeys(seq) if s not in ref]
            k = next((i for i, (a, b) in enumerate(zip(seq, ref)) if a != b), min(len(seq), len(ref)))
            d = "cambia en el paso %d: %s → %s" % (k, ref[k] if k < len(ref) else "(fin)", seq[k] if k < len(seq) else "(fin)")
            if falta:
                d += "; faltan: " + ", ".join(falta)
            if sobra:
                d += "; sobran: " + ", ".join(sobra)
            motivos.append(d)
        if motivos:
            fallos += 1
            print("%-10s FALLO  %s" % (c, " | ".join(motivos)))
        else:
            print("%-10s OK     %d estados%s" % (c, len(seq), ("  (bucle conocido: " + ", ".join(bucles) + ")") if bucles else ""))
    if not base_mode:
        print("== %d/%d OK" % (len(casos) - fallos, len(casos)))
    sys.exit(1 if fallos else 0)


main()
