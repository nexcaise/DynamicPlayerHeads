#pragma once

#include <cstdint>

namespace dph {

/// True when an entry last seen at `lastSeen` is older than `keepFrames`.
constexpr bool isStale(std::uint64_t currentFrame, std::uint64_t lastSeen, std::uint64_t keepFrames) noexcept {
    return currentFrame >= lastSeen && currentFrame - lastSeen > keepFrames;
}

/// Erases map entries whose `lastSeenFrame` member is stale.
template <typename Map>
void pruneStale(Map& entries, std::uint64_t currentFrame, std::uint64_t keepFrames) {
    for (auto it = entries.begin(); it != entries.end();) {
        if (isStale(currentFrame, it->second.lastSeenFrame, keepFrames)) {
            it = entries.erase(it);
        } else {
            ++it;
        }
    }
}

} // namespace dph
