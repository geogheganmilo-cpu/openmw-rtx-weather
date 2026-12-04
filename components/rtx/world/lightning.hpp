#pragma once

#include <array>
#include <cstdint>

#include <osg/Vec3f>

#include "skylight.hpp"

namespace Rtx
{
    /// The game's lightning, found in the colours it lights: `MWWorld::WeatherManager::calculateWeatherResult` adds
    /// a strike's flash to the sun's, the ambient's and the fog's colour alike, the same white in all nine channels
    /// at once, which nothing else the weather does is. So a frame in which every channel rose by about the same
    /// amount is a strike, the colours before it are the sky without it, and how far the colours stand over those is
    /// the flash, until it has decayed. Read this way so the game's own weather code stays as upstream wrote it.
    ///
    /// Each strike stands somewhere in the sky: a direction drawn from the strike's count, higher the brighter it
    /// came, as the game's nearer strikes are the brighter (`Weather::lightningAndThunder`).
    class Lightning
    {
    public:
        /// The colours of one frame, in the world's own file space as `MWRender::WorldState` holds them.
        struct Colours
        {
            osg::Vec3f mSun;
            osg::Vec3f mAmbient;
            osg::Vec3f mFog;
        };

        /// Looks at one unpaused frame's colours. Nothing out of doors forgets what it saw: a room has no
        /// lightning, and the colours across a door are not a strike.
        void watch(const Colours& colours, bool outdoors);

        /// How much white the game added to every colour this frame for its lightning, in file space: nought
        /// between strikes.
        float getFlash() const { return mFlash; }

        /// Where the last strike stands in the sky, unit, so `-getBolt()` is where its light travels.
        const osg::Vec3f& getBolt() const { return mBolt; }

    private:
        void strike(float brightness);

        Colours mLast{};
        Colours mBase{};
        bool mSeen = false;
        bool mActive = false;
        float mFlash = 0.0f;
        osg::Vec3f mBolt{ 0.0f, 0.0f, 1.0f };
        std::uint32_t mStrikes = 0;
    };

    /// Lights `light` by a strike `flash` strong in the game's terms (one the nearest, a quarter the farthest) from
    /// `bolt`, scaled by `brightness` (`[RTX] lightning brightness`): a flash with a direction, and the sky it lights
    /// all round. The sun gives way to it while it lasts, because a sky has one source that stands somewhere, and
    /// a storm's sun is a dim one; the disc is not drawn meanwhile. The exposure's bias is left as the sky without
    /// it made it, so a flash shows as one.
    void strikeLight(Skylight& light, const osg::Vec3f& bolt, float flash, float brightness);
}
