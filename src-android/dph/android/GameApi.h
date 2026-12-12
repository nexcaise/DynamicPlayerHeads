#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace dph::android {

/// Game functions resolved from libminecraftpe.so by byte signature (Minsa signature scanner).
class GameApi {
public:
    using GetLocalPlayerFn   = void* (*)(void*);
    using ActorIsPlayerFn    = bool (*)(void*);
    using RuntimeActorListFn = std::vector<void*> (*)(void const*);

    /// Resolves every signature. Returns false (leaving the API unusable) if any is missing.
    [[nodiscard]] bool resolve();

    [[nodiscard]] void*              getLocalPlayer(void* client) const { return mGetLocalPlayer(client); }
    [[nodiscard]] bool               isPlayer(void* actor) const { return mActorIsPlayer(actor); }
    [[nodiscard]] std::vector<void*> getRuntimeActorList(void const* level) const { return mRuntimeActorList(level); }

    /// Name of the first signature that was missing or ambiguous after a failed resolve(), else nullptr.
    [[nodiscard]] char const* failedSignature() const noexcept { return mFailedSignature; }

    /// Address of the HUD "finish" function that is hooked to draw the overlay.
    [[nodiscard]] std::uintptr_t hudFinishAddress() const noexcept { return mHudFinish; }

private:
    GetLocalPlayerFn   mGetLocalPlayer   = nullptr;
    ActorIsPlayerFn    mActorIsPlayer    = nullptr;
    RuntimeActorListFn mRuntimeActorList = nullptr;
    std::uintptr_t     mHudFinish        = 0;
    char const*        mFailedSignature  = nullptr;
};

} // namespace dph::android
