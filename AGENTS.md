# AGENTS.md

Dynamic Player Heads is a Minecraft Bedrock client mod (Windows via LeviLamina, Android via Preloader), written in
C++20 and built with xmake.

## Repository layout

| Path                      | What it is                                                                     |
| ------------------------- | ------------------------------------------------------------------------------ |
| `src/dph/core`            | Platform-independent, header-only core. No game or platform headers allowed.   |
| `src-android/dph/android` | Android adapter: game memory access, signatures, overlay renderer, mod entry.  |
| `src-windows/dph/win`     | Windows adapter built on the LeviLamina client SDK.                            |
| `src-test/common`         | GTest suites for `src/dph/core`.                                               |
| `scripts`                 | `format_all.py`.                                                               |
| `docs/contributing`       | Build and style guides.                                                        |

## Rules

- Follow `docs/contributing/cpp_style.md`; run `python scripts/format_all.py` before committing.
- New core behaviour needs a test in `src-test/common`; run `xmake f --tests=y && xmake build && xmake test`.
- Android game offsets live only in `GameMemory.h` (`layout`), signatures only in `GameApi.cpp`. Never change them
  without verifying against the target `libminecraftpe.so`.
- The Windows DLL must never be packaged for Android, and vice versa.
- Do not claim a package is game-tested unless it was run in a live Minecraft session.
- Add user-visible changes to `## [Unreleased]` in `CHANGELOG.md`; write commits as Conventional Commits.
