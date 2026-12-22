#!/usr/bin/env bash
# Builds a self-contained, ad-hoc signed arm64 .app from the macOS build.
#
# The bundle carries every non-system dylib the executable needs plus the Vulkan driver
# (KosmicKrisp, ADR-0001) in Frameworks, with its ICD manifest in Resources/vulkan.
# It never contains game data: the user installs their own PKG from the launcher. It must not contain code translated
# from the game either: build with -DOSL_GAME_DYLIB=ON (tools/build-macos.sh --game-dylib) so the player's Mac translates
# and compiles their own copy on first Play. tools/check-bundle-no-game-code.sh proves it on the finished bundle, and
# this script refuses a bundle that fails it. --allow-game-code lets a build with the shards linked in be packaged for
# local use only; it cannot be combined with --dmg.
#
# --zip also makes the file RecompLauncher installs (https://recomplauncher.com): the .app and recomplauncher.json at the
# top of Odin-Sphere-Leifthrasir-<version>-macos-arm64.zip, with no AppleDouble entries. It cannot be combined with
# --allow-game-code either.
#
# Usage: tools/package-macos.sh [--build-dir DIR] [--out DIR] [--icd-dir DIR] [--dmg] [--zip] [--allow-game-code]
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="$ROOT/build/cmake/macos-arm64"
OUT_DIR="$ROOT/dist"
ICD_DIR="${OSL_KOSMICKRISP_DIR:-/opt/homebrew/share/android-commandlinetools/emulator/lib64/vulkan}"
APP_NAME="Odin Sphere Leifthrasir"
EXE_NAME="odin_sphere_leifthrasir"
VERSION="$(sed -n 's/^set(OSL_PORT_VERSION "\([0-9.]*\)").*/\1/p' "$ROOT/CMakeLists.txt" | head -1)"
VERSION="${VERSION:-0.0.0}"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --build-dir) BUILD_DIR="$2"; shift 2 ;;
    --out) OUT_DIR="$2"; shift 2 ;;
    --icd-dir) ICD_DIR="$2"; shift 2 ;;
    --dmg) MAKE_DMG=1; shift ;;
    --zip) MAKE_ZIP=1; shift ;;
    --allow-game-code) ALLOW_GAME_CODE=1; shift ;;
    *) echo "unknown option: $1" >&2; exit 2 ;;
  esac
done

if [[ "${ALLOW_GAME_CODE:-0}" == "1" && ( "${MAKE_DMG:-0}" == "1" || "${MAKE_ZIP:-0}" == "1" ) ]]; then
  echo "--allow-game-code is for local use only and cannot make a disk image or a zip" >&2; exit 2
fi
EXE="$BUILD_DIR/bin/$EXE_NAME"
[[ -x "$EXE" ]] || { echo "missing $EXE (build first: tools/build-macos.sh)" >&2; exit 1; }
RECOMP_TOOL="$BUILD_DIR/bin/dcp_recompile"
[[ -x "$RECOMP_TOOL" ]] || { echo "missing $RECOMP_TOOL (build it: ninja -C $BUILD_DIR dcp_recompile)" >&2; exit 1; }
[[ "$(lipo -archs "$EXE")" == "arm64" ]] || { echo "executable is not arm64-only" >&2; exit 1; }
for f in libvulkan_kosmickrisp.dylib libkosmickrisp_icd.json; do
  [[ -f "$ICD_DIR/$f" ]] || { echo "missing $ICD_DIR/$f (set --icd-dir or OSL_KOSMICKRISP_DIR)" >&2; exit 1; }
done

