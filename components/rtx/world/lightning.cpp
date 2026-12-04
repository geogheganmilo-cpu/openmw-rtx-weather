#include "lightning.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <limits>
#include <utility>

#include <osg/Math>

#include <components/rtx/shaders/look.h>
#include <components/rtx/shaders/scene.h>

namespace Rtx
{
    namespace
    {
        /// How far every channel must rise in one frame to be a strike, in file space: the game's farthest adds a
        /// quarter, and no time of day moves a colour a fiftieth in a frame.
        constexpr float sJump = 0.02f;

        /// How evenly: the least channel's rise against the most's, below which the rise was not one white
        /// added to all. Less than one, because a colour the game clamps rises less than the flash.
        constexpr float sEven = 0.5f;

        /// What is left of a flash once it counts as gone, and how far under the sky before it a channel may fall
        /// before the colours have changed for another reason and the flash is let go.
        constexpr float sGone = 0.005f;
        constexpr float sDrift = 0.05f;

        /// What a strike's light is: a cold white, and at the game's nearest a few times a clear noon's sun
        /// (`Shaders::DAYLIGHT`), as a bolt over the next hill outshines it for the instant it lasts.
        const osg::Vec3f sBoltColour{ 0.80f, 0.86f, 1.0f };
        constexpr float sBoltGain = 3.0f;

        /// How much of the strike the sky round it sends on from every side, against what reaches a surface from
        /// the bolt: the cloud lit from inside and the rain lit, which no shadow keeps out.
        constexpr float sBoltSpread = 1.5f;

        /// The lowest and highest a strike stands, in degrees: the farthest at the horizon's edge, the nearest
        /// high overhead.
        constexpr float sLowest = 12.0f;
        constexpr float sHighest = 62.0f;

        std::pair<float, float> spread(const Lightning::Colours& a, const Lightning::Colours& b)
        {
            float low = std::numeric_limits<float>::max();
            float high = std::numeric_limits<float>::lowest();
            for (const auto& [x, y] : { std::pair(a.mSun, b.mSun), std::pair(a.mAmbient, b.mAmbient),
                     std::pair(a.mFog, b.mFog) })
                for (std::size_t channel = 0; channel < 3; ++channel)
                {
                    const float rise = x[channel] - y[channel];
                    low = std::min(low, rise);
                    high = std::max(high, rise);
                }
            return { low, high };
        }

        /// A number from nought to one out of `key`, the same each time.
        float hashed(std::uint32_t key)
        {
            key ^= key >> 16;
            key *= 0x7feb352du;
            key ^= key >> 15;
            key *= 0x846ca68bu;
            key ^= key >> 16;
            return static_cast<float>(key >> 8) / static_cast<float>(1u << 24);
        }
    }

    void Lightning::watch(const Colours& colours, const bool outdoors)
    {
        if (!outdoors)
        {
            mSeen = false;
            mActive = false;
            mFlash = 0.0f;
            return;
        }

        if (!mSeen)
        {
            mLast = colours;
            mSeen = true;
            return;
        }

        const auto [low, high] = spread(colours, mLast);
        const bool jumped = low > sJump && low > sEven * high;
        if (jumped)
        {
            // A strike on top of one still fading adds to it, and stands where the newer one does.
            if (!mActive)
                mBase = mLast;
            mActive = true;
            strike(high);
        }

        if (mActive)
        {
            const auto [under, over] = spread(colours, mBase);
            mFlash = std::max(over, 0.0f);
            if (over < sGone || under < -sDrift)
            {
                mActive = false;
                mFlash = 0.0f;
            }
        }

        mLast = colours;
    }

    void Lightning::strike(const float brightness)
    {
        ++mStrikes;
        const float around = hashed(mStrikes * 2u) * 2.0f * static_cast<float>(osg::PI);
        const float nearness = std::clamp(brightness, 0.0f, 1.0f);
        const float degrees
            = sLowest + (sHighest - sLowest) * nearness + (hashed(mStrikes * 2u + 1u) - 0.5f) * 15.0f;
        const float up = osg::DegreesToRadians(std::clamp(degrees, sLowest, sHighest + 10.0f));
        mBolt = osg::Vec3f(std::cos(up) * std::sin(around), std::cos(up) * std::cos(around), std::sin(up));
    }

    void strikeLight(Skylight& light, const osg::Vec3f& bolt, const float flash, const float brightness)
    {
        if (!(flash > 0.0f) || !(brightness > 0.0f))
            return;

        const osg::Vec3f irradiance = sBoltColour * (flash * brightness * sBoltGain * Shaders::DAYLIGHT);
        const osg::Vec3f around = irradiance * (sBoltSpread * Shaders::INV_FOUR_PI);
        for (Sun* sun : { &light.mSun, &light.mSunAloft })
        {
            sun->mPosition = bolt;
            sun->mIrradiance += irradiance;
            sun->mDiscColour = osg::Vec3f();
        }
        light.mAmbient += around;
        light.mSurfaceAmbient += around;
        light.mWaterAmbient += around;
    }
}
