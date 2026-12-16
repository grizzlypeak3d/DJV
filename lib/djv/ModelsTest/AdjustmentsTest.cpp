// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/AdjustmentsTest.h>

#include <djv/Models/Adjustments.h>

#include <ftk/Core/Assert.h>

#include <algorithm>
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
        }
    }
}