APP="$OUT_DIR/$APP_NAME.app"
MACOS="$APP/Contents/MacOS"
FRAMEWORKS="$APP/Contents/Frameworks"
rm -rf "$APP"
mkdir -p "$MACOS" "$FRAMEWORKS" "$APP/Contents/Resources/vulkan"
cp "$EXE" "$MACOS/$EXE_NAME"
# The launcher reads its images from Resources/assets/launcher inside a bundle.
mkdir -p "$APP/Contents/Resources/assets"
cp -R "$ROOT/assets/launcher" "$APP/Contents/Resources/assets/launcher"
cp "$ICD_DIR/libvulkan_kosmickrisp.dylib" "$FRAMEWORKS/"
# The renderer points VK_DRIVER_FILES at Resources/vulkan when it exists (vk_platform.cpp).
sed 's#"./libvulkan_kosmickrisp.dylib"#"../../Frameworks/libvulkan_kosmickrisp.dylib"#' \
  "$ICD_DIR/libkosmickrisp_icd.json" > "$APP/Contents/Resources/vulkan/libkosmickrisp_icd.json"

# Non-system dependencies of a Mach-O file (resolved paths).
deps_of() {
  otool -L "$1" | tail -n +2 | awk '{print $1}' | grep -E '^(/opt/homebrew|/usr/local)' || true
}

# Copy the dependency closure into Frameworks and rewrite every reference to @rpath.
bundle_deps() {
  local target="$1" dep base
  while read -r dep; do
    [[ -n "$dep" ]] || continue
    base="$(basename "$dep")"
    if [[ ! -f "$FRAMEWORKS/$base" ]]; then
      cp -L "$dep" "$FRAMEWORKS/$base"
      chmod u+w "$FRAMEWORKS/$base"
      install_name_tool -id "@rpath/$base" "$FRAMEWORKS/$base"
      bundle_deps "$FRAMEWORKS/$base"
    fi
    install_name_tool -change "$dep" "@rpath/$base" "$target"
  done < <(deps_of "$target")
}

