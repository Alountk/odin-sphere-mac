#!/usr/bin/env bash
# Builds the libraries that tools/build-macos.sh links against as Mach-O x86_64 STATIC libraries into the
# project-local prefix deps-x86_64/ (no system installs): Homebrew ships arm64-only dylibs, which ld64 ignores
# when linking x86_64, and the legacy Intel Homebrew cannot be repaired without sudo. The counterpart of
# packaging/linux/ci-deps.sh (which pins the same dependency families for the Ubuntu AppImage), but nothing is
# installed system-wide and the sources stay in build/deps-src/. Run once; per-dep stamps in build/deps-stamps/
# make re-runs skip what is already installed. Every CMake dependency is configured for x86_64, deployment
# target 11.0 and static libraries only; long build output goes to build/deps-src/<name>.log (the tail is
# printed only on failure).
#
#   tools/deps-macos-x86_64.sh
#
# Deliberately NOT built here: glslang (build-time shader compiler: the arm64 Homebrew binary runs natively and
# nothing links it), robin-map (header-only; the Homebrew headers are arch-neutral), zlib (the universal
# MacOSX SDK libz.tbd is linked), MoltenVK (runtime ICD, deferred to the renderer-decision stage) and boost
# (only the header-only Boost::headers target is used: the arch-neutral headers in /opt/homebrew/include/boost
# are reused). Vulkan-Loader's APPLE_STATIC_LOADER option upstream "builds but does not install" the static
# loader and skips vulkan.pc, so this script installs both by hand.
set -euo pipefail

root=$(cd -- "$(dirname -- "$0")/.." && pwd)
prefix=$root/deps-x86_64
src=$root/build/deps-src
stamps=$root/build/deps-stamps
jobs=$(sysctl -n hw.ncpu)
export MACOSX_DEPLOYMENT_TARGET=11.0

die() { echo "ERROR: $*" >&2; exit 1; }
step() { printf '\n==> %s\n' "$*"; }

[[ $(uname -s) == Darwin ]] || die 'this script builds on macOS'
for tool in git cmake ninja pkg-config clang lipo; do
    command -v "$tool" >/dev/null || die "missing $tool"
done
mkdir -p "$src" "$stamps" "$prefix"

# run <command...>: append the output to $log (set per dependency); print the log tail and fail on error.
log=$src/deps.log
run() {
    echo "\$ $*" >>"$log"
    if ! "$@" >>"$log" 2>&1; then
        printf -- '--- last lines of %s ---\n' "${log#"$root"/}" >&2
        tail -n 40 "$log" >&2
        die "command failed: $* (full log: ${log#"$root"/})"
    fi
}

# clone <dir> <url> <tag>: verify the tag exists before fetching; reuse an existing checkout only when HEAD
# is the commit the tag points at (a commit can carry several tags).
clone() {
    local dir=$1 url=$2 tag=$3 tagged
    if [[ -d $dir/.git ]]; then
        tagged=$(git -C "$dir" rev-parse -q --verify "refs/tags/$tag^{commit}" 2>/dev/null || true)
        [[ -n $tagged && $(git -C "$dir" rev-parse HEAD) == "$tagged" ]] ||
            die "${dir#"$root"/} is not at tag '$tag' (tags at HEAD: $(git -C "$dir" tag --points-at HEAD | paste -sd' ' -)) - remove that folder and re-run"
        return
    fi
    git ls-remote --tags --exit-code "$url" "refs/tags/$tag" >/dev/null 2>&1 ||
        die "tag '$tag' does not exist in $url (check candidates with: git ls-remote --tags $url '*${tag#v}*')"
    git clone --quiet --depth 1 --branch "$tag" -c advice.detachedHead=false "$url" "$dir" ||
        die "git clone of $url at $tag failed"
}

