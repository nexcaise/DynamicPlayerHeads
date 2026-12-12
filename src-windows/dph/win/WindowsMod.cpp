#include "dph/core/LocatorOverlay.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ll/api/event/EventBus.h"
#include "ll/api/event/render/UIRenderEvent.h"
#include "ll/api/mod/NativeMod.h"
#include "ll/api/mod/RegisterHelper.h"

#include "mc/client/game/IClientInstance.h"
#include "mc/client/gui/controls/UIControl.h"
#include "mc/client/gui/controls/VisualTree.h"
#include "mc/client/gui/screens/ScreenView.h"
#include "mc/client/multiplayer/ClientLevel.h"
#include "mc/client/player/LocalPlayer.h"
#include "mc/client/renderer/screen/MinecraftUIRenderContext.h"
#include "mc/deps/core/image/ImageFormat.h"
#include "mc/deps/core/math/Color.h"
#include "mc/deps/input/RectangleArea.h"
#include "mc/util/ThreadOwner.h"
#include "mc/world/actor/player/Player.h"
#include "mc/world/actor/player/PlayerListEntry.h"
#include "mc/world/actor/player/SerializedSkinImpl.h"
#include "mc/world/actor/player/SerializedSkinRef.h"
#include "mc/world/actor/player/SkinImage.h"
#include "mc/world/level/Level.h"
#include "mc/world/level/PlayerListManager.h"
#include "mc/world/level/PlayerLocationReceiver.h"

namespace dph::win {
namespace {

constexpr std::size_t MaxUiNodes       = 4096;
constexpr std::size_t MaxUiDepth       = 32;
constexpr float       DegreesToRadians = 0.01745329251994329577f;

std::uint8_t colorChannel(float value) noexcept {
    float const clamped = std::clamp(value, 0.0f, 1.0f);
    return static_cast<std::uint8_t>(clamped * 255.0f + 0.5f);
}

dph::MarkerColor toMarkerColor(mce::Color const& color) noexcept {
    return {colorChannel(color.r), colorChannel(color.g), colorChannel(color.b), colorChannel(color.a)};
}

RectangleArea makeRectangle(float x, float y, float width, float height) {
    RectangleArea result{};
    result._x0 = x;
    result._x1 = x + width;
    result._y0 = y;
    result._y1 = y + height;
    return result;
}

std::shared_ptr<UIControl>
findLocatorControl(std::shared_ptr<UIControl> const& node, std::size_t& visited, std::size_t depth) {
    if (!node || depth > MaxUiDepth || visited++ >= MaxUiNodes) {
        return {};
    }

    std::string const& name = node->mName.get();
    if (name.find("locator_bar") != std::string::npos && node->mIsVisibleInTree) {
        auto const& size = node->mSize.get();
        if (size.x > 24.0f && size.y > 0.0f) {
            return node;
        }
    }

    auto const& children = node->mChildren.get();
    for (auto const& child : children) {
        if (auto found = findLocatorControl(child, visited, depth + 1)) {
            return found;
        }
    }
    return {};
}

bool getLocatorBounds(ScreenView& screenView, dph::Rect& output) {
    if (!screenView.mVisualTree) {
        return false;
    }

    auto const& root = screenView.mVisualTree->mRootControl;
    if (!root) {
        return false;
    }

    std::size_t visited = 0;
    auto const  locator = findLocatorControl(root, visited, 0);
    if (!locator) {
        return false;
    }

    auto const& position = locator->mCachedPosition.get();
    auto const& size     = locator->mSize.get();
    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(size.x) || !std::isfinite(size.y)
        || size.x <= 24.0f || size.y <= 0.0f) {
        return false;
    }