bundle_deps "$MACOS/$EXE_NAME"
# The translator and the runtime headers: the player's Mac translates and compiles their own game
# with them (on-device-build.md). They are our code; no translated game code is ever in the bundle.
mkdir -p "$APP/Contents/Helpers" "$APP/Contents/Resources/recomp/runtime"
cp "$RECOMP_TOOL" "$APP/Contents/Helpers/dcp_recompile"
cp "$ROOT"/recomp/runtime/*.h "$APP/Contents/Resources/recomp/runtime/"
bundle_deps "$APP/Contents/Helpers/dcp_recompile"
install_name_tool -add_rpath "@executable_path/../Frameworks" "$APP/Contents/Helpers/dcp_recompile"
# The Vulkan driver may link Homebrew libraries too (a Mesa build links SPIRV-Tools).
chmod u+w "$FRAMEWORKS/libvulkan_kosmickrisp.dylib"
bundle_deps "$FRAMEWORKS/libvulkan_kosmickrisp.dylib"
install_name_tool -add_rpath "@executable_path/../Frameworks" "$MACOS/$EXE_NAME"

cp "$ROOT/docs/THIRD-PARTY-NOTICES-MACOS.md" "$APP/Contents/Resources/"

# App icon: .icns built from the 1024 px master (packaging/icons/macos-icon-1024.png).
MASTER="$ROOT/packaging/icons/macos-icon-1024.png"
ICONSET="$(mktemp -d)/AppIcon.iconset"
mkdir -p "$ICONSET"
for size in 16 32 128 256 512; do
  sips -z $size $size "$MASTER" --out "$ICONSET/icon_${size}x${size}.png" >/dev/null
  sips -z $((size * 2)) $((size * 2)) "$MASTER" --out "$ICONSET/icon_${size}x${size}@2x.png" >/dev/null
done
iconutil -c icns "$ICONSET" -o "$APP/Contents/Resources/AppIcon.icns"
rm -rf "$(dirname "$ICONSET")"

cat > "$APP/Contents/Info.plist" <<PLIST
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleName</key><string>$APP_NAME</string>
  <key>CFBundleDisplayName</key><string>$APP_NAME</string>
  <key>CFBundleIdentifier</key><string>io.github.alountk.odin-sphere-mac</string>
  <key>CFBundleIconFile</key><string>AppIcon</string>
  <key>CFBundleExecutable</key><string>$EXE_NAME</string>
  <key>CFBundlePackageType</key><string>APPL</string>
  <key>CFBundleVersion</key><string>$VERSION</string>
  <key>CFBundleShortVersionString</key><string>$VERSION</string>
  <key>LSMinimumSystemVersion</key><string>26.0</string>
  <key>LSApplicationCategoryType</key><string>public.app-category.games</string>
  <key>NSHighResolutionCapable</key><true/>
</dict>
</plist>
PLIST

# Ad-hoc signature: required for arm64 code; the user may need to allow the app once (not notarized).
find "$FRAMEWORKS" "$MACOS" -type f \( -name '*.dylib' \) -exec codesign --force --sign - {} \; >/dev/null
codesign --force --sign - "$APP/Contents/Helpers/dcp_recompile" >/dev/null
codesign --force --sign - --entitlements /dev/stdin "$MACOS/$EXE_NAME" >/dev/null <<ENT
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>com.apple.security.cs.allow-jit</key><true/>
  <key>com.apple.security.cs.disable-library-validation</key><true/>
</dict></plist>
ENT
codesign --force --sign - "$APP" >/dev/null

# Self-containment check: nothing may still point at Homebrew.
bad=0
while read -r f; do
  if otool -L "$f" | tail -n +2 | grep -qE '/opt/homebrew|/usr/local'; then echo "unbundled reference in $f" >&2; bad=1; fi
done < <(find "$APP" -type f \( -name '*.dylib' -o -name "$EXE_NAME" -o -name dcp_recompile \))
[[ $bad -eq 0 ]] || exit 1
codesign --verify --deep --strict "$APP"

# No code translated from the game may be in a bundle that can be shared.
if ! "$ROOT/tools/check-bundle-no-game-code.sh" "$APP"; then
  if [[ "${ALLOW_GAME_CODE:-0}" == "1" ]]; then
    echo "WARNING: this bundle holds translated game code: use it on this Mac only, never share it" >&2
  else
    echo "refusing to package it. Build with -DOSL_GAME_DYLIB=ON, or pass --allow-game-code for local use" >&2
    rm -rf "$APP"
    exit 1
  fi
fi
echo "bundle ready: $APP ($(du -sh "$APP" | cut -f1))"

# Optional disk image (--dmg): the .app plus an Applications shortcut, compressed.
if [[ "${MAKE_DMG:-0}" == "1" ]]; then
  STAGE="$(mktemp -d)"
  cp -R "$APP" "$STAGE/"
  ln -s /Applications "$STAGE/Applications"
  DMG="$OUT_DIR/Odin-Sphere-Leifthrasir-macOS-arm64-v$VERSION.dmg"
  rm -f "$DMG"
  hdiutil create -quiet -volname "$APP_NAME" -srcfolder "$STAGE" -format UDZO "$DMG"
  rm -rf "$STAGE"
  echo "disk image ready: $DMG ($(du -sh "$DMG" | cut -f1))"
  # The launcher's self-update checks the disk image against this file (publish both with the release).
  SUM="${DMG%.dmg}.sha256"
  (cd "$OUT_DIR" && shasum -a 256 "$(basename "$DMG")" > "$(basename "$SUM")")
  echo "checksum ready: $SUM"
fi

# Optional zip (--zip), what RecompLauncher installs: the .app with recomplauncher.json beside it, no `._*` entries.
if [[ "${MAKE_ZIP:-0}" == "1" ]]; then
  STAGE="$(mktemp -d)"
  cp -R "$APP" "$STAGE/"
  cp "$ROOT/recomplauncher.json" "$STAGE/"
  ZIP="$OUT_DIR/Odin-Sphere-Leifthrasir-$VERSION-macos-arm64.zip"
  rm -f "$ZIP"
  ditto -c -k --norsrc --noextattr "$STAGE" "$ZIP"
  rm -rf "$STAGE"
  echo "zip ready: $ZIP ($(du -sh "$ZIP" | cut -f1))"
fi
