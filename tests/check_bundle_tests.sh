#!/usr/bin/env bash
# tools/check-bundle-no-game-code.sh against small stand-in bundles: clean, a translated function, a defined
# dcp_register_*, a translated table, the library file and a shard file. Needs clang and the macOS tools.
set -uo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
check="$root/tools/check-bundle-no-game-code.sh"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT
checks=0; failures=0
expect() { # expect <exit status> <name> <folder>
  checks=$((checks + 1))
  "$check" "$3" >"$work/out" 2>&1; local status=$?
  if [[ $status -ne $1 ]]; then failures=$((failures + 1)); echo "FAIL $2: exit $status, wanted $1"; cat "$work/out"; fi
}
build() { # build <folder> <c source> [-dynamiclib]
  mkdir -p "$1/Contents/MacOS"
  printf '%s\n' "$2" > "$work/src.c"
  clang -arch arm64 -w ${3:+$3} -o "$1/Contents/MacOS/prog" "$work/src.c"
}
main='int main(void){return 0;}'

build "$work/clean" "$main"
expect 0 "clean bundle" "$work/clean"
expect 2 "missing path" "$work/nothing"

build "$work/fn" "static int f_eboot_7d54e0(void){return 1;} int main(void){return f_eboot_7d54e0();}"
expect 1 "translated function" "$work/fn"

build "$work/table" "static const int kFunctions_libc[2]={1,2}; int main(void){return kFunctions_libc[0]-1;}"
expect 1 "translated table" "$work/table"

build "$work/reg" "void dcp_register_fios2(void){} int main(void){return 0;}"
expect 1 "defined dcp_register" "$work/reg"

# A reference to dcp_register_* (what the dylib-mode app has) is not translated code.
build "$work/ref" "extern void dcp_register_eboot(void); int main(void){dcp_register_eboot(); return 0;}" -Wl,-undefined,dynamic_lookup
[[ -x "$work/ref/Contents/MacOS/prog" ]] || { echo "FAIL stand-in for the undefined reference was not built"; exit 1; }
expect 0 "undefined reference only" "$work/ref"

mkdir -p "$work/lib/Contents/Resources" && : > "$work/lib/Contents/Resources/libosl_game.dylib"
expect 1 "library file" "$work/lib"
mkdir -p "$work/shard" && : > "$work/shard/eboot_003.cpp"
expect 1 "shard file" "$work/shard"

echo "$checks checks, $failures failures"
[[ $failures -eq 0 ]]
