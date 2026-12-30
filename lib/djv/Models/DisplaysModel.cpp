// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/DisplaysModel.h>

#include <djv/Models/ColorModel.h>
#include <djv/Models/OCIOModel.h>
#include <djv/Models/SettingsKeys.h>

#include <ftk/UI/Settings.h>
#include <ftk/Core/Error.h>
#include <ftk/Core/Path.h>
#include <ftk/Core/String.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>

namespace djv
{
    namespace models
    {
        FTK_ENUM_IMPL(
            SecondaryZoom,
            "Fit",
            "Same as viewport");

        OutputView getOutputView(
            SecondaryZoom zoom,
            const ftk::V2I& viewPos,
            double viewZoom,
            bool viewFrame,
            const ftk::Size2I& viewSize,
            const ftk::Size2I& renderSize,
            const ftk::Size2I& outputSize)
        {
            OutputView out;
            if (SecondaryZoom::SameAsViewport == zoom &&
                !viewFrame &&
                viewZoom > 0.0 &&
                viewSize.isValid() &&
                renderSize.isValid() &&
                outputSize.isValid())
            {
                const auto fit = [&renderSize](const ftk::Size2I& value)
                    {
                        return std::min(
                            value.w / static_cast<double>(renderSize.w),
                            value.h / static_cast<double>(renderSize.h));
                    };
                out.frame = false;
                out.zoom = viewZoom * fit(outputSize) / fit(viewSize);
                const double x = (viewSize.w / 2.0 - viewPos.x) / viewZoom;
                const double y = (viewSize.h / 2.0 - viewPos.y) / viewZoom;
                out.pos.x = static_cast<int>(std::lround(outputSize.w / 2.0 - x * out.zoom));
                out.pos.y = static_cast<int>(std::lround(outputSize.h / 2.0 - y * out.zoom));
            }
            return out;
        }

        DisplayColor validateDisplayColor(
            const DisplayColor& chosen,
            const std::vector<std::string>& displays,
            const std::vector<std::string>& views)
        {
            DisplayColor out;
            if (!chosen.display.empty() &&
                std::find(displays.begin(), displays.end(), chosen.display) != displays.end())
            {
                out.display = chosen.display;
                out.view =
                    std::find(views.begin(), views.end(), chosen.view) != views.end() ?
                    chosen.view :
                    (!views.empty() ? views.front() : std::string());
            }
            return out;
        }

        tl::OCIOOptions applyDisplayColor(
            const tl::OCIOOptions& value,
            const DisplayColor& color)
        {
            tl::OCIOOptions out = value;
            if (!color.display.empty())
            {
                out.display = color.display;
                out.view = color.view;
                out.enabled = true;
            }
            return out;
        }

        ColorChain getColorChain(
            const tl::OCIOOptions& options,
            const std::string& resolvedInput,
            const tl::LUTOptions& lut,
            const DisplayColor& color)
        {
            ColorChain out;
            const tl::OCIOOptions applied = applyDisplayColor(options, color);
            out.managed = applied.enabled;
            if (out.managed)
            {
                out.input = resolvedInput;
                // A timeline's clips resolve one by one in the render, so
                // it has no input of its own and is managed all the same.
                out.unresolved =
                    applied.input.empty() &&
                    !resolvedInput.empty() &&
                    resolvedInput != "Per clip";
                out.look = applied.look;
                out.display = applied.display;
                out.view = applied.view;
            }
            if (lut.enabled && !lut.fileName.empty())
            {
                out.lut = ftk::Path(lut.fileName).getFileName();
                out.lutFirst = tl::LUTOrder::PreConfig == lut.order;
                out.lutInverse = tl::LUTDirection::Inverse == lut.direction;
            }
            return out;
        }

        namespace
        {
            std::string getLUTLabel(const ColorChain& value)
            {
                return value.lut + (value.lutInverse ? " (inverse)" : "");
            }
        }

        bool isCalibration(const tl::OCIOOptions& ocio, const tl::LUTOptions& lut)
        {
            return
                ocio.enabled &&
                !lut.fileName.empty() &&
                tl::LUTOrder::PostConfig == lut.order;
        }

        std::string getLookLabel(const ColorChain& value)
        {
            std::vector<std::string> out;
            if (!value.lut.empty() && (value.lutFirst || !value.managed))
            {
                out.push_back(getLUTLabel(value));
            }
            if (value.managed && !value.look.empty())
            {
                out.push_back(value.look);
            }
            return ftk::join(out, ", ");
        }

        std::string getDisplayLabel(const ColorChain& value)
        {
            std::vector<std::string> out;
            if (value.managed)
            {
                for (const auto& i : { value.display, value.view })
                {
                    if (!i.empty())
                    {
                        out.push_back(i);
                    }
                }
                if (!value.lut.empty() && !value.lutFirst)
                {
                    out.push_back(getLUTLabel(value));
                }
            }
            if (!value.hdr.empty())
            {
                out.push_back(value.hdr);
            }
            return ftk::join(out, ", ");
        }

