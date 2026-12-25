#!/bin/bash
# The HD maker as a program of its own, for the packages: <out>/hd (nsmb-hd[.exe] and _internal), which goes beside the port's.
#   tools/hd/build.sh <work folder>      Windows: Git Bash or MSYS2 (PYTHON: a python.org Python, 3.12 or newer); Linux
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
W=${1:?the folder to work in}
mkdir -p "$W" && W=$(cd "$W" && pwd)
case "$(uname -s)" in MINGW*|MSYS*) BIN=$W/venv/Scripts; ROOT=$(cygpath -m "$ROOT"); P=$(cygpath -m "$W") ;; *) BIN=$W/venv/bin; P=$W ;; esac
if [ ! -f "$W/venv/.ok" ]; then
    rm -rf "$W/venv" && "${PYTHON:-python3}" -m venv "$W/venv"
    "$BIN/python" -m pip install -q --disable-pip-version-check numpy==2.3.5 pillow==12.0.0 zstandard==0.25.0 pyinstaller==6.22.3
    touch "$W/venv/.ok"
fi
cd "$ROOT"
"$BIN/python" -m PyInstaller --noconfirm --clean --log-level WARN --distpath "$P" --workpath "$P/work" tools/hd/nsmb_hd.spec
du -sh "$W/hd"
