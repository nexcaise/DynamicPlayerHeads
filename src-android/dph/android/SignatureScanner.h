#pragma once

#include <cstdint>
#include <string_view>

namespace dph::android {

/// Self-contained AArch64 byte-signature scanner for libminecraftpe.so.
///
/// Preloader's `pl::memory::resolveSignature` is NOT exported by every LeviLauncher
/// build (dlopen fails with "cannot locate symbol _ZN2pl6memory16resolveSignature...").
/// Like BedrockTools, the scan is therefore done in-process via dl_iterate_phdr,
/// so the only Preloader symbols this mod imports are the hook / mod-menu ones.
///
/// Pattern syntax: hex bytes separated by single spaces, "?" is a wildcard byte.
/// The pattern length must be a multiple of 4 and contain at least one fully fixed
/// 4-byte instruction (used as the search anchor).
class SignatureScanner {
public:
    /// Returns the address of the unique match inside `library`, or 0 if the library is
    /// not loaded, the pattern is invalid, nothing matches, or the match is ambiguous.
    [[nodiscard]] static std::uintptr_t find(std::string_view library, std::string_view pattern);
};

} // namespace dph::android
