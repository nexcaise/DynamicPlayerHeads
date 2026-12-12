#include "dph/android/AndroidMod.h"

#include <chrono>
#include <string>
#include <string_view>

#include "minsa/api/Minsa.h"

#include "dph/android/Log.h"
#include "dph/android/OverlayRenderer.h"

namespace dph::android {

namespace {

constexpr std::string_view ModuleId  = "dynamic-player-heads";
constexpr std::string_view GameLib   = "libminecraftpe.so";
constexpr auto             PollEvery = std::chrono::milliseconds(200);
constexpr auto             GiveUpAt  = std::chrono::seconds(120);

using FinishFn = void (*)(void*);

/// Original HUD finish function, set by the hook; global because the detour is a free function.
FinishFn finishOriginal = nullptr;

void finishDetour(void* renderContext) {
    OverlayRenderer::getInstance().frame(renderContext);
    if (finishOriginal != nullptr) {
        finishOriginal(renderContext);
    }
}

} // namespace

AndroidPlayerHeads& AndroidPlayerHeads::getInstance() {
    static AndroidPlayerHeads instance;
    return instance;
}

void AndroidPlayerHeads::start() {
    if (mStarted) {
        return;
    }
    mStarted = true;

    minsa::modmenu::ModuleInfo module;
    module.moduleId        = std::string{ModuleId};
    module.displayName     = "Dynamic Player Heads";
    module.description     = "Replaces locator-bar dots with live player skin heads.";
    module.modId           = std::string{ModuleId};
    module.defaultEnabled  = true;
    module.hideInHudEditor = true;
    module.onToggle        = [](std::string_view, bool enabled) {
        OverlayRenderer::getInstance().setEnabled(enabled);
        if (!enabled) {
            OverlayRenderer::getInstance().reset();
        }
    };
    if (!minsa::modmenu::registerModule(std::move(module))) {
        log().error("Could not register Dynamic Player Heads in the Minsa Mod Menu.");
    }

    mWorker = std::thread([this] { bootstrap(); });
}

void AndroidPlayerHeads::stop() {
    if (!mStarted) {
        return;
    }
    mStarted = false;
    {
        std::lock_guard lock(mMutex);
        mStopping.store(true, std::memory_order_release);
    }
    mWake.notify_all();
    if (mWorker.joinable()) {
        mWorker.join();
    }

    OverlayRenderer::getInstance().setEnabled(false);
    if (mHookInstalled) {
        minsa::memory::unhook(mHookTarget, reinterpret_cast<minsa::memory::Address>(&finishDetour));
        mHookInstalled = false;
        finishOriginal = nullptr;
    }
    OverlayRenderer::getInstance().reset();
    OverlayRenderer::getInstance().shutdownUi();
    minsa::modmenu::unregisterModule(ModuleId);
}

/// Waits (up to GiveUpAt) until libminecraftpe.so is mapped into the process.
bool AndroidPlayerHeads::waitForGame() {
    auto const deadline = std::chrono::steady_clock::now() + GiveUpAt;
    std::unique_lock lock(mMutex);
    while (!mStopping.load(std::memory_order_acquire)) {
        if (minsa::memory::moduleBase(GameLib) != 0) {
            return true;
        }
        if (std::chrono::steady_clock::now() >= deadline) {
            return false;
        }
        mWake.wait_for(lock, PollEvery);
    }
    return false;
}

bool AndroidPlayerHeads::installHook() {
    mHookTarget = mGame.hudFinishAddress();
    int const result = minsa::memory::hook(
        mHookTarget,
        reinterpret_cast<minsa::memory::Address>(&finishDetour),
        reinterpret_cast<minsa::memory::Address*>(&finishOriginal),
        minsa::memory::HookPriority::Lowest
    );
    mHookInstalled = result == 0;
    return mHookInstalled;
}

void AndroidPlayerHeads::bootstrap() {
    if (!waitForGame()) {
        if (!mStopping.load(std::memory_order_acquire)) {
            log().error("{} was not loaded within {}s. The HUD hook was not installed.", GameLib, GiveUpAt.count());
        }
        return;
    }

    if (!mGame.resolve()) {
        std::string const failed = mGame.failedSignature() != nullptr ? mGame.failedSignature() : "?";
        log().error("Required 1.26.70 game signature '{}' was not found. The HUD hook was not installed.", failed);
        return;
    }
    OverlayRenderer::getInstance().setGameApi(mGame);

    if (!installHook()) {
        log().error("Could not install the Android HUD finish hook.");
        return;
    }
    log().info("Dynamic Player Heads loaded for Bedrock 1.26.70 ARM64 (Minsa {}).", minsa::version().toString());
}

} // namespace dph::android

// Library lifecycle (Minsa mods have no Preloader PL_REGISTER_MOD entry point).
__attribute__((constructor)) static void dphOnLoad() { dph::android::AndroidPlayerHeads::getInstance().start(); }

__attribute__((destructor)) static void dphOnUnload() { dph::android::AndroidPlayerHeads::getInstance().stop(); }
