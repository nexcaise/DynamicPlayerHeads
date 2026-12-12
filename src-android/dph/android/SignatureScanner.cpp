#include "dph/android/SignatureScanner.h"

#include <charconv>
#include <cstddef>
#include <cstring>
#include <link.h>
#include <vector>

namespace dph::android {

namespace {

constexpr std::size_t InstructionSize = 4;

struct FixedByte {
    std::size_t  offset;
    std::uint8_t value;
};

struct Pattern {
    std::size_t            size         = 0;
    std::uint32_t          anchor       = 0;
    std::size_t            anchorOffset = 0;
    bool                   hasAnchor    = false;
    std::vector<FixedByte> fixed;
};

/// Parses the textual pattern. Returns an empty (size == 0) pattern if it is invalid.
Pattern compile(std::string_view text) {
    Pattern       result;
    std::uint32_t word       = 0;
    unsigned      fixedCount = 0;

    while (!text.empty()) {
        auto const end   = text.find(' ');
        auto const token = text.substr(0, end);
        if (token != "?") {
            unsigned value  = 0;
            auto const parsed = std::from_chars(token.data(), token.data() + token.size(), value, 16);
            if (parsed.ec != std::errc{} || parsed.ptr != token.data() + token.size() || value > 0xFF) {
                return {};
            }
            result.fixed.push_back({result.size, static_cast<std::uint8_t>(value)});
            word |= static_cast<std::uint32_t>(value) << (8 * (result.size % InstructionSize));
            ++fixedCount;
        }
        ++result.size;
        if (result.size % InstructionSize == 0) {
            if (fixedCount == InstructionSize && !result.hasAnchor) {
                result.hasAnchor    = true;
                result.anchor       = word;
                result.anchorOffset = result.size - InstructionSize;
            }
            word       = 0;
            fixedCount = 0;
        }
        if (end == std::string_view::npos) {
            break;
        }
        text.remove_prefix(end + 1);
    }

    if (result.size == 0 || result.size % InstructionSize != 0 || !result.hasAnchor) {
        return {};
    }
    return result;
}

struct ScanState {
    std::string_view library;
    Pattern const*   pattern   = nullptr;
    std::uintptr_t   found     = 0;
    bool             ambiguous = false;
};

void scanSegment(ScanState& state, std::uintptr_t start, std::size_t size) {
    auto const& pattern = *state.pattern;
    auto const* bytes   = reinterpret_cast<std::uint8_t const*>(start);
    auto const  align   = (InstructionSize - start % InstructionSize) % InstructionSize;

    for (std::size_t offset = align; offset + InstructionSize <= size; offset += InstructionSize) {
        std::uint32_t word;
        std::memcpy(&word, bytes + offset, InstructionSize);
        if (word != pattern.anchor || offset < pattern.anchorOffset) {
            continue;
        }
        auto const first = offset - pattern.anchorOffset;
        if (pattern.size > size - first) {
            continue;
        }
        bool matches = true;
        for (auto const& byte : pattern.fixed) {
            if (bytes[first + byte.offset] != byte.value) {
                matches = false;
                break;
            }
        }
        if (!matches) {
            continue;
        }
        if (state.found != 0) {
            state.ambiguous = true;
            return;
        }
        state.found = start + first;
    }
}

int visitModule(dl_phdr_info* info, std::size_t, void* data) {
    auto&                 state = *static_cast<ScanState*>(data);
    std::string_view const path = info->dlpi_name != nullptr ? info->dlpi_name : "";
    auto const             name = path.substr(path.find_last_of('/') + 1);
    if (name != state.library) {
        return 0; // keep iterating
    }
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        auto const& header = info->dlpi_phdr[i];
        if (header.p_type != PT_LOAD || (header.p_flags & (PF_X | PF_R)) != (PF_X | PF_R)) {
            continue;
        }
        scanSegment(state, info->dlpi_addr + header.p_vaddr, header.p_filesz);
        if (state.ambiguous) {
            break;
        }
    }
    return 1; // library found: stop iterating
}

} // namespace

std::uintptr_t SignatureScanner::find(std::string_view library, std::string_view pattern) {
    auto const compiled = compile(pattern);
    if (compiled.size == 0) {
        return 0;
    }
    ScanState state;
    state.library = library;
    state.pattern = &compiled;
    dl_iterate_phdr(visitModule, &state);
    return state.ambiguous ? 0 : state.found;
}

} // namespace dph::android
