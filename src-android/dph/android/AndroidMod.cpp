#include "dph/android/AndroidMod.h"

#include <string>
#include <string_view>

#include "pl/ModMenu.hpp"
#include "pl/memory/Hook.hpp"

#include "dph/android/OverlayRenderer.h"

namespace dph::android {

namespace {

constexpr std::string_view ModuleId = "dynamic-player-heads";

using FinishFn = void (*)(void*);

/// Original HUD finish function, set by the hook; global because the detour is a free function.
FinishFn finishOriginal = nullptr;
/// RAII owner of the installed HUD hook.
pl::memory::HookHandle finishHook;

void finishDetour(void* renderContext) {
    OverlayRenderer::getInstance().render(renderContext);
    if (finishOriginal != nullptr) {
        finishOriginal(renderContext);
    }
}

} // namespace

AndroidPlayerHeads& AndroidPlayerHeads::getInstance() {
    static AndroidPlayerHeads instance;
    return instance;
}

bool AndroidPlayerHeads::load(pl::mod::ModContext& context) {
    bool const registered = pl::modmenu::ModuleBuilder(std::string{ModuleId}, "Dynamic Player Heads")
                                .description("Replaces locator-bar dots with live player skin heads.")
                                .modId(context.id())
                                .defaultEnabled(true)
                                .hideInHudEditor(true)
                                .onToggle([](std::string_view, bool enabled) {
                                    OverlayRenderer::getInstance().setEnabled(enabled);
                                    if (!enabled) {
                                        OverlayRenderer::clearScreen();
                                    }
                                })
                                .registerModule();
    if (!registered) {
        context.logger().error("Could not register Dynamic Player Heads in Preloader Mod Menu.");
        return false;
    }

    if (!mGame.resolve()) {
        std::string const failed = mGame.failedSignature() != nullptr ? mGame.failedSignature() : "?";
        context.logger().error(
            "Required 1.26.70 game signature '" + failed + "' was not found (or is ambiguous). The HUD hook was not installed."
        );
        return false;
    }
    OverlayRenderer::getInstance().setGameApi(mGame);

    context.logger().info("Dynamic Player Heads Android adapter loaded for Bedrock 1.26.70 ARM64.");
    return true;
}

bool AndroidPlayerHeads::enable(pl::mod::ModContext& context) {
    OverlayRenderer::getInstance().setEnabled(true);
    if (!finishHook.installed()) {
        finishHook = pl::memory::HookHandle(
            reinterpret_cast<void*>(mGame.hudFinishAddress()),
            reinterpret_cast<void*>(finishDetour),
            reinterpret_cast<void**>(&finishOriginal),
            pl::memory::HookPriority::Lowest
        );
    }
    if (!finishHook.installed()) {
        context.logger().error("Could not install the Android HUD finish hook.");
        return false;
    }
    return true;
}

bool AndroidPlayerHeads::disable(pl::mod::ModContext&) {
    OverlayRenderer::getInstance().setEnabled(false);
    finishHook.reset();
    finishOriginal = nullptr;
    OverlayRenderer::getInstance().reset();
    return true;
}

bool AndroidPlayerHeads::unload(pl::mod::ModContext& context) {
    disable(context);
    pl::modmenu::unregisterModule(ModuleId);
    return true;
}

} // namespace dph::android

PL_REGISTER_MOD(dph::android::AndroidPlayerHeads, dph::android::AndroidPlayerHeads::getInstance());
