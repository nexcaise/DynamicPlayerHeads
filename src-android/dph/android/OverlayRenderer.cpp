#include "dph/android/OverlayRenderer.h"

#include <algorithm>
#include <span>

#include "dph/android/GameMemory.h"

namespace dph::android {

namespace {

using pl::modmenu::DrawCommand;
using pl::modmenu::DrawCommandType;

constexpr std::string_view ModuleId = "dynamic-player-heads";

constexpr float DegreesToRadians = 0.01745329251994329577f;
constexpr float MinBarWidth      = 80.0f;
constexpr float DefaultBarWidth  = 180.0f;
constexpr float MaxBarWidth      = 360.0f;
constexpr float BarWidthFraction = 0.65f;
constexpr float BarBottomOffset  = 34.0f;
constexpr float BarHeight        = 5.0f;
constexpr float RingThickness    = 1.5f;

/// Frames before a player that is no longer reported is dropped.
constexpr std::uint64_t KeepFrames = 8;
/// Skins change rarely, so they are re-read at this interval instead of every frame.
constexpr std::uint64_t SkinRecheckFrames = 30;
/// The server's locator color is not exposed on Android, so a neutral ring is used.
constexpr MarkerColor RingColor{255, 255, 255, 255};

constexpr std::uint32_t packColor(MarkerColor const& color) noexcept {
    return (static_cast<std::uint32_t>(color.a) << 24) | (static_cast<std::uint32_t>(color.b) << 16)
         | (static_cast<std::uint32_t>(color.g) << 8) | static_cast<std::uint32_t>(color.r);
}

/// Vanilla's locator bar is a short, bottom-middle HUD control. Preloader does not
/// expose its UIControl tree, so the bar is approximated from the HUD surface size.
Rect locatorBarRect(pl::modmenu::HudSurfaceSize const& surface) noexcept {
    float const width =
        std::clamp(std::min(DefaultBarWidth, surface.width * BarWidthFraction), MinBarWidth, MaxBarWidth);
    return {(surface.width - width) * 0.5f, std::max(0.0f, surface.height - BarBottomOffset), width, BarHeight};
}

void appendRing(std::vector<DrawCommand>& out, float x, float y, float size, MarkerColor const& color) {
    float const         t      = std::max(1.0f, RingThickness);
    std::uint32_t const packed = packColor(color);

    auto const add = [&](float left, float top, float width, float height) {
        DrawCommand& command = out.emplace_back();
        command.type         = DrawCommandType::RectFilled;
        command.x            = left;
        command.y            = top;
        command.w            = width;
        command.h            = height;
        command.color        = packed;
    };
    add(x - t, y - t, size + 2.0f * t, t);    // top
    add(x - t, y + size, size + 2.0f * t, t); // bottom
    add(x - t, y, t, size);                   // left
    add(x + size, y, t, size);                // right
}

/// Marks the renderer busy for the current scope; falsy if it already was.
class ScopedFlag {
public:
    explicit ScopedFlag(std::atomic_bool& flag) noexcept
    : mFlag(flag),
      mAcquired(!flag.exchange(true, std::memory_order_acq_rel)) {}

    ~ScopedFlag() {
        if (mAcquired) {
            mFlag.store(false, std::memory_order_release);
        }
    }

    ScopedFlag(ScopedFlag const&)            = delete;
    ScopedFlag& operator=(ScopedFlag const&) = delete;

