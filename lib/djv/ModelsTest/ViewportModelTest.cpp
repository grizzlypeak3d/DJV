// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/ViewportModelTest.h>

#include <djv/ModelsTest/ModelsTestUtil.h>

#include <djv/Models/ViewportModel.h>


#include <ftk/UI/Settings.h>

#include <ftk/Core/Assert.h>
#include <ftk/Core/Observable.h>

#include <filesystem>

namespace djv
{
    namespace models_tests
    {
        ViewportModelTest::ViewportModelTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::ViewportModelTest")
        {}

        std::shared_ptr<ViewportModelTest> ViewportModelTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<ViewportModelTest>(new ViewportModelTest(context));
        }

        void ViewportModelTest::run()
        {
            _behavior();
            _colorAdjustments();
            _colorPicker();
            _persistence();
        }

        void ViewportModelTest::_colorPicker()
        {
            // The options: one pixel, as it is, until they are changed;
            // and a size below one is one.
            const auto settings = ftk::Settings::create(_context, std::filesystem::path(), true);
            auto model = models::ViewportModel::create(_context, settings);
            FTK_CHECK(models::ColorPickerOptions() == model->getColorPickerOptions());
            FTK_CHECK(1 == model->getColorPickerOptions().sampleSize);
            FTK_CHECK(models::ColorPickerFormat::Float == model->getColorPickerOptions().format);
            FTK_CHECK(models::ColorPickerSource::Display == model->getColorPickerOptions().source);
            models::ColorPickerOptions options;
            options.sampleSize = 0;
            options.format = models::ColorPickerFormat::U10;
            model->setColorPickerOptions(options);
            FTK_CHECK(1 == model->getColorPickerOptions().sampleSize);
            FTK_CHECK(models::ColorPickerFormat::U10 == model->getColorPickerOptions().format);

            // What is read is kept with the rest.
            options.source = models::ColorPickerSource::Scene;
            model->setColorPickerOptions(options);
            FTK_CHECK(models::ColorPickerSource::Scene == model->getColorPickerOptions().source);

            // The sizes offered start with the one pixel and are odd, so
            // that the pixel picked is in the middle.
            const auto sizes = models::getColorPickerSampleSizes();
            FTK_CHECK(!sizes.empty() && 1 == sizes.front());
            for (int size : sizes)
            {
                FTK_CHECK(1 == size % 2);
            }
            FTK_CHECK("1 pixel" == models::getColorPickerSampleLabel(1));
            FTK_CHECK("5 x 5" == models::getColorPickerSampleLabel(5));

            // A color as it is, to three places: the first 8-bit value
            // above black is not black.
            const ftk::Color4F color(1.F / 255.F, .5F, 1.F, 1.F);
            FTK_CHECK("0.004 0.500 1.000 1.000" ==
                models::getColorPickerText(color, models::ColorPickerFormat::Float));
            // As code values, rounded.
            FTK_CHECK("1 128 255 255" ==
                models::getColorPickerText(color, models::ColorPickerFormat::U8));
            FTK_CHECK("4 512 1023 1023" ==
                models::getColorPickerText(color, models::ColorPickerFormat::U10));
            FTK_CHECK("16 2048 4095 4095" ==
                models::getColorPickerText(color, models::ColorPickerFormat::U12));
            FTK_CHECK("257 32768 65535 65535" ==
                models::getColorPickerText(color, models::ColorPickerFormat::U16));
            // Past the range of the bit depth they are not clamped, so
            // that a value over white or under black shows.
            FTK_CHECK("-26 510 0 255" ==
                models::getColorPickerText(
                    ftk::Color4F(-.1F, 2.F, 0.F, 1.F),
                    models::ColorPickerFormat::U8));
            // With a width, each value is padded to it.
            FTK_CHECK("   1  128  255  255" ==
                models::getColorPickerText(
                    color,
                    models::ColorPickerFormat::U8,
                    models::getColorPickerWidth(models::ColorPickerFormat::U8)));

            // The options are written as they are named.
            nlohmann::json json;
            models::ColorPickerOptions written;
            written.sampleSize = 11;
            written.format = models::ColorPickerFormat::U16;
            written.source = models::ColorPickerSource::Scene;
            to_json(json, written);
            models::ColorPickerOptions read;
            from_json(json, read);
            FTK_CHECK(written == read);
            // Settings written before there was a choice of what is read
            // read the display.
            json.erase("Source");
            read = models::ColorPickerOptions();
            from_json(json, read);
            FTK_CHECK(models::ColorPickerSource::Display == read.source);
        }

