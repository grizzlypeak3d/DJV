// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/ViewportModel.h>
#include <djv/Models/SettingsKeys.h>

#include <tlRender/UI/Viewport.h>

#include <ftk/UI/Settings.h>
#include <ftk/GL/Init.h>
#include <ftk/GL/OffscreenBuffer.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/String.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <sstream>

namespace djv
{
    namespace models
    {
        FTK_ENUM_IMPL(
            HUDItem,
            "File Name",
            "Information",
            "Cache",
            "Time",
            "View Zoom",
            "Color Picker",
            "Render",
            "LUT");

        std::vector<HUDItem> getHUDItemOrder()
        {
            // The LUT under the file name: which LUT is on is said about
            // the file being looked at (#921).
            return
            {
                HUDItem::FileName,
                HUDItem::LUT,
                HUDItem::Info,
                HUDItem::Cache,
                HUDItem::Time,
                HUDItem::ViewZoom,
                HUDItem::ColorPicker,
                HUDItem::Render
            };
        }

        FTK_ENUM_IMPL(
            HUDPos,
            "None",
            "Top Left",
            "Top Right",
            "Bottom Left",
            "Bottom Right");

        FTK_ENUM_IMPL(
            ColorPickerSource,
            "Display",
            "Scene");

        FTK_ENUM_IMPL(
            ColorPickerFormat,
            "Float",
            "8-bit",
            "10-bit",
            "12-bit",
            "16-bit");

        std::vector<int> getColorPickerSampleSizes()
        {
            return { 1, 3, 5, 11, 21 };
        }

        std::string getColorPickerSampleLabel(int value)
        {
            return value < 2 ?
                std::string("1 pixel") :
                ftk::Format("{0} x {1}").arg(value).arg(value).str();
        }

        namespace
        {
            //! The largest code value of a format, or zero for none.
            int colorPickerMax(ColorPickerFormat value)
            {
                int out = 0;
                switch (value)
                {
                case ColorPickerFormat::U8: out = 255; break;
                case ColorPickerFormat::U10: out = 1023; break;
                case ColorPickerFormat::U12: out = 4095; break;
                case ColorPickerFormat::U16: out = 65535; break;
                default: break;
                }
                return out;
            }
        }

        int getColorPickerWidth(ColorPickerFormat value)
        {
            int out = 6;
            switch (value)
            {
            case ColorPickerFormat::U8: out = 4; break;
            case ColorPickerFormat::U10:
            case ColorPickerFormat::U12: out = 5; break;
            case ColorPickerFormat::U16: out = 6; break;
            default: break;
            }
            return out;
        }

        std::string getColorPickerText(
            const ftk::Color4F& color,
            ColorPickerFormat format,
            int width)
        {
            const int max = colorPickerMax(format);
            if (max > 0)
            {
                const auto code = [max](float value)
                {
                    return static_cast<int>(std::lround(value * max));
                };
                return ftk::Format("{0} {1} {2} {3}").
                    arg(code(color.r), width).
                    arg(code(color.g), width).
                    arg(code(color.b), width).
                    arg(code(color.a), width);
            }
            // Three places: the first value above black in an 8-bit picture
            // is 0.004, and at two it read as black, 0.00, beside pixels the
            // clipping warning had marked and it had not (#1015).
            return ftk::Format("{0} {1} {2} {3}").
                arg(color.r, 3, width).
                arg(color.g, 3, width).
                arg(color.b, 3, width).
                arg(color.a, 3, width);
        }

        struct ViewportModel::Private
        {
            std::weak_ptr<ftk::Context> context;
            std::shared_ptr<ftk::Settings> settings;
            std::shared_ptr<ftk::Observable<ftk::ImageOptions> > imageOptions;
            std::shared_ptr<ftk::Observable<tl::DisplayOptions> > displayOptions;
            std::shared_ptr<ftk::Observable<AspectRatioOptions> > aspectRatioOptions;
            std::shared_ptr<ftk::Observable<tl::BackgroundOptions> > backgroundOptions;
            std::shared_ptr<ftk::Observable<tl::ForegroundOptions> > foregroundOptions;
            std::shared_ptr<ftk::Observable<ftk::ImageType> > colorBuffer;
            std::shared_ptr<ftk::Observable<tl::HDR_EOTF> > hdrTransfer;
            std::shared_ptr<ftk::Observable<float> > hdrWhite;
            std::shared_ptr<ftk::Observable<bool> > dither;
            std::shared_ptr<ftk::Observable<ColorPickerOptions> > colorPickerOptions;
            std::shared_ptr<ftk::Observable<HUDOptions> > hudOptions;
        };

