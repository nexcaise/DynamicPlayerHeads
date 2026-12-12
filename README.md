# Dynamic Player Heads

A native Minecraft Bedrock client mod that replaces vanilla player locator-bar dots with the matching player's active skin head, including the outer hat layer, while preserving the server/player-list marker color as a ring.

## Platform targets

- **Android:** Bedrock 1.26.70 / LeviLauncher profile 1.26.70.03, ARM64, native mod on the Minsa SDK (no Preloader), packaged for LeviLauncher.
- **Windows:** LeviLamina client 26.60.14 (Bedrock 1.26.60), x64.

The Android manifest explicitly accepts both version strings, since LeviLauncher compares the complete profile version.

## Repository layout

| Path | What it is |
| ---- | ---------- |
| `src/dph/core` | Platform-independent core: head extraction, skin cache, waypoint cache, marker projection. Header-only, no game dependencies. |
| `src-android/dph/android` | Android (Minsa) adapter. |
| `src-windows/dph/win` | Windows (LeviLamina client) adapter. |
| `src-test/common` | GTest suites for the core. |
| `third_party/minsa` | Minsa SDK used by the Android build. |
| `scripts` | `format_all.py` (applies / checks `.clang-format`). |
| `docs` | Platform notes and contributor guides. |
| `manifest.json`, `manifest.android.json`, `lip.toml` | Package metadata (Windows template, Android, LIP). |

## Building

Android is built with CMake; Windows and the tests with [xmake](https://xmake.io). See [docs/contributing/building.md](docs/contributing/building.md).

```sh
# Core tests (any host)
xmake f --tests=y && xmake build && xmake test

# Android ARM64 (.mcmod / .levipack)
export ANDROID_NDK_HOME=/path/to/ndk
cmake --preset android-release && cmake --build --preset android-release
# -> build/android-release/DynamicPlayerHeads-Android-1.26.70.{mcmod,levipack}

# Windows (LeviLamina 26.60.14 client)
xmake f -p windows -a x64 -m release -y && xmake
```

## Status

- **Core:** covered by the GTest suites (`xmake test`).
- **Windows:** the adapter is wired to LeviLamina's `AfterUIRenderEvent`. It finds the live `locator_bar` control, reads player positions from the client level's server-fed `PlayerLocationReceiver`, gets the player color from `PlayerListManager`, reads the active `Player::mSkin` image and draws the head plus color ring with `MinecraftUIRenderContext`.
- **Android:** see [docs/android-1.26.70.md](docs/android-1.26.70.md). The Windows DLL must never be loaded by the Android client.

Engine-version gates and remaining validation steps: [docs/native-integration-status.md](docs/native-integration-status.md).
