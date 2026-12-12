#pragma once

#include <atomic>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "minsa/api/Minsa.h"

#include "dph/android/GameApi.h"
#include "dph/core/LocatorOverlay.h"

namespace dph::android {

/// Reads nearby players from game memory, keeps their head pixels up to date and draws the
/// locator-bar head + ring overlay through Minsa's UI runtime once per HUD frame.
///
/// Drawing goes through a Minsa JSON-UI custom element (`dph_locator`) so that the overlay and
/// Minsa's own Mod Menu are rendered by the same `minsa::ui::renderFrame()` call.
///
/// Render-thread only, except for setEnabled() and setGameApi().
class OverlayRenderer {
public:
    static OverlayRenderer& getInstance();

    /// Gives the renderer the resolved game functions. Must precede frame().
    void setGameApi(GameApi const& api);

    void setEnabled(bool enabled) noexcept;

    /// Builds and draws one frame. `renderContext` is the hooked MinecraftUIRenderContext. Safe to
    /// call re-entrantly (nested calls are ignored).
    void frame(void* renderContext);

    /// Drops all cached players and head pixels.
    void reset();

    /// Removes the custom element from Minsa's document. Call when the mod unloads.
    void shutdownUi();

private:
    /// Per-player bookkeeping.
    struct PlayerState {
        std::uint64_t nextSkinCheck = 0;
        std::uint64_t lastSeenFrame = 0;
    };

    OverlayRenderer() = default;

    bool ensureUi();
    bool querySurfacePixels(float& width, float& height) const;
    void collectPlayers(void* localPlayer, std::vector<void*> const& actors);
    void pruneStale();
    /// Custom element callback: draws mMarkers with `ctx`.
    void drawMarkers(minsa::ui::Context& ctx) const;

    GameApi                                         mGame;
    std::atomic_bool                                mHasGame{false};
    DynamicPlayerHeadOverlay                        mOverlay;
    std::unordered_map<std::int64_t, PlayerState>   mPlayers;
    std::vector<HeadMarkerDrawCommand>              mMarkers; // valid until the next buildFrame()
    float                                           mScale = 1.0f;
    bool                                            mUiRegistered = false;
    bool                                            mUiWarned     = false;
    bool                                            mRenderWarned = false;
    std::uint64_t                                   mFrame = 0;
    std::atomic_bool                                mEnabled{true};
    std::atomic_bool                                mInsideFrame{false};
};

} // namespace dph::android
