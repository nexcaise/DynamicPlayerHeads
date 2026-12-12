cmake_minimum_required(VERSION 3.22)

# Dynamic Player Heads - Android (arm64-v8a) native mod built on the Minsa SDK.
#
#   export ANDROID_NDK_HOME=/path/to/ndk            # r27 or newer
#   cmake --preset android-release
#   cmake --build --preset android-release           # -> build/android-release/DynamicPlayerHeads-Android-1.26.70.{mcmod,levipack}
#
# The Windows (LeviLamina) build and the platform-independent tests stay in xmake.lua.

project(DynamicPlayerHeads VERSION 0.1.1 LANGUAGES CXX)

if(NOT ANDROID)
    message(FATAL_ERROR
        "This CMake project builds the Android target only. Configure it with the NDK toolchain, e.g.\n"
        "  cmake --preset android-release\n"
        "(set ANDROID_NDK_HOME first). Windows and the tests are built with xmake.")
endif()

if(NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "Only arm64-v8a is supported (ANDROID_ABI=${ANDROID_ABI}).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# --- Minsa SDK ------------------------------------------------------------------------------------
# Headers + libminsa.so + libfmod.so. Defaults to the copy in third_party/minsa.
set(MINSA_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/minsa" CACHE PATH "Minsa SDK root (contains include/ and lib/)")
option(DPH_BUNDLE_MINSA "Also package libminsa.so/libfmod.so next to the mod library" OFF)

if(NOT EXISTS "${MINSA_ROOT}/lib/cmake/Minsa/MinsaConfig.cmake")
    message(FATAL_ERROR "Minsa SDK not found at ${MINSA_ROOT}. Extract minsa-android-arm64-v8a.tar.gz there or pass -DMINSA_ROOT=<dir>.")
endif()

# MinsaTargets-release.cmake lists the bundled FMOD runtime as a dependent library of minsa::minsa.
if(NOT TARGET minsa_fmod)
    add_library(minsa_fmod SHARED IMPORTED)
    set_target_properties(minsa_fmod PROPERTIES
        IMPORTED_LOCATION "${MINSA_ROOT}/lib/libfmod.so"
        IMPORTED_SONAME "libfmod.so")
endif()

# The NDK toolchain sets CMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY, which would re-root the search under the
# NDK sysroot and never see third_party/minsa; NO_CMAKE_FIND_ROOT_PATH opts out for this lookup.
if(POLICY CMP0144)
    cmake_policy(SET CMP0144 NEW) # MINSA_ROOT is our own variable, not find_package's <PKG>_ROOT hint
endif()
set(Minsa_DIR "${MINSA_ROOT}/lib/cmake/Minsa" CACHE PATH "" FORCE)
find_package(Minsa CONFIG REQUIRED PATHS "${MINSA_ROOT}/lib/cmake/Minsa"
             NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)

# The SDK only ships a Release import; use it for every configuration.
set_target_properties(minsa::minsa PROPERTIES
    MAP_IMPORTED_CONFIG_DEBUG          RELEASE
    MAP_IMPORTED_CONFIG_MINSIZEREL     RELEASE
    MAP_IMPORTED_CONFIG_RELWITHDEBINFO RELEASE)

# --- Mod library ------------------------------------------------------------------------------------
add_library(dynamic_player_heads SHARED
    src-android/dph/android/AndroidMod.cpp
    src-android/dph/android/GameApi.cpp
    src-android/dph/android/GameMemory.cpp
    src-android/dph/android/OverlayRenderer.cpp)

# Produces libdynamic_player_heads.so (the manifest's "entry").
set_target_properties(dynamic_player_heads PROPERTIES OUTPUT_NAME dynamic_player_heads)

target_include_directories(dynamic_player_heads PRIVATE src src-android)
target_link_libraries(dynamic_player_heads PRIVATE minsa::minsa log EGL GLESv3)

target_compile_options(dynamic_player_heads PRIVATE
    -fno-rtti
    -ffunction-sections -fdata-sections
    -Wall -Wextra)

# Same libc++ instance as libminecraftpe.so (ANDROID_STL=c++_shared is set by the preset).
target_link_options(dynamic_player_heads PRIVATE
    -Wl,--gc-sections
    -Wl,--icf=safe
    -Wl,--hash-style=gnu
    -Wl,-z,max-page-size=16384           # 16 KiB page-size devices
    -Wl,--no-undefined)                  # a missing import must fail the build, not dlopen on the device

# RUNPATH=$ORIGIN lets a bundled libminsa.so be found next to the mod (DPH_BUNDLE_MINSA). Only $ORIGIN
# goes into the library: no absolute build paths.
set_target_properties(dynamic_player_heads PROPERTIES
    BUILD_WITH_INSTALL_RPATH ON
    INSTALL_RPATH "$ORIGIN")

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    target_link_options(dynamic_player_heads PRIVATE -Wl,--strip-all)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT dph_ipo OUTPUT dph_ipo_log LANGUAGES CXX)
    if(dph_ipo)
        set_property(TARGET dynamic_player_heads PROPERTY INTERPROCEDURAL_OPTIMIZATION ON)
    endif()
endif()

# --- Package: .mcmod / .levipack --------------------------------------------------------------------
set(DPH_PACKAGE_BASE "DynamicPlayerHeads-Android-1.26.70")
set(DPH_PACKAGE_DIR  "${CMAKE_CURRENT_BINARY_DIR}")

add_custom_command(TARGET dynamic_player_heads POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        -DLIBRARY=$<TARGET_FILE:dynamic_player_heads>
        -DMANIFEST=${CMAKE_CURRENT_SOURCE_DIR}/manifest.android.json
        -DOUT_DIR=${DPH_PACKAGE_DIR}
        -DBASE_NAME=${DPH_PACKAGE_BASE}
        -DBUNDLE_MINSA=${DPH_BUNDLE_MINSA}
        -DMINSA_LIB_DIR=${MINSA_ROOT}/lib
        -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/PackageMod.cmake
    COMMENT "Packaging ${DPH_PACKAGE_BASE}.mcmod / .levipack"
    VERBATIM)
