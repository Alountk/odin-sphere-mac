# Static recompiler for the Odin Sphere Leifthrasir eboot (host tool, runs on the user's
# machine against their own dump). Vendored from opencrown-mac linux-port/recomp/ (MIT,
# opencrown-mac/docs/NOTICE.md:13) with a repo-local SELF/ELF reader (tools/elf_reader.*).
#
# Dual-mode (T10.c): standalone (this file is the top-level CMakeLists: the tools and the tests
# build, Zydis is fetched) or as a subdirectory of the main odin_sphere_leifthrasir build (only
# the dcp_rt runtime of recompiled code is built and linked into the launcher).
cmake_minimum_required(VERSION 3.22)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  set(RECOMP_STANDALONE ON)
else()
  set(RECOMP_STANDALONE OFF)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(RECOMP_STANDALONE)
  project(odin_sphere_recomp C CXX)

  if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
  endif()
  add_compile_options(-Wall -Wextra)
  if(APPLE)
    add_compile_definitions(_XOPEN_SOURCE=700 _DARWIN_C_SOURCE)
  endif()
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
  set(THREADS_PREFER_PTHREAD_FLAG ON)
  find_package(Threads REQUIRED)
  enable_testing()

  include(FetchContent)
  set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
  FetchContent_Declare(zydis
    GIT_REPOSITORY https://github.com/zyantific/zydis.git
    GIT_TAG v4.1.0
    GIT_SHALLOW TRUE)
  set(ZYDIS_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(ZYDIS_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
  set(ZYDIS_BUILD_DOXYGEN OFF CACHE BOOL "" FORCE)
  set(ZYDIS_BUILD_TESTS OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(zydis)
endif()

# Runtime of recompiled code (guest-address dispatch). Plain C++, arm64 included. Built in both
# modes: the main build links it into the launcher (src/recomp_host.cpp).
add_library(dcp_rt STATIC runtime/dcp_dispatch.cpp runtime/dcp_guest.cpp runtime/dcp_foreign.cpp)
target_include_directories(dcp_rt PUBLIC runtime)

# The translator as a helper of the app (the player's Mac translates their own game on first run,
# on-device-build.md T1). Built from the same sources as the standalone tool, against the Zydis the
# main build already finds; the packaging script copies it into the bundle.
option(OSL_BUILD_RECOMP_TOOL "Build dcp_recompile as part of the main build" ON)
if(NOT RECOMP_STANDALONE AND OSL_BUILD_RECOMP_TOOL)
  find_package(Zydis REQUIRED)  # the imported target of gpu/ is not visible from this directory
  add_executable(dcp_recompile tools/dcp_recompile.cpp tools/module.cpp tools/emit.cpp tools/elf_reader.cpp
                 src/decoder.cpp src/cfg.cpp src/lift.cpp)
  target_include_directories(dcp_recompile PRIVATE src tools)
  target_link_libraries(dcp_recompile PRIVATE Zydis::Zydis)
  if(APPLE)
    target_compile_definitions(dcp_recompile PRIVATE _XOPEN_SOURCE=700 _DARWIN_C_SOURCE)
  endif()
  # Same reason as oslgpu (gpu/CMakeLists.txt): Homebrew's Zydis names Zycore without a directory.
  get_target_property(DCP_ZYDIS_LIB Zydis::Zydis IMPORTED_LOCATION_RELEASE)
  if(NOT DCP_ZYDIS_LIB)
    get_target_property(DCP_ZYDIS_LIB Zydis::Zydis IMPORTED_LOCATION)
  endif()
  if(DCP_ZYDIS_LIB)
    get_filename_component(DCP_ZYDIS_DIR "${DCP_ZYDIS_LIB}" DIRECTORY)
    target_link_directories(dcp_recompile PRIVATE "${DCP_ZYDIS_DIR}")
  endif()
endif()

if(RECOMP_STANDALONE)
  # Lifter: x86-64 decode -> CFG -> C++ (arch-independent; it only decodes x86-64 bytes).
  add_library(dcp_recomp STATIC src/decoder.cpp src/cfg.cpp src/lift.cpp)
  target_include_directories(dcp_recomp PUBLIC src)
  target_link_libraries(dcp_recomp PUBLIC Zydis)

  # Module loading: SELF/ELF -> base-0 image + function list (shared by dcp_scan/dcp_recompile).
  add_library(dcp_recomp_module STATIC tools/module.cpp tools/emit.cpp tools/elf_reader.cpp)
  target_include_directories(dcp_recomp_module PUBLIC tools)
  target_link_libraries(dcp_recomp_module PUBLIC dcp_recomp)

  add_executable(test_recomp tests/test_recomp.cpp)
  target_link_libraries(test_recomp PRIVATE dcp_recomp)
  add_test(NAME recomp COMMAND test_recomp)

  # Differential lifter test needs an x86-64 host (native or Rosetta 2): configure a separate
  # -DCMAKE_OSX_ARCHITECTURES=x86_64 build for it; the arm64 build skips it.
  if(CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64" OR (NOT APPLE AND CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64"))
    add_executable(test_lift_diff tests/test_lift_diff.cpp)
    target_include_directories(test_lift_diff PRIVATE runtime)
    target_link_libraries(test_lift_diff PRIVATE dcp_recomp ${CMAKE_DL_LIBS})
    target_compile_definitions(test_lift_diff PRIVATE
      DCP_TEST_CXX="${CMAKE_CXX_COMPILER}"
      DCP_TEST_RT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/runtime"
      DCP_TEST_ARCH="$<IF:$<BOOL:${APPLE}>,-arch x86_64 -isysroot ${CMAKE_OSX_SYSROOT},>")
    add_test(NAME lift_diff COMMAND test_lift_diff)
  endif()

  add_executable(test_atomic tests/test_atomic.cpp)
  target_include_directories(test_atomic PRIVATE runtime)
  target_link_libraries(test_atomic PRIVATE Threads::Threads)
  if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64" OR CMAKE_OSX_ARCHITECTURES STREQUAL "x86_64")
    target_compile_options(test_atomic PRIVATE -mcx16)
  endif()
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(test_atomic PRIVATE atomic)
  endif()
  add_test(NAME atomic COMMAND test_atomic)

  add_executable(test_abi tests/test_abi.cpp)
  target_include_directories(test_abi PRIVATE runtime)
  add_test(NAME abi COMMAND test_abi)

  add_executable(test_guest tests/test_guest.cpp)
  target_link_libraries(test_guest PRIVATE dcp_rt)
  add_test(NAME guest COMMAND test_guest)

  add_executable(test_dispatch tests/test_dispatch.cpp)
  target_link_libraries(test_dispatch PRIVATE dcp_rt)
  add_test(NAME dispatch COMMAND test_dispatch)

  # Generic foreign call (T10.c): SysV marshalling out of the guest Ctx into the host service.
  add_executable(test_foreign tests/test_foreign.cpp)
  target_link_libraries(test_foreign PRIVATE dcp_rt)
  target_include_directories(test_foreign PRIVATE runtime)
  add_test(NAME foreign COMMAND test_foreign)

  # End to end: lift hand-assembled functions, compile them with the dispatch runtime, run them.
  set(DCP_E2E_ARCH "")
  if(APPLE)
    if(CMAKE_OSX_ARCHITECTURES)
      set(DCP_E2E_ARCH "-arch ${CMAKE_OSX_ARCHITECTURES}")
    endif()
    string(APPEND DCP_E2E_ARCH " -isysroot ${CMAKE_OSX_SYSROOT}")
  endif()
  add_executable(test_dispatch_e2e tests/test_dispatch_e2e.cpp)
  target_include_directories(test_dispatch_e2e PRIVATE runtime)
  target_link_libraries(test_dispatch_e2e PRIVATE dcp_recomp ${CMAKE_DL_LIBS})
  target_compile_definitions(test_dispatch_e2e PRIVATE
    DCP_TEST_CXX="${CMAKE_CXX_COMPILER}"
    DCP_TEST_RT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/runtime"
    DCP_TEST_ARCH="${DCP_E2E_ARCH}")
  add_test(NAME dispatch_e2e COMMAND test_dispatch_e2e)

  add_executable(test_module tests/test_module.cpp)
  target_link_libraries(test_module PRIVATE dcp_recomp_module ${CMAKE_DL_LIBS})
  target_include_directories(test_module PRIVATE runtime)
  target_compile_definitions(test_module PRIVATE
    DCP_TEST_CXX="${CMAKE_CXX_COMPILER}"
    DCP_TEST_RT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/runtime"
    DCP_TEST_ARCH="${DCP_E2E_ARCH}")
  add_test(NAME module COMMAND test_module)

  add_executable(dcp_recompile tools/dcp_recompile.cpp)
  target_link_libraries(dcp_recompile PRIVATE dcp_recomp_module)
  add_executable(dcp_scan tools/dcp_scan.cpp)
  target_link_libraries(dcp_scan PRIVATE dcp_recomp_module)
endif()
