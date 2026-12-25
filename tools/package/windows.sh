#!/bin/bash
# Makes the Windows package, build/dist/replumbed-<version>-windows-x64.zip, from what is built (Git Bash or MSYS2):
#   tools/package/windows.sh [build folder] [HD maker's work folder]        (build/host, build/hd/win)
# The build folder is CMake's; the HD maker's is made here when it is missing (tools/hd/build.sh). In the zip: the program, its DLLs, the
# HD maker, RecompLauncher's setup file and the licenses. No game data: the player's own ROM has that. The program updates itself from this file (pc/frontend/update.cpp).
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
build="$(cd "${1:-$root/build/host}" && pwd)"
maker="${2:-$root/build/hd/win}"
deps="${NSMB_NETDEPS:-$root/build/netdeps-win}"
mingw="${MINGW:-/c/msys64/ucrt64}"
python="${PYTHON:-python3}"
[ -f "$build/replumbed.exe" ] || { echo "there is no replumbed.exe in $build" >&2; exit 1; }
[ -f "$maker/hd/nsmb-hd.exe" ] || PYTHON="$python" bash "$root/tools/hd/build.sh" "$maker"

value() { sed -n "s/^set($1 \"\([^\"]*\)\").*/\1/p" "$root/CMakeLists.txt" | tr -d '\r'; }
version="v$(value NSMB_VERSION)$(value NSMB_PLAYTEST)"
name="replumbed-$version-windows-x64"
work="$root/build/package-windows"
app="$work/$name"
rm -rf "$work"
mkdir -p "$app/licenses" "$root/build/dist"
cp "$build/replumbed.exe" "$app/"
cp "$root/recomplauncher.json" "$app/"   # (RecompLauncher sets the game up from it, and only reads it in here)
for f in SDL2.dll zlib1.dll libwinpthread-1.dll; do cp "$mingw/bin/$f" "$app/"; done
cp -r "$maker/hd" "$app/hd"
cp "$root/LICENSE" "$app/licenses/LICENSE-GPL-3.0.txt"
for d in SDL2 zlib zstd winpthreads; do
    for f in "$mingw/share/licenses/$d"/*; do [ -f "$f" ] && cp "$f" "$app/licenses/$d-$(basename "$f" .txt).txt"; done
done
for f in "$deps"/licenses/*; do cp "$f" "$app/licenses/online-$(basename "$f")"; done
if grep -rlaiE '[/\\]Users[/\\][a-z]|/home/[a-z]' "$app/replumbed.exe" || grep -rlaF -e "$(cygpath -m "$root")" -e "$(cygpath -w "$root")" "$app"; then
    echo "folders of this PC are in these files" >&2; exit 1
fi
out="$root/build/dist/$name.zip"
rm -f "$out"
(cd "$work" && "$python" -c "import shutil, sys; shutil.make_archive(sys.argv[1], 'zip', '.', sys.argv[1])" "$name")
mv "$work/$name.zip" "$out"
ls -la "$out"
