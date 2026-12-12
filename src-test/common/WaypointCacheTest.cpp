#include "gtest/gtest.h"

#include "dph/core/WaypointCache.h"

namespace dph::test {

TEST(WaypointCacheTest, PartialUpdatesPreserveServerColor) {
    WaypointCache     cache;
    MarkerColor const serverColor{20, 80, 230, 255};

    WaypointUpdate initial;
    initial.actorId  = 42;
    initial.position = Vec3{10.0f, 64.0f, 20.0f};
    initial.color    = serverColor;
    initial.visible  = true;
    initial.frame    = 1;
    EXPECT_TRUE(cache.apply(initial)) << "first update creates the entry";
    EXPECT_TRUE(cache.drawable(42));
    EXPECT_EQ(cache.find(42)->color, serverColor);

    WaypointUpdate positionOnly;
    positionOnly.actorId  = 42;
    positionOnly.position = Vec3{11.0f, 64.0f, 21.0f};
    positionOnly.frame    = 2;
    EXPECT_FALSE(cache.apply(positionOnly));
    EXPECT_EQ(cache.find(42)->color, serverColor);

    WaypointUpdate hide;
    hide.actorId = 42;
    hide.visible = false;
    hide.frame   = 3;
    cache.apply(hide);
    EXPECT_FALSE(cache.drawable(42));
}

TEST(WaypointCacheTest, ColorWithoutPositionIsNotDrawable) {
    WaypointCache  cache;
    WaypointUpdate colorOnly;
    colorOnly.actorId = 77;
    colorOnly.color   = MarkerColor{200, 40, 50, 255};
    colorOnly.frame   = 4;
    cache.apply(colorOnly);
    EXPECT_FALSE(cache.drawable(77));
}

TEST(WaypointCacheTest, PrunesExpiredWaypoints) {
    WaypointCache  cache;
    WaypointUpdate update;
    update.actorId = 1;
    update.frame   = 1;
    cache.apply(update);

    cache.prune(20, 4);
    EXPECT_EQ(cache.size(), 0u);
}

} // namespace dph::test