    explicit operator bool() const noexcept { return mAcquired; }

private:
    std::atomic_bool& mFlag;
    bool              mAcquired;
};

} // namespace

OverlayRenderer& OverlayRenderer::getInstance() {
    static OverlayRenderer instance;
    return instance;
}

void OverlayRenderer::setEnabled(bool enabled) noexcept { mEnabled.store(enabled, std::memory_order_release); }

void OverlayRenderer::clearScreen() { pl::modmenu::submitDrawCommands(ModuleId, std::span<DrawCommand const>{}); }

void OverlayRenderer::reset() {
    mOverlay.clear();
    mTextures.clear();
    mCommands.clear();
    mCommands.shrink_to_fit();
    clearScreen();
}

void OverlayRenderer::render(void* renderContext) {
    if (renderContext == nullptr || !mEnabled.load(std::memory_order_acquire)) {
        return;
    }
    ScopedFlag const guard{mInsideRender};
    if (!guard) {
        return;
    }

    void* const client      = readField<void*>(renderContext, layout::UiRenderClient);
    void* const localPlayer = client ? mGame.getLocalPlayer(client) : nullptr;
    void const* level       = readField<void const*>(localPlayer, layout::ActorLevel);
    if (level == nullptr) {
        return;
    }

    auto const surface = pl::modmenu::getHudSurfaceSize();
    if (surface.width <= 0.0f || surface.height <= 0.0f) {
        return;
    }

    ++mFrame;
    collectPlayers(localPlayer, mGame.getRuntimeActorList(level));

    LocatorOverlaySettings settings;
    settings.ringThickness = RingThickness;
    settings.showCardinals = false;

    auto const frame = mOverlay.buildFrame(
        locatorBarRect(surface),
        actorPosition(localPlayer),
        actorRotation(localPlayer).y * DegreesToRadians,
        settings
    );

    mCommands.clear();
    for (auto const& marker : frame.markers) {
        emitMarker(marker);
    }

    pruneStale();
    pl::modmenu::submitDrawCommands(ModuleId, mCommands);
}

/// Feeds every remote player's position (each frame) and skin (throttled).
void OverlayRenderer::collectPlayers(void* localPlayer, std::vector<void*> const& actors) {
    for (void* actor : actors) {
        if (actor == nullptr || actor == localPlayer || !mGame.isPlayer(actor)) {
            continue;
        }

        auto const actorId = static_cast<std::int64_t>(reinterpret_cast<std::uintptr_t>(actor));

        WaypointUpdate update;
        update.actorId  = actorId;
        update.position = actorPosition(actor);
        update.color    = RingColor;
        update.visible  = true;
        update.frame    = mFrame;
        mOverlay.applyWaypointUpdate(update);

        PlayerTexture& texture = mTextures[actorId];
        texture.lastSeenFrame  = mFrame;
        if (mFrame < texture.nextSkinCheck) {
            mOverlay.touchPlayerSkin(actorId, mFrame);
            continue;
        }

        if (auto const skin = activeSkinImage(actor); skin.rgba != nullptr) {
            mOverlay.updatePlayerSkin(actorId, skin, mFrame);
            texture.nextSkinCheck = mFrame + SkinRecheckFrames;
        } else {
            // The skin is not ready yet; retry on the next frame.
            mOverlay.touchPlayerSkin(actorId, mFrame);
        }
    }
}

/// Uploads the head texture if its revision changed. Returns its image id, or nullptr if unavailable.
std::string const* OverlayRenderer::ensureTexture(HeadMarkerDrawCommand const& marker) {
    PlayerTexture& texture = mTextures[marker.actorId];
    if (texture.uploadedRevision != marker.textureRevision) {
        if (texture.imageId.empty()) {
            texture.imageId = "dph-head-" + std::to_string(marker.actorId);
        }
        std::span<unsigned char const> const bytes{marker.headPixels->data(), marker.headPixels->size()};
        if (!pl::modmenu::registerImage(
                texture.imageId,
                bytes,
                static_cast<int>(HeadTextureSize),
                static_cast<int>(HeadTextureSize)
            )) {
            return nullptr;
        }
        texture.uploadedRevision = marker.textureRevision;
    }
    return texture.uploadedRevision == 0 ? nullptr : &texture.imageId;
}

void OverlayRenderer::emitMarker(HeadMarkerDrawCommand const& marker) {
    if (marker.headPixels == nullptr) {
        return;
    }
    std::string const* const imageId = ensureTexture(marker);
    if (imageId == nullptr) {
        return;
    }

    float const size = marker.placement.faceSize;
    float const x    = marker.placement.centerX - size * 0.5f;
    float const y    = marker.placement.centerY - size * 0.5f;
    appendRing(mCommands, x, y, size, marker.ringColor);

    DrawCommand& image = mCommands.emplace_back();
    image.type         = DrawCommandType::Image;
    image.x            = x;
    image.y            = y;
    image.w            = size;
    image.h            = size;
    image.imageId      = *imageId;
}

void OverlayRenderer::pruneStale() {
    mOverlay.prune(mFrame, KeepFrames);
    std::erase_if(mTextures, [this](auto const& entry) {
        return isStale(mFrame, entry.second.lastSeenFrame, KeepFrames);
    });
}

} // namespace dph::android
