// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/ColorModelTest.h>

#include <djv/ModelsTest/ModelsTestUtil.h>

#include <djv/Models/ColorModel.h>
#include <djv/Models/OCIOModel.h>

#include <ftk/Core/Assert.h>
#include <ftk/Core/Path.h>

#include <filesystem>
#include <fstream>

namespace djv
{
    namespace models_tests
    {
        ColorModelTest::ColorModelTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::ColorModelTest")
        {}

        std::shared_ptr<ColorModelTest> ColorModelTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<ColorModelTest>(new ColorModelTest(context));
        }

        void ColorModelTest::run()
        {
            _resolve();
            _labels();
            _lut();
            _fitToConfig();
            _ocioIndexes();
            _defaults();
        }

        // Choosing a display by its index shows in the data: its index and
        // the views it has. Only setOptions() had updated them.
        void ColorModelTest::_ocioIndexes()
        {
#if defined(TLRENDER_OCIO)
            auto model = models::OCIOModel::create(_context);
            tl::OCIOOptions options = model->observeOptions()->get();
            options.enabled = true;
            model->setOptions(options);
            const auto data = model->observeData()->get();
            if (data.displays.size() > 2)
            {
                const size_t index = data.displayIndex != 1 ? 1 : 2;
                model->setDisplayIndex(index);
                const auto after = model->observeData()->get();
                FTK_CHECK(index == after.displayIndex);
                FTK_CHECK(after.displays[index] == model->observeOptions()->get().display);
            }
#endif // TLRENDER_OCIO
        }

        // Options that name what the configuration does not have -- saved
        // with another configuration, or another version of it -- are fitted
        // to it: the input becomes automatic, the display and the view its
        // defaults, the look none.
        void ColorModelTest::_fitToConfig()
        {
#if defined(TLRENDER_OCIO)
            auto settings = createTestSettings(_context);
            auto model = models::ColorModel::create(_context, settings);
            tl::OCIOOptions options = model->getOCIOOptions();
            options.enabled = true;
            const std::string display = options.display;
            const std::string view = options.view;
            FTK_CHECK(!display.empty());
            FTK_CHECK(!view.empty());

            options.input = "No such color space";
            options.look = "No such look";
            model->setOCIOOptions(options);
            FTK_CHECK(model->getOCIOOptions().input.empty());
            FTK_CHECK(model->getOCIOOptions().look.empty());
            FTK_CHECK(display == model->getOCIOOptions().display);
            FTK_CHECK(view == model->getOCIOOptions().view);

            options.input = std::string();
            options.look = std::string();
            options.view = "No such view";
            model->setOCIOOptions(options);
            FTK_CHECK(display == model->getOCIOOptions().display);
            FTK_CHECK(view == model->getOCIOOptions().view);

            options.display = "No such display";
            model->setOCIOOptions(options);
            FTK_CHECK(display == model->getOCIOOptions().display);
            FTK_CHECK(view == model->getOCIOOptions().view);

            // A role names a color space, and stays.
            options.display = display;
            options.view = view;
            options.input = "scene_linear";
            model->setOCIOOptions(options);
            FTK_CHECK("scene_linear" == model->getOCIOOptions().input);
#endif // TLRENDER_OCIO
        }

        void ColorModelTest::_defaults()
        {
            // OpenColorIO off by default unless the application turns it
            // on, as DJV Studio does; the environment variable turns it on
            // regardless, so the test stands aside when it is set.
            if (!tl::hasOCIOEnvVar())
            {
                FTK_CHECK(!models::ColorModel::getDefaultOCIOOptions().enabled);
                models::ColorModel::setDefaultOCIOEnabled(true);
                const auto options = models::ColorModel::getDefaultOCIOOptions();
                FTK_CHECK(options.enabled);
                FTK_CHECK(tl::OCIOConfig::BuiltIn == options.config);
                models::ColorModel::setDefaultOCIOEnabled(false);
                FTK_CHECK(!models::ColorModel::getDefaultOCIOOptions().enabled);
            }
        }

