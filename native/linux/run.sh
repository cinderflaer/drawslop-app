#!/bin/sh
# Launches native Linux Drawslop with hardware GPU acceleration (e.g. AMD radeonsi)
# using ONLY the vsection store's glibc/Mesa/Wayland/Fontconfig libraries (zero host installs,
# zero host glibc mixing). Falls back cleanly if already running inside vsection --gui.
#
# Usage: ./native/linux/run.sh [--build | --build-only] [drawslop args...]
set -eu

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BIN="$ROOT/target/linux/drawslop"
DO_BUILD=0
BUILD_ONLY=0

while [ $# -gt 0 ]; do
    case "$1" in
        --build)
            DO_BUILD=1
            shift
            ;;
        --build-only)
            DO_BUILD=1
            BUILD_ONLY=1
            shift
            ;;
        --)
            shift
            break
            ;;
        *)
            break
            ;;
    esac
done

# If already running inside vsection sandbox, build/run directly.
if [ ! -d /sys/class/drm ] && [ -x /usr/local/bin/blood ]; then
    if [ "$DO_BUILD" -eq 1 ] || [ ! -x "$BIN" ]; then
        "$ROOT/native/linux/build.sh"
    fi
    [ "$BUILD_ONLY" -eq 1 ] && exit 0
    exec "$BIN" "$@"
fi

VSECTION=${VSECTION:-$(command -v vsection 2>/dev/null || echo "$HOME/.local/bin/vsection")}
if [ ! -x "$VSECTION" ]; then
    echo "run.sh: vsection not found (expected $VSECTION)" >&2
    exit 1
fi

# Ensure vsection store is populated from locked system.conf + system.lock.
"$VSECTION" build --frozen -c "$ROOT/system.conf" >/dev/null

# Build inside disposable vsection session if binary is missing or --build was requested.
if [ "$DO_BUILD" -eq 1 ] || [ ! -x "$BIN" ]; then
    SESS="drawslop-build-$$"
    BASE=$(basename "$ROOT")
    cleanup() {
        "$VSECTION" down "$SESS" >/dev/null 2>&1 || true
    }
    trap cleanup EXIT INT TERM
    "$VSECTION" up -c "$ROOT/system.conf" --frozen --name "$SESS" --copy "$ROOT" --print-path >/dev/null
    "$VSECTION" exec "$SESS" --cwd "/work/$BASE" -- sh ./native/linux/build.sh
    mkdir -p "$ROOT/target/linux"
    "$VSECTION" export "$SESS" "$BASE/target/linux/drawslop" "$BIN" --force >/dev/null
    chmod +x "$BIN"
    cleanup
    trap - EXIT INT TERM
fi

[ "$BUILD_ONLY" -eq 1 ] && exit 0

STORE="${XDG_CACHE_HOME:-$HOME/.cache}/vsection/store"
VSEC_LD=$(ls "$STORE"/*-glibc-*/lib/ld-linux-x86-64.so.2 2>/dev/null | head -n 1 || true)
MESA_DIR=$(ls -d "$STORE"/*-mesa-26.* 2>/dev/null | grep -v libgbm | head -n 1 || true)
if [ -z "$VSEC_LD" ] || [ -z "$MESA_DIR" ]; then
    echo "run.sh: could not locate vsection glibc/mesa in $STORE" >&2
    exit 1
fi

LIBPATH=$(grep -oE '"/nix/store/[^"]+"' "$ROOT/system.lock" \
    | tr -d '"' \
    | sort -u \
    | sed "s|^/nix/store|$STORE|" \
    | while IFS= read -r p; do [ -d "$p/lib" ] && printf '%s/lib:' "$p"; done)

RT_DIR="$ROOT/target/linux/.runtime"
mkdir -p "$RT_DIR/egl_vendor"
cat > "$RT_DIR/egl_vendor/50_mesa.json" << EOF
{
    "file_format_version" : "1.0.0",
    "ICD" : {
        "library_path" : "$MESA_DIR/lib/libEGL_mesa.so.0"
    }
}
EOF

DEJAVU_DIR=$(ls -d "$STORE"/*-dejavu-fonts-*/share/fonts/truetype 2>/dev/null | head -n 1 || true)
cat > "$RT_DIR/fonts.conf" << EOF
<?xml version="1.0"?>
<!DOCTYPE fontconfig SYSTEM "urn:fontconfig:fonts.dtd">
<fontconfig>
  <dir>${DEJAVU_DIR:-/usr/share/fonts}</dir>
  <cachedir>$RT_DIR/fc-cache</cachedir>
  <alias><family>sans-serif</family><prefer><family>DejaVu Sans</family></prefer></alias>
  <alias><family>monospace</family><prefer><family>DejaVu Sans Mono</family></prefer></alias>
</fontconfig>
EOF

export __EGL_VENDOR_LIBRARY_DIRS="$RT_DIR/egl_vendor"
export LIBGL_DRIVERS_PATH="$MESA_DIR/lib/dri"
export FONTCONFIG_FILE="$RT_DIR/fonts.conf"

exec "$VSEC_LD" --inhibit-rpath "" --library-path "$LIBPATH" "$BIN" "$@"
