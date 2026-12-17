// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/ColorTabsModelTest.h>

#include <djv/ModelsTest/ModelsTestUtil.h>

#include <djv/Models/Adjustments.h>
#include <djv/Models/ColorModel.h>
#include <djv/Models/ColorTabsModel.h>
#include <djv/Models/ViewportModel.h>

#include <ftk/UI/Settings.h>

#include <ftk/Core/Assert.h>
#include <ftk/Core/Path.h>

#include <filesystem>

namespace djv
{
    namespace models_tests
    {
        namespace
        {
            typedef std::vector<std::string> Labels;

            struct Models
            {
                Models(
                    const std::shared_ptr<ftk::Context>& context,
                    const std::shared_ptr<ftk::Settings>& settings) :
                    color(models::ColorModel::create(context, settings)),
                    viewport(models::ViewportModel::create(context, settings)),
                    tabs(models::ColorTabsModel::create(settings, color, viewport))
                {}

                std::shared_ptr<models::ColorModel> color;
                std::shared_ptr<models::ViewportModel> viewport;
                std::shared_ptr<models::ColorTabsModel> tabs;

                void setLUT(const std::string& value)
                {
                    tl::LUTOptions options;
                    options.enabled = !value.empty();
                    options.fileName = value;
                    color->setLUTOptions(options);
                }

                void setExposure(float value)
                {
                    auto options = viewport->getDisplayOptions();
                    options.exposure.enabled = 0.F != value;
                    options.exposure.exposure = value;
                    viewport->setDisplayOptions(options);
                }

                Labels labels() const
                {
                    return models::getColorTabLabels(tabs->getTabs());
                }
            };
        }

        ColorTabsModelTest::ColorTabsModelTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "djv::models_tests::ColorTabsModelTest")
        {}

