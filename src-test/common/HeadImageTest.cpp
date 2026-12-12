#include "gtest/gtest.h"

#include <array>
#include <vector>

#include "dph/core/HeadImage.h"

#include "TestSkin.h"

namespace dph::test {

TEST(HeadImageTest, CompositesHatLayerOverFace) {
    auto const skin = makeSkin();
    HeadPixels head{};
    ASSERT_TRUE(extractHead(viewOf(skin), head));

    // Opaque red face blended with a 50%-alpha blue hat pixel.
    EXPECT_NEAR(head[0], 127, 1);
    EXPECT_EQ(head[1], 0);
    EXPECT_NEAR(head[2], 128, 1);
    EXPECT_EQ(head[3], 255);
}

TEST(HeadImageTest, ExpandsEachFacePixelToEightByEightBlock) {
    auto skin = makeSkin();
    tweakFace(skin);
    HeadPixels head{};
    ASSERT_TRUE(extractHead(viewOf(skin), head));

    for (std::size_t y = 0; y < HeadUpscale; ++y) {
        for (std::size_t x = 0; x < HeadUpscale; ++x) {
            auto const offset = (y * HeadTextureSize + x) * 4;
            EXPECT_NE(head[offset], 255) << "block pixel " << x << ',' << y;
        }
    }
}

TEST(HeadImageTest, LegacySkinHasNoHatLayer) {
    std::array<std::uint8_t, 64 * 32 * 4> skin{};
    for (std::uint32_t y = 8; y < 16; ++y) {
        for (std::uint32_t x = 8; x < 16; ++x) {
            auto* pixel = &skin[pixelOffset(x, y)];
            pixel[0]    = 220;
            pixel[1]    = 30;
            pixel[2]    = 30;
            pixel[3]    = 255;
        }
        // On a 64x32 skin this atlas region belongs to the body, not a hat.
        for (std::uint32_t x = 40; x < 48; ++x) {
            auto* pixel = &skin[pixelOffset(x, y)];
            pixel[2]    = 255;
            pixel[3]    = 255;
        }
    }

    HeadPixels head{};
    ASSERT_TRUE(extractHead({skin.data(), skin.size(), 64, 32}, head));
    EXPECT_EQ(head[0], 220);
    EXPECT_EQ(head[1], 30);
    EXPECT_EQ(head[2], 30);
}

TEST(HeadImageTest, RejectsInvalidSkins) {
    auto const skin = makeSkin();
    HeadPixels head{};

    EXPECT_FALSE(extractHead({skin.data(), 64, 64, 64}, head)) << "truncated buffer";
    EXPECT_FALSE(extractHead({nullptr, 0, 64, 64}, head)) << "null pixels";
    EXPECT_FALSE(extractHead({skin.data(), skin.size(), 48, 64}, head)) << "width not a multiple of 64";
    EXPECT_FALSE(extractHead({skin.data(), skin.size(), 64, 16}, head)) << "too short";
    EXPECT_FALSE(isValidSkin({skin.data(), skin.size(), 1024, 1024})) << "too wide";
}

TEST(HeadImageTest, SupportsHighResolutionSkins) {
    std::vector<std::uint8_t> skin(128u * 128u * 4u, 255);
    HeadPixels                head{};
    EXPECT_TRUE(extractHead({skin.data(), skin.size(), 128, 128}, head));
}

} // namespace dph::test
