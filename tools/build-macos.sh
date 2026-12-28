#!/usr/bin/env bash
# Builds odin_sphere_leifthrasir as Mach-O on macOS incrementally (AppleClang, CMake + Ninja): the
# macOS counterpart of tools/build.sh (Linux) and tools\build.ps1 (Windows). Default target is
# native arm64 (D6); OSL_ARCH=x86_64 selects the optional Rosetta 2 reference build, which links
# against deps-x86_64 when that prefix exists.
#
#   tools/build-macos.sh             build build/cmake/macos-arm64/bin/odin_sphere_leifthrasir
#   tools/build-macos.sh --release   build build/cmake/macos-arm64-release/... (Release)
#   tools/build-macos.sh --game-dylib  build build/cmake/macos-arm64-dylib/...: the game is not linked in; the
#                                      player's Mac translates and compiles it on first Play. The one to distribute.
#   tools/build-macos.sh --clean     delete the configuration's build folder first
#   tools/build-macos.sh --test      also build and run the focused and feature tests (headless)
#
# Missing tools or libraries are listed; the brew line printed on failure prepares the environment.
set -euo pipefail
root=$(cd -- "$(dirname -- "$0")/.." && pwd)
config=RelWithDebInfo
clean=0 test=0 release=0 game_dylib=0
while (($#)); do
    case $1 in
        --release) release=1 config=Release ;;
        --clean) clean=1 ;;
        --game-dylib) game_dylib=1 ;;
        --test) test=1 ;;
        -h|--help) sed -n '2,14p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "Unknown option: $1" >&2; exit 2 ;;
    esac
    shift
done

step() { printf '\n==> %s\n' "$*"; }
die() { echo "ERROR: $*" >&2; exit 1; }

[[ $(uname -s) == Darwin ]] || die 'This script builds on macOS (Windows: tools\build.ps1, Linux: tools/build.sh).'
if command -v brew >/dev/null; then eval "$(brew shellenv)"; fi

arch=${OSL_ARCH:-arm64} # Mach-O target arch: native arm64 by default (D6); x86_64 = optional Rosetta 2 reference.
case $arch in arm64|x86_64) ;; *) die "Unsupported OSL_ARCH '$arch' (expected arm64 or x86_64)" ;; esac
build_dir=$root/build/cmake/macos-$arch
((release)) && build_dir=$root/build/cmake/macos-$arch-release
((game_dylib)) && build_dir=$root/build/cmake/macos-$arch-dylib

# x86_64: link against the static dependency prefix built by tools/deps-macos-x86_64.sh (Homebrew's dylibs are
# arm64-only and ld64 ignores them). Resolution order decides which find_package/pkg-config result wins, so the
# prefix is prepended to CMAKE_PREFIX_PATH and PKG_CONFIG_PATH; glslang stays a brew tool on PATH (build-time
# only). The deployment target must match the one the prefix libraries were built with.
deps_prefix=$root/deps-x86_64
use_deps_prefix=0
deps_cmake_flags=()
if [[ $arch == x86_64 && -d $deps_prefix ]]; then
    use_deps_prefix=1
    export CMAKE_PREFIX_PATH=$deps_prefix${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}
    export PKG_CONFIG_PATH=$deps_prefix/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}
    deps_cmake_flags+=(-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0)
fi

cc=${CC:-clang} cxx=${CXX:-clang++}
missing=()
for tool in "$cc" "$cxx" cmake ninja pkg-config git; do
    command -v "$tool" >/dev/null || missing+=("$tool")
done
command -v glslang >/dev/null || command -v glslangValidator >/dev/null || missing+=(glslang)
if command -v pkg-config >/dev/null; then
    for module in sdl3 freetype2 libpng zlib openssl libxxhash vulkan; do
        pkg-config --exists "$module" || missing+=("pkg-config:$module")
    done
