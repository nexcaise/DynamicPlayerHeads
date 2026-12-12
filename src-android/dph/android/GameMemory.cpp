#include "dph/android/GameMemory.h"

namespace dph::android {

Vec3 actorPosition(void const* actor) noexcept { return readIndirect<Vec3>(actor, layout::ActorPosition); }

Vec2 actorRotation(void const* actor) noexcept { return readIndirect<Vec2>(actor, layout::ActorRotation); }

SkinImageView activeSkinImage(void const* player) noexcept {
    auto const* skinRef = readField<void const*>(player, layout::PlayerSkin);
    // SerializedSkinRef points to a ThreadOwner whose payload (the
    // SerializedSkinImpl) starts at offset zero.
    auto const* implementation = readField<std::byte const*>(skinRef, 0);
    if (implementation == nullptr) {
        return {};
    }

    auto const*         image = implementation + layout::SkinImage;
    SkinImageView const view{
        readField<std::uint8_t const*>(image, layout::ImageBytes),
        readField<std::size_t>(image, layout::ImageByteCount),
        readField<std::uint32_t>(image, layout::ImageWidth),
        readField<std::uint32_t>(image, layout::ImageHeight),
    };
    return isValidSkin(view) ? view : SkinImageView{};
}

} // namespace dph::android
