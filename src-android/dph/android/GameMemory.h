#pragma once

#include <cstddef>

#include "dph/core/HeadImage.h"
#include "dph/core/LocatorMath.h"

namespace dph::android {

/// Memory layout of Bedrock 1.26.70 (ARM64). Re-verify after every game update.
namespace layout {

inline constexpr std::size_t PlayerSkin     = 0xA30; // Player::mSkin (SerializedSkinRef*)
inline constexpr std::size_t ActorRotation  = 0x240; // Actor -> Vec2 {pitch, yaw} in degrees
inline constexpr std::size_t ActorPosition  = 0x230; // Actor -> Vec3
inline constexpr std::size_t ActorLevel     = 0x1F0; // Actor::mLevel
inline constexpr std::size_t SkinImage      = 0x60;  // SerializedSkinImpl::mSkinImage
inline constexpr std::size_t ImageWidth     = 0x04;  // mce::Image
inline constexpr std::size_t ImageHeight    = 0x08;
inline constexpr std::size_t ImageBytes     = 0x18;
inline constexpr std::size_t ImageByteCount = 0x28;
inline constexpr std::size_t UiRenderClient = 0x08; // MinecraftUIRenderContext::mClient

} // namespace layout

/// Reads a `T` located `offset` bytes into `object`; returns `T{}` for a null object.
template <typename T>
[[nodiscard]] T readField(void const* object, std::size_t offset) noexcept {
    if (object == nullptr) {
        return T{};
    }
    return *reinterpret_cast<T const*>(static_cast<std::byte const*>(object) + offset);
}

/// Follows the pointer stored at `offset` and reads a `T` from its start.
template <typename T>
[[nodiscard]] T readIndirect(void const* object, std::size_t offset) noexcept {
    return readField<T>(readField<void const*>(object, offset), 0);
}

[[nodiscard]] Vec3 actorPosition(void const* actor) noexcept;

/// Pitch (x) and yaw (y) in degrees.
[[nodiscard]] Vec2 actorRotation(void const* actor) noexcept;

/// Player::mSkin -> SerializedSkinRef -> SerializedSkinImpl::mSkinImage.
/// Returns an empty view while the skin is unavailable or malformed.
[[nodiscard]] SkinImageView activeSkinImage(void const* player) noexcept;

} // namespace dph::android