    output = dph::Rect{position.x, position.y, size.x, size.y};
    return true;
}

bool updateSkinCache(
    dph::DynamicPlayerHeadOverlay& overlay,
    Player&                        player,
    std::int64_t                   actorId,
    std::uint64_t                  frame
) {
    SerializedSkinRef* skinRef = player.mSkin.get();
    if (skinRef == nullptr) {
        return false;
    }
    auto skinOwner = skinRef->mSkinImpl.get();
    if (!skinOwner) {
        return false;
    }

    SerializedSkinImpl& implementation = skinOwner->mObject;
    SkinImage&          image          = implementation.mSkinImage.get();
    if (image.imageFormat != mce::ImageFormat::RGBA8Unorm) {
        return false;
    }

    dph::SkinImageView const view{image.mImageBytes.data(), image.mImageBytes.size(), image.mWidth, image.mHeight};
    return overlay.updatePlayerSkin(actorId, view, frame);
}

void drawHeadMarker(MinecraftUIRenderContext& renderer, dph::HeadMarkerDrawCommand const& marker) {
    if (marker.headPixels == nullptr || !marker.placement.visible) {
        return;
    }

    float const faceSize  = marker.placement.faceSize;
    float const border    = std::max(1.0f, marker.placement.ringThickness);
    float const outerSize = faceSize + border * 2.0f;
    float const left      = marker.placement.centerX - faceSize * 0.5f;
    float const top       = marker.placement.centerY - faceSize * 0.5f;

    auto const&      ring = marker.ringColor;
    mce::Color const ringColor(ring.r, ring.g, ring.b, ring.a);
    auto const       ringRect = makeRectangle(
        marker.placement.centerX - outerSize * 0.5f,
        marker.placement.centerY - outerSize * 0.5f,
        outerSize,
        outerSize
    );
    renderer.drawRectangle(
        ringRect,
        ringColor,
        1.0f,
        std::max(1, static_cast<int>(std::round(marker.placement.ringThickness)))
    );

    // The shared extractor expands every original 8x8 face pixel to an 8x8
    // block in its 64x64 RGBA buffer. Sampling each block's center preserves
    // crisp pixel-art skin details without a temporary texture allocation.
    constexpr std::size_t TextureSize = 64;
    constexpr std::size_t Upscale     = 8;
    constexpr float       PixelScale  = 1.0f / 8.0f;
    float const           pixelSize   = faceSize * PixelScale;

    for (std::size_t y = 0; y < 8; ++y) {
        for (std::size_t x = 0; x < 8; ++x) {
            std::size_t const  sourceX      = x * Upscale + Upscale / 2;
            std::size_t const  sourceY      = y * Upscale + Upscale / 2;
            std::size_t const  sourceOffset = (sourceY * TextureSize + sourceX) * 4;
            auto const&        pixels       = *marker.headPixels;
            std::uint8_t const alpha        = pixels[sourceOffset + 3];
            if (alpha == 0) {
                continue;
            }

            mce::Color const
                        pixelColor(pixels[sourceOffset + 0], pixels[sourceOffset + 1], pixels[sourceOffset + 2], 255);
            float const pixelX = left + static_cast<float>(x) * pixelSize;
            float const pixelY = top + static_cast<float>(y) * pixelSize;
            renderer.fillRectangle(
                makeRectangle(pixelX, pixelY, pixelSize + 0.15f, pixelSize + 0.15f),
                pixelColor,
                static_cast<float>(alpha) / 255.0f
            );
        }
    }
}

} // namespace

class DynamicPlayerHeadsMod {
public:
    static DynamicPlayerHeadsMod& getInstance() {
        static DynamicPlayerHeadsMod instance;
        return instance;
    }

    DynamicPlayerHeadsMod() : mSelf(*ll::mod::NativeMod::current()) {}

    bool load() {
        getSelf().getLogger().info("Dynamic Player Heads: Windows client adapter for LeviLamina 26.60.14");
        mListener = ll::event::EventBus::getInstance().emplaceListener<ll::event::AfterUIRenderEvent>(
            [this](ll::event::AfterUIRenderEvent& event) {
                if (mEnabled.load(std::memory_order_relaxed)) {
                    render(event);
                }
            }
        );
        return static_cast<bool>(mListener);
    }

