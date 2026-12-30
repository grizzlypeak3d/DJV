// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/DisplaysModelTest.h>

#include <djv/ModelsTest/ModelsTestUtil.h>

#include <djv/Models/ColorModel.h>
#include <djv/Models/DisplaysModel.h>
#include <djv/Models/SettingsKeys.h>

#include <ftk/UI/Settings.h>
#include <ftk/Core/Assert.h>

#include <algorithm>
#include <cmath>

namespace djv
{
    namespace models_tests
    {
        DisplaysModelTest::DisplaysModelTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::DisplaysModelTest")
        {}

        std::shared_ptr<DisplaysModelTest> DisplaysModelTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<DisplaysModelTest>(new DisplaysModelTest(context));
        }

        void DisplaysModelTest::run()
        {
            _functions();
            _model();
        }

        void DisplaysModelTest::_functions()
        {
            const std::vector<std::string> displays = { "sRGB", "Rec.2100-PQ" };
            const std::vector<std::string> views = { "ACES 2.0", "Un-tone-mapped" };

            // Nothing chosen follows the viewport; a display the
            // configuration has keeps its view when the display has it,
            // and takes the first otherwise; one it does not have follows
            // the viewport.
            FTK_CHECK(models::DisplayColor() ==
                models::validateDisplayColor({}, displays, views));
            FTK_CHECK((models::DisplayColor{ "Rec.2100-PQ", "Un-tone-mapped" }) ==
                models::validateDisplayColor({ "Rec.2100-PQ", "Un-tone-mapped" }, displays, views));
            FTK_CHECK((models::DisplayColor{ "Rec.2100-PQ", "ACES 2.0" }) ==
                models::validateDisplayColor({ "Rec.2100-PQ", "Gone" }, displays, views));
            FTK_CHECK(models::DisplayColor() ==
                models::validateDisplayColor({ "Gone", "ACES 2.0" }, displays, views));

            // Applied, a display turns color management on and leaves the
            // input to resolve; none leaves the options as they were.
            tl::OCIOOptions off;
            off.display = "sRGB";
            off.view = "ACES 2.0";
            FTK_CHECK(off == models::applyDisplayColor(off, {}));
            const auto on = models::applyDisplayColor(off, { "Rec.2100-PQ", "Un-tone-mapped" });
            FTK_CHECK(on.enabled);
            FTK_CHECK("Rec.2100-PQ" == on.display);
            FTK_CHECK("Un-tone-mapped" == on.view);
            FTK_CHECK(off.input == on.input);

            // The settings round trip.
            models::SecondaryDisplay secondary;
            secondary.color = { "Rec.2100-PQ", "Un-tone-mapped" };
            secondary.zoom = models::SecondaryZoom::SameAsViewport;
            secondary.monitor = "LG TV SSCR2";
            secondary.open = true;
            nlohmann::json json;
            models::to_json(json, secondary);
            models::SecondaryDisplay read;
            models::from_json(json, read);
            FTK_CHECK(secondary == read);

            // The view of an output. Fitting, it is fitted whatever the
            // viewport shows; following a fitted viewport it is fitted too.
            {
                const ftk::Size2I viewSize(1000, 600);
                const ftk::Size2I renderSize(1920, 1080);
                const ftk::Size2I outputSize(1920, 1200);
                // The viewport fits by its width: 1000 / 1920.
                const double viewFit = 1000.0 / 1920.0;
                const ftk::V2I viewFitPos(0, static_cast<int>(300 - 540 * viewFit));
                FTK_CHECK(models::OutputView() == models::getOutputView(
                    models::SecondaryZoom::Fit,
                    ftk::V2I(-200, -100), 2.0, false,
                    viewSize, renderSize, outputSize));
                FTK_CHECK(models::OutputView() == models::getOutputView(
                    models::SecondaryZoom::SameAsViewport,
                    viewFitPos, viewFit, true,
                    viewSize, renderSize, outputSize));

                // Following a viewport that shows the picture as a fit
                // would, not fitted: the output's own fit, the picture in
                // the middle at 1920 / 1920.
                const auto same = models::getOutputView(
                    models::SecondaryZoom::SameAsViewport,
                    viewFitPos, viewFit, false,
                    viewSize, renderSize, outputSize);
                FTK_CHECK(!same.frame);
                FTK_CHECK(std::abs(same.zoom - 1.0) < .0001);
                FTK_CHECK(std::abs(same.pos.x - 0) <= 1);
                FTK_CHECK(std::abs(same.pos.y - 60) <= 1);

                // Zoomed to twice that about the middle of the viewport,
                // the output is at twice its fit about its own middle.
                const double zoom = viewFit * 2.0;
                const ftk::V2I pos(
                    static_cast<int>(500 - 960 * zoom),
                    static_cast<int>(300 - 540 * zoom));
                const auto twice = models::getOutputView(
                    models::SecondaryZoom::SameAsViewport,
                    pos, zoom, false,
                    viewSize, renderSize, outputSize);
                FTK_CHECK(!twice.frame);
                FTK_CHECK(std::abs(twice.zoom - 2.0) < .0001);
                FTK_CHECK(std::abs(twice.pos.x - (960 - 960 * 2)) <= 2);
                FTK_CHECK(std::abs(twice.pos.y - (600 - 540 * 2)) <= 2);

                // Panned across the picture, the output pans the same
                // distance across it: 100 viewport pixels at this zoom are
                // 192 of the output's.
                const auto panned = models::getOutputView(
                    models::SecondaryZoom::SameAsViewport,
                    pos + ftk::V2I(100, 0), zoom, false,
                    viewSize, renderSize, outputSize);
                FTK_CHECK(std::abs((panned.pos.x - twice.pos.x) - 192) <= 1);
                FTK_CHECK(panned.pos.y == twice.pos.y);

                // With nothing to go by -- no picture, no size -- fitted.
                FTK_CHECK(models::OutputView() == models::getOutputView(
                    models::SecondaryZoom::SameAsViewport,
                    pos, zoom, false,
                    viewSize, ftk::Size2I(), outputSize));
                FTK_CHECK(models::OutputView() == models::getOutputView(
                    models::SecondaryZoom::SameAsViewport,
                    pos, zoom, false,
                    ftk::Size2I(), renderSize, outputSize));
            }

            // The secondary window fits the picture unless it is asked to
            // follow the viewport, and settings from before the choice
            // read as that.
            FTK_CHECK(models::SecondaryZoom::Fit == models::SecondaryDisplay().zoom);
            json.erase("Zoom");
            models::SecondaryDisplay before;
            models::from_json(json, before);
            FTK_CHECK(models::SecondaryZoom::Fit == before.zoom);

            // The path the picture takes to a place, as it is said: the
            // input, the look, and the display and view, a step a line.
            const std::string arrow = "\xe2\x86\x92 ";
            using Labels = std::vector<std::string>;
            tl::OCIOOptions managed = off;
            managed.enabled = true;
            managed.input = "ACEScg";
            managed.look = "Show";
            tl::LUTOptions lut;
            models::ColorChain chain = models::getColorChain(managed, "ACEScg (file)", lut);
            FTK_CHECK(chain.managed);
            FTK_CHECK((Labels{
                "ACEScg (file)",
                arrow + "Look: Show",
                arrow + "sRGB / ACES 2.0" }) == models::getChainLabels(chain));
            FTK_CHECK(
                "ACEScg (file)\n" + arrow + "Look: Show\n" + arrow + "sRGB / ACES 2.0" ==
                models::getChainLabel(chain));

            // OpenColorIO off is said, and a place with a display of its own
            // is color managed all the same. The input is resolved whether
            // or not OpenColorIO is on, as the color model's options have
            // it.
            tl::OCIOOptions resolvedOff = off;
            resolvedOff.input = "ACEScg";
            chain = models::getColorChain(resolvedOff, "ACEScg (file)", lut);
            FTK_CHECK(!chain.managed);
            FTK_CHECK((Labels{ "OCIO is off" }) == models::getChainLabels(chain));
            chain = models::getColorChain(
                resolvedOff, "ACEScg (file)", lut, { "Rec.2100-PQ", "Un-tone-mapped" });
            FTK_CHECK(chain.managed);
            FTK_CHECK((Labels{
                "ACEScg (file)",
                arrow + "Rec.2100-PQ / Un-tone-mapped" }) == models::getChainLabels(chain));

            // The LUT is where it is applied, after the configuration or
            // before it, and applies with OpenColorIO off as well.
            lut.enabled = true;
            lut.fileName = "/luts/grade.cube";
            lut.order = tl::LUTOrder::PostConfig;
            chain = models::getColorChain(resolvedOff, "ACEScg (file)", lut);
            FTK_CHECK((Labels{
                "OCIO is off",
                arrow + "LUT: grade.cube" }) == models::getChainLabels(chain));
            lut.order = tl::LUTOrder::PreConfig;
            chain = models::getColorChain(managed, "ACEScg (file)", lut);
            FTK_CHECK((Labels{
                "LUT: grade.cube",
                arrow + "ACEScg (file)",
                arrow + "Look: Show",
                arrow + "sRGB / ACES 2.0" }) == models::getChainLabels(chain));

            // A LUT is a part of the look where it comes first, and the
            // display's calibration where it comes last; without
            // OpenColorIO there is only the look.
            FTK_CHECK("grade.cube, Show" == models::getLookLabel(chain));
            FTK_CHECK("sRGB, ACES 2.0" == models::getDisplayLabel(chain));
            FTK_CHECK(!models::isCalibration(managed, lut));
            lut.order = tl::LUTOrder::PostConfig;
            lut.direction = tl::LUTDirection::Inverse;
            chain = models::getColorChain(managed, "ACEScg (file)", lut);
            FTK_CHECK("Show" == models::getLookLabel(chain));
            FTK_CHECK("sRGB, ACES 2.0, grade.cube (inverse)" == models::getDisplayLabel(chain));
            FTK_CHECK(arrow + "LUT: grade.cube (inverse)" == models::getChainLabels(chain).back());
            FTK_CHECK(models::isCalibration(managed, lut));
            chain = models::getColorChain(off, std::string(), lut);
            FTK_CHECK("grade.cube (inverse)" == models::getLookLabel(chain));
            FTK_CHECK(models::getDisplayLabel(chain).empty());
            FTK_CHECK(!models::isCalibration(off, lut));
            lut = tl::LUTOptions();
            FTK_CHECK(!models::isCalibration(managed, lut));

            // A file that declares a color space the configuration does not
            // have is not color managed; a timeline, whose clips resolve one
            // by one, is.
            tl::OCIOOptions automatic = managed;
            automatic.input.clear();
            automatic.look.clear();
            chain = models::getColorChain(automatic, "XYZ (not in the configuration)", lut);
            FTK_CHECK(chain.unresolved);
            FTK_CHECK((Labels{
                "XYZ (not in the configuration)",
                arrow + "Not color managed" }) == models::getChainLabels(chain));
            chain = models::getColorChain(automatic, "Per clip", lut);
            FTK_CHECK(!chain.unresolved);
            FTK_CHECK((Labels{
                "Per clip",
                arrow + "sRGB / ACES 2.0" }) == models::getChainLabels(chain));

            // Managed with nothing to say of it, as with no configuration,
            // is said rather than left blank.
            tl::OCIOOptions empty;
            empty.enabled = true;
            FTK_CHECK((Labels{ "Not color managed" }) ==
                models::getChainLabels(models::getColorChain(empty, std::string(), lut)));

            // What a screen is sent and told comes last.
            chain.signal = "2160p 24";
            chain.hdr = "HDR (PQ)";
            FTK_CHECK(arrow + "2160p 24, HDR (PQ)" == models::getChainLabels(chain).back());
            chain.signal.clear();
            FTK_CHECK(arrow + "HDR (PQ)" == models::getChainLabels(chain).back());
        }

