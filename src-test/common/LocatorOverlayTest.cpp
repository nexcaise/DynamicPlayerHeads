#include "gtest/gtest.h"

#include "dph/core/LocatorOverlay.h"

#include "TestSkin.h"

namespace dph::test {

namespace {

constexpr Rect Bar{100.0f, 20.0f, 400.0f, 16.0f};
constexpr Vec3 Local{0.0f, 64.0f, 0.0f};

WaypointUpdate makeWaypoint(std::int64_t actorId, Vec3 position, MarkerColor color, std::uint64_t frame) {
    WaypointUpdate update;
    update.actorId  = actorId;
    update.position = position;
    update.color    = color;
    update.visible  = true;
    update.frame    = frame;
    return update;
}

} // namespace

TEST(LocatorOverlayTest, BuildsServerColoredHeadMarkers) {
    auto                     skin = makeSkin();
    DynamicPlayerHeadOverlay overlay;
    MarkerColor const        color{20, 80, 230, 255};

    EXPECT_TRUE(overlay.applyWaypointUpdate(makeWaypoint(42, {0.0f, 64.0f, 30.0f}, color, 1)));
    EXPECT_TRUE(overlay.updatePlayerSkin(42, viewOf(skin), 1));

    LocatorOverlaySettings settings;
    settings.showCardinals = true;
    auto frame             = overlay.buildFrame(Bar, Local, 0.0f, settings);

    ASSERT_EQ(frame.markers.size(), 1u);
    auto const& marker = frame.markers.front();
    EXPECT_EQ(marker.actorId, 42);
    EXPECT_NE(marker.headPixels, nullptr);
    EXPECT_EQ(marker.textureRevision, 1u);
    EXPECT_EQ(marker.ringColor, color);
    EXPECT_NEAR(marker.placement.centerX, 300.0f, 0.01f);
    EXPECT_TRUE(frame.hasCardinals);

    WaypointUpdate positionOnly;
    positionOnly.actorId  = 42;
    positionOnly.position = Vec3{0.0f, 64.0f, 40.0f};
    positionOnly.frame    = 2;
    overlay.applyWaypointUpdate(positionOnly);
    frame = overlay.buildFrame(Bar, Local, 0.0f, settings);
    ASSERT_EQ(frame.markers.size(), 1u);
    EXPECT_EQ(frame.markers.front().ringColor, color) << "position-only update keeps the ring color";

    tweakFace(skin);
    EXPECT_TRUE(overlay.updatePlayerSkin(42, viewOf(skin), 3));
    EXPECT_EQ(overlay.buildFrame(Bar, Local, 0.0f, settings).markers.front().textureRevision, 2u);
}

TEST(LocatorOverlayTest, DoesNotInventOrKeepStaleMarkers) {
    auto const               skin = makeSkin();
    DynamicPlayerHeadOverlay overlay;

    overlay.applyWaypointUpdate(makeWaypoint(100, {0.0f, 64.0f, 25.0f}, {220, 40, 50, 255}, 1));
    EXPECT_TRUE(overlay.buildFrame(Bar, Local, 0.0f).markers.empty()) << "no skin, no fake head";

    overlay.updatePlayerSkin(100, viewOf(skin), 2);
    EXPECT_EQ(overlay.buildFrame(Bar, Local, 0.0f).markers.size(), 1u) << "late skin makes the marker drawable";

    WaypointUpdate hide;
    hide.actorId = 100;
    hide.visible = false;
    hide.frame   = 3;
    overlay.applyWaypointUpdate(hide);
    EXPECT_TRUE(overlay.buildFrame(Bar, Local, 0.0f).markers.empty()) << "server-hidden marker";

    WaypointUpdate offscreen;
    offscreen.actorId  = 100;
    offscreen.visible  = true;
    offscreen.position = Vec3{50.0f, 64.0f, 0.0f};
    offscreen.frame    = 4;
    overlay.applyWaypointUpdate(offscreen);
    EXPECT_TRUE(overlay.buildFrame(Bar, Local, 0.0f).markers.empty()) << "outside the field of view";

    EXPECT_TRUE(overlay.removePlayer(100));
    EXPECT_TRUE(overlay.buildFrame(Bar, Local, 0.0f).markers.empty());
}

TEST(LocatorOverlayTest, OrdersMarkersByActorId) {
    auto const               skin = makeSkin();
    DynamicPlayerHeadOverlay overlay;
    for (std::int64_t id : {30, 10, 20}) {
        overlay.applyWaypointUpdate(makeWaypoint(id, {0.0f, 64.0f, 30.0f}, {1, 2, 3, 255}, 1));
        overlay.updatePlayerSkin(id, viewOf(skin), 1);
    }

    auto const frame = overlay.buildFrame(Bar, Local, 0.0f);
    ASSERT_EQ(frame.markers.size(), 3u);
    EXPECT_EQ(frame.markers[0].actorId, 10);
    EXPECT_EQ(frame.markers[1].actorId, 20);
    EXPECT_EQ(frame.markers[2].actorId, 30);
}

} // namespace dph::test
