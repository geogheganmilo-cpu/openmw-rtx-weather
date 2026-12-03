#include "wetness.hpp"

#include <algorithm>

#include "weather.hpp"

namespace Rtx
{
    namespace
    {
        /// The longest step the clock may take and still be weather rather than a load or a clock set by hand.
        constexpr double sLongestStep = 7.0 * 24.0 * 3600.0;

        constexpr double sSecondsPerHour = 3600.0;

        /// The shortest pace either way, so a pace of nought soaks or dries at once rather than dividing by it.
        constexpr float sQuickestHours = 0.01f;

        /// How hard a weather rains, from nought to one: a thunderstorm harder than rain.
        float rainOf(const std::int32_t id)
        {
            const std::optional<Weather> weather = weatherOfScriptId(id);
            if (weather == Weather::Thunderstorm)
                return 1.0f;
            if (weather == Weather::Rain)
                return 0.8f;
            return 0.0f;
        }
    }

    float rainFalling(const std::int32_t weather, const std::optional<std::int32_t> next, const float transition)
    {
        if (!next.has_value())
            return rainOf(weather);

        const float leaving = std::clamp(transition, 0.0f, 1.0f);
        return rainOf(weather) * leaving + rainOf(*next) * (1.0f - leaving);
    }

    void Wetness::step(const double gameSeconds, const float rain, const WetnessPace& pace)
    {
        const double elapsed = mLastSeconds.has_value() ? gameSeconds - *mLastSeconds : 0.0;
        mLastSeconds = gameSeconds;
        if (!(elapsed > 0.0) || elapsed > sLongestStep)
            return;

        const auto hours = static_cast<float>(elapsed / sSecondsPerHour);
        const float falling = std::clamp(rain, 0.0f, 1.0f);

        // Soaking by how hard it rains; drying only where it has all but stopped, so a lull in a storm does
        // not dry what the storm wet.
        const float soaked = falling * hours / std::max(pace.mSoakHours, sQuickestHours);
        const float dried = (1.0f - std::min(falling * 2.0f, 1.0f)) * hours / std::max(pace.mDryHours, sQuickestHours);
        mWetness = std::clamp(mWetness + soaked - dried, 0.0f, 1.0f);
    }
}