        void ViewportModel::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings)
        {
            FTK_P();

            p.context = context;
            p.settings = settings;

            ftk::ImageOptions imageOptions;
            // .1: the minify and magnify filters used to be written to the
            // display options and were never read from here, so a blob from
            // before that says nothing about what the view was set to.
            p.settings->getT(settingsKeys::viewportImage, imageOptions);
            p.imageOptions = ftk::Observable<ftk::ImageOptions>::create(imageOptions);

            tl::DisplayOptions displayOptions;
            p.settings->getT(settingsKeys::viewportDisplay, displayOptions);
            p.displayOptions = ftk::Observable<tl::DisplayOptions>::create(displayOptions);

            AspectRatioOptions aspectRatioOptions;
            p.settings->getT(settingsKeys::viewportAspectRatio, aspectRatioOptions);
            p.aspectRatioOptions = ftk::Observable<AspectRatioOptions>::create(aspectRatioOptions);

            tl::BackgroundOptions backgroundOptions;
            p.settings->getT(settingsKeys::viewportBackground, backgroundOptions);
            p.backgroundOptions = ftk::Observable<tl::BackgroundOptions>::create(
                backgroundOptions);

            tl::ForegroundOptions foregroundOptions;
            p.settings->getT(settingsKeys::viewportForeground, foregroundOptions);
            p.foregroundOptions = ftk::Observable<tl::ForegroundOptions>::create(
                foregroundOptions);

            // Half rather than full float. The viewport is display referred,
            // where half's eleven bits of mantissa are ample and its range
            // past 1.0 and below zero is what a fixed point buffer lacks --
            // and it halves what every buffer costs, 66 MB rather than 132
            // for one at 4K, with several of them live in a comparison.
            // Exporting keeps full float: see ExportWidget, where the
            // picture is written rather than shown.
            // The labels are the ones the renderer's texture type had, so a
            // settings file from before reads as it did.
            ftk::ImageType colorBuffer = tl::ui::getViewportColorBufferDefault();
            std::string s = ftk::to_string(colorBuffer);
            p.settings->get(settingsKeys::viewportColorBuffer, s);
            ftk::from_string(s, colorBuffer);
            p.colorBuffer = ftk::Observable<ftk::ImageType>::create(colorBuffer);

            tl::HDR_EOTF hdrTransfer = tl::HDR_EOTF::SDR;
            s = tl::to_string(hdrTransfer);
            p.settings->get(settingsKeys::viewportHDRTransfer, s);
            tl::from_string(s, hdrTransfer);
            p.hdrTransfer = ftk::Observable<tl::HDR_EOTF>::create(hdrTransfer);
            // 203 nits is the reference white for HDR: a picture's white is
            // then as bright as the user interface's.
            float hdrWhite = 203.F;
            p.settings->get(settingsKeys::viewportHDRWhite, hdrWhite);
            p.hdrWhite = ftk::Observable<float>::create(hdrWhite);

            bool dither = false;
            p.settings->get(settingsKeys::viewportDither, dither);
            p.dither = ftk::Observable<bool>::create(dither);

            HUDOptions hudOptions;
            hudOptions.items[HUDItem::FileName] = HUDPos::TopLeft;
            hudOptions.items[HUDItem::Cache] = HUDPos::BottomRight;
            hudOptions.items[HUDItem::Time] = HUDPos::TopRight;
            hudOptions.items[HUDItem::ColorPicker] = HUDPos::BottomLeft;
            p.settings->getT(settingsKeys::viewportHUD, hudOptions);

            ColorPickerOptions colorPickerOptions;
            p.settings->getT(settingsKeys::viewportColorPicker, colorPickerOptions);
            p.colorPickerOptions = ftk::Observable<ColorPickerOptions>::create(colorPickerOptions);
            p.hudOptions = ftk::Observable<HUDOptions>::create(hudOptions);
        }

        ViewportModel::ViewportModel() :
            _p(new Private)
        {}

        ViewportModel::~ViewportModel()
        {
            save();
        }

