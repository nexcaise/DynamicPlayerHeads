# Bundled Preloader link dependency

This directory contains the ARM64 public headers and the exact shared-library link input supplied for this build.

- Header source: `preloader-android-main` archive supplied with the project inputs (archive revision comment: `cc08b40a31471d3e2dedb267f5f17b28da2b0604`).
- Binary: `lib/ARM64/libpreloader.so`.
- ELF machine: AArch64 / Android ARM64.
- ELF SONAME: `libpreloader.so`.
- Built with Android NDK r28c (revision `13676358`), targeting Android API 28.

The mod is linked against this library and records `DT_NEEDED: libpreloader.so`. The Preloader library is intentionally a link-time dependency only and is **not** copied into the `.mcmod` / `.levipack` package: LeviLauncher supplies and loads its own Preloader runtime in the game process. The runtime must expose the same ABI as this supplied library.
