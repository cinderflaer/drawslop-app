#!/bin/sh
# Builds native Linux Drawslop binary at target/linux/drawslop inside vsection.
# Usage: ./native/linux/build.sh
set -eu

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT="$ROOT/target/linux"
SHADERS="$OUT/shaders"
WL_OUT="$OUT/wl"
IR_OUT="$OUT/ir"
APP_OBJ="$OUT/app_obj"
C_OBJ="$OUT/c_obj"
JOBS=${JOBS:-$(nproc 2>/dev/null || echo 8)}

mkdir -p "$OUT" "$SHADERS" "$WL_OUT" "$APP_OBJ" "$C_OBJ"

# 1. Compile shared HLSL -> GLSL ES 3.20 (31 stages -> target/linux/glsl.h)
if [ ! -s "$OUT/glsl.h" ] || [ "$ROOT/native/shaders.hlsl.h" -nt "$OUT/glsl.h" ]; then
    echo "[linux] compiling shaders -> target/linux/glsl.h"
    JOBS="$JOBS" sh "$ROOT/native/android/shaders.sh" "$SHADERS"
    cp "$SHADERS/glsl.h" "$OUT/glsl.h"
fi

# 2. Generate Wayland protocol C code and client headers via wayland-scanner
WL_PROTO=${WAYLAND_PROTOCOLS_DIR:-/usr/local/share/wayland-protocols}
WL_CORE_XML=$(ls /nix/store/*-wayland-scanner-*/share/wayland/wayland.xml 2>/dev/null | head -n 1 || true)
if [ -n "$WL_CORE_XML" ] && { [ ! -s "$WL_OUT/wayland-client-protocol.h" ] || [ "$WL_CORE_XML" -nt "$WL_OUT/wayland-client-protocol.h" ]; }; then
    wayland-scanner client-header "$WL_CORE_XML" "$WL_OUT/wayland-client-protocol.h"
fi
gen_wl() {
    xml="$WL_PROTO/$1"
    base="$2"
    if [ ! -s "$WL_OUT/$base-protocol.c" ] || [ "$xml" -nt "$WL_OUT/$base-protocol.c" ]; then
        wayland-scanner private-code "$xml" "$WL_OUT/$base-protocol.c"
    fi
    if [ ! -s "$WL_OUT/$base-client-protocol.h" ] || [ "$xml" -nt "$WL_OUT/$base-client-protocol.h" ]; then
        wayland-scanner client-header "$xml" "$WL_OUT/$base-client-protocol.h"
    fi
}
gen_wl "stable/xdg-shell/xdg-shell.xml" "xdg-shell"
gen_wl "unstable/tablet/tablet-unstable-v2.xml" "tablet-v2"
gen_wl "stable/viewporter/viewporter.xml" "viewporter"
gen_wl "staging/fractional-scale/fractional-scale-v1.xml" "fractional-scale-v1"

# 3. Compile Wayland protocol C files and minimal C/C++ shims
echo "[linux] compiling C shims + Wayland protocols"
PKG_CFLAGS=$(pkg-config --cflags wayland-client wayland-egl wayland-cursor xkbcommon freetype2 fontconfig libpng libturbojpeg egl glesv2 2>/dev/null || true)
for f in "$WL_OUT"/*.c; do
    base=$(basename "$f" .c)
    clang -O2 -fPIC -I"$ROOT/native/linux/c" -c "$f" -o "$C_OBJ/$base.o"
done
# shellcheck disable=SC2086
clang -O2 -fPIC $PKG_CFLAGS -I"$ROOT/native/linux/c" -I"$WL_OUT" -c "$ROOT/native/linux/c/wl_shim.c" -o "$C_OBJ/wl_shim.o"
# glsl.h uses C++ raw string literals R"GL(...)GL", so compile gl_shim.c as C++17 with extern "C"
# shellcheck disable=SC2086
clang++ -O2 -std=c++17 -fPIC $PKG_CFLAGS -x c++ -I"$ROOT/native/linux/c" -I"$OUT" -c "$ROOT/native/linux/c/gl_shim.c" -o "$C_OBJ/gl_shim.o"

# 4. Build drawslop Blood app LLVM IR (excludes host_stub.c) and compile shards
echo "[linux] emitting drawslop Blood IR"
rm -rf "$IR_OUT"
(cd "$ROOT" && blood build drawslop.main --emit ir -o "$IR_OUT")
CFLAGS=$(sed -n 's/^cflags: //p' "$IR_OUT/MANIFEST.txt")
rm -f "$APP_OBJ"/*.o
echo "[linux] compiling drawslop LLVM IR shards (jobs=$JOBS)"
ls "$IR_OUT"/*.ll | xargs -P "$JOBS" -n 1 sh -c 'clang -c '"$CFLAGS"' "$1" -o "'"$APP_OBJ"'/$(basename "$1" .ll).o"' _

# 5. Build drawslop_linux Blood host staticlib (--rt-prefix dslx avoids runtime symbol collision)
echo "[linux] building drawslop_linux Blood staticlib"
(cd "$ROOT/native/linux" && blood build drawslop_linux.ds_open --emit staticlib --rt-prefix dslx --emit-header "$OUT/ds_linux.h" -o "$OUT/libdrawslop_linux.a")

# 6. Link final native Linux binary
echo "[linux] linking target/linux/drawslop"
clang++ -O2 -fuse-ld=lld \
    "$APP_OBJ"/*.o \
    "$OUT/libdrawslop_linux.a" \
    "$C_OBJ"/*.o \
    -L/usr/local/lib -L/usr/lib \
    -lwayland-client -lwayland-egl -lwayland-cursor -lEGL -lGLESv2 -lxkbcommon -lfreetype -lfontconfig -lpng -ljpeg -lturbojpeg -lm -lpthread -ldl \
    -o "$OUT/drawslop"

echo "[linux] built $OUT/drawslop ($(du -h "$OUT/drawslop" | cut -f1))"
