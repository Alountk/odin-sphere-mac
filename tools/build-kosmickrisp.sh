#!/usr/bin/env bash
# Builds the KosmicKrisp Vulkan driver (Vulkan on Metal) from the Mesa sources, so the app bundle
# ships a driver with a known origin (Mesa is MIT licensed).
#
# Prerequisites (Homebrew): meson ninja llvm libclc spirv-llvm-translator spirv-tools cmake
# Python packages (a venv is recommended): mako pyyaml packaging
#
# Usage: tools/build-kosmickrisp.sh [--work DIR] [--tag mesa-26.3.1] [--out DIR]
# Output: DIR (default build/kosmickrisp) with libvulkan_kosmickrisp.dylib and
#         libkosmickrisp_icd.json, the layout `tools/package-macos.sh --icd-dir DIR` expects.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORK="$ROOT/build/mesa-src"
TAG="mesa-26.3.1"
OUT="$ROOT/build/kosmickrisp"
while [[ $# -gt 0 ]]; do
  case "$1" in
    --work) WORK="$2"; shift 2 ;;
    --tag) TAG="$2"; shift 2 ;;
    --out) OUT="$2"; shift 2 ;;
    *) echo "unknown option: $1" >&2; exit 2 ;;
  esac
done

export PATH="/opt/homebrew/opt/llvm/bin:$PATH"
for tool in meson ninja llvm-config python3; do
  command -v "$tool" >/dev/null || { echo "missing $tool (see the prerequisites in this script)" >&2; exit 1; }
done
python3 -c "import mako, yaml, packaging" 2>/dev/null ||
  { echo "python packages mako, pyyaml and packaging are required (activate a venv that has them)" >&2; exit 1; }

if [[ ! -d "$WORK/.git" ]]; then
  git clone --depth 1 --branch "$TAG" https://gitlab.freedesktop.org/mesa/mesa.git "$WORK"
fi
BUILD="$WORK/../mesa-build"
if [[ ! -d "$BUILD" ]]; then
  (cd "$WORK" && meson setup "$BUILD" --buildtype=release -Dplatforms=macos -Dvulkan-drivers=kosmickrisp \
     -Dgallium-drivers= -Dopengl=false -Dzstd=disabled --prefer-static)
fi
ninja -C "$BUILD"

mkdir -p "$OUT"
cp "$BUILD/src/kosmickrisp/vulkan/libvulkan_kosmickrisp.dylib" "$OUT/"
# The renderer selects the directory holding the manifest; the library sits beside it.
cat > "$OUT/libkosmickrisp_icd.json" <<JSON
{
    "ICD": {
        "api_version": "1.4.0",
        "library_path": "./libvulkan_kosmickrisp.dylib"
    },
    "file_format_version": "1.0.0"
}
JSON
echo "KosmicKrisp ($TAG) ready in $OUT"
