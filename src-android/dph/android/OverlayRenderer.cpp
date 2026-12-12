#include "dph/android/OverlayRenderer.h"

#include <EGL/egl.h>
#include <GLES3/gl3.h>

#include <algorithm>
#include <cmath>

#include "dph/android/GameMemory.h"
#include "dph/android/Log.h"

namespace dph::android {

namespace {

constexpr char const* CustomRendererName = "dph_locator";
constexpr char const* DocumentJson       = R"({"type":"custom","renderer":"dph_locator"})";

constexpr float DegreesToRadians = 0.01745329251994329577f;
constexpr float MinBarWidth      = 80.0f;
constexpr float DefaultBarWidth  = 180.0f;
constexpr float MaxBarWidth      = 360.0f;
constexpr float BarWidthFraction = 0.65f;
constexpr float BarBottomOffset  = 34.0f;
constexpr float BarHeight        = 5.0f;
constexpr float RingThickness    = 1.5f;

/// Overlay coordinates are expressed in "GUI units"; one unit is `scale` framebuffer pixels.
/// The surface is roughly 360 units tall, which matches the usual phone GUI scale.
constexpr float TargetSurfaceHeight = 360.0f;

/// Frames before a player that is no longer reported is dropped.
constexpr std::uint64_t KeepFrames = 8;
/// Skins change rarely, so they are re-read at this interval instead of every frame.
constexpr std::uint64_t SkinRecheckFrames = 30;
/// The server's locator color is not exposed on Android, so a neutral ring is used.
constexpr MarkerColor RingColor{255, 255, 255, 255};

/// Vanilla's locator bar is a short, bottom-middle HUD control. The bar is approximated from the
/// HUD surface size (in GUI units).
Rect locatorBarRect(float surfaceWidth, float surfaceHeight) noexcept {
    float const width =
        std::clamp(std::min(DefaultBarWidth, surfaceWidth * BarWidthFraction), MinBarWidth, MaxBarWidth);
    return {(surfaceWidth - width) * 0.5f, std::max(0.0f, surfaceHeight - BarBottomOffset), width, BarHeight};
}

minsa::ui::Color toColor(std::uint8_t r, std::uint8_t g, std::uint8_t b, std::uint8_t a) noexcept {
    constexpr float k = 1.0f / 255.0f;
    return {static_cast<float>(r) * k, static_cast<float>(g) * k, static_cast<float>(b) * k, static_cast<float>(a) * k};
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

/// Fills the pixel-aligned rectangle [x0, x1) x [y0, y1).
void fillRect(minsa::ui::Context& ctx, float x0, float y0, float x1, float y1, minsa::ui::Color const& color) {
    if (x1 > x0 && y1 > y0) {
        ctx.rect({x0, y0, x1 - x0, y1 - y0}, color);
    }
}

} // namespace

OverlayRenderer& OverlayRenderer::getInstance() {
    static OverlayRenderer instance;
    return instance;
}

void OverlayRenderer::setGameApi(GameApi const& api) {
    mGame = api;
    mHasGame.store(true, std::memory_order_release);
}

void OverlayRenderer::setEnabled(bool enabled) noexcept { mEnabled.store(enabled, std::memory_order_release); }

void OverlayRenderer::reset() {
    mOverlay.clear();
    mPlayers.clear();
    mMarkers.clear();
}

void OverlayRenderer::shutdownUi() {
    if (!mUiRegistered) {
        return;
    }
    if (auto* document = minsa::ui::document()) {
        document->unregisterCustomElementRenderer(CustomRendererName);
        document->clear();
    }
    mUiRegistered = false;
}

/// Registers the custom element and attaches Minsa's GL backend. Returns false while Minsa's UI
/// is not usable (the next frame retries).
bool OverlayRenderer::ensureUi() {
    if (!mUiRegistered) {
        auto* document = minsa::ui::document();
        if (document == nullptr) {
            return false;
        }
        document->registerCustomElementRenderer(CustomRendererName, [this](minsa::ui::CustomElementRenderContext& c) {
            drawMarkers(c.ui);
        });
        std::string error;
        if (!document->loadJson(DocumentJson, &error)) {
            log().error("Could not load the overlay document: {}", error);
            document->unregisterCustomElementRenderer(CustomRendererName);
            return false;
        }
        mUiRegistered = true;
    }
    if (!minsa::ui::isGraphicsInitialized() && !minsa::ui::attachOpenGL()) {
        if (!mUiWarned) {
            mUiWarned = true;
            log().warn("Minsa could not attach OpenGL yet: {}", minsa::ui::lastError());
        }
        return false;
    }
    return true;
}

/// Size of the current drawable in physical pixels.
bool OverlayRenderer::querySurfacePixels(float& width, float& height) const {
    EGLDisplay const display = eglGetCurrentDisplay();
    EGLSurface const surface = eglGetCurrentSurface(EGL_DRAW);
    EGLint           w = 0, h = 0;
    if (display != EGL_NO_DISPLAY && surface != EGL_NO_SURFACE && eglQuerySurface(display, surface, EGL_WIDTH, &w)
        && eglQuerySurface(display, surface, EGL_HEIGHT, &h) && w > 0 && h > 0) {
        width  = static_cast<float>(w);
        height = static_cast<float>(h);
        return true;
    }
    GLint viewport[4]{};
    glGetIntegerv(GL_VIEWPORT, viewport);
    if (viewport[2] > 0 && viewport[3] > 0) {
        width  = static_cast<float>(viewport[2]);
        height = static_cast<float>(viewport[3]);
        return true;
    }
    return false;
}

void OverlayRenderer::frame(void* renderContext) {
    if (renderContext == nullptr || !mHasGame.load(std::memory_order_acquire)) {
        return;
    }
    ScopedFlag const guard{mInsideFrame};
    if (!guard) {
        return;
    }

    mMarkers.clear();
    if (!ensureUi()) {
        return;
    }

    float widthPx = 0.0f, heightPx = 0.0f;
    if (!querySurfacePixels(widthPx, heightPx)) {
        return;
    }
    mScale = std::max(1.0f, std::round(heightPx / TargetSurfaceHeight));

    // While disabled the markers stay empty, but renderFrame() still runs so that Minsa's Mod Menu
    // (which is what re-enables the module) keeps drawing.
    if (mEnabled.load(std::memory_order_acquire)) {
        void* const client      = readField<void*>(renderContext, layout::UiRenderClient);
        void* const localPlayer = client ? mGame.getLocalPlayer(client) : nullptr;
        void const* level       = readField<void const*>(localPlayer, layout::ActorLevel);
        if (level != nullptr) {
            ++mFrame;
            collectPlayers(localPlayer, mGame.getRuntimeActorList(level));

            LocatorOverlaySettings settings;
            settings.ringThickness = RingThickness;
            settings.showCardinals = false;

            auto overlay = mOverlay.buildFrame(
                locatorBarRect(widthPx / mScale, heightPx / mScale),
                actorPosition(localPlayer),
                actorRotation(localPlayer).y * DegreesToRadians,
                settings
            );
            mMarkers = std::move(overlay.markers);
            pruneStale();
        }
    }

    if (!minsa::ui::renderFrame(widthPx, heightPx) && !mRenderWarned) {
        mRenderWarned = true;
        log().warn("minsa::ui::renderFrame failed: {}", minsa::ui::lastError());
    }
    mMarkers.clear(); // head pointers are only valid until the next buildFrame()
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

        PlayerState& state = mPlayers[actorId];
        state.lastSeenFrame = mFrame;
        if (mFrame < state.nextSkinCheck) {
            mOverlay.touchPlayerSkin(actorId, mFrame);
            continue;
        }

        if (auto const skin = activeSkinImage(actor); skin.rgba != nullptr) {
            mOverlay.updatePlayerSkin(actorId, skin, mFrame);
            state.nextSkinCheck = mFrame + SkinRecheckFrames;
        } else {
            // The skin is not ready yet; retry on the next frame.
            mOverlay.touchPlayerSkin(actorId, mFrame);
        }
    }
}

/// Draws the ring and the 8x8 face of every marker. Minsa's GL backend has no texture upload path,
/// so each head is drawn as horizontal runs of equally colored face texels.
void OverlayRenderer::drawMarkers(minsa::ui::Context& ctx) const {
    constexpr std::uint32_t Cells = FaceSize;

    for (auto const& marker : mMarkers) {
        if (marker.headPixels == nullptr) {
            continue;
        }
        float const size  = marker.placement.faceSize * mScale;
        float const left  = std::round(marker.placement.centerX * mScale - size * 0.5f);
        float const top   = std::round(marker.placement.centerY * mScale - size * 0.5f);
        float const right = left + std::max(1.0f, std::round(size));
        float const bottom = top + std::max(1.0f, std::round(size));
        float const ring  = std::max(1.0f, std::round(RingThickness * mScale));

        auto const ringColor = toColor(marker.ringColor.r, marker.ringColor.g, marker.ringColor.b, marker.ringColor.a);
        fillRect(ctx, left - ring, top - ring, right + ring, top, ringColor);       // top
        fillRect(ctx, left - ring, bottom, right + ring, bottom + ring, ringColor); // bottom
        fillRect(ctx, left - ring, top, left, bottom, ringColor);                   // left
        fillRect(ctx, right, top, right + ring, bottom, ringColor);                 // right

        float const cell = (right - left) / static_cast<float>(Cells);
        auto const  texel = [&](std::uint32_t cx, std::uint32_t cy) {
            // The 64x64 head is an 8x upscale of the 8x8 face; sample the middle of each block.
            std::size_t const x = static_cast<std::size_t>(cx) * HeadUpscale + HeadUpscale / 2;
            std::size_t const y = static_cast<std::size_t>(cy) * HeadUpscale + HeadUpscale / 2;
            return marker.headPixels->data() + (y * HeadTextureSize + x) * 4;
        };

        for (std::uint32_t cy = 0; cy < Cells; ++cy) {
            float const y0 = std::round(top + cell * static_cast<float>(cy));
            float const y1 = std::round(top + cell * static_cast<float>(cy + 1));
            for (std::uint32_t cx = 0; cx < Cells;) {
                std::uint8_t const* const first = texel(cx, cy);
                std::uint32_t             end   = cx + 1;
                while (end < Cells && std::equal(first, first + 4, texel(end, cy))) {
                    ++end;
                }
                if (first[3] != 0) {
                    float const x0 = std::round(left + cell * static_cast<float>(cx));
                    float const x1 = std::round(left + cell * static_cast<float>(end));
                    fillRect(ctx, x0, y0, x1, y1, toColor(first[0], first[1], first[2], first[3]));
                }
                cx = end;
            }
        }
    }
}

void OverlayRenderer::pruneStale() {
    mOverlay.prune(mFrame, KeepFrames);
    std::erase_if(mPlayers, [this](auto const& entry) {
        return isStale(mFrame, entry.second.lastSeenFrame, KeepFrames);
    });
}

} // namespace dph::android
