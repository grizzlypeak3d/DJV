// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/AdjustmentsTest.h>

#include <djv/Models/Adjustments.h>

#include <ftk/Core/Assert.h>

#include <algorithm>
#include <cmath>
#include <set>

namespace djv
{
    namespace models_tests
    {
        namespace
        {
            const models::AdjustmentValue& find(const std::string& name)
            {
                const auto& values = models::getAdjustmentValues();
                return *std::find_if(
                    values.begin(),
                    values.end(),
                    [&name](const models::AdjustmentValue& value) { return name == value.name; });
            }

            void set(tl::DisplayOptions& options, const std::string& name, float value)
            {
                models::setAdjustmentValue(options, find(name), value);
            }
        }

        AdjustmentsTest::AdjustmentsTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "djv::models_tests::AdjustmentsTest")
        {}

        std::shared_ptr<AdjustmentsTest> AdjustmentsTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<AdjustmentsTest>(new AdjustmentsTest(context));
        }

        void AdjustmentsTest::run()
        {
            _values();
            _enabled();
            _label();
            _levelsHistogram();
        }

        void AdjustmentsTest::_values()
        {
            // Every adjustment has a value, each has a name of its own, and
            // the defaults are the display options' own.
            const tl::DisplayOptions defaults;
            std::set<models::Adjustment> adjustments;
            std::set<std::string> names;
            for (const auto& value : models::getAdjustmentValues())
            {
                adjustments.insert(value.adjustment);
                names.insert(value.name);
                FTK_CHECK(value.defaultValue == value.get(defaults));
                FTK_CHECK(ftk::contains(value.range, value.defaultValue));

                // What is set is what is read, and changes that value alone.
                tl::DisplayOptions options;
                const float v = (value.defaultValue + value.range.max() * 2.F) / 3.F + .1F;
                models::setAdjustmentValue(options, value, v);
                FTK_CHECK(std::abs(value.get(options) - v) < .001F);
                FTK_CHECK(models::isAdjusted(options, value.adjustment));
                for (const auto adjustment : models::getAdjustmentEnums())
                {
                    FTK_CHECK((adjustment == value.adjustment) ==
                        models::isAdjusted(options, adjustment));
                }
                models::resetAdjustment(options, value.adjustment);
                FTK_CHECK(defaults == options);
            }
            FTK_CHECK(models::getAdjustmentEnums().size() == adjustments.size());
            FTK_CHECK(models::getAdjustmentValues().size() == names.size());
            FTK_CHECK(!models::isAdjusted(defaults));
        }

        void AdjustmentsTest::_enabled()
        {
            // Setting a value turns it on; the value it has does not, as a
            // slider that is told it says it back.
            tl::DisplayOptions options;
            set(options, "Saturation", 1.F);
            FTK_CHECK(tl::DisplayOptions() == options);
            set(options, "Saturation", .5F);
            set(options, "Exposure", 2.F);
            FTK_CHECK(options.color.enabled);
            FTK_CHECK(options.exposure.enabled);
            FTK_CHECK(!options.levels.enabled);
            FTK_CHECK(models::areAdjustmentsEnabled(options));

            // Off and on again, with the values kept, and nothing turned on
            // that was not adjusted.
            const tl::DisplayOptions before = options;
            models::setAdjustmentsEnabled(options, false);
            FTK_CHECK(!models::areAdjustmentsEnabled(options));
            FTK_CHECK(models::isAdjusted(options));
            FTK_CHECK(!options.color.enabled);
            FTK_CHECK(!options.exposure.enabled);
            models::setAdjustmentsEnabled(options, true);
            FTK_CHECK(before == options);

            // Two that share a switch: it stays on for the other one.
            set(options, "Contrast", 1.5F);
            models::resetAdjustment(options, models::Adjustment::Contrast);
            FTK_CHECK(options.color.enabled);
            models::resetAdjustment(options, models::Adjustment::Saturation);
            FTK_CHECK(!options.color.enabled);
            FTK_CHECK(options.exposure.enabled);

            // On with nothing adjusted is not on, as a script or an older
            // version's settings can have it.
            options = tl::DisplayOptions();
            options.color.enabled = true;
            FTK_CHECK(!models::areAdjustmentsEnabled(options));

            // The rest of the display options are left alone.
            options.negative = true;
            set(options, "Gamma", 2.F);
            models::resetAdjustments(options);
            tl::DisplayOptions negative;
            negative.negative = true;
            FTK_CHECK(negative == options);
        }

        void AdjustmentsTest::_label()
        {
            tl::DisplayOptions options;
            FTK_CHECK(models::getAdjustmentsLabel(options).empty());
            set(options, "Exposure", .5F);
            FTK_CHECK("Exposure +0.50" == models::getAdjustmentsLabel(options));
            set(options, "Exposure", -1.F);
            FTK_CHECK("Exposure -1.00" == models::getAdjustmentsLabel(options));

            // In the order they are applied, not the order they were set.
            set(options, "Hue", 90.F);
            set(options, "Saturation", .8F);
            FTK_CHECK(
                "Saturation 0.80, Hue 90, Exposure -1.00" ==
                models::getAdjustmentsLabel(options));

            // Only what is on.
            options.color.enabled = false;
            FTK_CHECK("Exposure -1.00" == models::getAdjustmentsLabel(options));
            models::setAdjustmentsEnabled(options, false);
            FTK_CHECK(models::getAdjustmentsLabel(options).empty());

            // A value that two places would write as nothing is written
            // to its own.
            options = tl::DisplayOptions();
            options.levels.enabled = true;
            options.levels.inHigh = .000244F;
            FTK_CHECK("In high 0.000244" == models::getAdjustmentsLabel(options));
        }

        void AdjustmentsTest::_levelsHistogram()
        {
            const auto close = [](float a, float b)
            {
                return std::fabs(a - b) < .0001F;
            };
            const auto ranges = [](float min, float max)
            {
                tl::ImageRanges out;
                out.channels[0] = tl::ImageRange{ min, max };
                return out;
            };

            // The histogram is across the picture's own range, taken out
            // to zero and to one where it comes near them.
            {
                // Without a picture, and for an ordinary one that falls a
                // little short of both ends: zero to one.
                FTK_CHECK((tl::ImageRange{ 0.F, 1.F }) ==
                    models::getLevelsHistogramRange(tl::ImageRanges()));
                FTK_CHECK((tl::ImageRange{ 0.F, 1.F }) ==
                    models::getLevelsHistogramRange(ranges(.01F, .97F)));
                // Values all near zero: up to the greatest of them.
                const auto tiny = models::getLevelsHistogramRange(ranges(0.F, .000244F));
                FTK_CHECK(0.F == tiny.min && close(tiny.max * 1000.F, .244F));
                // Values far past one, and below zero: as they are, with
                // nothing of the picture left outside.
                FTK_CHECK((tl::ImageRange{ 0.F, 500.F }) ==
                    models::getLevelsHistogramRange(ranges(0.F, 500.F)));
                FTK_CHECK((tl::ImageRange{ -3.F, 500.F }) ==
                    models::getLevelsHistogramRange(ranges(-3.F, 500.F)));
                FTK_CHECK((tl::ImageRange{ 0.F, 1.02F }) ==
                    models::getLevelsHistogramRange(ranges(.01F, 1.02F)));
                // A dark picture: up to where it ends.
                const auto dark = models::getLevelsHistogramRange(ranges(0.F, .4F));
                FTK_CHECK(0.F == dark.min && close(dark.max, .4F));
                // The channels together, and not the alpha.
                tl::ImageRanges several;
                several.channels[0] = tl::ImageRange{ 2.F, 3.F };
                several.channels[1] = tl::ImageRange{ 5.F, 8.F };
                several.channels[3] = tl::ImageRange{ -100.F, 100.F };
                FTK_CHECK((tl::ImageRange{ 2.F, 8.F }) ==
                    models::getLevelsHistogramRange(several));
            }

            // The gamma's handle: in the middle for none, to the left for a
            // gamma that brightens, and each is the other's inverse.
            FTK_CHECK(close(.5F, models::getLevelsGammaPos(1.F)));
            FTK_CHECK(models::getLevelsGammaPos(2.F) < .5F);
            FTK_CHECK(models::getLevelsGammaPos(.5F) > .5F);
            for (const float gamma : { .25F, .5F, 1.F, 1.74F, 4.F })
            {
                FTK_CHECK(close(gamma, models::getLevelsGamma(models::getLevelsGammaPos(gamma))));
            }
            // The ends are kept to the gamma's limits.
            FTK_CHECK(close(.1F, models::getLevelsGamma(1.F)));
            FTK_CHECK(models::getLevelsGamma(0.F) <= 10.F);
        }
    }
}
