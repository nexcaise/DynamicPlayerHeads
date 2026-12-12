# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Android target is built with xmake (`xmake package` produces the `.mcmod` and `.levipack`).
- GTest suites under `src-test/common`, run with `xmake test`.
- `scripts/format_all.py` and LeviLamina's `.clang-format` / `.clang-tidy` / `.clangd`.

### Fixed

- Android: `UnsatisfiedLinkError: dlopen failed: cannot locate symbol "_ZN2pl6memory16resolveSignature..."`. Preloader's `pl::memory::resolveSignature` is not exported by every LeviLauncher build, so the mod now scans `libminecraftpe.so` with its own `SignatureScanner` (as BedrockTools does) and no longer imports that symbol.
- Android: a failed signature lookup now logs which signature was missing or ambiguous.

### Changed

- Repository layout now follows LeviLamina: `src`, `src-android`, `src-windows`, `src-test`, a single `xmake.lua`, one `build.yml` workflow.
- Sources renamed to PascalCase `.h` files and reformatted; constants are PascalCase.
- The Android adapter is split into `GameMemory`, `GameApi`, `OverlayRenderer` and `AndroidMod`.
- Head change detection hashes the 8x8 face instead of the 64x64 texture; the texture is only rebuilt when the face changes.
- Android re-reads skins every 30 frames, reuses draw-command buffers and prunes texture bookkeeping.
- Android release builds use `-O2`, LTO, hidden visibility, `--gc-sections`, `--icf=safe` and stripped symbols.

### Removed

- CMake build (replaced by xmake).

## [0.1.1]

- Android manifest accepts both `1.26.70` and `1.26.70.03`.
