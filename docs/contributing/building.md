# Build Guide

Dynamic Player Heads is built with [xmake](https://xmake.io) 2.8.5 or newer. `xmake.lua` is the single source of
truth for dependency versions.

## Core tests (any host)

```sh
xmake f --tests=y
xmake build
xmake test
```

Needs a C++20 compiler; GTest is fetched by xmake.

## Android (Bedrock 1.26.70, ARM64)

Requires the Android NDK (28.2.13676358 is what CI uses) and API level 26.

```sh
xmake f -p android -a arm64-v8a -m release --ndk=$ANDROID_NDK_HOME --ndk_sdkver=26 -y
xmake build -y -v
xmake package -y -o dist   # dist/DynamicPlayerHeads-Android-1.26.70.{mcmod,levipack}
```

The Preloader Android API headers are fetched at a pinned commit (header-only) together with fmt.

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
| `--tests`       | `y`/`n` | `n`    | Build the GTest suites (not on Android)                    |
| `--publish`     | `y`/`n` | `n`    | Windows: omit the git hash from the mod version            |
| `--levimc_repo` | URL    | -       | Windows: custom levimc xmake-repo                          |

## Formatting

```sh
python scripts/format_all.py          # apply
python scripts/format_all.py --check  # verify (CI)
```

Requires `clang-format` 16 or newer.