        void DisplaysModelTest::_model()
        {
            auto settings = createTestSettings(_context);
            auto colorModel = models::ColorModel::create(_context, settings);
            {
                auto model = models::DisplaysModel::create(_context, settings, colorModel);
                FTK_CHECK(models::SecondaryDisplay() == model->getSecondary());
                FTK_CHECK(models::DisplayColor() == model->observeSecondaryColor()->get());
                FTK_CHECK(!model->observeSecondaryHDRTransfer()->get().has_value());

#if defined(TLRENDER_OCIO)
                // The configuration's displays, and a display chosen from
                // them is what the window is given, with a view it has.
                const auto lists = model->observeSecondaryLists()->get();
                FTK_CHECK(!lists.displays.empty());
                FTK_CHECK(!lists.views.empty());
                if (!lists.displays.empty())
                {
                    const std::string display = lists.displays.back();
                    model->setSecondaryColor({ display, "No such view" });
                    const auto color = model->observeSecondaryColor()->get();
                    FTK_CHECK(display == color.display);
                    const auto views = model->observeSecondaryLists()->get().views;
                    FTK_CHECK(std::find(views.begin(), views.end(), color.view) != views.end());
                }

                // A PQ display is HDR, and an SDR one is not; the built in
                // configuration has both.
                model->setSecondaryColor({ "Rec.2100-PQ - Display", "" });
                FTK_CHECK(tl::HDR_EOTF::ST2084 == model->observeSecondaryHDRTransfer()->get());
                model->setSecondaryColor({ "sRGB - Display", "" });
                FTK_CHECK(tl::HDR_EOTF::SDR == model->observeSecondaryHDRTransfer()->get());

                // With OpenColorIO off the viewport is not color managed,
                // and the window with a display of its own is; turned on,
                // the viewport is as well, and a LUT is on both paths.
                FTK_CHECK(!model->observeViewportChain()->get().managed);
                FTK_CHECK(model->observeSecondaryChain()->get().managed);
                FTK_CHECK("sRGB - Display" == model->observeSecondaryChain()->get().display);
                tl::OCIOOptions options = colorModel->getOCIOOptions();
                options.enabled = true;
                colorModel->setOCIOOptions(options);
                FTK_CHECK(model->observeViewportChain()->get().managed);
                FTK_CHECK(!model->observeViewportChain()->get().display.empty());
                tl::LUTOptions lut;
                lut.enabled = true;
                lut.fileName = "grade.cube";
                colorModel->setLUTOptions(lut);
                FTK_CHECK("grade.cube" == model->observeViewportChain()->get().lut);
                FTK_CHECK("grade.cube" == model->observeSecondaryChain()->get().lut);
                colorModel->setLUTOptions(tl::LUTOptions());
                options.enabled = false;
                colorModel->setOCIOOptions(options);
                FTK_CHECK(!model->observeViewportChain()->get().managed);
#endif // TLRENDER_OCIO

                // A display the configuration does not have follows the
                // viewport, though it is kept as chosen.
                model->setSecondaryColor({ "No such display", "" });
                FTK_CHECK("No such display" == model->getSecondary().color.display);
                FTK_CHECK(models::DisplayColor() == model->observeSecondaryColor()->get());
                FTK_CHECK(!model->observeSecondaryHDRTransfer()->get().has_value());

                model->setSecondaryMonitor("LG TV SSCR2");
                FTK_CHECK(models::SecondaryZoom::Fit == model->getSecondary().zoom);
                model->setSecondaryZoom(models::SecondaryZoom::SameAsViewport);
                model->setSecondaryOpen(true);
                FTK_CHECK(model->getSecondary().open);
                model->save();
            }
            {
                // Remembered.
                auto model = models::DisplaysModel::create(_context, settings, colorModel);
                FTK_CHECK("LG TV SSCR2" == model->getSecondary().monitor);
                FTK_CHECK(models::SecondaryZoom::SameAsViewport == model->getSecondary().zoom);
                FTK_CHECK("No such display" == model->getSecondary().color.display);
                FTK_CHECK(model->getSecondary().open);
            }
        }
    }
}