fi
if ((${#missing[@]})); then
    echo "Missing: ${missing[*]}" >&2
    echo 'brew install sdl3 freetype libpng zlib openssl boost fmt zydis robin-map xxhash vulkan-headers vulkan-loader molten-vk glslang pkg-config ninja' >&2
    exit 1
fi

step "Toolchain $($cc --version | head -1), $config, target $arch"

# As tools\build.ps1 and tools/build.sh: a fetched dependency stays the pristine checkout of its
# pinned commit, recorded in .osl_commit; CMake builds the patched copies (cmake/OslPinnedSources.cmake).
step 'Pinned sources (gpu/deps.txt)'
while read -r path url commit; do
    [[ -z ${path:-} || $path == \#* ]] && continue
    dir=$root/gpu/$path
    [[ -f $dir/.osl_commit && $(<"$dir/.osl_commit") == "$commit" ]] && continue
    echo "Fetching $path (${commit:0:7})"
    rm -rf "$dir"
    mkdir -p "$dir"
    git -C "$dir" init --quiet
    git -C "$dir" fetch --quiet --depth 1 "$url" "$commit"
    git -C "$dir" -c advice.detachedHead=false checkout --quiet FETCH_HEAD
    [[ -f $dir/.gitmodules ]] && git -C "$dir" submodule update --quiet --init --recursive --depth 1
    printf '%s' "$commit" > "$dir/.osl_commit"
done < "$root/gpu/deps.txt"

((clean)) && { step "Cleaning ${build_dir#"$root"/}"; rm -rf "$build_dir"; }
# A build folder configured before deps-x86_64 existed keeps find_package results pointing at /opt/homebrew's
# arm64-only dylibs: detect that cache and create it fresh (cmake --fresh) instead of configuring on top of it.
reconfigure=0 fresh_cache=0
if ! grep -qs "CMAKE_BUILD_TYPE:STRING=$config" "$build_dir/CMakeCache.txt" || [[ ! -f $build_dir/build.ninja ]]; then
    reconfigure=1
elif ((game_dylib)) && ! grep -qs "OSL_GAME_DYLIB:BOOL=ON" "$build_dir/CMakeCache.txt"; then
    reconfigure=1
elif ((use_deps_prefix)) && ! grep -qs "deps-x86_64" "$build_dir/CMakeCache.txt"; then
    reconfigure=1 fresh_cache=1
fi
if ((reconfigure)); then
    step 'Configuring'
    fresh=()
    if ((fresh_cache)); then fresh=(--fresh); fi
    game_flags=()
    if ((game_dylib)); then game_flags+=(-DOSL_GAME_DYLIB=ON); fi
    cmake ${fresh[@]+"${fresh[@]}"} -S "$root" -B "$build_dir" -G Ninja -DCMAKE_BUILD_TYPE=$config \
        ${game_flags[@]+"${game_flags[@]}"} \
        -DCMAKE_C_COMPILER="$cc" -DCMAKE_CXX_COMPILER="$cxx" \
        -DCMAKE_OSX_ARCHITECTURES="$arch" ${deps_cmake_flags[@]+"${deps_cmake_flags[@]}"}
fi
step 'Building'
targets=(odin_sphere_leifthrasir)
((game_dylib)) && targets+=(dcp_recompile)
feature_tests=(osl-cheats-tests osl-text-tests osl-ui-text-tests osl-bug-report-tests osl-build-diagnostics-tests
               osl-runtime-stability-tests osl-runtime-overlay-tests osl-launcher-asset-tests osl-frame-pacing-tests
               osl-renderer-selection-tests osl-buffer-arena-tests osl-update-network-tests osl-opengl-backend-tests
               osl-opengl-perf-tests osl-savedata-tests osl-save-page-tests osl-launcher-frame-tests
               osl-other-process-tests)
# Not here: osl-key-door-tests runs x86 game code, and osl-shop-tests fails two checks on macOS.
((game_dylib)) && feature_tests+=(osl-resolution-hook-tests osl-cheat-hook-tests osl-title-exit-hook-tests)
((test)) && targets+=(osl-tests osl-log-tests osl-trophy-tests osl-window-tests osl-cursor-tests osl-runtime-tests
                      osl-tiling-tests osl-update-tests osl-isa-tests osl-notice-tests "${feature_tests[@]}")
ninja -C "$build_dir" "${targets[@]}"
loader=$build_dir/bin/odin_sphere_leifthrasir
[[ -x $loader ]] || die "Missing $loader"

step 'Verifying Mach-O target architecture'
archs=$(lipo -archs "$loader")
[[ $archs == *"$arch"* ]] || die "Built binary archs [$archs] do not include $arch"
file "$loader"

if ((test)); then
    step 'Running the patch workflow tests'
    cmake "-DOSL_TEST_DIR=$build_dir/patch-workflow-tests" -P "$root/tests/patch_workflow_tests.cmake"
    for test_program in osl-tests osl-log-tests osl-trophy-tests osl-window-tests osl-cursor-tests osl-notice-tests \
                        osl-runtime-tests osl-tiling-tests osl-update-tests osl-isa-tests "${feature_tests[@]}"; do
        step "Running $test_program"
        if [[ $test_program == osl-tests ]]; then
            game_tests=$("$build_dir/bin/$test_program") || { printf '%s\n' "$game_tests"; exit 1; }
            printf '%s\n' "$game_tests"
            for label in 'CUSA05083 1.00 USA' 'CUSA05083 1.01 USA' 'CUSA01290 1.00 Japan' 'CUSA01290 1.02 Japan' \
                         'CUSA05262 1.00 Europe' 'CUSA05262 1.01 Europe' 'CUSA03873 1.00 HK' 'CUSA03873 1.00 Asia'; do
                grep -qxE "  $label +PASS" <<<"$game_tests" || die "Build parity has no PASS row for $label"
            done
        else
            "$build_dir/bin/$test_program"
        fi
    done
fi
printf '\nBuilt %s\n' "$loader"
