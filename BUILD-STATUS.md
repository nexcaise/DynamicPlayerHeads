# Build status for the supplied Preloader integration

- Shared C++ core: configured, built, and tested locally with CMake; `ctest` passes (1/1).
- Android ARM64: workflow and link configuration updated to use the supplied Preloader headers and `libpreloader.so` directly. The build enforces `--no-undefined` and checks `DT_NEEDED: libpreloader.so`.
- Android package: not built in this workspace because Android NDK r28c is not installed here. The GitHub Actions workflow installs the matching NDK before cross-compiling.
- Runtime: not tested in LeviLauncher or in Minecraft Bedrock 1.26.70.03. A successful native link does not verify game signatures, object offsets, rendering, or runtime loading.
