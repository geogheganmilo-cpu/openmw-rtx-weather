#include "wetness.hpp"

#include <algorithm>
#include <cmath>

#include "weather.hpp"

namespace Rtx
{
    namespace
    {
        /// The longest step the clock may take and still be weather rather than a load or a clock set by hand.
        constexpr double sLongestStep = 7.0 * 24.0 * 3600.0;

        constexpr double sSecondsPerHour = 3600.0;

        /// The shortest pace either way, so a pace of nought acts at once rather than dividing by it.
        constexpr float sQuickestHours = 0.01f;

        /// What each weather lets fall: a thunderstorm rains harder than rain, a blizzard snows harder than snow.
        WeatherFall fallOf(const std::int32_t id)
        {
            switch (weatherOfScriptId(id).value_or(Weather::Clear))
            {
                case Weather::Rain:
                    return WeatherFall{ .mRain = 0.8f };
                case Weather::Thunderstorm:
                    return WeatherFall{ .mRain = 1.0f };
                case Weather::Snow:
                    return WeatherFall{ .mSnow = 0.7f };
                case Weather::Blizzard:
                    return WeatherFall{ .mSnow = 1.0f };
                case Weather::Foggy:
                    return WeatherFall{ .mFog = 1.0f };
                default:
                    return WeatherFall{};
            }
        }

        float towards(const float value, const float to, const float hours, const float pace)
        {
            return to + (value - to) * std::exp(-hours / std::max(pace, sQuickestHours));
        }
    }

    WeatherFall weatherFalling(const std::int32_t weather, const std::optional<std::int32_t> next, const float transition)
    {
        const WeatherFall leaving = fallOf(weather);
        if (!next.has_value())
            return leaving;

        const WeatherFall arriving = fallOf(*next);
        const float share = std::clamp(transition, 0.0f, 1.0f);
        return WeatherFall{
            .mRain = leaving.mRain * share + arriving.mRain * (1.0f - share),
            .mSnow = leaving.mSnow * share + arriving.mSnow * (1.0f - share),
            .mFog = leaving.mFog * share + arriving.mFog * (1.0f - share),
        };
    }

    float dawnMist(const float gameHour)
    {
        if (gameHour < 3.0f || gameHour >= 9.0f)
            return 0.0f;
        if (gameHour < 5.0f)
            return (gameHour - 3.0f) / 2.0f;
        if (gameHour < 7.0f)
            return 1.0f;
        return (9.0f - gameHour) / 2.0f;
    }

    void GroundWeather::step(const double gameSeconds, const float gameHour, const WeatherFall& fall, const GroundPace& pace)
    {
        const double elapsed = mLastSeconds.has_value() ? gameSeconds - *mLastSeconds : 0.0;
        mLastSeconds = gameSeconds;
        if (!(elapsed > 0.0) || elapsed > sLongestStep)
            return;

        const auto hours = static_cast<float>(elapsed / sSecondsPerHour);
        const float rain = std::clamp(fall.mRain, 0.0f, 1.0f);
        const float snow = std::clamp(fall.mSnow, 0.0f, 1.0f);
        const float fog = std::clamp(fall.mFog, 0.0f, 1.0f);

        // Soaking by how hard it rains; drying only where it has all but stopped, so a lull in a storm does
        // not dry what the storm wet. Snow lying on the ground keeps it from drying as it melts into it.
        const float soaked = rain * hours / std::max(pace.mSoakHours, sQuickestHours);
        const float stillWet = std::min(rain * 2.0f + mSnow, 1.0f);
        const float dried = (1.0f - stillWet) * hours / std::max(pace.mDryHours, sQuickestHours);
        mWetness = std::clamp(mWetness + soaked - dried, 0.0f, 1.0f);

        // Snow settles by how hard it falls and melts once it stops, three times as fast under rain.
        const float settled = snow * hours / std::max(pace.mSnowHours, sQuickestHours);
        const float melted
            = (1.0f - std::min(snow * 2.0f, 1.0f)) * (1.0f + 2.0f * rain) * hours / std::max(pace.mMeltHours, sQuickestHours);
        mSnow = std::clamp(mSnow + settled - melted, 0.0f, 1.0f);

        // What the air banks up toward: all of a fog, half of a rain, the mist off drying ground, and a dawn's,
        // most of all over wet ground.
        const float drying = 0.5f * mWetness * (1.0f - std::min(rain * 2.0f, 1.0f));
        const float dawn = dawnMist(gameHour) * (0.35f + 0.65f * mWetness);
        const float asked = std::clamp(std::max({ fog, 0.5f * rain, drying, dawn }), 0.0f, 1.0f);
        mMist = std::clamp(towards(mMist, asked, hours, pace.mMistHours), 0.0f, 1.0f);
    }
}
