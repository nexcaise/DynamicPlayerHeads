# Build Guide

Dynamic Player Heads is built with CMake (Android) and [xmake](https://xmake.io) 2.8.5 or newer (Windows and tests). `xmake.lua` is the single source of
truth for dependency versions.

## Core tests (any host)

```sh
xmake f --tests=y
xmake build
xmake test
```

Needs a C++20 compiler; GTest is fetched by xmake.

## Android (Bedrock 1.26.70, ARM64)

Built with CMake (3.22+) and Ninja. Requires the Android NDK (r27+; 28.2.13676358 is what CI uses) and API level 26.
The Minsa SDK is vendored in `third_party/minsa`.

```sh
export ANDROID_NDK_HOME=/path/to/ndk
cmake --preset android-release
cmake --build --preset android-release   # build/android-release/DynamicPlayerHeads-Android-1.26.70.{mcmod,levipack}
```

See [../android-1.26.70.md](../android-1.26.70.md) for the CMake options (`MINSA_ROOT`, `DPH_BUNDLE_MINSA`).

## Windows (LeviLamina 26.60.14 client, x64)

Requires xmake 3.x, LLVM (`clang-cl`) and MSVC 2022 (Windows SDK).

```sh
xmake repo -u
xmake f -p windows -a x64 -m release -y
xmake
```

The `levibuildscript` modpacker writes the mod folder under `bin/`.

## Build options

| Option          | Values | Default | Description                                                |
| --------------- | ------ | ------- | ---------------------------------------------------------- |
| `--tests`       | `y`/`n` | `n`    | Build the GTest suites                                     |
| `--publish`     | `y`/`n` | `n`    | Windows: omit the git hash from the mod version            |
| `--levimc_repo` | URL    | -       | Windows: custom levimc xmake-repo                          |

## Formatting

```sh
python scripts/format_all.py          # apply
python scripts/format_all.py --check  # verify (CI)
```

Requires `clang-format` 16 or newer.
