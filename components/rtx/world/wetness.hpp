#pragma once

#include <cstdint>
#include <optional>

namespace Rtx
{
    /// How fast the open ground soaks and dries, in the game's hours: `wet soak hours` of steady rain soak it
    /// through, and `wet dry hours` without any dry it out.
    struct WetnessPace
    {
        float mSoakHours = 1.0f;
        float mDryHours = 4.0f;
    };

    /// How much rain falls on the world this frame, from nought to one: the weather's own, and across a
    /// transition each weather's share of the mix, the leaving one's `transition` and the arriving one's the
    /// rest. Rain and thunderstorm wet the ground; snow, ash and blight do not.
    ///
    /// @param weather the weather's script id, `WorldState::mWeatherId`.
    /// @param next the one it is turning into, if any.
    /// @param transition how far that turn has left to run, one at its start and nought at its end.
    float rainFalling(std::int32_t weather, std::optional<std::int32_t> next, float transition);

    /// How soaked the open ground is, from nought to one, stepped on the game's clock and not on frames: an hour
    /// waited through a storm soaks the ground as an hour walked through it does.
    class Wetness
    {
    public:
        /// Moves the ground on to `gameSeconds` under `rain`. The first step only notes the clock; a clock that
        /// stood still or went back (a load) or leapt more than a week moves nothing.
        void step(double gameSeconds, float rain, const WetnessPace& pace);

        float get() const { return mWetness; }

    private:
        float mWetness = 0.0f;
        std::optional<double> mLastSeconds;
    };
}
