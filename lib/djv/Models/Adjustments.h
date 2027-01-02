// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <tlRender/Timeline/DisplayOptions.h>

#include <tlRender/Core/ImageRange.h>

#include <ftk/Core/Range.h>
#include <ftk/Core/Util.h>

#include <string>
#include <vector>

namespace djv
{
    namespace models
    {
        //! The adjustments made to the picture in the viewer, which are for
        //! looking at it rather than a part of its look. They are in the
        //! order they are applied, and are what can be added one at a time;
        //! the display options keep them in fewer groups, each with one
        //! switch.
        enum class DJV_MODELS_API_TYPE Adjustment
        {
            Offset,
            Brightness,
            Contrast,
            Saturation,
            Hue,
            //! The black and white points of the input and the output.
            Levels,
            Gamma,
            Exposure,
            SoftClip,

            Count,
            First = Offset
        };
        FTK_ENUM(DJV_MODELS_API, Adjustment);

        //! A value of an adjustment, and how it is edited.
        struct DJV_MODELS_API_TYPE AdjustmentValue
        {
            Adjustment adjustment = Adjustment::First;
            //! The value's name: the adjustment's when it has only one.
            std::string name;
            //! The range to edit it in; a value can be outside it.
            ftk::RangeF range;
            //! The value that changes nothing.
            float       defaultValue = 0.F;
            float     (*get)(const tl::DisplayOptions&) = nullptr;
            void      (*set)(tl::DisplayOptions&, float) = nullptr;
        };

        //! Get the adjustments' values, in the order they are applied.
        DJV_MODELS_API const std::vector<AdjustmentValue>& getAdjustmentValues();

        //! Set a value, which turns its adjustment on. Setting the value it
        //! has changes nothing.
        DJV_MODELS_API void setAdjustmentValue(
            tl::DisplayOptions&,
            const AdjustmentValue&,
            float);

        //! Get whether an adjustment has a value that is not its default,
        //! whether or not it is on.
        DJV_MODELS_API bool isAdjusted(const tl::DisplayOptions&, Adjustment);

        //! Get whether any adjustment does.
        DJV_MODELS_API bool isAdjusted(const tl::DisplayOptions&);

        //! Put an adjustment back to its defaults.
        DJV_MODELS_API void resetAdjustment(tl::DisplayOptions&, Adjustment);

        //! Put all of the adjustments back to their defaults, and off.
        DJV_MODELS_API void resetAdjustments(tl::DisplayOptions&);

        //! Get whether any adjustment that has been made is on.
        DJV_MODELS_API bool areAdjustmentsEnabled(const tl::DisplayOptions&);

        //! Turn the adjustments that have been made on or off, to see the
        //! picture with and without them.
        DJV_MODELS_API void setAdjustmentsEnabled(tl::DisplayOptions&, bool);

        //! Get the range the histogram the levels are set by is drawn
        //! across, from the range of the picture's color
        //! (tl::getImageColorRange()): the picture's own, so that it
        //! fills the width whatever the values are, and taken out to zero
        //! and to one where it falls a little short of them, so that an
        //! ordinary picture's is zero to one from frame to frame. Zero to
        //! one where there is no range.
        DJV_MODELS_API tl::ImageRange getLevelsHistogramRange(const std::optional<tl::ImageRange>&);

        //! Get where between the levels' input low and high, from zero to
        //! one, the value is that a gamma takes to the middle of the
        //! output: the place of the middle handle under a histogram.
        DJV_MODELS_API float getLevelsGammaPos(float gamma);

        //! Get the gamma that takes the value at a place between the
        //! input low and high to the middle of the output.
        DJV_MODELS_API float getLevelsGamma(float pos);

        //! Get the adjustments that are on and change the picture, as text:
        //! "Saturation 0.80, Exposure +0.50". Empty when none does.
        DJV_MODELS_API std::string getAdjustmentsLabel(const tl::DisplayOptions&);
    }
}