# cmake_install <source-dir> <extra cmake options...>: configure + install a static Release build into $prefix.
cmake_install() {
    local dir=$1
    shift
    run cmake -S "$dir" -B "$dir/build-x86_64" -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
        -DCMAKE_INSTALL_PREFIX="$prefix" -DCMAKE_PREFIX_PATH="$prefix" \
        -DBUILD_SHARED_LIBS=OFF "$@"
    run ninja -C "$dir/build-x86_64" install
}

# require <path...>: every file must exist after the install.
require() {
    local f
    for f in "$@"; do
        [[ -e $f ]] || die "expected ${f#"$root"/} after the install - see ${log#"$root"/}"
    done
}

# require_pc <file...>: a pkg-config file must exist in the prefix (the module name alone could resolve to a
# Homebrew .pc behind our back).
require_pc() {
    local f
    for f in "$@"; do
        require "$prefix/lib/pkgconfig/$f"
    done
}

# require_x86_64 <file...>: every Mach-O library must carry the x86_64 architecture.
require_x86_64() {
    local f archs
    for f in "$@"; do
        archs=$(lipo -archs "$f" 2>/dev/null) || die "$f is not a Mach-O library - see ${log#"$root"/}"
        [[ $archs == *x86_64* ]] || die "$f is [$archs], expected x86_64"
    done
}

# gen_pc <file> <name> <version> <description> <libs>: write a minimal pkg-config file for the few upstreams
# that do not install one (Zycore, Zydis, and Vulkan-Loader for APPLE_STATIC_LOADER).
gen_pc() {
    printf 'prefix=%s\nexec_prefix=${prefix}\nlibdir=${exec_prefix}/lib\nincludedir=${prefix}/include\n\nName: %s\nDescription: %s\nVersion: %s\nLibs: -L${libdir} %s\nCflags: -I${includedir}\n' \
        "$prefix" "$2" "$4" "$3" "$5" >"$1"
}

# zycore_target_bridge: zydis 4.1.1 links the bare "Zycore" CMake target (only a target in the in-tree
# submodule build), while the installed zycore v1.5.2 export provides Zycore::Zycore only. Export the bridge
# target name from the prefix (MSYS2/Homebrew patch zydis for the same gap) so ZYAN_SYSTEM_ZYCORE=ON works.
zycore_target_bridge() {
    require "$prefix/lib/cmake/zycore/zycore-config.cmake"
    cat >"$prefix/lib/cmake/zycore/ZycoreConfig.cmake" <<'EOF'
# Generated by tools/deps-macos-x86_64.sh: bridge from the bare "Zycore" target name zydis links to the
# Zycore::Zycore target of the installed zycore export.
include("${CMAKE_CURRENT_LIST_DIR}/zycore-config.cmake")
if (NOT TARGET Zycore)
    add_library(Zycore INTERFACE IMPORTED)
    set_target_properties(Zycore PROPERTIES INTERFACE_LINK_LIBRARIES "Zycore::Zycore")
endif()
EOF
}

# dep <name> <tag> <build function...>: skip when the completion stamp is there, else build and stamp.
dep() {
    local name=$1 tag=$2
    shift 2
    if [[ -f $stamps/$name-$tag.done && -d $prefix ]]; then
        step "$name $tag: already installed (stamp), skipping"
        return
    fi
    step "$name $tag"
    log=$src/$name.log
    : >"$log"
    "$@"
    touch "$stamps/$name-$tag.done"
}

build_libpng() {
    clone "$src/libpng" https://github.com/pnggroup/libpng.git v1.6.58
    cmake_install "$src/libpng" -DPNG_SHARED=OFF -DPNG_STATIC=ON -DPNG_TESTS=OFF -DPNG_TOOLS=OFF -DPNG_FRAMEWORK=OFF
    require "$prefix/lib/libpng16.a"
    require_pc libpng.pc libpng16.pc
    require_x86_64 "$prefix/lib/libpng16.a"
}

build_freetype() {
    clone "$src/freetype" https://github.com/freetype/freetype.git VER-2-14-3
    cmake_install "$src/freetype" \
        -DFT_DISABLE_ZLIB=TRUE -DFT_DISABLE_BZIP2=TRUE -DFT_DISABLE_HARFBUZZ=TRUE -DFT_DISABLE_BROTLI=TRUE
    require "$prefix/lib/libfreetype.a"
    require_pc freetype2.pc
    require_x86_64 "$prefix/lib/libfreetype.a"
}