        // The resolution order against the built-in configuration, which
        // carries the canonical names and interop aliases the resolver
        // matches. The tests compare resolutions to each other rather than
        // to configuration names, so a configuration update that renames a
        // space does not break them. Without OpenColorIO -- the GLES3
        // continuous integration build -- nothing resolves, and the tests
        // check that instead.
        void ColorModelTest::_resolve()
        {
            auto settings = createTestSettings(_context);
            auto model = models::ColorModel::create(_context, settings);

#if defined(TLRENDER_OCIO)
            // The colorInteropID attribute is the file naming its color
            // space directly.
            const std::string rec709 = model->resolveInput(
                "render.0001.exr", { { "colorInteropID", "lin_rec709" } });
            FTK_CHECK(!rec709.empty());

            // Chromaticities within tolerance of a standard set resolve
            // to that set.
            FTK_CHECK(rec709 == model->resolveInput(
                "render.0001.exr",
                { { "Chromaticities",
                    "0.64 0.33 0.3 0.6 0.15 0.06 0.3127 0.329" } }));
            const std::string acescg = model->resolveInput(
                "render.0001.exr",
                { { "Chromaticities",
                    "0.713 0.293 0.165 0.83 0.128 0.044 0.32168 0.33767" } });
            FTK_CHECK(!acescg.empty());
            FTK_CHECK(acescg != rec709);

            // An OpenEXR that declares nothing is what the configuration's
            // rules say, not the format's default: the built-in
            // configuration has a rule for the extension.
            const std::string exrRule = model->resolveInput("render.0001.exr");
            FTK_CHECK(!exrRule.empty());

            // A declaration the configuration cannot match resolves nothing,
            // even for an OpenEXR: the file said what it is, and neither the
            // format default nor an extension rule may paper over it.
            FTK_CHECK(model->resolveInput(
                "render.0001.exr",
                { { "colorInteropID", "not_a_color_space" } }).empty());

            // Movie color primaries and transfer tags resolve like a
            // declaration.
            FTK_CHECK(!model->resolveInput(
                "movie.mov",
                { { "Color Primaries", "bt709" },
                  { "Color Transfer", "iec61966-2-1" } }).empty());

            // Display P3, as an iPhone's photo says it, is the
            // configuration's P3, not its sRGB.
            const std::string p3 = model->resolveInput(
                "photo.heic",
                { { "Color Primaries", "smpte432" },
                  { "Color Transfer", "iec61966-2-1" } });
            FTK_CHECK(!p3.empty());
            FTK_CHECK(p3 != model->resolveInput(
                "movie.mov",
                { { "Color Primaries", "bt709" },
                  { "Color Transfer", "iec61966-2-1" } }));

            // Primaries alone are not a declaration: what the transfer
            // would be is for the configuration's rules to say, not for
            // a guess here, so the file resolves as an untagged one.
            FTK_CHECK(model->resolveInput(
                "clip.xyz", { { "Color Primaries", "bt709" } }) ==
                model->resolveInput("clip.xyz"));

            // A file that declares nothing and matches no other rule takes
            // the configuration's default rule.
            FTK_CHECK(!model->resolveInput("image.png").empty());

            // A timeline is a container of media in their own color spaces,
            // not an image with one of its own.
            FTK_CHECK(model->resolveInput("timeline.otio").empty());
            FTK_CHECK(model->resolveInput("timeline.otioz").empty());

            // The user's extension assignments outrank everything the file
            // says and the configuration's rules.
            model->setExtColorSpaces({ { ".exr", acescg } });
            FTK_CHECK(acescg == model->resolveInput("render.0001.exr"));
#else // TLRENDER_OCIO
            FTK_CHECK(model->resolveInput(
                "render.0001.exr",
                { { "colorInteropID", "lin_rec709" } }).empty());
            FTK_CHECK(model->resolveInput("image.png").empty());
#endif // TLRENDER_OCIO
        }

