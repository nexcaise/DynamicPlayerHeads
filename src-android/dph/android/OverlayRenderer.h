#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "pl/ModMenu.hpp"

#include "dph/android/GameApi.h"
#include "dph/core/LocatorOverlay.h"

namespace dph::android {

/// Reads nearby players from game memory, keeps their head textures up to date and
/// submits the locator-bar head + ring overlay to Preloader's Mod Menu each HUD frame.
///
/// Render-thread only, except for setEnabled().
class OverlayRenderer {
public:
    static OverlayRenderer& getInstance();

    /// Gives the renderer the resolved game functions. Must precede render().
    void setGameApi(GameApi const& api) { mGame = api; }

    void setEnabled(bool enabled) noexcept;

    /// Builds and submits one frame of the overlay. `renderContext` is the hooked
    /// MinecraftUIRenderContext. Safe to call re-entrantly (nested calls are ignored).
    void render(void* renderContext);

    /// Drops all cached players/textures and removes the overlay from the screen.
    void reset();

    /// Removes the overlay from the screen without dropping caches.
    static void clearScreen();

private:
    /// Per-player GPU texture bookkeeping.
    struct PlayerTexture {
        std::string   imageId;
        std::uint64_t uploadedRevision = 0;
        std::uint64_t nextSkinCheck    = 0;
        std::uint64_t lastSeenFrame    = 0;
    };

    OverlayRenderer() = default;

    void               collectPlayers(void* localPlayer, std::vector<void*> const& actors);
    void               emitMarker(HeadMarkerDrawCommand const& marker);
    std::string const* ensureTexture(HeadMarkerDrawCommand const& marker);
    void               pruneStale();

    GameApi                                         mGame;
    DynamicPlayerHeadOverlay                        mOverlay;
    std::unordered_map<std::int64_t, PlayerTexture> mTextures;
    std::vector<pl::modmenu::DrawCommand>           mCommands; // reused every frame
    std::uint64_t                                   mFrame = 0;
    std::atomic_bool                                mEnabled{true};
    std::atomic_bool                                mInsideRender{false};
};

} // namespace dph::android
