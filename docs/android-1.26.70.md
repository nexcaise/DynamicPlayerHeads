# Android 1.26.70 native adapter

This target is separate from the Windows LeviLamina client build.

## Target

- Bedrock 1.26.70 and the full LeviLauncher profile version 1.26.70.03
- ARM64 Android
- Native mod built on the **Minsa** SDK (`libminsa.so`). It does **not** use Preloader: the library imports no
  `pl::` symbols and has no `PL_REGISTER_MOD` entry point.
- Outputs: .mcmod and .levipack ZIP aliases containing the same native library and manifest

The package manifest lists both `1.26.70` and `1.26.70.03`. LeviLauncher compares the version strings from the selected profile, so both forms must be accepted explicitly.

## Runtime integration

| Need | Minsa API |
| ---- | --------- |
| Find game functions | `minsa::memory::resolveSignature("libminecraftpe.so", pattern)` |
| Hook the HUD "finish" function | `minsa::memory::hook(..., HookPriority::Lowest)` |
| Mod Menu entry (enable toggle) | `minsa::modmenu::registerModule` |
| Draw the overlay | `minsa::ui::renderFrame()` + a JSON-UI custom element (`dph_locator`) |
| Logging | `minsa::io::Logger` (logcat tag `DynamicPlayerHeads`) |

**Lifecycle.** There is no Preloader `load/enable/disable/unload`. The library's own constructor registers the Mod
Menu module and starts a worker thread that waits for `libminecraftpe.so`, resolves the signatures and installs the
hook; the destructor removes the hook, the custom element and the module. Toggling the module off only stops drawing
(the hook stays installed and is a cheap early-out).

**Drawing.** Each HUD frame the detour collects nearby players, builds the locator markers and calls
`minsa::ui::renderFrame(w, h)`. The `dph_locator` custom element then draws the markers with the Minsa UI context.
Because the same call also renders Minsa's Mod Menu, the menu keeps working while the module is disabled.
Minsa's OpenGL backend has no texture-upload path, so a head is drawn as the 8x8 face (horizontal runs of equally
colored texels) instead of an uploaded 64x64 texture. The overlay works in "GUI units" (about 360 units tall); the
framebuffer size comes from EGL and the pixel scale is `max(1, round(height / 360))`.

The runtime checks the version-family signatures before installing the post-UI render hook. It reads the active
player skin from the runtime Player::mSkin -> SerializedSkinRef -> SerializedSkinImpl -> SkinImage path and uses the
shared face/hat extraction and locator projection code.

Minsa does not expose the client's locator UIControl tree or server waypoint color map. The Android adapter therefore
places heads over the vanilla bottom-center locator region using the current surface size, and uses a neutral ring
color. It filters players to active player actors within the locator projection view. This is not yet a byte-for-byte
replacement of every vanilla locator dot or a claim that the vanilla server ring color is available on Android.

The runtime signature and skin structure references are adapted independently from the published BedrockTools v1.5.16
SDK metadata, which covers the 1.26.7x.x Bedrock family. Exact device runtime validation on 1.26.70.03 is still
required before declaring the package game-tested.

## Source layout

| Path | Contents |
| ---- | -------- |
| `src/dph/core` | Platform-independent core (shared with Windows) |
| `src-android/dph/android` | `GameMemory` (offsets, skin reader), `GameApi` (signatures), `OverlayRenderer` (per-frame overlay), `AndroidMod` (library entry point and hook), `Log.h` |
| `third_party/minsa` | Minsa SDK (headers, `libminsa.so`, `libfmod.so`, CMake package) |
| `manifest.android.json` | Package manifest bundled into the `.mcmod` / `.levipack` |

## Build (CMake)

Needs the Android NDK (r27 or newer; CI uses 28.2.13676358), CMake 3.22+ and Ninja. API level 26.

```sh
export ANDROID_NDK_HOME=/path/to/ndk
cmake --preset android-release
cmake --build --preset android-release
# build/android-release/DynamicPlayerHeads-Android-1.26.70.{mcmod,levipack}
```

Without presets:

```sh
cmake -S . -B build/android -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DANDROID_STL=c++_shared \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/android
```

Options:

| Option | Default | Description |
| ------ | ------- | ----------- |
| `MINSA_ROOT` | `third_party/minsa` | Minsa SDK root (needs `include/` and `lib/cmake/Minsa`). |
| `DPH_BUNDLE_MINSA` | `OFF` | Also put `libminsa.so` + `libfmod.so` in the package (RUNPATH is `$ORIGIN`). Leave it off when the launcher already loads Minsa: a second copy would have separate state. |

The library is `libdynamic_player_heads.so`, linked against the shared `libc++` (the same runtime as the game), with
`-O2`, LTO, hidden visibility, `--gc-sections`, `--icf=safe`, 16 KiB max page size, `--no-undefined` and stripped
symbols. The packaging step runs `cmake/PackageMod.cmake` after the link.

CI: the `android` job in `.github/workflows/build.yml` runs these commands, then checks that the library is AArch64,
needs `libminsa.so`, imports no Preloader (`_ZN2pl`) symbols and only imports Minsa symbols that the bundled
`libminsa.so` exports.

## Runtime behaviour notes

- Player skins are re-read every 30 frames (and immediately for new players) instead of every frame; head pixels are hashed on the 8x8 face rather than the 64x64 texture, so change detection is almost free.
- Per-player bookkeeping is pruned together with the overlay cache.
- `libminsa.so` must be resolvable when the mod is loaded (LeviLauncher loads Minsa itself). If the log says
  `library "libminsa.so" not found`, rebuild with `-DDPH_BUNDLE_MINSA=ON`.
