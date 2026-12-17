// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/ColorTabsModel.h>

#include <djv/Models/Adjustments.h>
#include <djv/Models/ColorModel.h>
#include <djv/Models/SettingsKeys.h>
#include <djv/Models/ViewportModel.h>

#include <ftk/UI/Settings.h>

#include <ftk/Core/Math.h>
#include <ftk/Core/Path.h>

#include <nlohmann/json.hpp>

#include <algorithm>

namespace djv
{
    namespace models
    {
        namespace
        {
            std::string getLabel(const ColorTab& value)
            {
                if (!value.name.empty())
                {
                    return value.name;
                }
                if (value.lut.enabled && !value.lut.fileName.empty())
                {
                    return ftk::fromFileSystem(
                        ftk::toFileSystem(value.lut.fileName).stem());
                }
                if (value.ocio.enabled && !value.ocio.look.empty())
                {
                    return value.ocio.look;
                }
                tl::DisplayOptions options;
                options.color = value.color;
                options.levels = value.levels;
                options.exposure = value.exposure;
                options.softClip = value.softClip;
                const std::string adjustments = getAdjustmentsLabel(options);
                if (!adjustments.empty())
                {
                    return adjustments;
                }
                return value.ocio.enabled ? "OCIO" : "None";
            }
        }

        std::vector<std::string> getColorTabLabels(const std::vector<ColorTab>& value)
        {
            std::vector<std::string> out;
            for (const auto& tab : value)
            {
                const std::string label = getLabel(tab);
                std::string unique = label;
                for (int i = 2; std::find(out.begin(), out.end(), unique) != out.end(); ++i)
                {
                    unique = label + " " + std::to_string(i);
                }
                out.push_back(unique);
            }
            return out;
        }

        void to_json(nlohmann::json& json, const ColorTab& value)
        {
            json["Name"] = value.name;
            json["OCIO"] = value.ocio;
            json["OCIOExtColorSpaces"] = value.extColorSpaces;
            json["LUT"] = value.lut;
            json["Color"] = value.color;
            json["Levels"] = value.levels;
            json["Exposure"] = value.exposure;
            json["SoftClip"] = value.softClip;
        }

        void from_json(const nlohmann::json& json, ColorTab& value)
        {
            json.at("Name").get_to(value.name);
            json.at("OCIO").get_to(value.ocio);
            json.at("OCIOExtColorSpaces").get_to(value.extColorSpaces);
            json.at("LUT").get_to(value.lut);
            json.at("Color").get_to(value.color);
            json.at("Levels").get_to(value.levels);
            json.at("Exposure").get_to(value.exposure);
            json.at("SoftClip").get_to(value.softClip);
        }

        struct ColorTabsModel::Private
        {
            std::shared_ptr<ftk::Settings> settings;
            std::shared_ptr<ColorModel> colorModel;
            std::shared_ptr<ViewportModel> viewportModel;
            std::shared_ptr<ftk::ObservableList<ColorTab> > tabs;
            std::shared_ptr<ftk::Observable<int> > current;
            //! The settings are put in place one model at a time, and the
            //! ones part way are no tab's.
            bool setting = false;

            std::shared_ptr<ftk::Observer<tl::OCIOOptions> > ocioObserver;
            std::shared_ptr<ftk::Observer<std::map<std::string, std::string> > > extObserver;
            std::shared_ptr<ftk::Observer<tl::LUTOptions> > lutObserver;
            std::shared_ptr<ftk::Observer<tl::DisplayOptions> > displayObserver;
        };