build_openssl() {
    clone "$src/openssl" https://github.com/openssl/openssl.git openssl-3.6.3
    run cmake -E chdir "$src/openssl" ./Configure darwin64-x86_64-cc no-shared \
        --prefix="$prefix" --openssldir="$prefix/ssl"
    run make -C "$src/openssl" -j"$jobs"
    run make -C "$src/openssl" install_sw
    require "$prefix/lib/libcrypto.a" "$prefix/lib/libssl.a"
    require_pc openssl.pc libcrypto.pc libssl.pc
    require_x86_64 "$prefix/lib/libcrypto.a" "$prefix/lib/libssl.a"
}

build_xxhash() {
    clone "$src/xxhash" https://github.com/Cyan4973/xxHash.git v0.8.3
    cmake_install "$src/xxhash/cmake_unofficial" -DXXHASH_BUILD_XXHSUM=OFF
    require "$prefix/lib/libxxhash.a"
    require_pc libxxhash.pc
    require_x86_64 "$prefix/lib/libxxhash.a"
}

build_fmt() {
    clone "$src/fmt" https://github.com/fmtlib/fmt.git 12.2.1
    cmake_install "$src/fmt" -DFMT_TEST=OFF -DFMT_DOC=OFF
    require "$prefix/lib/libfmt.a"
    require_pc fmt.pc
    require_x86_64 "$prefix/lib/libfmt.a"
}

build_zycore() {
    clone "$src/zycore" https://github.com/zyantific/zycore-c.git v1.5.2
    cmake_install "$src/zycore" -DZYCORE_BUILD_SHARED_LIB=OFF
    require "$prefix/lib/libZycore.a" "$prefix/lib/cmake/zycore/zycore-config.cmake"
    # upstream installs no pkg-config file
    gen_pc "$prefix/lib/pkgconfig/zycore.pc" Zycore 1.5.2 "Zycore (generated: upstream installs no .pc)" -lZycore
    require_pc zycore.pc
    require_x86_64 "$prefix/lib/libZycore.a"
}

build_zydis() {
    clone "$src/zydis" https://github.com/zyantific/zydis.git v4.1.1
    cmake_install "$src/zydis" -DZYAN_SYSTEM_ZYCORE=ON -DZYDIS_BUILD_SHARED_LIB=OFF \
        -DZYDIS_BUILD_TOOLS=OFF -DZYDIS_BUILD_EXAMPLES=OFF -DZYDIS_BUILD_DOXYGEN=OFF
    require "$prefix/lib/libZydis.a" "$prefix/lib/cmake/zydis/zydis-config.cmake"
    # upstream installs no pkg-config file
    gen_pc "$prefix/lib/pkgconfig/zydis.pc" Zydis 4.1.1 "Zydis (generated: upstream installs no .pc)" -lZydis
    require_pc zydis.pc
    require_x86_64 "$prefix/lib/libZydis.a"
}

build_vulkan_headers() {
    clone "$src/vulkan-headers" https://github.com/KhronosGroup/Vulkan-Headers.git vulkan-sdk-1.4.363.0
    cmake_install "$src/vulkan-headers" -DVULKAN_HEADERS_ENABLE_TESTS=OFF -DVULKAN_HEADERS_ENABLE_MODULE=OFF
    require "$prefix/include/vulkan/vulkan_core.h" "$prefix/share/cmake/VulkanHeaders/VulkanHeadersConfig.cmake"
}