        // The LUTs beside the one in use, and stepping through them.
        void ColorModelTest::_lut()
        {
            auto settings = createTestSettings(_context);
            auto model = models::ColorModel::create(_context, settings);

            // Nothing to step from.
            model->stepLUT(1);
            FTK_CHECK(tl::LUTOptions() == model->getLUTOptions());

#if defined(TLRENDER_OCIO)
            const std::filesystem::path dir = ftk::createTmpDir();
            for (const std::string name : { "b.cube", "A.CUBE", "c.cc", "notes.txt", "d.exr" })
            {
                std::ofstream(dir / name).put(' ');
            }
            const auto file =
                [&dir](const std::string& name)
                {
                    return ftk::fromFileSystem(dir / name);
                };

            // By name whatever the case, and only LUTs.
            FTK_CHECK(
                (std::vector<std::string>{ file("A.CUBE"), file("b.cube"), file("c.cc") }) ==
                models::getLUTFiles(file("b.cube")));

            // Written the way the name given is, so that it is found among
            // them: on Windows with either slash.
            const std::string slashes = ftk::fromFileSystem(dir) + "//";
            FTK_CHECK(
                (std::vector<std::string>{ slashes + "A.CUBE", slashes + "b.cube", slashes + "c.cc" }) ==
                models::getLUTFiles(slashes + "b.cube"));

            // One that is not there is in the list, so that it can be
            // stepped away from; so is one whose directory is not.
            FTK_CHECK(4 == models::getLUTFiles(file("gone.cube")).size());
            const std::string gone = ftk::fromFileSystem(dir / "gone" / "a.cube");
            FTK_CHECK(std::vector<std::string>{ gone } == models::getLUTFiles(gone));

            // Around at the ends, turning the LUT on and leaving the rest
            // of its options alone.
            tl::LUTOptions options;
            options.fileName = file("b.cube");
            options.order = tl::LUTOrder::PreConfig;
            options.direction = tl::LUTDirection::Inverse;
            model->setLUTOptions(options);
            model->stepLUT(1);
            options.enabled = true;
            options.fileName = file("c.cc");
            FTK_CHECK(options == model->getLUTOptions());
            model->stepLUT(1);
            FTK_CHECK(file("A.CUBE") == model->getLUTOptions().fileName);
            model->stepLUT(-1);
            FTK_CHECK(file("c.cc") == model->getLUTOptions().fileName);

            std::filesystem::remove_all(dir);
#endif // TLRENDER_OCIO
        }

        // The resolved input label names the resolution and its source, or
        // says why nothing resolved.
        void ColorModelTest::_labels()
        {
            auto settings = createTestSettings(_context);
            auto model = models::ColorModel::create(_context, settings);

            // The label is resolved for the active file, and only while the
            // options are enabled with an automatic (empty) input.
            tl::OCIOOptions options;
            options.enabled = true;
            model->setOCIOOptions(options);

#if defined(TLRENDER_OCIO)
            const std::string rec709 = model->resolveInput(
                "render.0001.exr", { { "colorInteropID", "lin_rec709" } });
            model->setActiveFiles({ { "render.0001.exr", {} } });
            FTK_CHECK(
                model->resolveInput("render.0001.exr") + " (file rules)" ==
                model->observeResolvedInput()->get());

            // Matching only the default rule says so, since that is the
            // configuration's answer for everything it names no rule for.
            model->setActiveFiles({ { "image.png", {} } });
            FTK_CHECK(
                model->resolveInput("image.png") + " (default rule)" ==
                model->observeResolvedInput()->get());

            model->setActiveFiles({ {
                "render.0001.exr",
                { { "colorInteropID", "lin_rec709" } } } });
            FTK_CHECK(
                rec709 + " (file)" ==
                model->observeResolvedInput()->get());

            model->setActiveFiles({ {
                "render.0001.exr",
                { { "colorInteropID", "not_a_color_space" } } } });
            FTK_CHECK(
                "not_a_color_space (not in the configuration)" ==
                model->observeResolvedInput()->get());

            // Any file's, whichever is active: a timeline's current clip.
            FTK_CHECK(
                rec709 + " (file)" ==
                model->resolveInputLabel(
                    "clip.0001.exr", { { "colorInteropID", "lin_rec709" } }));
            FTK_CHECK("Per clip" == model->resolveInputLabel("timeline.otio"));

            // A timeline has no input of its own; the label says why,
            // rather than being empty.
            model->setActiveFiles({ { "timeline.otioz", {} } });
            FTK_CHECK("Per clip" == model->observeResolvedInput()->get());
            FTK_CHECK(model->resolveInput("timeline.otioz").empty());

            model->setExtColorSpaces({ { ".exr", rec709 } });
            model->setActiveFiles({ { "render.0001.exr", {} } });
            FTK_CHECK(
                rec709 + " (extension)" ==
                model->observeResolvedInput()->get());
#else // TLRENDER_OCIO
            model->setActiveFiles({ { "render.0001.exr", {} } });
            FTK_CHECK(model->observeResolvedInput()->get().empty());
#endif // TLRENDER_OCIO
        }
    }
}
