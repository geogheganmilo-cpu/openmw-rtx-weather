#include <gtest/gtest.h>

#include <osg/Vec3f>

#include <components/rtx/world/lightning.hpp>

namespace Rtx
{
    namespace
    {
        Lightning::Colours stormAt(const float lift)
        {
            const osg::Vec3f white(lift, lift, lift);
            return Lightning::Colours{
                .mSun = osg::Vec3f(0.30f, 0.32f, 0.36f) + white,
                .mAmbient = osg::Vec3f(0.20f, 0.21f, 0.25f) + white,
                .mFog = osg::Vec3f(0.24f, 0.26f, 0.30f) + white,
            };
        }

        /// One white added to all nine channels in a frame is a strike, and the flash is what stands over the sky
        /// before it until it has decayed.
        TEST(RtxLightningTest, aStrikeIsTheWhiteAddedToEveryColour)
        {
            Lightning lightning;
            lightning.watch(stormAt(0.0f), true);
            lightning.watch(stormAt(0.0f), true);
            EXPECT_EQ(lightning.getFlash(), 0.0f);

            lightning.watch(stormAt(0.75f), true);
            EXPECT_NEAR(lightning.getFlash(), 0.75f, 1.0e-5f);
            EXPECT_GT(lightning.getBolt().z(), 0.0f);
            EXPECT_NEAR(lightning.getBolt().length(), 1.0f, 1.0e-5f);

            lightning.watch(stormAt(0.4f), true);
            EXPECT_NEAR(lightning.getFlash(), 0.4f, 1.0e-5f);

            lightning.watch(stormAt(0.0f), true);
            EXPECT_EQ(lightning.getFlash(), 0.0f);
        }

        /// A change of colour that is not one white for all, as dusk's or a door's, is not a strike.
        TEST(RtxLightningTest, anUnevenChangeIsNoStrike)
        {
            Lightning lightning;
            lightning.watch(stormAt(0.0f), true);
            Lightning::Colours dusk = stormAt(0.0f);
            dusk.mSun += osg::Vec3f(0.3f, 0.1f, 0.0f);
            lightning.watch(dusk, true);
            EXPECT_EQ(lightning.getFlash(), 0.0f);
        }

        /// A room has no lightning, and the colours across its door are not one.
        TEST(RtxLightningTest, indoorsForgetsTheSky)
        {
            Lightning lightning;
            lightning.watch(stormAt(0.0f), true);
            lightning.watch(stormAt(0.5f), false);
            EXPECT_EQ(lightning.getFlash(), 0.0f);
            lightning.watch(stormAt(0.5f), true);
            EXPECT_EQ(lightning.getFlash(), 0.0f);
        }

        /// A strike a fading one has not let go of yet stands where it does.
        TEST(RtxLightningTest, aSecondStrikeMovesTheBolt)
        {
            Lightning lightning;
            lightning.watch(stormAt(0.0f), true);
            lightning.watch(stormAt(0.5f), true);
            const osg::Vec3f first = lightning.getBolt();
            lightning.watch(stormAt(1.2f), true);
            EXPECT_NEAR(lightning.getFlash(), 1.2f, 1.0e-5f);
            EXPECT_NE(lightning.getBolt(), first);
        }
    }
}