        std::shared_ptr<ColorTabsModelTest> ColorTabsModelTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<ColorTabsModelTest>(new ColorTabsModelTest(context));
        }

        void ColorTabsModelTest::run()
        {
            _tabs();
            _settings();
            _labels();
            _persistence();
        }

        void ColorTabsModelTest::_tabs()
        {
            Models m(_context, createTestSettings(_context));
            FTK_CHECK(1 == m.tabs->getTabs().size());
            FTK_CHECK(0 == m.tabs->getCurrent());

            // The last one stays, and is the next and the previous.
            m.tabs->close(0);
            m.tabs->next();
            m.tabs->prev();
            FTK_CHECK(1 == m.tabs->getTabs().size());
            FTK_CHECK(0 == m.tabs->getCurrent());

            // One is added after the current one, and gone to.
            m.setLUT("a.cube");
            m.tabs->add();
            m.setLUT("b.cube");
            m.tabs->add();
            m.setLUT("c.cube");
            FTK_CHECK((Labels{ "a", "b", "c" }) == m.labels());
            FTK_CHECK(2 == m.tabs->getCurrent());
            m.tabs->setCurrent(0);
            m.tabs->add();
            m.setLUT("d.cube");
            FTK_CHECK((Labels{ "a", "d", "b", "c" }) == m.labels());
            FTK_CHECK(1 == m.tabs->getCurrent());

            // Around at the ends, and nowhere that is not there.
            m.tabs->setCurrent(3);
            m.tabs->next();
            FTK_CHECK(0 == m.tabs->getCurrent());
            m.tabs->prev();
            FTK_CHECK(3 == m.tabs->getCurrent());
            m.tabs->setCurrent(4);
            m.tabs->setCurrent(-1);
            FTK_CHECK(3 == m.tabs->getCurrent());

            // Closing another leaves the settings alone; closing the
            // current one goes to the one that takes its place.
            m.tabs->close(0);
            FTK_CHECK((Labels{ "d", "b", "c" }) == m.labels());
            FTK_CHECK(2 == m.tabs->getCurrent());
            FTK_CHECK("c.cube" == m.color->getLUTOptions().fileName);
            m.tabs->close(2);
            FTK_CHECK(1 == m.tabs->getCurrent());
            FTK_CHECK("b.cube" == m.color->getLUTOptions().fileName);
            m.tabs->setCurrent(0);
            m.tabs->close(0);
            FTK_CHECK(0 == m.tabs->getCurrent());
            FTK_CHECK("b.cube" == m.color->getLUTOptions().fileName);
            FTK_CHECK(Labels{ "b" } == m.labels());
            m.tabs->close(5);

            // Closing loses nothing when the tab is a copy of another, or
            // has the default settings, or is the last one.
            FTK_CHECK(!m.tabs->closeLoses(0));
            FTK_CHECK(!m.tabs->closeOthersLoses());
            m.tabs->add();
            FTK_CHECK(!m.tabs->closeLoses(0));
            FTK_CHECK(!m.tabs->closeLoses(1));
            FTK_CHECK(!m.tabs->closeOthersLoses());
            m.tabs->rename(1, "Named");
            FTK_CHECK(!m.tabs->closeLoses(1));
            m.tabs->rename(1, "");
            m.setLUT("e.cube");
            FTK_CHECK(m.tabs->closeLoses(0));
            FTK_CHECK(m.tabs->closeLoses(1));
            FTK_CHECK(!m.tabs->closeLoses(2));
            FTK_CHECK(!m.tabs->closeLoses(-1));
            FTK_CHECK(m.tabs->closeOthersLoses());
            m.tabs->add();
            FTK_CHECK(!m.tabs->closeLoses(1));
            FTK_CHECK(!m.tabs->closeLoses(2));
            FTK_CHECK(m.tabs->closeOthersLoses());
            m.color->setLUTOptions(tl::LUTOptions());
            FTK_CHECK(!m.tabs->closeLoses(2));
            FTK_CHECK(m.tabs->closeOthersLoses());
            m.tabs->close(0);
            FTK_CHECK(m.tabs->closeLoses(0));
            FTK_CHECK(m.tabs->closeOthersLoses());
            m.tabs->setCurrent(0);
            FTK_CHECK(!m.tabs->closeOthersLoses());
            m.tabs->setCurrent(1);
            m.tabs->close(1);
            FTK_CHECK(Labels{ "e" } == m.labels());

            m.tabs->add();
            m.setLUT("f.cube");
            m.tabs->add();
            m.tabs->setCurrent(1);
            m.tabs->closeOthers();
            FTK_CHECK(Labels{ "f" } == m.labels());
            FTK_CHECK(0 == m.tabs->getCurrent());
        }

        void ColorTabsModelTest::_settings()
        {
            Models m(_context, createTestSettings(_context));

            // What is changed in a tab is there when it is gone back to.
            m.setLUT("a.cube");
            m.setExposure(1.F);
            m.color->setExtColorSpaces({ { ".exr", "ACEScg" } });
            m.tabs->add();
            FTK_CHECK(m.tabs->getTabs()[0] == m.tabs->getTabs()[1]);
            m.setLUT("b.cube");
            m.setExposure(-1.F);
            m.color->setExtColorSpaces({});
            m.tabs->setCurrent(0);
            FTK_CHECK("a.cube" == m.color->getLUTOptions().fileName);
            FTK_CHECK(1.F == m.viewport->getDisplayOptions().exposure.exposure);
            FTK_CHECK(1 == m.color->getExtColorSpaces().size());
            m.tabs->setCurrent(1);
            FTK_CHECK("b.cube" == m.color->getLUTOptions().fileName);
            FTK_CHECK(-1.F == m.viewport->getDisplayOptions().exposure.exposure);
            FTK_CHECK(m.color->getExtColorSpaces().empty());

            // The rest of the view options are not a tab's.
            auto options = m.viewport->getDisplayOptions();
            options.negative = true;
            m.viewport->setDisplayOptions(options);
            m.tabs->setCurrent(0);
            FTK_CHECK(m.viewport->getDisplayOptions().negative);

            // The tabs are not observed part way between two.
            const auto tabs = m.tabs->getTabs();
            bool same = true;
            auto observer = ftk::ListObserver<models::ColorTab>::create(
                m.tabs->observeTabs(),
                [&same, &tabs](const std::vector<models::ColorTab>& value)
                {
                    same &= tabs == value;
                });
            m.tabs->next();
            m.tabs->next();
            FTK_CHECK(same);
        }

        void ColorTabsModelTest::_labels()
        {
            Models m(_context, createTestSettings(_context));
            FTK_CHECK(Labels{ "None" } == m.labels());

            // For what it does, the look before the adjustments.
            m.setExposure(.5F);
            FTK_CHECK(Labels{ "Exposure +0.50" } == m.labels());
            m.setLUT("/luts/Show.v2.cube");
            FTK_CHECK(Labels{ "Show.v2" } == m.labels());

            // Numbered where they are the same.
            m.tabs->add();
            m.tabs->add();
            FTK_CHECK((Labels{ "Show.v2", "Show.v2 2", "Show.v2 3" }) == m.labels());

            // The name it was given, which a copy of it is not.
            m.tabs->rename(2, "Night");
            m.tabs->rename(9, "Nothing");
            FTK_CHECK((Labels{ "Show.v2", "Show.v2 2", "Night" }) == m.labels());
            m.setLUT("other.cube");
            FTK_CHECK("Night" == m.labels()[2]);
            m.tabs->add();
            FTK_CHECK("other" == m.labels()[3]);
            m.tabs->rename(2, std::string());
            FTK_CHECK((Labels{ "Show.v2", "Show.v2 2", "other", "other 2" }) == m.labels());
        }

        void ColorTabsModelTest::_persistence()
        {
            const std::filesystem::path path = ftk::createTmpDir() / "settings.json";
            {
                Models m(_context, ftk::Settings::create(_context, path, true));
                m.setLUT("a.cube");
                m.tabs->add();
                m.setLUT("b.cube");
                m.tabs->rename(1, "Night");
                m.tabs->add();
                m.setLUT("c.cube");
                m.tabs->setCurrent(1);
                m.color->save();
                m.viewport->save();
                m.tabs->save();
            }
            {
                auto settings = ftk::Settings::create(_context, path, false);
                Models m(_context, settings);
                FTK_CHECK((Labels{ "a", "Night", "c" }) == m.labels());
                FTK_CHECK(1 == m.tabs->getCurrent());
                FTK_CHECK("b.cube" == m.color->getLUTOptions().fileName);
                m.tabs->next();
                FTK_CHECK("c.cube" == m.color->getLUTOptions().fileName);
            }

            // The other models' settings win, as the command line's do: the
            // current tab has what is in use.
            {
                auto settings = ftk::Settings::create(_context, path, false);
                auto color = models::ColorModel::create(_context, settings);
                tl::LUTOptions lut;
                lut.enabled = true;
                lut.fileName = "command-line.cube";
                color->setLUTOptions(lut);
                auto viewport = models::ViewportModel::create(_context, settings);
                auto tabs = models::ColorTabsModel::create(settings, color, viewport);
                FTK_CHECK(lut == tabs->getTabs()[1].lut);
                FTK_CHECK("a.cube" == tabs->getTabs()[0].lut.fileName);
            }

            // Settings that cannot be read are one tab.
            {
                auto settings = ftk::Settings::create(_context, path, false);
                settings->set("/Color/Tabs", nlohmann::json({ { { "Name", "Broken" } } }));
                settings->set("/Color/Tab", 7);
                Models m(_context, settings);
                FTK_CHECK(1 == m.tabs->getTabs().size());
                FTK_CHECK(0 == m.tabs->getCurrent());
            }
            std::filesystem::remove_all(path.parent_path());
        }
    }
}