        void ColorTabsModel::_init(
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<ColorModel>& colorModel,
            const std::shared_ptr<ViewportModel>& viewportModel)
        {
            FTK_P();

            p.settings = settings;
            p.colorModel = colorModel;
            p.viewportModel = viewportModel;

            std::vector<ColorTab> tabs;
            if (!p.settings->getT(settingsKeys::colorTabs, tabs) || tabs.empty())
            {
                tabs.clear();
                tabs.push_back(ColorTab());
            }
            int current = 0;
            p.settings->get(settingsKeys::colorTab, current);
            current = ftk::clamp(current, 0, static_cast<int>(tabs.size()) - 1);
            _get(tabs[current]);
            p.tabs = ftk::ObservableList<ColorTab>::create(tabs);
            p.current = ftk::Observable<int>::create(current);

            p.ocioObserver = ftk::Observer<tl::OCIOOptions>::create(
                p.colorModel->observeOCIOOptions(),
                [this](const tl::OCIOOptions&)
                {
                    _currentUpdate();
                },
                ftk::ObserverAction::Suppress);
            p.extObserver = ftk::Observer<std::map<std::string, std::string> >::create(
                p.colorModel->observeExtColorSpaces(),
                [this](const std::map<std::string, std::string>&)
                {
                    _currentUpdate();
                },
                ftk::ObserverAction::Suppress);
            p.lutObserver = ftk::Observer<tl::LUTOptions>::create(
                p.colorModel->observeLUTOptions(),
                [this](const tl::LUTOptions&)
                {
                    _currentUpdate();
                },
                ftk::ObserverAction::Suppress);
            p.displayObserver = ftk::Observer<tl::DisplayOptions>::create(
                p.viewportModel->observeDisplayOptions(),
                [this](const tl::DisplayOptions&)
                {
                    _currentUpdate();
                },
                ftk::ObserverAction::Suppress);
        }

        ColorTabsModel::ColorTabsModel() :
            _p(new Private)
        {}

        ColorTabsModel::~ColorTabsModel()
        {}

        std::shared_ptr<ColorTabsModel> ColorTabsModel::create(
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<ColorModel>& colorModel,
            const std::shared_ptr<ViewportModel>& viewportModel)
        {
            auto out = std::shared_ptr<ColorTabsModel>(new ColorTabsModel);
            out->_init(settings, colorModel, viewportModel);
            return out;
        }

        void ColorTabsModel::save()
        {
            FTK_P();
            p.settings->setT(settingsKeys::colorTabs, p.tabs->get());
            p.settings->set(settingsKeys::colorTab, p.current->get());
        }

        const std::vector<ColorTab>& ColorTabsModel::getTabs() const
        {
            return _p->tabs->get();
        }

        std::shared_ptr<ftk::IObservableList<ColorTab> > ColorTabsModel::observeTabs() const
        {
            return _p->tabs;
        }

        int ColorTabsModel::getCurrent() const
        {
            return _p->current->get();
        }

        std::shared_ptr<ftk::IObservable<int> > ColorTabsModel::observeCurrent() const
        {
            return _p->current;
        }

        void ColorTabsModel::setCurrent(int value)
        {
            FTK_P();
            if (value != p.current->get() &&
                value >= 0 &&
                value < static_cast<int>(p.tabs->getSize()))
            {
                p.current->setIfChanged(value);
                _set(p.tabs->getItem(value));
            }
        }

        void ColorTabsModel::next()
        {
            FTK_P();
            setCurrent((p.current->get() + 1) % static_cast<int>(p.tabs->getSize()));
        }

        void ColorTabsModel::prev()
        {
            FTK_P();
            const int size = static_cast<int>(p.tabs->getSize());
            setCurrent((p.current->get() - 1 + size) % size);
        }

        void ColorTabsModel::add()
        {
            FTK_P();
            std::vector<ColorTab> tabs = p.tabs->get();
            const int index = p.current->get() + 1;
            ColorTab tab = tabs[p.current->get()];
            // The copy is not the one that was named.
            tab.name.clear();
            tabs.insert(tabs.begin() + index, tab);
            p.tabs->setIfChanged(tabs);
            // The same settings, so there are none to put in place.
            p.current->setIfChanged(index);
        }

        void ColorTabsModel::close(int value)
        {
            FTK_P();
            std::vector<ColorTab> tabs = p.tabs->get();
            if (tabs.size() > 1 && value >= 0 && value < static_cast<int>(tabs.size()))
            {
                tabs.erase(tabs.begin() + value);
                const int previous = p.current->get();
                const int current = std::min(
                    value < previous ? previous - 1 : previous,
                    static_cast<int>(tabs.size()) - 1);
                p.tabs->setIfChanged(tabs);
                p.current->setIfChanged(current);
                if (value == previous)
                {
                    _set(tabs[current]);
                }
            }
        }

