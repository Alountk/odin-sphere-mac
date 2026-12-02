#!/usr/bin/env bash
# Proves that an app bundle (or a .dmg, or a folder) holds no code translated from the game.
#
# The translated game is derived from the player's own files, so a distributed build must not carry it: the player's Mac
# builds it on first Play (odd/tasks/on-device-build.md). This looks for what the translator leaves behind:
#   - symbols named f_eboot_<addr>, f_libc_<addr>, f_fios2_<addr> or kFunctions_<module> in any Mach-O file;
#   - a defined dcp_register_eboot / dcp_register_libc / dcp_register_fios2 (the entry points of the translated library);
#   - files named libosl_game.dylib, or shards named eboot_NNN.cpp / libc_NNN.cpp / fios2_NNN.cpp.
# The symbol checks read names: they would miss translated code whose local symbols were stripped, and this project's
# builds are never stripped.
#
# Usage: tools/check-bundle-no-game-code.sh <App.app | folder | image.dmg>
# Exit status: 0 clean, 1 translated code found, 2 usage error.
set -euo pipefail

[[ $# -eq 1 ]] || { echo "usage: $0 <App.app | folder | image.dmg>" >&2; exit 2; }
target="$1"
[[ -e "$target" ]] || { echo "not found: $target" >&2; exit 2; }

mount_point=""
cleanup() {
  if [[ -n "$mount_point" ]]; then hdiutil detach -quiet "$mount_point" >/dev/null 2>&1 || true; fi
}
trap cleanup EXIT

root="$target"
if [[ -f "$target" && "$target" == *.dmg ]]; then
  mount_point="$(mktemp -d)"
  hdiutil attach -quiet -readonly -nobrowse -mountpoint "$mount_point" "$target" >/dev/null
  root="$mount_point"
fi

found=0
checked=0
report() { echo "translated game code: $1" >&2; found=1; }

while IFS= read -r -d '' file; do
  base="$(basename "$file")"
  case "$base" in
    libosl_game.dylib) report "$file (the translated game library)" ;;
    eboot_[0-9]*.cpp | libc_[0-9]*.cpp | fios2_[0-9]*.cpp | eboot_table.cpp | libc_table.cpp | fios2_table.cpp)
      report "$file (a translated shard)" ;;
  esac
  case "$(file -b "$file")" in
    *Mach-O*) ;;
    *) continue ;;
  esac
  checked=$((checked + 1))
  symbols="$(nm -a "$file" 2>/dev/null || true)"
  translated="$(printf '%s\n' "$symbols" | grep -cE 'f_(eboot|libc|fios2)_[0-9a-f]{4,}|kFunctions_(eboot|libc|fios2)' || true)"
  if [[ "$translated" != "0" ]]; then report "$file ($translated translated functions or tables)"; fi
  # A defined entry point (type T/S/D etc.); an undefined reference or a string is not translated code.
  if printf '%s\n' "$symbols" | grep -E ' [TtSsDd] _?dcp_register_(eboot|libc|fios2)$' >/dev/null; then
    report "$file (defines dcp_register_*)"
  fi
done < <(find "$root" -type f -print0)

if [[ $found -ne 0 ]]; then
  echo "FAIL: $target holds code translated from the game; it must not be distributed" >&2
  exit 1
fi
echo "ok: no translated game code in $target ($checked Mach-O files checked)"