    bool enable() {
        mEnabled.store(true, std::memory_order_relaxed);
        return true;
    }

    bool disable() {
        mEnabled.store(false, std::memory_order_relaxed);
        mOverlay.clear();
        return true;
    }

    bool unload() {
        mEnabled.store(false, std::memory_order_relaxed);
        if (mListener) {
            ll::event::EventBus::getInstance().removeListener(mListener);
            mListener.reset();
        }
        mOverlay.clear();
        return true;
    }

private:
    ll::mod::NativeMod& getSelf() const { return mSelf; }

    void render(ll::event::AfterUIRenderEvent& event) {
        auto&            renderer = event.uiRenderContext();
        IClientInstance& client   = renderer.mClient;
        if (!client.hasLevel()) {
            return;
        }

        ClientLevel* clientLevel = client.getLevel();
        LocalPlayer* localPlayer = client.getLocalPlayer();
        if (clientLevel == nullptr || localPlayer == nullptr) {
            return;
        }

        Level&    level = *clientLevel;
        dph::Rect locatorBounds{};
        if (!getLocatorBounds(event.screenView(), locatorBounds)) {
            return;
        }

        auto  listManager = level.getPlayerListManager();
        auto* receiver    = listManager->mPlayerLocationReceiver.get().get();
        if (receiver == nullptr) {
            return;
        }

        std::unordered_map<std::int64_t, dph::MarkerColor> serverColors;
        auto const&                                        playerEntries = listManager->mPlayerList.get();
        serverColors.reserve(playerEntries.size());
        for (auto const& [uuid, entry] : playerEntries) {
            (void)uuid;
            auto const& actorId         = entry.mId.get();
            serverColors[actorId.rawID] = toMarkerColor(entry.mColor.get());
        }

        ++mFrame;
        auto const& positions = receiver->mCurrentPlayerLocationData.get();
        for (auto const& [actorId, optionalPosition] : positions) {
            std::int64_t const key   = actorId.rawID;
            auto const         color = serverColors.find(key);

            dph::WaypointUpdate update;
            update.actorId = key;
            update.frame   = mFrame;

            if (!optionalPosition || color == serverColors.end()) {
                update.visible = false;
                mOverlay.applyWaypointUpdate(update);
                continue;
            }

            auto const& position = *optionalPosition;
            update.position      = dph::Vec3{position.x, position.y, position.z};
            update.color         = color->second;
            update.visible       = true;
            mOverlay.applyWaypointUpdate(update);

            if (Player* player = level.getPlayer(actorId)) {
                updateSkinCache(mOverlay, *player, key, mFrame);
            }
        }

        auto const&     localPosition = localPlayer->getPosition();
        auto const&     localRotation = localPlayer->getRotation();
        constexpr float horizontalFov = dph::DefaultHorizontalFov;
        float const     cameraYaw     = localRotation.y * DegreesToRadians;

        dph::LocatorOverlaySettings settings;
        settings.horizontalFovRadians        = horizontalFov;
        settings.showCardinals               = false;
        dph::LocatorOverlayFrame const frame = mOverlay.buildFrame(
            locatorBounds,
            dph::Vec3{localPosition.x, localPosition.y, localPosition.z},
            cameraYaw,
            settings
        );

        for (auto const& marker : frame.markers) {
            drawHeadMarker(renderer, marker);
        }

        mOverlay.prune(mFrame, 6);
    }

    ll::mod::NativeMod&           mSelf;
    std::atomic_bool              mEnabled{false};
    std::uint64_t                 mFrame{0};
    ll::event::ListenerPtr        mListener;
    dph::DynamicPlayerHeadOverlay mOverlay;
};

} // namespace dph::win

LL_REGISTER_MOD(dph::win::DynamicPlayerHeadsMod, dph::win::DynamicPlayerHeadsMod::getInstance());
