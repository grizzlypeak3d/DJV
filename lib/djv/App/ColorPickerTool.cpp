// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ColorPickerTool.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>
#include <djv/UI/Viewport.h>
#include <djv/Models/SettingsModel.h>
#include <djv/Models/ViewportModel.h>

#include <ftk/UI/ColorSwatch.h>
#include <ftk/UI/ComboBox.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/Core/Format.h>

namespace djv
{
    namespace app
    {
        struct ColorPickerTool::Private
        {
            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::weak_ptr<ui::Viewport> viewport;
            std::optional<ftk::Color4F> colorSample;
            std::optional<ftk::Color4F> colorSampleScene;
            models::ColorPickerOptions options;

            std::shared_ptr<ftk::ComboBox> sampleComboBox;
            std::shared_ptr<ftk::ComboBox> formatComboBox;
            std::shared_ptr<ftk::ComboBox> sourceComboBox;
            std::shared_ptr<ftk::Label> colorLabel;
            std::shared_ptr<ftk::Label> luminanceLabel;
            std::shared_ptr<ftk::Label> pixelLabel;
            std::shared_ptr<ftk::Label> mouseLabel;
            std::shared_ptr<ftk::FormLayout> formLayout;
            std::optional<bool> luminanceVisible;

            std::shared_ptr<ftk::Observer<std::optional<ftk::V2I> > > pickObserver;
            std::shared_ptr<ftk::Observer<std::optional<ftk::Color4F> > > colorSampleObserver;
            std::shared_ptr<ftk::Observer<std::optional<ftk::Color4F> > > colorSampleSceneObserver;
            std::shared_ptr<ftk::Observer<models::ColorPickerOptions> > optionsObserver;
            std::shared_ptr<ftk::Observer<tl::HDR_EOTF> > hdrTransferObserver;
            std::shared_ptr<ftk::Observer<float> > hdrWhiteObserver;
            std::shared_ptr<ftk::Observer<ftk::WindowHDR> > windowHDRObserver;
            std::shared_ptr<ftk::Observer<models::MouseSettings> > settingsObserver;
        };

        void ColorPickerTool::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            IToolWidget::_init(
                context,
                app,
                mainWindow,
                "Color Picker",
                "ColorPicker",
                "djv::app::ColorPickerTool",
                parent);
            FTK_P();

            p.viewport = mainWindow->getViewport();

            p.colorSwatch = ftk::ColorSwatch::create(context);
            p.colorSwatch->setColor(ftk::Color4F(0.F, 0.F, 0.F));
            p.colorSwatch->setBorder(false);
            p.colorSwatch->setSizeRole(ftk::SizeRole::SwatchLarge);

            p.colorLabel = ftk::Label::create(context);
            p.colorLabel->setFont(ftk::FontType::Mono);
            ftk::setScreenshotTag(p.colorLabel, "ColorPicker.Color");

            p.luminanceLabel = ftk::Label::create(context);
            p.luminanceLabel->setFont(ftk::FontType::Mono);
            p.luminanceLabel->setTooltip(
                ui::tooltip("Tools/ColorPickerLuminance"));
            ftk::setScreenshotTag(p.luminanceLabel, "ColorPicker.Luminance");

            p.pixelLabel = ftk::Label::create(context);
            p.pixelLabel->setFont(ftk::FontType::Mono);
            ftk::setScreenshotTag(p.pixelLabel, "ColorPicker.Pixel");

            p.mouseLabel = ftk::Label::create(context);
            ftk::setScreenshotTag(p.mouseLabel, "ColorPicker.Mouse");

            const std::vector<int> sampleSizes = models::getColorPickerSampleSizes();
            std::vector<std::string> sampleLabels;
            for (int size : sampleSizes)
            {
                sampleLabels.push_back(models::getColorPickerSampleLabel(size));
            }
            p.sampleComboBox = ftk::ComboBox::create(context, sampleLabels);
            p.sampleComboBox->setHStretch(ftk::Stretch::Expanding);
            p.sampleComboBox->setTooltip(ui::tooltip("Tools/ColorPickerSample"));
            ftk::setScreenshotTag(p.sampleComboBox, "ColorPicker.Sample");

