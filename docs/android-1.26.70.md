# Android 1.26.70 native adapter

This target is separate from the Windows LeviLamina client build.

## Target

- Bedrock 1.26.70 and the full LeviLauncher profile version 1.26.70.03
- ARM64 Android
- Preloader Android native mod package
- Outputs: .mcmod and .levipack ZIP aliases containing the same native library and manifest

The package manifest lists both `1.26.70` and `1.26.70.03`. LeviLauncher compares the version strings from the selected profile, so both forms must be accepted explicitly.

## Runtime integration

The Android adapter uses Preloader's signature resolver and hook API against libminecraftpe.so. It checks the version-family signatures before installing the post-UI render hook. It reads the active player skin from the runtime Player::mSkin -> SerializedSkinRef -> SerializedSkinImpl -> SkinImage path and uses the shared face/hat extraction and locator projection code.

Preloader's public API does not expose the client's locator UIControl tree or server waypoint color map. The Android adapter therefore places heads over the vanilla bottom-center locator region using the current HUD surface size, and uses a neutral ring color. It filters players to active player actors within the locator projection view. This is not yet a byte-for-byte replacement of every vanilla locator dot or a claim that the vanilla server ring color is available on Android.

The runtime signature and skin structure references are adapted independently from the published BedrockTools v1.5.16 SDK metadata, which covers the 1.26.7x.x Bedrock family. Exact device runtime validation on 1.26.70.03 is still required before declaring the package game-tested.

## Build

GitHub Actions workflow: .github/workflows/android-1.26.70.yml

The workflow uses the exact public headers and ARM64 `libpreloader.so` supplied alongside this project under `third_party/preloader/`. It compiles with Android NDK 28.2.13676358 (API 28), links directly against that binary, and verifies that the resulting mod has `DT_NEEDED: libpreloader.so` plus the exported `PLGetModRegistration` entry point. The build uses `--no-undefined`, so missing or ABI-incompatible Preloader API symbols fail the link instead of being silently left unresolved. The Preloader library is a link-time dependency only and is not copied into the `.mcmod` / `.levipack` package: LeviLauncher provides the runtime library and loads native mods in the same process.
