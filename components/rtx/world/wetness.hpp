#pragma once

#include <cstdint>
#include <optional>

namespace Rtx
{
    /// What the weather lets fall this frame, each from nought to one: across a transition each weather's share of
    /// the mix, the leaving one's `transition` and the arriving one's the rest.
    struct WeatherFall
    {
        /// Rain and a thunderstorm's harder rain: what soaks the ground and rings on it.
        float mRain = 0.0f;

        /// Snow and a blizzard's heavier snow: what settles on the tops of things.
        float mSnow = 0.0f;

        /// The weather named foggy: what banks the air up into a fog of its own.
        float mFog = 0.0f;
    };

    /// @param weather the weather's script id, `WorldState::mWeatherId`.
    /// @param next the one it is turning into, if any.
    /// @param transition how far that turn has left to run, one at its start and nought at its end.
    WeatherFall weatherFalling(std::int32_t weather, std::optional<std::int32_t> next, float transition);

    /// How fast the ground and the air answer the weather, in the game's hours.
    struct GroundPace
    {
        /// Steady rain soaks the open ground through in this many hours (`wet soak hours`)...
        float mSoakHours = 1.0f;

        /// ...and it dries out again in this many without any (`wet dry hours`).
        float mDryHours = 4.0f;

        /// Steady snow covers the tops of things in this many hours (`snow cover hours`)...
        float mSnowHours = 2.0f;

        /// ...and it melts in this many once it stops, a third as long in rain (`snow melt hours`).
        float mMeltHours = 6.0f;

        /// How long the air takes to bank up into a fog, or to clear, toward what the weather asks.
        float mMistHours = 0.75f;
    };

    /// How soaked the open ground is, how much snow lies on it and how much fog the air has banked up, each from
    /// nought to one, stepped on the game's clock and not on frames: an hour waited through a storm soaks the
    /// ground as an hour walked through it does.
    ///
    /// **The air banks up where the ground is wet**: under rain and fog, off ground drying after rain, and at
    /// dawn, most of all over wet ground. It thins toward clear in between.
    class GroundWeather
    {
    public:
        /// Moves the ground on to `gameSeconds`, at `gameHour` of the day, under `fall`. The first step only notes
        /// the clock; a clock that stood still, went back (a load) or leapt more than a week moves nothing.
        void step(double gameSeconds, float gameHour, const WeatherFall& fall, const GroundPace& pace);

        float getWetness() const { return mWetness; }
        float getSnow() const { return mSnow; }
        float getMist() const { return mMist; }

    private:
        float mWetness = 0.0f;
        float mSnow = 0.0f;
        float mMist = 0.0f;
        std::optional<double> mLastSeconds;
    };

    /// How much a dawn mist the hour `gameHour` stands: from three it gathers, from five to seven it is
    /// thickest, and by nine it has burned off.
    float dawnMist(float gameHour);
}
