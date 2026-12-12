#include "dph/android/GameApi.h"

#include "minsa/api/memory/Signature.h"

namespace dph::android {

namespace {

inline constexpr std::string_view GameLibrary = "libminecraftpe.so";

inline constexpr std::string_view SigGetLocalPlayer =
    "? ? ? D1 ? ? ? A9 ? ? ? F9 ? ? ? 91 53 D0 3B D5 E8 03 00 AA ? ? ? 91 ? ? ? F9 ? ? ? 91 ? ? ? F8 "
    "? ? ? ? ? ? ? 91 ? ? ? ? ? ? ? 36 ? ? ? 91 ? ? ? 52 ? ? ? ? ? ? ? ? E0 03 1F AA ? ? ? F9 ? ? ? "
    "F8 1F 01 09 EB ? ? ? 54 ? ? ? A9 ? ? ? F9 ? ? ? 91 C0 03 5F D6 ? ? ? ? C0 03 5F D6 C0 03 5F D6 ? "
    "? ? A9 ? ? ? F9";

inline constexpr std::string_view SigActorIsPlayer =
    "? ? ? F9 ? ? ? 52 ? ? ? 72 ? ? ? A9 08 01 0B CB ? ? ? D3 ? ? ? 51 0C 01 0A 8A ? ? ? B9 6B 0D 0C "
    "8B ? ? ? F9 ? ? ? F9 ? ? ? B1 ? ? ? 54 8B 15 0B 8B ? ? ? B9 BF 01 0A 6B ? ? ? 54 ? ? ? F9 7F 01 "
    "09 EB ? ? ? 54 ? ? ? F9 ? ? ? B4 ? ? ? A9 ? ? ? D3 6B 01 09 CB 5F 0D 8B EB ? ? ? 54 ? ? ? F8 ? ? "
    "? B4 ? ? ? 92 ? ? ? 12 ? ? ? 92 ? ? ? B8 28 01 08 4A ? ? ? 12 1F 01 09 6B E0 27 9F 1A C0 03 5F "
    "D6 E0 03 1F 2A C0 03 5F D6 ? ? ? D1 ? ? ? FD ? ? ? A9 ? ? ? A9 ? ? ? A9 ? ? ? 91 56 D0 3B D5";

inline constexpr std::string_view SigRuntimeActorList =
    "? ? ? F9 ? ? ? ? ? ? ? F9 ? ? ? B4 ? ? ? 39 ? ? ? 36 ? ? ? F9 C0 03 5F D6 ? ? ? ? ? ? ? 52 ? ? ? "
    "F9 ? ? ? 72 ? ? ? B9 ? ? ? F9";

inline constexpr std::string_view SigHudFinish =
    "? ? ? A9 ? ? ? A9 ? ? ? A9 ? ? ? A9 ? ? ? A9 FD 03 00 91 ? ? ? F9 ? ? ? 1E";

std::uintptr_t findSignature(std::string_view signature) {
    return minsa::memory::resolveSignature(GameLibrary, signature);
}

} // namespace

bool GameApi::resolve() {
    mFailedSignature = nullptr;

    struct Entry {
        char const*      name;
        std::string_view signature;
        std::uintptr_t   address = 0;
    };
    Entry entries[] = {
        {"getLocalPlayer", SigGetLocalPlayer},
        {"actorIsPlayer", SigActorIsPlayer},
        {"runtimeActorList", SigRuntimeActorList},
        {"hudFinish", SigHudFinish},
    };
    for (auto& entry : entries) {
        entry.address = findSignature(entry.signature);
        if (entry.address == 0) {
            mFailedSignature = entry.name; // reported by the caller
            return false;
        }
    }

    mGetLocalPlayer   = reinterpret_cast<GetLocalPlayerFn>(entries[0].address);
    mActorIsPlayer    = reinterpret_cast<ActorIsPlayerFn>(entries[1].address);
    mRuntimeActorList = reinterpret_cast<RuntimeActorListFn>(entries[2].address);
    mHudFinish        = entries[3].address;
    return true;
}

} // namespace dph::android
