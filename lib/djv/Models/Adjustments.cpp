// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/Adjustments.h>

#include <ftk/Core/Error.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/String.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace djv
{
    namespace models
    {
        FTK_ENUM_IMPL(
            Adjustment,
            "Offset",
            "Brightness",
            "Contrast",
            "Saturation",
            "Hue",
            "Levels",
            "Gamma",
            "Exposure",
            "Soft clip");

        namespace
        {
            // The display options' switch for an adjustment.
            bool& enabled(tl::DisplayOptions& options, Adjustment value)
            {
                switch (value)
                {
                case Adjustment::Levels:
                case Adjustment::Gamma: return options.levels.enabled;
                case Adjustment::Exposure: return options.exposure.enabled;
                case Adjustment::SoftClip: return options.softClip.enabled;
                default: return options.color.enabled;
                }
            }

            bool isEnabled(const tl::DisplayOptions& options, Adjustment value)
            {
                tl::DisplayOptions tmp = options;
                return enabled(tmp, value);
            }

            // A value that has been to a slider and back.
            bool equal(float a, float b)
            {
                return std::fabs(a - b) < .0001F;
            }

            bool isAdjusted(const tl::DisplayOptions& options, const AdjustmentValue& value)
            {
                return !equal(value.get(options), value.defaultValue);
            }
        }

        const std::vector<AdjustmentValue>& getAdjustmentValues()
        {
            typedef tl::DisplayOptions O;
            static const std::vector<AdjustmentValue> out =
            {
                { Adjustment::Offset, "Offset", ftk::RangeF(-1.F, 1.F), 0.F,
                    [](const O& o) { return o.color.add.x; },
                    [](O& o, float v) { o.color.add = ftk::V3F(v, v, v); } },
                { Adjustment::Brightness, "Brightness", ftk::RangeF(0.F, 4.F), 1.F,
                    [](const O& o) { return o.color.brightness.x; },
                    [](O& o, float v) { o.color.brightness = ftk::V3F(v, v, v); } },
                { Adjustment::Contrast, "Contrast", ftk::RangeF(0.F, 4.F), 1.F,
                    [](const O& o) { return o.color.contrast.x; },
                    [](O& o, float v) { o.color.contrast = ftk::V3F(v, v, v); } },
                { Adjustment::Saturation, "Saturation", ftk::RangeF(0.F, 4.F), 1.F,
                    [](const O& o) { return o.color.saturation.x; },
                    [](O& o, float v) { o.color.saturation = ftk::V3F(v, v, v); } },
                // In degrees; the options have it in turns.
                { Adjustment::Hue, "Hue", ftk::RangeF(0.F, 360.F), 0.F,
                    [](const O& o) { return o.color.hue * 360.F; },
                    [](O& o, float v) { o.color.hue = v / 360.F; } },
                { Adjustment::Levels, "In low", ftk::RangeF(0.F, 1.F), 0.F,
                    [](const O& o) { return o.levels.inLow; },
                    [](O& o, float v) { o.levels.inLow = v; } },
                { Adjustment::Levels, "In high", ftk::RangeF(0.F, 1.F), 1.F,
                    [](const O& o) { return o.levels.inHigh; },
                    [](O& o, float v) { o.levels.inHigh = v; } },
                { Adjustment::Gamma, "Gamma", ftk::RangeF(.1F, 4.F), 1.F,
                    [](const O& o) { return o.levels.gamma; },
                    [](O& o, float v) { o.levels.gamma = v; } },
                { Adjustment::Levels, "Out low", ftk::RangeF(0.F, 1.F), 0.F,
                    [](const O& o) { return o.levels.outLow; },
                    [](O& o, float v) { o.levels.outLow = v; } },
                { Adjustment::Levels, "Out high", ftk::RangeF(0.F, 1.F), 1.F,
                    [](const O& o) { return o.levels.outHigh; },
                    [](O& o, float v) { o.levels.outHigh = v; } },
                { Adjustment::Exposure, "Exposure", ftk::RangeF(-10.F, 10.F), 0.F,
                    [](const O& o) { return o.exposure.exposure; },
                    [](O& o, float v) { o.exposure.exposure = v; } },
                { Adjustment::SoftClip, "Soft clip", ftk::RangeF(0.F, 1.F), 0.F,
                    [](const O& o) { return o.softClip.value; },
                    [](O& o, float v) { o.softClip.value = v; } }
            };
            return out;
        }

        void setAdjustmentValue(
            tl::DisplayOptions& options,
            const AdjustmentValue& value,
            float v)
        {
            if (!equal(v, value.get(options)))
            {
                value.set(options, v);
                enabled(options, value.adjustment) = true;
            }
        }

        bool isAdjusted(const tl::DisplayOptions& options, Adjustment adjustment)
        {
            const auto& values = getAdjustmentValues();
            return std::any_of(
                values.begin(),
                values.end(),
                [&options, adjustment](const AdjustmentValue& value)
                {
                    return adjustment == value.adjustment && isAdjusted(options, value);
                });
        }

        bool isAdjusted(const tl::DisplayOptions& options)
        {
            const auto& values = getAdjustmentValues();
            return std::any_of(
                values.begin(),
                values.end(),
                [&options](const AdjustmentValue& value)
                {
                    return isAdjusted(options, value);
                });
        }

        void resetAdjustment(tl::DisplayOptions& options, Adjustment adjustment)
        {
            for (const auto& value : getAdjustmentValues())
            {
                if (adjustment == value.adjustment)
                {
                    value.set(options, value.defaultValue);
                }
            }
            // Off when nothing else that shares its switch is in use.
            bool& on = enabled(options, adjustment);
            bool used = false;
            for (const auto& value : getAdjustmentValues())
            {
                used |=
                    &on == &enabled(options, value.adjustment) &&
                    isAdjusted(options, value);
            }
            on = on && used;
        }

        void resetAdjustments(tl::DisplayOptions& options)
        {
            options.color = tl::Color();
            options.levels = tl::Levels();
            options.exposure = tl::Exposure();
            options.softClip = tl::SoftClip();
        }

        bool areAdjustmentsEnabled(const tl::DisplayOptions& options)
        {
            const auto& values = getAdjustmentValues();
            return std::any_of(
                values.begin(),
                values.end(),
                [&options](const AdjustmentValue& value)
                {
                    return isAdjusted(options, value) && isEnabled(options, value.adjustment);
                });
        }

        void setAdjustmentsEnabled(tl::DisplayOptions& options, bool on)
        {
            for (const auto adjustment : getAdjustmentEnums())
            {
                enabled(options, adjustment) = false;
            }
            for (const auto& value : getAdjustmentValues())
            {
                if (on && isAdjusted(options, value))
                {
                    enabled(options, value.adjustment) = true;
                }
            }
        }

        std::string getAdjustmentsLabel(const tl::DisplayOptions& options)
        {
            std::vector<std::string> out;
            for (const auto& value : getAdjustmentValues())
            {
                if (isAdjusted(options, value) && isEnabled(options, value.adjustment))
                {
                    const float v = value.get(options);
                    // The ones that add have a sign.
                    const bool sign = v > 0.F && value.range.min() < 0.F;
                    // To two places, but a value that would then read as
                    // nothing is written to three figures of its own.
                    std::string text = ftk::Format("{0}").arg(
                        v,
                        Adjustment::Hue == value.adjustment ? 0 : 2).str();
                    if (Adjustment::Hue != value.adjustment &&
                        v != 0.F &&
                        std::fabs(v) < .005F)
                    {
                        std::stringstream ss;
                        ss << std::setprecision(3) << v;
                        text = ss.str();
                    }
                    out.push_back(value.name + " " + (sign ? "+" : "") + text);
                }
            }
            return ftk::join(out, ", ");
        }

        tl::ImageRange getLevelsHistogramRange(const tl::ImageRanges& ranges)
        {
            tl::ImageRange out{ 0.F, 1.F };
            bool any = false;
            float min = 0.F;
            float max = 0.F;
            for (size_t c = 0; c < 3; ++c)
            {
                if (const auto& range = ranges.channels[c])
                {
                    min = any ? std::min(min, range->min) : range->min;
                    max = any ? std::max(max, range->max) : range->max;
                    any = true;
                }
            }
            const float width = max - min;
            if (any && width > 0.F && std::isfinite(width))
            {
                // Near is within a twentieth of the range, and short of
                // it: the range is taken out to zero and to one, never in,
                // so all of the picture is inside it.
                const float tolerance = width * .05F;
                out.min = (min >= 0.F && min <= tolerance) ? 0.F : min;
                out.max = (max <= 1.F && 1.F - max <= tolerance) ? 1.F : max;
                if (!(out.max > out.min))
                {
                    out = tl::ImageRange{ min, max };
                }
            }
            return out;
        }

        namespace
        {
            // The gamma's own limits; see the adjustments' values.
            const float gammaMin = .1F;
            const float gammaMax = 10.F;
        }

        float getLevelsGammaPos(float gamma)
        {
            // The levels raise the value to one over the gamma, so the one
            // taken to a half is a half to the gamma.
            return std::pow(.5F, std::clamp(gamma, gammaMin, gammaMax));
        }

        float getLevelsGamma(float pos)
        {
            const float t = std::clamp(pos, .001F, .999F);
            return std::clamp(std::log(t) / std::log(.5F), gammaMin, gammaMax);
        }
    }
}