            p.formatComboBox = ftk::ComboBox::create(
                context,
                models::getColorPickerFormatLabels());
            p.formatComboBox->setHStretch(ftk::Stretch::Expanding);
            p.formatComboBox->setTooltip(ui::tooltip("Tools/ColorPickerFormat"));
            ftk::setScreenshotTag(p.formatComboBox, "ColorPicker.Format");

            p.sourceComboBox = ftk::ComboBox::create(
                context,
                models::getColorPickerSourceLabels());
            p.sourceComboBox->setHStretch(ftk::Stretch::Expanding);
            p.sourceComboBox->setTooltip(ui::tooltip("Tools/ColorPickerSource"));
            ftk::setScreenshotTag(p.sourceComboBox, "ColorPicker.Source");

            auto layout = ftk::VerticalLayout::create(context);
            layout->setSpacingRole(ftk::SizeRole::None);
            p.colorSwatch->setParent(layout);
            p.formLayout = ftk::FormLayout::create(context, layout);
            p.formLayout->setMarginRole(ftk::SizeRole::Margin);
            p.formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.formLayout->addRow("Color:", p.colorLabel);
            p.formLayout->addRow("Luminance:", p.luminanceLabel);
            p.formLayout->addRow("Pixel:", p.pixelLabel);
            p.formLayout->addRow("Source:", p.sourceComboBox);
            p.formLayout->addRow("Sample:", p.sampleComboBox);
            p.formLayout->addRow("Values:", p.formatComboBox);
            p.formLayout->addRow("Mouse:", p.mouseLabel);

            _setWidget(layout);

            // The pixels that are averaged are outlined on the picture
            // while the tool is open.
            mainWindow->getViewport()->setSampleOutline(true);

            auto viewportModel = app->getViewportModel();
            std::weak_ptr<models::ViewportModel> viewportModelWeak(viewportModel);
            p.sampleComboBox->setIndexCallback(
                [viewportModelWeak, sampleSizes](int value)
                {
                    if (auto viewportModel = viewportModelWeak.lock())
                    {
                        if (value >= 0 && value < static_cast<int>(sampleSizes.size()))
                        {
                            auto options = viewportModel->getColorPickerOptions();
                            options.sampleSize = sampleSizes[value];
                            viewportModel->setColorPickerOptions(options);
                        }
                    }
                });
            p.formatComboBox->setIndexCallback(
                [viewportModelWeak](int value)
                {
                    if (auto viewportModel = viewportModelWeak.lock())
                    {
                        auto options = viewportModel->getColorPickerOptions();
                        options.format = static_cast<models::ColorPickerFormat>(value);
                        viewportModel->setColorPickerOptions(options);
                    }
                });

            p.sourceComboBox->setIndexCallback(
                [viewportModelWeak](int value)
                {
                    if (auto viewportModel = viewportModelWeak.lock())
                    {
                        auto options = viewportModel->getColorPickerOptions();
                        options.source = static_cast<models::ColorPickerSource>(value);
                        viewportModel->setColorPickerOptions(options);
                    }
                });

            p.optionsObserver = ftk::Observer<models::ColorPickerOptions>::create(
                viewportModel->observeColorPickerOptions(),
                [this, sampleSizes](const models::ColorPickerOptions& value)
                {
                    FTK_P();
                    p.options = value;
                    // A size that is not one of those offered, from a
                    // settings file or a script, shows as the nearest below.
                    int index = 0;
                    for (size_t i = 0; i < sampleSizes.size(); ++i)
                    {
                        if (sampleSizes[i] <= value.sampleSize)
                        {
                            index = static_cast<int>(i);
                        }
                    }
                    p.sampleComboBox->setCurrentIndex(index);
                    p.formatComboBox->setCurrentIndex(static_cast<int>(value.format));
                    p.sourceComboBox->setCurrentIndex(static_cast<int>(value.source));
                    _colorUpdate();
                });

            p.pickObserver = ftk::Observer<std::optional<ftk::V2I> >::create(
                mainWindow->getViewport()->observePick(),
                [this](const std::optional<ftk::V2I>& value)
                {
                    std::string text = "-";
                    if (value.has_value())
                    {
                        text = ftk::Format("{0}").arg(value.value());
                    }
                    _p->pixelLabel->setText(text);
                });

            p.colorSampleObserver = ftk::Observer<std::optional<ftk::Color4F> >::create(
                mainWindow->getViewport()->observeColorSample(),
                [this](const std::optional<ftk::Color4F>& value)
                {
                    _p->colorSample = value;
                    _colorUpdate();
                });