        void ColorTabsModel::closeOthers()
        {
            FTK_P();
            const ColorTab tab = p.tabs->getItem(p.current->get());
            p.tabs->setIfChanged({ tab });
            p.current->setIfChanged(0);
        }

        namespace
        {
            bool isDefault(const ColorTab& value)
            {
                const tl::DisplayOptions display;
                return
                    value.ocio == ColorModel::getDefaultOCIOOptions() &&
                    value.extColorSpaces.empty() &&
                    value.lut == tl::LUTOptions() &&
                    value.color == display.color &&
                    value.levels == display.levels &&
                    value.exposure == display.exposure &&
                    value.softClip == display.softClip;
            }

            //! The same settings, whatever the tabs are named.
            bool isSame(const ColorTab& a, ColorTab b)
            {
                b.name = a.name;
                return a == b;
            }
        }

        bool ColorTabsModel::closeLoses(int value) const
        {
            FTK_P();
            const std::vector<ColorTab>& tabs = p.tabs->get();
            const int size = static_cast<int>(tabs.size());
            // The last one stays.
            if (size < 2 || value < 0 || value >= size || isDefault(tabs[value]))
            {
                return false;
            }
            for (int i = 0; i < size; ++i)
            {
                if (i != value && isSame(tabs[value], tabs[i]))
                {
                    return false;
                }
            }
            return true;
        }

        bool ColorTabsModel::closeOthersLoses() const
        {
            FTK_P();
            const std::vector<ColorTab>& tabs = p.tabs->get();
            const int current = p.current->get();
            for (int i = 0; i < static_cast<int>(tabs.size()); ++i)
            {
                if (i != current && !isDefault(tabs[i]) && !isSame(tabs[i], tabs[current]))
                {
                    return true;
                }
            }
            return false;
        }

        void ColorTabsModel::rename(int index, const std::string& value)
        {
            FTK_P();
            std::vector<ColorTab> tabs = p.tabs->get();
            if (index >= 0 && index < static_cast<int>(tabs.size()))
            {
                tabs[index].name = value;
                p.tabs->setIfChanged(tabs);
            }
        }

        void ColorTabsModel::_get(ColorTab& value) const
        {
            FTK_P();
            value.ocio = p.colorModel->getOCIOOptions();
            value.extColorSpaces = p.colorModel->getExtColorSpaces();
            value.lut = p.colorModel->getLUTOptions();
            const tl::DisplayOptions& options = p.viewportModel->getDisplayOptions();
            value.color = options.color;
            value.levels = options.levels;
            value.exposure = options.exposure;
            value.softClip = options.softClip;
        }

        void ColorTabsModel::_set(const ColorTab& value)
        {
            FTK_P();
            const ColorTab tab = value;
            p.setting = true;
            p.colorModel->setExtColorSpaces(tab.extColorSpaces);
            p.colorModel->setOCIOOptions(tab.ocio);
            p.colorModel->setLUTOptions(tab.lut);
            // The channels, mirroring and the rest of the view options are
            // not the color tool's.
            tl::DisplayOptions options = p.viewportModel->getDisplayOptions();
            options.color = tab.color;
            options.levels = tab.levels;
            options.exposure = tab.exposure;
            options.softClip = tab.softClip;
            p.viewportModel->setDisplayOptions(options);
            p.setting = false;
            // What the models made of it: a display the configuration no
            // longer has is replaced, say.
            _currentUpdate();
        }

        void ColorTabsModel::_currentUpdate()
        {
            FTK_P();
            if (p.setting)
                return;
            const int current = p.current->get();
            ColorTab tab = p.tabs->getItem(current);
            _get(tab);
            p.tabs->setItemOnlyIfChanged(current, tab);
        }
    }
}
