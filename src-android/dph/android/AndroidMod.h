#pragma once

#include "pl/Mod.hpp"

#include "dph/android/GameApi.h"

namespace dph::android {

/// Preloader entry point: registers the Mod Menu module, resolves the game
/// functions and installs/removes the HUD hook.
class AndroidPlayerHeads {
public:
    static AndroidPlayerHeads& getInstance();

    bool load(pl::mod::ModContext& context);
    bool enable(pl::mod::ModContext& context);
    bool disable(pl::mod::ModContext& context);
    bool unload(pl::mod::ModContext& context);

private:
    GameApi mGame;
};

} // namespace dph::android
