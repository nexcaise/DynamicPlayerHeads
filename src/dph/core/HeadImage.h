#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dph {

inline constexpr std::uint32_t FaceSize         = 8;
inline constexpr std::uint32_t HeadTextureSize  = 64;
inline constexpr std::uint32_t HeadUpscale      = HeadTextureSize / FaceSize;
inline constexpr std::size_t   FaceBytes        = FaceSize * FaceSize * 4;
inline constexpr std::size_t   HeadTextureBytes = static_cast<std::size_t>(HeadTextureSize) * HeadTextureSize * 4;

// Skin atlas layout (in 64x64 units): base face and outer hat layer.
inline constexpr std::uint32_t FaceAtlasX = 8;
inline constexpr std::uint32_t HatAtlasX  = 40;
inline constexpr std::uint32_t HeadAtlasY = 8;

inline constexpr std::uint32_t MaxSkinWidth  = 512;
inline constexpr std::uint32_t MaxSkinHeight = 1024;

/// Native 8x8 RGBA face (base layer with the hat layer composited on top).
using FacePixels = std::array<std::uint8_t, FaceBytes>;
/// 64x64 RGBA head, the 8x8 face enlarged with nearest-neighbour sampling.
using HeadPixels = std::array<std::uint8_t, HeadTextureBytes>;

struct SkinImageView {
    std::uint8_t const* rgba      = nullptr;
    std::size_t         byteCount = 0;
    std::uint32_t       width     = 0;
    std::uint32_t       height    = 0;
};

/// True when the view is a readable 64-multiple-width skin atlas
/// (64x32 legacy, 64x64, or a high-resolution multiple of those).
constexpr bool isValidSkin(SkinImageView const& skin) noexcept {
    if (skin.rgba == nullptr || skin.width < 64 || skin.width > MaxSkinWidth || skin.width % 64 != 0) {
        return false;
    }
    std::uint32_t const scale = skin.width / 64;
    if (skin.height < 32 * scale || skin.height > MaxSkinHeight) {
        return false;
    }
    std::uint64_t const required = static_cast<std::uint64_t>(skin.width) * skin.height * 4u;
    return required <= skin.byteCount;
}

namespace detail {

inline std::uint8_t const* samplePixel(
    SkinImageView const& skin,
    std::uint32_t        scale,
    std::uint32_t        atlasX,
    std::uint32_t        atlasY,
    std::uint32_t        x,
    std::uint32_t        y
) noexcept {
    std::size_t const sx = static_cast<std::size_t>(atlasX + x) * scale + scale / 2;
    std::size_t const sy = static_cast<std::size_t>(atlasY + y) * scale + scale / 2;
    return skin.rgba + (sy * skin.width + sx) * 4;
}

/// Source-over blend of `src` onto `dst` (both straight-alpha RGBA).
inline void blendOver(std::uint8_t const* src, std::uint8_t* dst) noexcept {
    std::uint32_t const alpha = src[3];
    if (alpha == 0) {
        return;
    }
    if (alpha == 255) {
        std::copy_n(src, 4, dst);
        return;
    }
    std::uint32_t const inverse = 255u - alpha;
    for (std::size_t c = 0; c < 3; ++c) {
        dst[c] = static_cast<std::uint8_t>((src[c] * alpha + dst[c] * inverse + 127u) / 255u);
    }
    dst[3] = static_cast<std::uint8_t>((alpha * 255u + dst[3] * inverse + 127u) / 255u);
}

} // namespace detail

/// Samples the front 8x8 face and alpha-composites the outer hat layer.
/// Legacy 64x32 skins have no hat layer, so only the base face is used.
inline bool extractFace(SkinImageView const& skin, FacePixels& face) noexcept {
    if (!isValidSkin(skin)) {
        return false;
    }
    std::uint32_t const scale       = skin.width / 64;
    bool const          hasHatLayer = skin.height >= 64u * scale;

    for (std::uint32_t y = 0; y < FaceSize; ++y) {
        for (std::uint32_t x = 0; x < FaceSize; ++x) {
            std::uint8_t* out = face.data() + (y * FaceSize + x) * 4;
            std::copy_n(detail::samplePixel(skin, scale, FaceAtlasX, HeadAtlasY, x, y), 4, out);
            if (hasHatLayer) {
                detail::blendOver(detail::samplePixel(skin, scale, HatAtlasX, HeadAtlasY, x, y), out);
            }
        }
    }
    return true;
}

/// Enlarges an 8x8 face to the 64x64 HUD texture.
inline void expandFace(FacePixels const& face, HeadPixels& head) noexcept {
    for (std::uint32_t y = 0; y < HeadTextureSize; ++y) {
        std::uint8_t const* faceRow = face.data() + (y / HeadUpscale) * FaceSize * 4;
        std::uint8_t*       out     = head.data() + static_cast<std::size_t>(y) * HeadTextureSize * 4;
        for (std::uint32_t x = 0; x < HeadTextureSize; ++x) {
            std::copy_n(faceRow + (x / HeadUpscale) * 4, 4, out + x * 4);
        }
    }
}

/// Extracts the front head face (with hat layer) as a 64x64 RGBA image.
inline bool extractHead(SkinImageView const& skin, HeadPixels& head) noexcept {
    FacePixels face;
    if (!extractFace(skin, face)) {
        return false;
    }
    expandFace(face, head);
    return true;
}

} // namespace dph
