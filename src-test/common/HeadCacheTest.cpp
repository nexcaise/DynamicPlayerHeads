#include "gtest/gtest.h"

#include <string>

#include "dph/core/HeadCache.h"

#include "TestSkin.h"

namespace dph::test {

TEST(HeadCacheTest, UpdatesOnlyWhenFaceChanges) {
    auto                   skin = makeSkin();
    HeadCache<std::string> cache;

    EXPECT_TRUE(cache.update("player-A", viewOf(skin), 1));
    ASSERT_NE(cache.find("player-A"), nullptr);
    EXPECT_EQ(cache.find("player-A")->textureRevision, 1u);

    EXPECT_FALSE(cache.update("player-A", viewOf(skin), 2)) << "unchanged head must not re-upload";
    EXPECT_EQ(cache.find("player-A")->textureRevision, 1u);

    tweakFace(skin);
    EXPECT_TRUE(cache.update("player-A", viewOf(skin), 3));
    EXPECT_EQ(cache.find("player-A")->textureRevision, 2u);
}

TEST(HeadCacheTest, RejectsInvalidSkinWithoutCreatingEntry) {
    HeadCache<int> cache;
    EXPECT_FALSE(cache.update(1, {nullptr, 0, 64, 64}, 1));
    EXPECT_EQ(cache.size(), 0u);
}

TEST(HeadCacheTest, PrunesStaleEntries) {
    auto const     skin = makeSkin();
    HeadCache<int> cache;
    cache.update(1, viewOf(skin), 1);

    cache.prune(5, 4);
    EXPECT_EQ(cache.size(), 1u) << "within the keep window";
    cache.prune(20, 4);
    EXPECT_EQ(cache.size(), 0u);
}

TEST(HeadCacheTest, TouchKeepsEntryAliveWithoutRereadingSkin) {
    auto const     skin = makeSkin();
    HeadCache<int> cache;
    cache.update(1, viewOf(skin), 1);

    EXPECT_TRUE(cache.touch(1, 50));
    EXPECT_FALSE(cache.touch(2, 50)) << "unknown players are ignored";
    cache.prune(55, 8);
    EXPECT_NE(cache.find(1), nullptr);
    cache.prune(100, 8);
    EXPECT_EQ(cache.find(1), nullptr);
}

TEST(HeadCacheTest, EraseAndClear) {
    auto const     skin = makeSkin();
    HeadCache<int> cache;
    cache.update(1, viewOf(skin), 1);
    cache.update(2, viewOf(skin), 1);

    EXPECT_TRUE(cache.erase(1));
    EXPECT_FALSE(cache.erase(1));
    cache.clear();
    EXPECT_EQ(cache.size(), 0u);
}

} // namespace dph::test
