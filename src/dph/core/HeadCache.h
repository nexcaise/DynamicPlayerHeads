#pragma once

#include "dph/core/HeadImage.h"
#include "dph/core/StalePrune.h"

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <utility>

namespace dph {

/// FNV-1a over the native 8x8 face. Hashing 256 bytes instead of the enlarged
/// 16 KiB texture keeps per-frame change detection nearly free.
inline std::uint64_t hashFace(FacePixels const& face) noexcept {
    std::uint64_t hash = 14695981039346656037ull;
    for (std::uint8_t const byte : face) {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    return hash;
}

template <typename PlayerKey, typename Hash = std::hash<PlayerKey>, typename Equal = std::equal_to<PlayerKey>>
class HeadCache {
public:
    struct Entry {
        HeadPixels    pixels{};
        std::uint64_t hash            = 0;
        std::uint64_t lastSeenFrame   = 0;
        std::uint64_t textureRevision = 0;
    };

    /// Updates a player's head when active skin-head pixels change.
    /// Returns true for a newly-created or changed cache entry. The 64x64
    /// texture is only rebuilt when the sampled face actually differs.
    bool update(PlayerKey const& key, SkinImageView const& skin, std::uint64_t frame) {
        FacePixels face;
        if (!extractFace(skin, face)) {
            return false;
        }

        std::uint64_t const hash  = hashFace(face);
        auto const [it, inserted] = mEntries.try_emplace(key);
        Entry& entry              = it->second;
        entry.lastSeenFrame       = frame;
        if (!inserted && entry.hash == hash) {
            return false;
        }

        expandFace(face, entry.pixels);
        entry.hash = hash;
        ++entry.textureRevision;
        return true;
    }

    /// Marks a player as still present without re-reading their skin.
    bool touch(PlayerKey const& key, std::uint64_t frame) noexcept {
        auto const it = mEntries.find(key);
        if (it == mEntries.end()) {
            return false;
        }
        it->second.lastSeenFrame = frame;
        return true;
    }

    Entry const* find(PlayerKey const& key) const {
        auto const it = mEntries.find(key);
        return it == mEntries.end() ? nullptr : &it->second;
    }

    /// Removes players not observed within the supplied frame window.
    void prune(std::uint64_t currentFrame, std::uint64_t keepFrames) { pruneStale(mEntries, currentFrame, keepFrames); }

    bool erase(PlayerKey const& key) noexcept { return mEntries.erase(key) != 0; }

    void        clear() noexcept { mEntries.clear(); }
    std::size_t size() const noexcept { return mEntries.size(); }

private:
    std::unordered_map<PlayerKey, Entry, Hash, Equal> mEntries;
};

} // namespace dph