        std::vector<std::string> getChainLabels(const ColorChain& value)
        {
            std::vector<std::string> out;
            const std::string lut = !value.lut.empty() ?
                "LUT: " + getLUTLabel(value) :
                std::string();
            if (!lut.empty() && value.lutFirst)
            {
                out.push_back(lut);
            }
            const size_t before = out.size();
            if (value.managed && !value.unresolved)
            {
                if (!value.input.empty())
                {
                    out.push_back(value.input);
                }
                if (!value.look.empty())
                {
                    out.push_back("Look: " + value.look);
                }
                if (!value.display.empty())
                {
                    out.push_back(value.display + " / " + value.view);
                }
                if (out.size() == before)
                {
                    // Managed, with nothing to say of it: no file open and
                    // no display, as with no configuration.
                    out.push_back("Not color managed");
                }
            }
            else
            {
                if (value.unresolved)
                {
                    out.push_back(value.input);
                    out.push_back("Not color managed");
                }
                else
                {
                    out.push_back("OCIO is off");
                }
            }
            if (!lut.empty() && !value.lutFirst)
            {
                out.push_back(lut);
            }
            if (!value.signal.empty() || !value.hdr.empty())
            {
                out.push_back(
                    value.signal +
                    (!value.signal.empty() && !value.hdr.empty() ? ", " : "") +
                    value.hdr);
            }
            for (size_t i = 1; i < out.size(); ++i)
            {
                out[i] = "\xe2\x86\x92 " + out[i];
            }
            return out;
        }

        std::string getChainLabel(const ColorChain& value)
        {
            std::string out;
            for (const auto& label : getChainLabels(value))
            {
                if (!out.empty())
                {
                    out += "\n";
                }
                out += label;
            }
            return out;
        }

        void to_json(nlohmann::json& json, const DisplayColor& value)
        {
            json["Display"] = value.display;
            json["View"] = value.view;
        }

        void from_json(const nlohmann::json& json, DisplayColor& value)
        {
            value.display = json.value("Display", std::string());
            value.view = json.value("View", std::string());
        }

        void to_json(nlohmann::json& json, const SecondaryDisplay& value)
        {
            json["Color"] = value.color;
            json["Zoom"] = to_string(value.zoom);
            json["Monitor"] = value.monitor;
            json["Open"] = value.open;
        }

        void from_json(const nlohmann::json& json, SecondaryDisplay& value)
        {
            if (json.contains("Color"))
            {
                json.at("Color").get_to(value.color);
            }
            if (json.contains("Zoom"))
            {
                from_string(json.at("Zoom").get<std::string>(), value.zoom);
            }
            value.monitor = json.value("Monitor", std::string());
            value.open = json.value("Open", false);
        }

        struct DisplaysModel::Private
        {
            std::shared_ptr<ftk::Settings> settings;
            std::shared_ptr<ColorModel> colorModel;

            //! A model of its own to read the configuration with: which
            //! displays it has, and which views the secondary window's
            //! display has, as the color tool's does for the viewport.
            std::shared_ptr<OCIOModel> ocioModel;

            std::shared_ptr<ftk::Observable<SecondaryDisplay> > secondary;
            std::shared_ptr<ftk::Observable<DisplayColor> > secondaryColor;
            std::shared_ptr<ftk::Observable<DisplayColorLists> > secondaryLists;
            std::shared_ptr<ftk::Observable<std::optional<tl::HDR_EOTF> > > secondaryHDRTransfer;
            std::shared_ptr<ftk::Observable<ColorChain> > viewportChain;
            std::shared_ptr<ftk::Observable<ColorChain> > secondaryChain;

            std::shared_ptr<ftk::Observer<tl::OCIOOptions> > ocioOptionsObserver;
            std::shared_ptr<ftk::Observer<std::string> > resolvedInputObserver;
            std::shared_ptr<ftk::Observer<tl::LUTOptions> > lutOptionsObserver;
        };

        void DisplaysModel::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<ColorModel>& colorModel)
        {
            FTK_P();
            p.settings = settings;
            p.colorModel = colorModel;
            p.ocioModel = OCIOModel::create(context);

            SecondaryDisplay secondary;
            if (p.settings)
            {
                p.settings->getT(settingsKeys::displaysSecondary, secondary);
            }
            p.secondary = ftk::Observable<SecondaryDisplay>::create(secondary);
            p.secondaryColor = ftk::Observable<DisplayColor>::create();
            p.secondaryLists = ftk::Observable<DisplayColorLists>::create();
            p.secondaryHDRTransfer = ftk::Observable<std::optional<tl::HDR_EOTF> >::create();
            p.viewportChain = ftk::Observable<ColorChain>::create();
            p.secondaryChain = ftk::Observable<ColorChain>::create();

            if (p.colorModel)
            {
                p.ocioOptionsObserver = ftk::Observer<tl::OCIOOptions>::create(
                    p.colorModel->observeResolvedOCIOOptions(),
                    [this](const tl::OCIOOptions&)
                    {
                        _secondaryUpdate();
                    });
                p.resolvedInputObserver = ftk::Observer<std::string>::create(
                    p.colorModel->observeResolvedInputAlways(),
                    [this](const std::string&)
                    {
                        _chainUpdate();
                    },
                    ftk::ObserverAction::Suppress);
                p.lutOptionsObserver = ftk::Observer<tl::LUTOptions>::create(
                    p.colorModel->observeLUTOptions(),
                    [this](const tl::LUTOptions&)
                    {
                        _chainUpdate();
                    },
                    ftk::ObserverAction::Suppress);
            }
            _secondaryUpdate();
        }

