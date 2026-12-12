# C++ Style Guide

This project follows the [LeviLamina C++ style](https://github.com/LiteLDev/LeviLamina/blob/main/docs/contributing/cpp_style.md).
`.clang-format` is authoritative for layout (4 spaces, 120 columns, east-const, left pointers); the naming rules in short:

| Thing                         | Style                 | Example            |
| ----------------------------- | --------------------- | ------------------ |
| Directories, namespaces       | snake_case            | `dph::core`        |
| Files                         | PascalCase            | `HeadCache.h`      |
| Types                         | PascalCase            | `HeadCache`        |
| Functions, variables          | camelCase             | `extractHead`      |
| Non-public data members       | `mCamelCase`          | `mTextures`        |
| Public data members           | camelCase             | `textureRevision`  |
| Constants                     | PascalCase            | `HeadTextureSize`  |
| Enumerators                   | PascalCase            | `Cardinal::South`  |
| Macros                        | UPPER_SNAKE_CASE      | `PL_REGISTER_MOD`  |

Comments: `///` for documentation, `//` for end-of-line notes. Every non-obvious class, function and global should
say what it is for. Headers use `#pragma once`; platform adapters keep game-specific code out of `src/dph/core`.
