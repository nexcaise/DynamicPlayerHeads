# Android 1.26.70 native adapter

This target is separate from the Windows LeviLamina client build.

## Target

- Bedrock 1.26.70 and the full LeviLauncher profile version 1.26.70.03
- ARM64 Android
- Preloader Android native mod package
- Outputs: .mcmod and .levipack ZIP aliases containing the same native library and manifest

The package manifest lists both `1.26.70` and `1.26.70.03`. LeviLauncher compares the version strings from the selected profile, so both forms must be accepted explicitly.

## Runtime integration

The Android adapter scans libminecraftpe.so with its own signature scanner (`SignatureScanner`, based on `dl_iterate_phdr`, like BedrockTools) and uses Preloader's hook API. It deliberately does not import `pl::memory::resolveSignature`, which some LeviLauncher builds do not export. It checks the version-family signatures before installing the post-UI render hook. It reads the active player skin from the runtime Player::mSkin -> SerializedSkinRef -> SerializedSkinImpl -> SkinImage path and uses the shared face/hat extraction and locator projection code.

Preloader's public API does not expose the client's locator UIControl tree or server waypoint color map. The Android adapter therefore places heads over the vanilla bottom-center locator region using the current HUD surface size, and uses a neutral ring color. It filters players to active player actors within the locator projection view. This is not yet a byte-for-byte replacement of every vanilla locator dot or a claim that the vanilla server ring color is available on Android.

The runtime signature and skin structure references are adapted independently from the published BedrockTools v1.5.16 SDK metadata, which covers the 1.26.7x.x Bedrock family. Exact device runtime validation on 1.26.70.03 is still required before declaring the package game-tested.

## Source layout

| Path | Contents |
| ---- | -------- |
| `src/dph/core` | Platform-independent core (shared with Windows) |
| `src-android/dph/android` | `GameMemory` (offsets, skin reader), `GameApi` (signatures), `OverlayRenderer` (per-frame overlay), `AndroidMod` (Preloader entry point and hook) |
| `manifest.android.json` | Package manifest bundled into the `.mcmod` / `.levipack` |

## Build (xmake)

The Android target is built with [xmake](https://xmake.io) (2.8.5+) and the Android NDK (28.2.13676358 recommended, API 26).

```sh
xmake f -p android -a arm64-v8a -m release --ndk=$ANDROID_NDK_HOME --ndk_sdkver=26 -y
xmake build -y -v
xmake package -y -o dist   # dist/DynamicPlayerHeads-Android-1.26.70.{mcmod,levipack}
```

xmake fetches the pinned Preloader Android API headers (commit `cc08b40`, header-only) and fmt 11.2.0 (header-only) automatically. The native library is built as a shared `libdynamic_player_heads.so` linked against the shared `libc++` (the same runtime as the game), with `-O2`, ThinLTO, hidden visibility, `--gc-sections`, `--icf=safe`, 16 KiB max page size and stripped symbols. Imported Preloader symbols are resolved by the loader at load time. `xmake package` bundles the library with `manifest.android.json`.

CI: the `android` job in `.github/workflows/build.yml` runs exactly these commands, then checks that the library is AArch64 and exports `PLGetModRegistration`.

## Runtime behaviour notes

- Player skins are re-read every 30 frames (and immediately for new players) instead of every frame; head pixels are hashed on the 8x8 face rather than the 64x64 texture, so change detection is almost free.
- Draw commands and per-player texture ids are reused across frames, and texture bookkeeping is pruned together with the overlay cache.