        DisplaysModel::DisplaysModel() :
            _p(new Private)
        {}

        DisplaysModel::~DisplaysModel()
        {}

        std::shared_ptr<DisplaysModel> DisplaysModel::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<ColorModel>& colorModel)
        {
            auto out = std::shared_ptr<DisplaysModel>(new DisplaysModel);
            out->_init(context, settings, colorModel);
            return out;
        }

        void DisplaysModel::save()
        {
            FTK_P();
            if (p.settings)
            {
                p.settings->setT(settingsKeys::displaysSecondary, p.secondary->get());
            }
        }

        const SecondaryDisplay& DisplaysModel::getSecondary() const
        {
            return _p->secondary->get();
        }

        std::shared_ptr<ftk::IObservable<SecondaryDisplay> > DisplaysModel::observeSecondary() const
        {
            return _p->secondary;
        }

        void DisplaysModel::setSecondaryColor(const DisplayColor& value)
        {
            FTK_P();
            auto secondary = p.secondary->get();
            secondary.color = value;
            if (p.secondary->setIfChanged(secondary))
            {
                _secondaryUpdate();
            }
        }

        void DisplaysModel::setSecondaryZoom(SecondaryZoom value)
        {
            FTK_P();
            auto secondary = p.secondary->get();
            secondary.zoom = value;
            p.secondary->setIfChanged(secondary);
        }

        void DisplaysModel::setSecondaryMonitor(const std::string& value)
        {
            FTK_P();
            auto secondary = p.secondary->get();
            secondary.monitor = value;
            p.secondary->setIfChanged(secondary);
        }

        void DisplaysModel::setSecondaryOpen(bool value)
        {
            FTK_P();
            auto secondary = p.secondary->get();
            secondary.open = value;
            p.secondary->setIfChanged(secondary);
        }

        std::shared_ptr<ftk::IObservable<DisplayColor> > DisplaysModel::observeSecondaryColor() const
        {
            return _p->secondaryColor;
        }

        std::shared_ptr<ftk::IObservable<std::optional<tl::HDR_EOTF> > > DisplaysModel::observeSecondaryHDRTransfer() const
        {
            return _p->secondaryHDRTransfer;
        }

        std::shared_ptr<ftk::IObservable<DisplayColorLists> > DisplaysModel::observeSecondaryLists() const
        {
            return _p->secondaryLists;
        }

        std::shared_ptr<ftk::IObservable<ColorChain> > DisplaysModel::observeViewportChain() const
        {
            return _p->viewportChain;
        }

        std::shared_ptr<ftk::IObservable<ColorChain> > DisplaysModel::observeSecondaryChain() const
        {
            return _p->secondaryChain;
        }

        void DisplaysModel::_chainUpdate()
        {
            FTK_P();
            if (!p.colorModel)
            {
                return;
            }
            const tl::OCIOOptions& options = p.colorModel->observeResolvedOCIOOptions()->get();
            const std::string& input = p.colorModel->observeResolvedInputAlways()->get();
            const tl::LUTOptions& lut = p.colorModel->getLUTOptions();
            p.viewportChain->setIfChanged(getColorChain(options, input, lut));
            p.secondaryChain->setIfChanged(
                getColorChain(options, input, lut, p.secondaryColor->get()));
        }

        void DisplaysModel::_secondaryUpdate()
        {
            FTK_P();
            // The viewport's configuration, asked with the secondary
            // window's display: its views are what that display has. On
            // whether or not the viewport color manages, since choosing a
            // display is how the window is color managed on its own.
            const DisplayColor& chosen = p.secondary->get().color;
            tl::OCIOOptions options = p.colorModel ?
                p.colorModel->observeResolvedOCIOOptions()->get() :
                tl::OCIOOptions();
            if (!chosen.display.empty())
            {
                options.display = chosen.display;
                options.view = chosen.view;
            }
            options.enabled = true;
            p.ocioModel->setOptions(options);
            const OCIOModelData& data = p.ocioModel->observeData()->get();
            p.secondaryLists->setIfChanged({ data.displays, data.views });
            const DisplayColor color = validateDisplayColor(chosen, data.displays, data.views);
            p.secondaryColor->setIfChanged(color);
            // The data's view is the one in use, as the validated color's.
            std::optional<tl::HDR_EOTF> hdrTransfer;
            if (!color.display.empty())
            {
                hdrTransfer = data.hdr ? tl::HDR_EOTF::ST2084 : tl::HDR_EOTF::SDR;
            }
            p.secondaryHDRTransfer->setIfChanged(hdrTransfer);
            _chainUpdate();
        }
    }
}
