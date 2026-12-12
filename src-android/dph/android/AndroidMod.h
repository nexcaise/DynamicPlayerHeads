#pragma once

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

#include "minsa/api/memory/Memory.h"

#include "dph/android/GameApi.h"

namespace dph::android {

/// Minsa-hosted mod: registers the Mod Menu module, resolves the game functions and installs the
/// HUD hook. There is no Preloader involved; the lifecycle is the library's own load/unload.
class AndroidPlayerHeads {
public:
    static AndroidPlayerHeads& getInstance();

    /// Called when the library is loaded. Returns immediately: the game hook is installed on a
    /// worker thread as soon as libminecraftpe.so is mapped.
    void start();

    /// Called when the library is unloaded.
    void stop();

private:
    void bootstrap();
    bool installHook();
    bool waitForGame();

    GameApi                    mGame;
    minsa::memory::Address     mHookTarget = 0;
    std::thread                mWorker;
    std::mutex                 mMutex;
    std::condition_variable    mWake;
    std::atomic_bool           mStopping{false};
    bool                       mStarted      = false;
    bool                       mHookInstalled = false;
};

} // namespace dph::android
