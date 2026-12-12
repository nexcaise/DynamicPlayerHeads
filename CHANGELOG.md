# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Android CMake build (`cmake --preset android-release`) that produces the `.mcmod` and `.levipack`.
- GTest suites under `src-test/common`, run with `xmake test`.
- `scripts/format_all.py` and LeviLamina's `.clang-format` / `.clang-tidy` / `.clangd`.

### Fixed

- Android: `UnsatisfiedLinkError: dlopen failed: cannot locate symbol "_ZN2pl6memory16resolveSignature..."` and then
  `"_ZN2pl7modmenu18submitDrawCommands..."`. These symbols are provided by Preloader and are missing in some
  LeviLauncher builds. The Android adapter no longer uses Preloader at all (see Changed).
- Android: a failed signature lookup now logs which signature was missing.

### Changed

- Android is now built with **CMake** (`CMakeLists.txt`, `CMakePresets.json`, `cmake/PackageMod.cmake`) instead of xmake.
  xmake remains for Windows and the tests.
- Android now uses the **Minsa** SDK (vendored in `third_party/minsa`) instead of Preloader: Minsa's signature scanner,
  hook API, Mod Menu, logger and UI renderer replace `pl::memory`, `pl::modmenu` and `pl::mod`. The mod's lifecycle is
  the library constructor/destructor; the head overlay is drawn with a Minsa JSON-UI custom element (the face as 8x8
  color runs, since Minsa's GL backend has no texture upload).
- CI checks that the Android library needs `libminsa.so`, imports no `pl::` symbols and only imports exported Minsa symbols.
- Repository layout now follows LeviLamina: `src`, `src-android`, `src-windows`, `src-test`, a single `xmake.lua`, one `build.yml` workflow.
- Sources renamed to PascalCase `.h` files and reformatted; constants are PascalCase.
- The Android adapter is split into `GameMemory`, `GameApi`, `OverlayRenderer` and `AndroidMod`.
- Head change detection hashes the 8x8 face instead of the 64x64 texture; the texture is only rebuilt when the face changes.
- Android re-reads skins every 30 frames, reuses draw-command buffers and prunes texture bookkeeping.
- Android release builds use `-O2`, LTO, hidden visibility, `--gc-sections`, `--icf=safe` and stripped symbols.

### Removed

- Preloader Android dependency and the xmake Android target.

## [0.1.1]

- Android manifest accepts both `1.26.70` and `1.26.70.03`.
