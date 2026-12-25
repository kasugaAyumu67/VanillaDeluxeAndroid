#!/bin/bash
# Builds the Linux package on a Linux system (here: WSL Ubuntu 24.04): build/dist/replumbed-<version>-linux-x86_64.AppImage.
#   tools/package/appimage.sh GAME_ELF [build folder]
# GAME_ELF: the game's code for x86-64, which tools/pc/build.py makes for the Windows build (build/host/game.elf); it is the
# same for both systems, so save states fit both. Needs cmake, ninja, g++ and Python 3 with venv, and
#   NSMB_SDL2_SOURCE, NSMB_ZSTD_SOURCE   the unpacked releases of SDL 2 and zstd
#   NSMB_NETDEPS                         online play's libraries (tools/pc/build_netdeps.sh; made there when missing)
#   APPIMAGETOOL, APPIMAGE_RUNTIME       appimagetool 1.9.1 and the type 2 runtime
# In it: the program, the HD maker (tools/hd), RecompLauncher's setup file and the licenses. No game data: the player's own ROM
# has that.
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
elf="$(realpath "${1:?game.elf is missing}")"
build="${2:-$HOME/nsmb-build}"
mkdir -p "$build" && build="$(cd "$build" && pwd)"
deps="${NSMB_NETDEPS:-$HOME/nsmb-netdeps}"
jobs="${JOBS:-20}"
for v in NSMB_SDL2_SOURCE NSMB_ZSTD_SOURCE APPIMAGETOOL APPIMAGE_RUNTIME; do [ -e "${!v:-}" ] || { echo "$v is not set to what it needs" >&2; exit 1; }; done
[ -d "$deps/licenses" ] || bash "$root/tools/pc/build_netdeps.sh" "$deps"

# (no folder of this PC's in the program)
maps=""
for d in "$root" "$build" "$deps" "$NSMB_SDL2_SOURCE" "$NSMB_ZSTD_SOURCE" "$HOME"; do maps="$maps -ffile-prefix-map=$d=."; done
cmake -S "$root" -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_FLAGS="$maps" -DCMAKE_CXX_FLAGS="$maps" \
      -DNSMB_SDL2_SOURCE="$NSMB_SDL2_SOURCE" -DNSMB_ZSTD_SOURCE="$NSMB_ZSTD_SOURCE" -DNSMB_GAME_PROGRAM="$elf" -DNSMB_NETDEPS="$deps" > "$build/configure.txt"
grep -q "online play: yes" "$build/configure.txt" || { echo "online play is missing: $build/configure.txt" >&2; exit 1; }
ninja -C "$build" -j "$jobs" replumbed > "$build/build.txt" || { grep -E "error|undefined" "$build/build.txt" | head -20; exit 1; }
bash "$root/tools/hd/build.sh" "$build/hd-maker" > "$build/hd.txt" 2>&1 || { tail -20 "$build/hd.txt"; exit 1; }

version="v$(sed -n 's/^set(NSMB_VERSION "\([^"]*\)").*/\1/p' "$root/CMakeLists.txt" | tr -d '\r')$(sed -n 's/^set(NSMB_PLAYTEST "\([^"]*\)").*/\1/p' "$root/CMakeLists.txt" | tr -d '\r')"
app="$build/AppDir"
rm -rf "$app"
mkdir -p "$app/usr/bin" "$app/usr/share/doc/replumbed"
cp "$build/replumbed" "$app/usr/bin/"
strip -s "$app/usr/bin/replumbed"
cp -r "$build/hd-maker/hd" "$app/usr/bin/hd"
cp "$root/LICENSE" "$app/usr/share/doc/replumbed/LICENSE-GPL-3.0.txt"
for f in "$deps"/licenses/*; do cp "$f" "$app/usr/share/doc/replumbed/online-$(basename "$f")"; done
cp "$NSMB_ZSTD_SOURCE/LICENSE" "$app/usr/share/doc/replumbed/zstd-LICENSE.txt"
cp "$NSMB_SDL2_SOURCE/LICENSE.txt" "$app/usr/share/doc/replumbed/SDL2-LICENSE.txt"
cp "$root/recomplauncher.json" "$app/"   # (RecompLauncher sets the game up from it, and only reads it in here)
cp "$root/pc/icon/icon.png" "$app/replumbed.png"
ln -s replumbed.png "$app/.DirIcon"
# (a file of its own: RecompLauncher's check of a release doesn't follow a link here)
cat > "$app/AppRun" <<'EOF'
#!/bin/sh
exec "$(dirname "$(readlink -f "$0")")/usr/bin/replumbed" "$@"
EOF
chmod +x "$app/AppRun"
cat > "$app/replumbed.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Replumbed
Exec=replumbed
Icon=replumbed
Categories=Game;
Terminal=false
EOF
if grep -rlaF -e "$HOME" -e "$root" "$app" || grep -laE '/mnt/[a-z]/|[/\\]Users[/\\]' "$app/usr/bin/replumbed"; then echo "folders of this PC are in these files" >&2; exit 1; fi

mkdir -p "$root/build/dist"
out="$root/build/dist/replumbed-$version-linux-x86_64.AppImage"
rm -f "$out"
APPIMAGE_EXTRACT_AND_RUN=1 ARCH=x86_64 "$APPIMAGETOOL" --no-appstream --runtime-file "$APPIMAGE_RUNTIME" --mksquashfs-opt=-no-xattrs "$app" "$build/out.AppImage" > "$build/appimage.txt" 2>&1 \
    || { tail -20 "$build/appimage.txt"; exit 1; }
mv "$build/out.AppImage" "$out"
echo "needs glibc $(objdump -T "$app/usr/bin/replumbed" | grep -o 'GLIBC_2\.[0-9]*' | sort -uV | tail -1)"
ls -la "$out"