build_vulkan_loader() {
    clone "$src/vulkan-loader" https://github.com/KhronosGroup/Vulkan-Loader.git v1.4.363
    cmake_install "$src/vulkan-loader" -DAPPLE_STATIC_LOADER=ON -DBUILD_TESTS=OFF
    # APPLE_STATIC_LOADER upstream: "it will be built but not installed, and vulkan.pc and VulkanLoaderConfig
    # .cmake won't be generated" - install the archive and a vulkan.pc by hand.
    run cmake -E make_directory "$prefix/lib/pkgconfig"
    run cmake -E copy_if_different "$src/vulkan-loader/build-x86_64/loader/libvulkan.a" "$prefix/lib/libvulkan.a"
    gen_pc "$prefix/lib/pkgconfig/vulkan.pc" Vulkan-Loader 1.4.363 \
        "Vulkan loader (generated: upstream skips vulkan.pc for APPLE_STATIC_LOADER)" -lvulkan
    require "$prefix/lib/libvulkan.a"
    require_pc vulkan.pc
    require_x86_64 "$prefix/lib/libvulkan.a"
}

build_sdl3() {
    clone "$src/sdl3" https://github.com/libsdl-org/SDL.git release-3.4.20
    cmake_install "$src/sdl3" -DSDL_SHARED=OFF -DSDL_STATIC=ON \
        -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_TEST_LIBRARY=OFF
    require "$prefix/lib/libSDL3.a" "$prefix/lib/cmake/SDL3/SDL3Config.cmake"
    require_pc sdl3.pc
    require_x86_64 "$prefix/lib/libSDL3.a"
}

step "Building the x86_64 dependency set into ${prefix#"$root"/} ($jobs jobs, deployment target 11.0)"
# libpng before freetype (freetype resolves PNG from the prefix), zycore before zydis, headers before the loader.
dep libpng         v1.6.58               build_libpng
dep freetype       VER-2-14-3            build_freetype
dep openssl        openssl-3.6.3         build_openssl
dep xxhash         v0.8.3                build_xxhash
dep fmt            12.2.1                build_fmt
dep zycore         v1.5.2                build_zycore
step 'Zycore target-name bridge (zydis 4.1.1 links bare "Zycore")'
zycore_target_bridge
dep zydis          v4.1.1                build_zydis
dep vulkan-headers vulkan-sdk-1.4.363.0  build_vulkan_headers
dep vulkan-loader  v1.4.363              build_vulkan_loader
dep sdl3           release-3.4.20        build_sdl3

step 'Installed libraries (all Mach-O x86_64, static)'
for spec in \
    'libpng v1.6.58 libpng16.a libpng16' \
    'freetype VER-2-14-3 libfreetype.a freetype2' \
    'openssl openssl-3.6.3 libcrypto.a+libssl.a openssl' \
    'xxhash v0.8.3 libxxhash.a libxxhash' \
    'fmt 12.2.1 libfmt.a fmt' \
    'zycore v1.5.2 libZycore.a zycore' \
    'zydis v4.1.1 libZydis.a zydis' \
    'vulkan-headers vulkan-sdk-1.4.363.0 headers-only -' \
    'vulkan-loader v1.4.363 libvulkan.a vulkan' \
    'sdl3 release-3.4.20 libSDL3.a sdl3'; do
    set -- $spec
    modver=-
    [[ $4 == - ]] || modver=$(PKG_CONFIG_PATH=$prefix/lib/pkgconfig pkg-config --modversion "$4" 2>/dev/null || echo '?')
    printf '  %-15s %-20s %-28s pkg-config %s\n' "$1" "$2" "$3" "$modver"
done

step 'Deliberately skipped'
cat <<'EOF'
  boost 1.92.0   only Boost::headers is linked: reuse the arch-neutral headers at /opt/homebrew/include/boost
  glslang        build-time shader compiler: the arm64 Homebrew binary runs natively, nothing links it
  robin-map      header-only: the Homebrew headers are arch-neutral
  zlib           linked from the universal MacOSX SDK libz.tbd
  molten-vk      runtime Vulkan ICD, deferred to the renderer-decision stage
EOF

printf '\nReady: %s\nNext: rm -rf build/cmake/macos-x86_64 (stale find_package cache) and run tools/build-macos.sh.\n' \
    "${prefix#"$root"/}"