            p.colorSampleSceneObserver = ftk::Observer<std::optional<ftk::Color4F> >::create(
                mainWindow->getViewport()->observeColorSampleScene(),
                [this](const std::optional<ftk::Color4F>& value)
                {
                    _p->colorSampleScene = value;
                    _colorUpdate();
                });

            // What a color stands for, and is shown as, turns on what the
            // picture is said to be as well as on the color.
            p.hdrTransferObserver = ftk::Observer<tl::HDR_EOTF>::create(
                app->getViewportModel()->observeHDRTransfer(),
                [this](tl::HDR_EOTF)
                {
                    _colorUpdate();
                });

            p.hdrWhiteObserver = ftk::Observer<float>::create(
                app->getViewportModel()->observeHDRWhite(),
                [this](float)
                {
                    _colorUpdate();
                });

            // The window becomes HDR, or stops being, when it is moved to
            // another display or the display is changed.
            p.windowHDRObserver = ftk::Observer<ftk::WindowHDR>::create(
                mainWindow->observeHDR(),
                [this](const ftk::WindowHDR&)
                {
                    _colorUpdate();
                });

            p.settingsObserver = ftk::Observer<models::MouseSettings>::create(
                app->getSettingsModel()->observeMouse(),
                [this](const models::MouseSettings& value)
                {
                    std::vector<std::string> s;
                    if (auto i = value.bindings.find(models::MouseAction::Pick);
                        i != value.bindings.end())
                    {
                        if (i->second.button != ftk::MouseButton::None)
                        {
                            if (i->second.modifier != ftk::KeyModifier::None)
                            {
                                s.push_back(ftk::to_string(i->second.modifier));
                            }
                            s.push_back(ftk::getLabel(i->second.button));
                        }
                    }
                    _p->mouseLabel->setText(
                        ftk::Format("{0} Click").arg(ftk::join(s, " + ")));
                });
        }

        void ColorPickerTool::_colorUpdate()
        {
            FTK_P();
            // The widgets are made before the first observer speaks.
            if (!p.luminanceLabel)
                return;
            ftk::Color4F swatch;
            std::string colorText = "-";
            std::string luminanceText = "-";
            // The numbers are of the display or of the scene; the swatch
            // and the luminance are of the display either way.
            const auto& sample =
                models::ColorPickerSource::Scene == p.options.source ?
                p.colorSampleScene :
                p.colorSample;
            if (sample.has_value())
            {
                colorText = models::getColorPickerText(sample.value(), p.options.format);
            }
            if (p.colorSample.has_value())
            {
                const ftk::Color4F& color = p.colorSample.value();
                swatch = color;
                if (auto viewport = p.viewport.lock())
                {
                    // The swatch is the color as the picture shows it.
                    swatch = viewport->getColorSampleDisplay(color);
                    if (const auto nits = viewport->getColorSampleNits(color))
                    {
                        luminanceText = ftk::Format("{0} nits").arg(nits.value(), 2);
                    }
                }
            }
            p.colorSwatch->setColor(swatch);
            p.colorLabel->setText(colorText);
            p.luminanceLabel->setText(luminanceText);
            _luminanceUpdate();
        }

        void ColorPickerTool::_luminanceUpdate()
        {
            FTK_P();
            if (!p.formLayout)
                return;
            // The row is there where a color stands for a luminance, a PQ
            // picture or an HDR window, whether or not one has been picked.
            bool visible = false;
            if (auto viewport = p.viewport.lock())
            {
                visible = viewport->getColorSampleNits(ftk::Color4F()).has_value();
            }
            if (visible != p.luminanceVisible)
            {
                p.luminanceVisible = visible;
                p.formLayout->setRowVisible(p.luminanceLabel, visible);
            }
        }

        ColorPickerTool::ColorPickerTool() :
            _p(new Private)
        {}

        ColorPickerTool::~ColorPickerTool()
        {
            if (auto viewport = _p->viewport.lock())
            {
                viewport->setSampleOutline(false);
            }
        }

        std::shared_ptr<ColorPickerTool> ColorPickerTool::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ColorPickerTool>(new ColorPickerTool);
            out->_init(context, app, mainWindow, parent);
            return out;
        }
    }
}
