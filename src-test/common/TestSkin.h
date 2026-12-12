#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "dph/core/HeadImage.h"

namespace dph::test {

inline constexpr std::uint32_t SkinSize = 64;

using SkinPixels = std::array<std::uint8_t, SkinSize * SkinSize * 4>;

/// Byte offset of atlas pixel (x, y) in a 64-wide RGBA skin.
constexpr std::size_t pixelOffset(std::uint32_t x, std::uint32_t y) noexcept {
    return (static_cast<std::size_t>(y) * SkinSize + x) * 4;
}

/// A 64x64 skin with an opaque red face and a half-transparent blue hat layer.
inline SkinPixels makeSkin() {
    SkinPixels skin{};
    for (std::uint32_t y = 8; y < 16; ++y) {
        for (std::uint32_t x = 8; x < 16; ++x) {
            auto* pixel = &skin[pixelOffset(x, y)];
            pixel[0]    = 255;
            pixel[3]    = 255;
        }
        for (std::uint32_t x = 40; x < 48; ++x) {
            auto* pixel = &skin[pixelOffset(x, y)];
            pixel[2]    = 255;
            pixel[3]    = 128;
        }
    }
    return skin;
}

inline SkinImageView viewOf(SkinPixels const& skin) { return {skin.data(), skin.size(), SkinSize, SkinSize}; }

/// Changes one face pixel, as a skin edit would.
inline void tweakFace(SkinPixels& skin) {
    auto* pixel = &skin[pixelOffset(8, 8)];
    pixel[0]    = 20;
    pixel[1]    = 220;
    pixel[2]    = 20;
}

} // namespace dph::test