        void ViewportModelTest::_behavior()
        {
            // In-memory settings keep this test isolated (no file I/O).
            auto settings = createTestSettings(_context);
            auto model = models::ViewportModel::create(_context, settings);

            // Observe the color buffer type. With ObserverAction::Trigger (the
            // default) the callback fires immediately with the current value.
            ftk::ImageType colorBuffer = ftk::ImageType::None;
            auto observer = ftk::Observer<ftk::ImageType>::create(
                model->observeColorBuffer(),
                [&colorBuffer](const ftk::ImageType& value) { colorBuffer = value; });

            // The observer should see the current (default) value. The default is
            // platform-dependent, so compare against the model rather than a
            // literal.
            FTK_CHECK(model->getColorBuffer() == colorBuffer);

            // Set the color buffer; the observer should see the change.
            model->setColorBuffer(ftk::ImageType::RGBA_U16);
            FTK_CHECK(ftk::ImageType::RGBA_U16 == model->getColorBuffer());

            FTK_CHECK(!model->getDither());
            model->setDither(true);
            FTK_CHECK(model->getDither());
            FTK_CHECK(ftk::ImageType::RGBA_U16 == colorBuffer);
        }

        void ViewportModelTest::_colorAdjustments()
        {
            auto settings = createTestSettings(_context);
            auto model = models::ViewportModel::create(_context, settings);
            FTK_CHECK(!model->hasColorAdjustments());

            tl::DisplayOptions options = model->getDisplayOptions();
            options.channels = ftk::ChannelDisplay::Red;
            options.negative = true;
            model->setDisplayOptions(options);
            // How the picture is viewed is not an adjustment.
            FTK_CHECK(!model->hasColorAdjustments());

            options.color.enabled = true;
            options.color.hue = 90.F;
            options.levels.enabled = true;
            options.levels.gamma = 2.F;
            options.exposure.enabled = true;
            options.softClip.enabled = true;
            model->setDisplayOptions(options);
            FTK_CHECK(model->hasColorAdjustments());

            // Each half on its own.
            model->resetColorAdjustments(true, false);
            FTK_CHECK(model->getDisplayOptions().color == tl::Color());
            FTK_CHECK(!model->getDisplayOptions().exposure.enabled);
            FTK_CHECK(!model->getDisplayOptions().softClip.enabled);
            FTK_CHECK(model->getDisplayOptions().levels.enabled);
            FTK_CHECK(model->hasColorAdjustments());
            model->resetColorAdjustments(false, true);
            FTK_CHECK(model->getDisplayOptions().levels == tl::Levels());
            FTK_CHECK(!model->hasColorAdjustments());

            // And the view options left as they were.
            FTK_CHECK(ftk::ChannelDisplay::Red == model->getDisplayOptions().channels);
            FTK_CHECK(model->getDisplayOptions().negative);
        }

        void ViewportModelTest::_persistence()
        {
            // A real (temporary) file is needed so the state survives across
            // model instances.
            const std::filesystem::path path =
                std::filesystem::temp_directory_path() / "djv-ViewportModelTest.json";
            std::filesystem::remove(path);

            // Change to a value that differs from either platform default, so a
            // successful reload proves the value was loaded rather than defaulted.
            {
                auto settings = ftk::Settings::create(_context, path, true);
                auto model = models::ViewportModel::create(_context, settings);
                model->setColorBuffer(ftk::ImageType::RGBA_U16);
                models::ColorPickerOptions colorPicker;
                colorPicker.sampleSize = 5;
                colorPicker.format = models::ColorPickerFormat::U8;
                model->setColorPickerOptions(colorPicker);
            }

            // Recreate from the same file (reset=false loads it) and verify.
            {
                auto settings = ftk::Settings::create(_context, path, false);
                auto model = models::ViewportModel::create(_context, settings);
                FTK_CHECK(ftk::ImageType::RGBA_U16 == model->getColorBuffer());
                FTK_CHECK(5 == model->getColorPickerOptions().sampleSize);
                FTK_CHECK(models::ColorPickerFormat::U8 == model->getColorPickerOptions().format);
            }

            std::filesystem::remove(path);
        }
    }
}
