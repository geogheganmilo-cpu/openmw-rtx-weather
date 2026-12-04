#pragma once

#include <cstdint>

#include <components/rtx/frame/upscale.hpp>
#include <components/rtx/shaders/gbuffer.h>
#include <components/settings/sanitizerimpl.hpp>
#include <components/settings/settingvalue.hpp>

namespace Settings
{
    /// The ray tracing renderer's own settings, read as they are wanted.
    // An exception here ends the process, which is what this function means.
    // NOLINTNEXTLINE(bugprone-exception-escape)
    struct RTXCategory : WithIndex
    {
        using WithIndex::WithIndex;

        /// The most cells `distant land cells` takes: a bound on how much world a frame is asked to
        /// stand, and so on what the ring's ask costs. Nought stays nought, which hands the reach
        /// back to `viewing distance`.
        static constexpr float sMaxDistantLandCells = 30.0f;

        /// The fewest the two menus offer. A file may name fewer, and the launcher leaves such a
        /// value as it found it.
        static constexpr float sMinDistantLandCellsInMenu = 4.0f;

        /// The most bounce rays the eye's surface may trace, which the trace keeps a landing's list for.
        static constexpr std::int32_t sMaxBounceRays = static_cast<std::int32_t>(Rtx::Shaders::MAX_BOUNCE_RAYS);

        /// How far out from the eye the world is built, in cells: handed to the world mirror where the
        /// renderer is made and again when the menu moves it, so the rings, the air and the map follow one
        /// number. It is a property of the structure rays are cast against, not of the camera, which is
        /// what `viewing distance` is about (`Rtx::CellGrid::reachOf`).
        SettingValue<float> mDistantLandCells{ mIndex, "RTX", "distant land cells",
            makeClampSanitizerFloat(0.0f, sMaxDistantLandCells) };

        /// How hard the upscaler works, as `Rtx::sUpscaleModeNames` spells the modes and read by it at
        /// load. Changing it rebuilds every target; under no upscaler it waits for one. `Rtx::sUpscaleMenu`
        /// is what the launcher and the settings window offer of it.
        SettingValue<Rtx::Upscale> mUpscale{ mIndex, "RTX", "upscale" };

        /// Which upscaler does the work, or none, as `Rtx::sUpscalerNames` spells them. Read once where
        /// the renderer is made, because each brings its own histories and pipelines.
        SettingValue<Rtx::UpscalerChoice> mUpscaler{ mIndex, "RTX", "upscaler" };

        /// Whether the eye's surface traces bounces, or the record's ambient stands on it:
        /// `Rtx::SamplingSwitches::mIndirect`, handed to the renderer where it is made and again when
        /// the menu moves it, as the count below is.
        SettingValue<bool> mIndirectLighting{ mIndex, "RTX", "indirect lighting" };

        /// How many bounce rays the eye's surface traces a frame: `Rtx::SamplingSwitches::mBounceRays`.
        SettingValue<std::int32_t> mBounceRays{ mIndex, "RTX", "bounce rays",
            makeClampSanitizerInt(1, sMaxBounceRays) };

        /// Whether rain soaks what it falls on: `Rtx::GroundWeather` on the host and `wetted` in the trace.
        SettingValue<bool> mWetWeather{ mIndex, "RTX", "wet weather" };

        /// In-game hours of steady rain that soak the open ground through (`Rtx::GroundPace::mSoakHours`).
        SettingValue<float> mWetSoakHours{ mIndex, "RTX", "wet soak hours", makeClampSanitizerFloat(0.1f, 24.0f) };

        /// In-game hours without rain that dry it out again (`Rtx::GroundPace::mDryHours`).
        SettingValue<float> mWetDryHours{ mIndex, "RTX", "wet dry hours", makeClampSanitizerFloat(0.1f, 48.0f) };

        /// How much standing water a soaked ground holds in its low patches: nought for none, one as shipped, two
        /// for twice the cover.
        SettingValue<float> mPuddles{ mIndex, "RTX", "puddles", makeClampSanitizerFloat(0.0f, 2.0f) };

        /// The steepest slope rain still rings on, in degrees; what is steeper sheds it as runoff (`wetted`).
        SettingValue<float> mRainRingMaxSlope{ mIndex, "RTX", "rain ring max slope",
            makeClampSanitizerFloat(0.0f, 60.0f) };

        /// How strongly rain runs down what is too steep to ring on: nought for none, one as shipped, two for twice.
        SettingValue<float> mRainRunoff{ mIndex, "RTX", "rain runoff", makeClampSanitizerFloat(0.0f, 2.0f) };

        /// How hard rain splashes along the drip line under an eave, a ledge or a bridge: nought for no drip line, one
        /// as shipped, two for twice.
        SettingValue<float> mRainDrips{ mIndex, "RTX", "rain drips", makeClampSanitizerFloat(0.0f, 2.0f) };

        /// How brightly a lightning strike lights the world from where it stands: nought for the game's own even
        /// flash, one as shipped, three for thrice.
        SettingValue<float> mLightningBrightness{ mIndex, "RTX", "lightning brightness",
            makeClampSanitizerFloat(0.0f, 3.0f) };

        /// Whether snow settles on the tops of things and melts afterwards (`Rtx::GroundWeather`, `wetted`).
        SettingValue<bool> mSnowCover{ mIndex, "RTX", "snow cover" };

        /// In-game hours of steady snow that cover the tops of things (`Rtx::GroundPace::mSnowHours`).
        SettingValue<float> mSnowCoverHours{ mIndex, "RTX", "snow cover hours", makeClampSanitizerFloat(0.1f, 24.0f) };

        /// In-game hours without snow that melt it (`Rtx::GroundPace::mMeltHours`).
        SettingValue<float> mSnowMeltHours{ mIndex, "RTX", "snow melt hours", makeClampSanitizerFloat(0.1f, 72.0f) };

        /// How much fog the air banks up under rain and fog, off drying ground and at dawn, on top of what each
        /// weather records: nought for none, one as shipped, two for twice.
        SettingValue<float> mFogBuildUp{ mIndex, "RTX", "fog build up", makeClampSanitizerFloat(0.0f, 2.0f) };
    };
}