        void ViewportModel::save()
        {
            FTK_P();
            p.settings->setT(settingsKeys::viewportImage, p.imageOptions->get());
            p.settings->setT(settingsKeys::viewportDisplay, p.displayOptions->get());
            p.settings->setT(settingsKeys::viewportAspectRatio, p.aspectRatioOptions->get());
            p.settings->setT(settingsKeys::viewportBackground, p.backgroundOptions->get());
            p.settings->setT(settingsKeys::viewportForeground, p.foregroundOptions->get());
            p.settings->set(settingsKeys::viewportColorBuffer, ftk::to_string(p.colorBuffer->get()));
            p.settings->set(settingsKeys::viewportHDRTransfer, tl::to_string(p.hdrTransfer->get()));
            p.settings->set(settingsKeys::viewportHDRWhite, p.hdrWhite->get());
            p.settings->set(settingsKeys::viewportDither, p.dither->get());
            p.settings->setT(settingsKeys::viewportHUD, p.hudOptions->get());
            p.settings->setT(settingsKeys::viewportColorPicker, p.colorPickerOptions->get());
        }

        std::shared_ptr<ViewportModel> ViewportModel::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings)
        {
            auto out = std::shared_ptr<ViewportModel>(new ViewportModel);
            out->_init(context, settings);
            return out;
        }

        const ftk::ImageOptions& ViewportModel::getImageOptions() const
        {
            return _p->imageOptions->get();
        }

        std::shared_ptr<ftk::IObservable<ftk::ImageOptions> > ViewportModel::observeImageOptions() const
        {
            return _p->imageOptions;
        }

        void ViewportModel::setImageOptions(const ftk::ImageOptions& value)
        {
            _p->imageOptions->setIfChanged(value);
        }

        const tl::DisplayOptions& ViewportModel::getDisplayOptions() const
        {
            return _p->displayOptions->get();
        }

        std::shared_ptr<ftk::IObservable<tl::DisplayOptions> > ViewportModel::observeDisplayOptions() const
        {
            return _p->displayOptions;
        }

        void ViewportModel::setDisplayOptions(const tl::DisplayOptions& value)
        {
            FTK_P();
            const auto& aspectRatioOptions = p.aspectRatioOptions->get();
            tl::DisplayOptions tmp = value;
            tmp.aspectRatio =
                aspectRatioOptions.index >= 0 &&
                aspectRatioOptions.index < static_cast<int>(aspectRatioOptions.options.size()) ?
                aspectRatioOptions.options[aspectRatioOptions.index] :
                tl::AspectRatioOptions();
            p.displayOptions->setIfChanged(tmp);
        }

        bool ViewportModel::hasColorAdjustments() const
        {
            const tl::DisplayOptions& options = _p->displayOptions->get();
            return
                options.color.enabled ||
                options.levels.enabled ||
                options.exposure.enabled ||
                options.softClip.enabled;
        }

        void ViewportModel::resetColorAdjustments(bool color, bool levels)
        {
            tl::DisplayOptions options = _p->displayOptions->get();
            const tl::DisplayOptions defaults;
            if (color)
            {
                options.color = defaults.color;
                options.exposure = defaults.exposure;
                options.softClip = defaults.softClip;
            }
            if (levels)
            {
                options.levels = defaults.levels;
            }
            setDisplayOptions(options);
        }

        const AspectRatioOptions& ViewportModel::getAspectRatioOptions() const
        {
            return _p->aspectRatioOptions->get();
        }

        std::shared_ptr<ftk::IObservable<AspectRatioOptions> > ViewportModel::observeAspectRatioOptions() const
        {
            return _p->aspectRatioOptions;
        }

        void ViewportModel::setAspectRatioOptions(const AspectRatioOptions& value)
        {
            FTK_P();
            if (p.aspectRatioOptions->setIfChanged(value))
            {
                auto displayOptions = p.displayOptions->get();
                displayOptions.aspectRatio =
                    value.index >= 0 && value.index < static_cast<int>(value.options.size()) ?
                    value.options[value.index] :
                    tl::AspectRatioOptions();
                p.displayOptions->setIfChanged(displayOptions);
            }
        }

        const tl::BackgroundOptions& ViewportModel::getBackgroundOptions() const
        {
            return _p->backgroundOptions->get();
        }

        std::shared_ptr<ftk::IObservable<tl::BackgroundOptions> > ViewportModel::observeBackgroundOptions() const
        {
            return _p->backgroundOptions;
        }

        void ViewportModel::setBackgroundOptions(const tl::BackgroundOptions& value)
        {
            _p->settings->setT(settingsKeys::viewportBackground, value);
            _p->backgroundOptions->setIfChanged(value);
        }

        const tl::ForegroundOptions& ViewportModel::getForegroundOptions() const
        {
            return _p->foregroundOptions->get();
        }

        std::shared_ptr<ftk::IObservable<tl::ForegroundOptions> > ViewportModel::observeForegroundOptions() const
        {
            return _p->foregroundOptions;
        }

        void ViewportModel::setForegroundOptions(const tl::ForegroundOptions& value)
        {
            _p->settings->setT(settingsKeys::viewportForeground, value);
            _p->foregroundOptions->setIfChanged(value);
        }

        ftk::ImageType ViewportModel::getColorBuffer() const
        {
            return _p->colorBuffer->get();
        }

        std::shared_ptr<ftk::IObservable<ftk::ImageType> > ViewportModel::observeColorBuffer() const
        {
            return _p->colorBuffer;
        }

        void ViewportModel::setColorBuffer(ftk::ImageType value)
        {
            _p->colorBuffer->setIfChanged(value);
        }

        tl::HDR_EOTF ViewportModel::getHDRTransfer() const
        {
            return _p->hdrTransfer->get();
        }

        std::shared_ptr<ftk::IObservable<tl::HDR_EOTF> > ViewportModel::observeHDRTransfer() const
        {
            return _p->hdrTransfer;
        }

        void ViewportModel::setHDRTransfer(tl::HDR_EOTF value)
        {
            _p->hdrTransfer->setIfChanged(value);
        }

        float ViewportModel::getHDRWhite() const
        {
            return _p->hdrWhite->get();
        }

        std::shared_ptr<ftk::IObservable<float> > ViewportModel::observeHDRWhite() const
        {
            return _p->hdrWhite;
        }

        void ViewportModel::setHDRWhite(float value)
        {
            _p->hdrWhite->setIfChanged(value);
        }

        bool ViewportModel::getDither() const
        {
            return _p->dither->get();
        }

        std::shared_ptr<ftk::IObservable<bool> > ViewportModel::observeDither() const
        {
            return _p->dither;
        }

        void ViewportModel::setDither(bool value)
        {
            _p->dither->setIfChanged(value);
        }

        const ColorPickerOptions& ViewportModel::getColorPickerOptions() const
        {
            return _p->colorPickerOptions->get();
        }

        std::shared_ptr<ftk::IObservable<ColorPickerOptions> > ViewportModel::observeColorPickerOptions() const
        {
            return _p->colorPickerOptions;
        }

        void ViewportModel::setColorPickerOptions(const ColorPickerOptions& value)
        {
            ColorPickerOptions tmp = value;
            tmp.sampleSize = std::max(1, tmp.sampleSize);
            _p->colorPickerOptions->setIfChanged(tmp);
        }

        const HUDOptions& ViewportModel::getHUDOptions() const
        {
            return _p->hudOptions->get();
        }

        std::shared_ptr<ftk::IObservable<HUDOptions> > ViewportModel::observeHUDOptions() const
        {
            return _p->hudOptions;
        }

        void ViewportModel::setHUDOptions(const HUDOptions& value)
        {
            _p->hudOptions->setIfChanged(value);
        }

        void to_json(nlohmann::json& json, const AspectRatioOptions& in)
        {
            json["Index"] = in.index;
            json["Options"] = in.options;
        }

        void to_json(nlohmann::json& json, const ColorPickerOptions& in)
        {
            json["SampleSize"] = in.sampleSize;
            json["Format"] = to_string(in.format);
            json["Source"] = to_string(in.source);
        }

        void to_json(nlohmann::json& json, const HUDOptions& in)
        {
            json["Enabled"] = in.enabled;
            json["Items"] = in.items;
        }

        void from_json(const nlohmann::json& json, AspectRatioOptions& out)
        {
            json.at("Index").get_to(out.index);
            json.at("Options").get_to(out.options);
        }

        void from_json(const nlohmann::json& json, ColorPickerOptions& out)
        {
            json.at("SampleSize").get_to(out.sampleSize);
            from_string(json.at("Format").get<std::string>(), out.format);
            // Not in settings written before there was one.
            if (json.contains("Source"))
            {
                from_string(json.at("Source").get<std::string>(), out.source);
            }
        }

        void from_json(const nlohmann::json& json, HUDOptions& out)
        {
            json.at("Enabled").get_to(out.enabled);
            json.at("Items").get_to(out.items);
        }
    }
}
