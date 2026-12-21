// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/ViewWidgets.h>

#include <djv/Models/ViewportModel.h>

#include <ftk/UI/Bellows.h>
#include <ftk/UI/ButtonGroup.h>
#include <ftk/UI/CheckBox.h>
#include <ftk/UI/ColorSwatch.h>
#include <ftk/UI/ComboBox.h>
#include <ftk/UI/DoubleEdit.h>
#include <ftk/UI/FloatEditSlider.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/GridLayout.h>
#include <ftk/UI/GroupBox.h>
#include <ftk/UI/IntEdit.h>
#include <ftk/UI/IntEditSlider.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/LineEdit.h>
#include <ftk/UI/LineEditModel.h>
#include <ftk/UI/RadioButton.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/UI/ScrollWidget.h>
#include <ftk/GL/Init.h>
#include <tlRender/UI/Viewport.h>
#include <ftk/Core/Assert.h>
#include <ftk/Core/Format.h>

#include <sstream>

namespace djv
{
    namespace ui
    {
        namespace
        {
            //! An aspect ratio typed as a ratio, "16:9", or as a number,
            //! "2.39": the aspect ratio and frame guide sections both take
            //! one, and keep it as typed. A ratio is replaced rather than
            //! edited, so the text is selected when the field is.
            std::shared_ptr<ftk::LineEdit> createRatioEdit(
                const std::shared_ptr<ftk::Context>& context)
            {
                auto out = ftk::LineEdit::create(context);
                out->setFormat("0.00:0");
                out->setSelectAllOnFocus(true);
                out->getModel()->setRegex("[0-9\\.\\: ]*");
                return out;
            }
        }

        struct ViewOptionsWidget::Private
        {
            std::vector<ftk::ImageType> colorBuffers;

            std::shared_ptr<ftk::ComboBox> channelsComboBox;
            std::shared_ptr<ftk::CheckBox> negativeCheckBox;
            std::shared_ptr<ftk::CheckBox> mirrorXCheckBox;
            std::shared_ptr<ftk::CheckBox> mirrorYCheckBox;
            std::shared_ptr<ftk::ComboBox> minifyComboBox;
            std::shared_ptr<ftk::ComboBox> magnifyComboBox;
            std::shared_ptr<ftk::ComboBox> videoLevelsComboBox;
            std::shared_ptr<ftk::ComboBox> alphaBlendComboBox;
            std::shared_ptr<ftk::ComboBox> colorBufferComboBox;
            std::shared_ptr<ftk::CheckBox> ditherCheckBox;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<ftk::ImageOptions> > imageOptionsObserver;
            std::shared_ptr<ftk::Observer<tl::DisplayOptions> > displayOptionsObserver;
            std::shared_ptr<ftk::Observer<ftk::ImageType> > colorBufferObserver;
            std::shared_ptr<ftk::Observer<bool> > ditherObserver;
        };

        void ViewOptionsWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewOptionsWidget", parent);
            FTK_P();

            p.channelsComboBox = ftk::ComboBox::create(
                context,
                ftk::getChannelDisplayLabels());
            p.channelsComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.channelsComboBox, "View.Options.Channels");

            p.negativeCheckBox = ftk::CheckBox::create(context);
            ftk::setScreenshotTag(p.negativeCheckBox, "View.Options.Negative");

            p.mirrorXCheckBox = ftk::CheckBox::create(context, "Horizontal");
            p.mirrorYCheckBox = ftk::CheckBox::create(context, "Vertical");
            auto mirrorLayout = ftk::HorizontalLayout::create(context);
            mirrorLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.mirrorXCheckBox->setParent(mirrorLayout);
            p.mirrorYCheckBox->setParent(mirrorLayout);
            ftk::setScreenshotTag(mirrorLayout, "View.Options.Mirror");

            p.minifyComboBox = ftk::ComboBox::create(
                context,
                ftk::getImageFilterLabels());
            p.minifyComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.minifyComboBox, "View.Options.Minify");

            p.magnifyComboBox = ftk::ComboBox::create(
                context,
                ftk::getImageFilterLabels());
            p.magnifyComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.magnifyComboBox, "View.Options.Magnify");

            p.videoLevelsComboBox = ftk::ComboBox::create(
                context,
                ftk::getInputVideoLevelsLabels());
            p.videoLevelsComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.videoLevelsComboBox, "View.Options.VideoLevels");

            p.alphaBlendComboBox = ftk::ComboBox::create(
                context,
                ftk::getAlphaBlendLabels());
            p.alphaBlendComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.alphaBlendComboBox, "View.Options.AlphaBlend");

            p.colorBuffers = tl::ui::getViewportColorBuffers();
            std::vector<std::string> items;
            for (size_t i = 0; i < p.colorBuffers.size(); ++i)
            {
                std::stringstream ss;
                ss << p.colorBuffers[i];
                items.push_back(ss.str());
            }
            p.colorBufferComboBox = ftk::ComboBox::create(context, items);
            p.colorBufferComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.colorBufferComboBox, "View.Options.ColorBuffer");

            p.ditherCheckBox = ftk::CheckBox::create(context);
            p.ditherCheckBox->setTooltip(
                "Dither the picture when the window is 8-bit, which can help\n"
                "with banding.\n"
                "\n"
                "Only applies to the final display; not the color picker,\n"
                "magnifier, or exports.");
            ftk::setScreenshotTag(p.ditherCheckBox, "View.Options.Dither");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Channels:", p.channelsComboBox);
            p.layout->addRow("Negative:", p.negativeCheckBox);
            p.layout->addRow("Mirror:", mirrorLayout);
            p.layout->addRow("Minify:", p.minifyComboBox);
            p.layout->addRow("Magnify:", p.magnifyComboBox);
            p.layout->addRow("Video levels:", p.videoLevelsComboBox);
            p.layout->addRow("Alpha blend:", p.alphaBlendComboBox);
            p.layout->addRow("Color buffer:", p.colorBufferComboBox);
            p.layout->addRow("Dither:", p.ditherCheckBox);

            p.imageOptionsObserver = ftk::Observer<ftk::ImageOptions>::create(
                viewportModel->observeImageOptions(),
                [this](const ftk::ImageOptions& value)
                {
                    FTK_P();
                    p.videoLevelsComboBox->setCurrentIndex(static_cast<int>(value.videoLevels));
                    p.alphaBlendComboBox->setCurrentIndex(static_cast<int>(value.alphaBlend));
                    p.minifyComboBox->setCurrentIndex(static_cast<int>(value.imageFilters.minify));
                    p.magnifyComboBox->setCurrentIndex(static_cast<int>(value.imageFilters.magnify));
                });

            p.displayOptionsObserver = ftk::Observer<tl::DisplayOptions>::create(
                viewportModel->observeDisplayOptions(),
                [this](const tl::DisplayOptions& value)
                {
                    FTK_P();
                    p.channelsComboBox->setCurrentIndex(static_cast<int>(value.channels));
                    p.negativeCheckBox->setChecked(value.negative);
                    p.mirrorXCheckBox->setChecked(value.mirror.x);
                    p.mirrorYCheckBox->setChecked(value.mirror.y);
                });

            p.colorBufferObserver = ftk::Observer<ftk::ImageType>::create(
                viewportModel->observeColorBuffer(),
                [this](ftk::ImageType value)
                {
                    FTK_P();
                    int index = -1;
                    const auto i = std::find(p.colorBuffers.begin(), p.colorBuffers.end(), value);
                    if (i != p.colorBuffers.end())
                    {
                        index = i - p.colorBuffers.begin();
                    }
                    _p->colorBufferComboBox->setCurrentIndex(index);
                });

            p.ditherObserver = ftk::Observer<bool>::create(
                viewportModel->observeDither(),
                [this](bool value)
                {
                    _p->ditherCheckBox->setChecked(value);
                });

            p.ditherCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    viewportModel->setDither(value);
                });

            p.channelsComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getDisplayOptions();
                    options.channels = static_cast<ftk::ChannelDisplay>(value);
                    viewportModel->setDisplayOptions(options);
                });

            p.negativeCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getDisplayOptions();
                    options.negative = value;
                    viewportModel->setDisplayOptions(options);
                });

            p.mirrorXCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getDisplayOptions();
                    options.mirror.x = value;
                    viewportModel->setDisplayOptions(options);
                });

            p.mirrorYCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getDisplayOptions();
                    options.mirror.y = value;
                    viewportModel->setDisplayOptions(options);
                });

            p.minifyComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getImageOptions();
                    options.imageFilters.minify = static_cast<ftk::ImageFilter>(value);
                    viewportModel->setImageOptions(options);
                });

            p.magnifyComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getImageOptions();
                    options.imageFilters.magnify = static_cast<ftk::ImageFilter>(value);
                    viewportModel->setImageOptions(options);
                });

            p.videoLevelsComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getImageOptions();
                    options.videoLevels = static_cast<ftk::InputVideoLevels>(value);
                    viewportModel->setImageOptions(options);
                });

            p.alphaBlendComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getImageOptions();
                    options.alphaBlend = static_cast<ftk::AlphaBlend>(value);
                    viewportModel->setImageOptions(options);
                });

            p.colorBufferComboBox->setIndexCallback(
                [this, viewportModel](int value)
                {
                    FTK_P();
                    if (value >= 0 && value < static_cast<int>(p.colorBuffers.size()))
                    {
                        viewportModel->setColorBuffer(p.colorBuffers[value]);
                    }
                });
        }

        ViewOptionsWidget::ViewOptionsWidget() :
            _p(new Private)
        {}

        ViewOptionsWidget::~ViewOptionsWidget()
        {}

        std::shared_ptr<ViewOptionsWidget> ViewOptionsWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewOptionsWidget>(new ViewOptionsWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        struct AspectRatioWidget::Private
        {
            tl::AspectRatioOptions value;
            std::shared_ptr<ftk::LineEdit> edit;
            std::shared_ptr<ftk::ComboBox> typeComboBox;
            std::shared_ptr<ftk::HorizontalLayout> layout;
            std::function<void(const tl::AspectRatioOptions&)> callback;
        };

        void AspectRatioWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::AspectRatioWidget", parent);
            FTK_P();

            p.edit = createRatioEdit(context);

            // The full names here: the type's own labels are what settings
            // and reviews save, so they stay short (#940, #941). In the
            // order of tl::AspectRatioType.
            const std::vector<std::string> typeLabels =
            {
                "Pixel Aspect Ratio (PAR)",
                "Display Aspect Ratio (DAR)"
            };
            FTK_ASSERT(typeLabels.size() == static_cast<size_t>(tl::AspectRatioType::Count));
            p.typeComboBox = ftk::ComboBox::create(context, typeLabels);
            p.typeComboBox->setHStretch(ftk::Stretch::Expanding);
            p.typeComboBox->setTooltip(
                "Pixel aspect ratio: the shape of a pixel, applied to the\n"
                "stored resolution. Also called the lens squeeze factor.\n"
                "\n"
                "Display aspect ratio: the finished shape of the image.");

            p.layout = ftk::HorizontalLayout::create(context);
            _setWidget(p.layout);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.edit->setParent(p.layout);
            p.typeComboBox->setParent(p.layout);

            _widgetUpdate();

            p.edit->setCallback(
                [this](const std::string value)
                {
                    FTK_P();
                    const bool valid = tl::parseAspectRatio(value, p.value.value);
                    _widgetUpdate();
                    if (valid && p.callback)
                    {
                        p.callback(p.value);
                    }
                });

            p.typeComboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    p.value.type = static_cast<tl::AspectRatioType>(value);
                    if (p.callback)
                    {
                        p.callback(p.value);
                    }
                });
        }

        AspectRatioWidget::AspectRatioWidget() :
            _p(new Private)
        {}

        AspectRatioWidget::~AspectRatioWidget()
        {}

        std::shared_ptr<AspectRatioWidget> AspectRatioWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<AspectRatioWidget>(new AspectRatioWidget);
            out->_init(context, parent);
            return out;
        }

        const tl::AspectRatioOptions& AspectRatioWidget::getValue() const
        {
            return _p->value;
        }

        void AspectRatioWidget::setValue(const tl::AspectRatioOptions& value)
        {
            FTK_P();
            if (value == p.value)
                return;
            p.value = value;
            _widgetUpdate();
        }

        void AspectRatioWidget::setCallback(const std::function<void(const tl::AspectRatioOptions&)>& value)
        {
            _p->callback = value;
        }

        void AspectRatioWidget::_widgetUpdate()
        {
            FTK_P();
            p.edit->setText(tl::getLabel(p.value.value));
            p.typeComboBox->setCurrentIndex(static_cast<int>(p.value.type));
        }

        struct ViewAspectRatioWidget::Private
        {
            std::shared_ptr<models::ViewportModel> viewportModel;
            std::shared_ptr<ftk::ButtonGroup> buttonGroup;
            std::vector<std::shared_ptr<ftk::RadioButton> > buttons;
            std::vector<std::shared_ptr<AspectRatioWidget> > widgets;
            std::shared_ptr<ftk::GridLayout> layout;

            std::shared_ptr<ftk::Observer<models::AspectRatioOptions> > optionsObserver;
        };

        void ViewAspectRatioWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewAspectRatioWidget", parent);
            FTK_P();

            p.viewportModel = viewportModel;

            p.buttonGroup = ftk::ButtonGroup::create(context, ftk::ButtonGroupType::Radio);

            p.layout = ftk::GridLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);

            p.optionsObserver = ftk::Observer<models::AspectRatioOptions>::create(
                viewportModel->observeAspectRatioOptions(),
                [this](const models::AspectRatioOptions& value)
                {
                    _widgetUpdate(value);
                });
            
            p.buttonGroup->setCheckedCallback(
                [this](int index, bool value)
                {
                    FTK_P();
                    if (value)
                    {
                        auto options = p.viewportModel->getAspectRatioOptions();
                        options.index = index;
                        p.viewportModel->setAspectRatioOptions(options);
                    }
                });
        }

        ViewAspectRatioWidget::ViewAspectRatioWidget() :
            _p(new Private)
        {}

        ViewAspectRatioWidget::~ViewAspectRatioWidget()
        {}

        std::shared_ptr<ViewAspectRatioWidget> ViewAspectRatioWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewAspectRatioWidget>(new ViewAspectRatioWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        void ViewAspectRatioWidget::_widgetUpdate(const models::AspectRatioOptions& value)
        {
            FTK_P();
            if (value.options.size() != p.buttons.size())
            {
                p.buttonGroup->clearButtons();
                p.buttons.clear();
                p.widgets.clear();
                p.layout->clear();
                auto context = getContext();
                for (int i = 0; i < static_cast<int>(value.options.size()); ++i)
                {
                    auto button = ftk::RadioButton::create(context, p.layout);
                    button->setText(0 == i ?
                        "Default" :
                        ftk::Format("Custom {0}").arg(i).str());
                    ftk::setScreenshotTag(button, 0 == i ?
                        "View.AspectRatio.Default" :
                        "View.AspectRatio.Custom");
                    p.layout->setGridPos(button, i, 0);
                    p.buttonGroup->addButton(button);
                    p.buttons.push_back(button);

                    if (0 == i)
                    {
                        p.widgets.push_back(nullptr);
                    }
                    else
                    {
                        auto widget = AspectRatioWidget::create(context, p.layout);
                        widget->setHStretch(ftk::Stretch::Expanding);
                        p.layout->setGridPos(widget, i, 1);
                        p.widgets.push_back(widget);
                        widget->setCallback(
                            [this, i](const tl::AspectRatioOptions& value)
                            {
                                FTK_P();
                                auto options = p.viewportModel->getAspectRatioOptions();
                                if (options.index >= 0 && options.index < static_cast<int>(options.options.size()))
                                {
                                    options.options[i] = value;
                                }
                                p.viewportModel->setAspectRatioOptions(options);
                            });
                    }
                }
            }
            p.buttonGroup->setChecked(value.index);
            for (int i = 1; i < static_cast<int>(value.options.size()); ++i)
            {
                p.widgets[i]->setValue(value.options[i]);
            }
        }

        struct ViewBackgroundWidget::Private
        {
            std::shared_ptr<ftk::ComboBox> typeComboBox;
            std::shared_ptr<ftk::ColorSwatch> solidSwatch;
            std::pair< std::shared_ptr<ftk::ColorSwatch>, std::shared_ptr<ftk::ColorSwatch> > checkersSwatch;
            std::shared_ptr<ftk::IntEditSlider> checkersSizeSlider;
            std::pair< std::shared_ptr<ftk::ColorSwatch>, std::shared_ptr<ftk::ColorSwatch> > gradientSwatch;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::BackgroundOptions> > backgroundOptionsObserver;
        };

        void ViewBackgroundWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewBackgroundWidget", parent);
            FTK_P();

            p.typeComboBox = ftk::ComboBox::create(
                context,
                tl::getBackgroundLabels());
            p.typeComboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.typeComboBox, "View.Background.Type");

            p.solidSwatch = ftk::ColorSwatch::create(context);
            p.solidSwatch->setEditable(true);
            p.solidSwatch->setHAlign(ftk::HAlign::Left);
            ftk::setScreenshotTag(p.solidSwatch, "View.Background.Color");

            p.checkersSwatch.first = ftk::ColorSwatch::create(context);
            p.checkersSwatch.first->setEditable(true);
            p.checkersSwatch.second = ftk::ColorSwatch::create(context);
            p.checkersSwatch.second->setEditable(true);
            p.checkersSizeSlider = ftk::IntEditSlider::create(context);
            p.checkersSizeSlider->setRange(10, 100);

            p.gradientSwatch.first = ftk::ColorSwatch::create(context);
            p.gradientSwatch.first->setEditable(true);
            p.gradientSwatch.second = ftk::ColorSwatch::create(context);
            p.gradientSwatch.second->setEditable(true);

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Type:", p.typeComboBox);
            p.layout->addRow("Color:", p.solidSwatch);
            p.layout->addRow("Color 1:", p.checkersSwatch.first);
            p.layout->addRow("Color 2:", p.checkersSwatch.second);
            p.layout->addRow("Size:", p.checkersSizeSlider);
            p.layout->addRow("Color 1:", p.gradientSwatch.first);
            p.layout->addRow("Color 2:", p.gradientSwatch.second);

            p.backgroundOptionsObserver = ftk::Observer<tl::BackgroundOptions>::create(
                viewportModel->observeBackgroundOptions(),
                [this](const tl::BackgroundOptions& value)
                {
                    _optionsUpdate(value);
                });

            p.typeComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.type = static_cast<tl::Background>(value);
                    viewportModel->setBackgroundOptions(options);
                });

            p.solidSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.solidColor = value;
                    viewportModel->setBackgroundOptions(options);
                });

            p.checkersSwatch.first->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.checkersColor.first = value;
                    viewportModel->setBackgroundOptions(options);
                });

            p.checkersSwatch.second->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.checkersColor.second = value;
                    viewportModel->setBackgroundOptions(options);
                });

            p.checkersSizeSlider->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.checkersSize.w = value;
                    options.checkersSize.h = value;
                    viewportModel->setBackgroundOptions(options);
                });

            p.gradientSwatch.first->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.gradientColor.first = value;
                    viewportModel->setBackgroundOptions(options);
                });

            p.gradientSwatch.second->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.gradientColor.second = value;
                    viewportModel->setBackgroundOptions(options);
                });
        }

        ViewBackgroundWidget::ViewBackgroundWidget() :
            _p(new Private)
        {}

        ViewBackgroundWidget::~ViewBackgroundWidget()
        {}

        std::shared_ptr<ViewBackgroundWidget> ViewBackgroundWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewBackgroundWidget>(new ViewBackgroundWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        void ViewBackgroundWidget::_optionsUpdate(const tl::BackgroundOptions& value)
        {
            FTK_P();
            p.typeComboBox->setCurrentIndex(static_cast<int>(value.type));
            p.solidSwatch->setColor(value.solidColor);
            p.checkersSwatch.first->setColor(value.checkersColor.first);
            p.checkersSwatch.second->setColor(value.checkersColor.second);
            p.checkersSizeSlider->setValue(value.checkersSize.w);
            p.gradientSwatch.first->setColor(value.gradientColor.first);
            p.gradientSwatch.second->setColor(value.gradientColor.second);

            p.layout->setRowVisible(p.solidSwatch, value.type == tl::Background::Solid);
            p.layout->setRowVisible(p.checkersSwatch.first, value.type == tl::Background::Checkers);
            p.layout->setRowVisible(p.checkersSwatch.second, value.type == tl::Background::Checkers);
            p.layout->setRowVisible(p.checkersSizeSlider, value.type == tl::Background::Checkers);
            p.layout->setRowVisible(p.gradientSwatch.first, value.type == tl::Background::Gradient);
            p.layout->setRowVisible(p.gradientSwatch.second, value.type == tl::Background::Gradient);
        }

        struct ViewOutlineWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::shared_ptr<ftk::IntEditSlider> lineWidthSlider;
            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::BackgroundOptions> > optionsObservers;
        };

        void ViewOutlineWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewOutlineWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the outline is enabled.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.Outline.Enabled");

            p.lineWidthSlider = ftk::IntEditSlider::create(context);
            p.lineWidthSlider->setRange(1, 100);
            ftk::setScreenshotTag(p.lineWidthSlider, "View.Outline.LineWidth");

            p.colorSwatch = ftk::ColorSwatch::create(context);
            p.colorSwatch->setEditable(true);
            p.colorSwatch->setHAlign(ftk::HAlign::Left);
            ftk::setScreenshotTag(p.colorSwatch, "View.Outline.Color");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Line width:", p.lineWidthSlider);
            p.layout->addRow("Color:", p.colorSwatch);

            p.optionsObservers = ftk::Observer<tl::BackgroundOptions>::create(
                viewportModel->observeBackgroundOptions(),
                [this](const tl::BackgroundOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.outline.enabled);
                    p.lineWidthSlider->setValue(value.outline.width);
                    p.colorSwatch->setColor(value.outline.color);
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.outline.enabled = value;
                    viewportModel->setBackgroundOptions(options);
                });

            p.lineWidthSlider->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.outline.width = value;
                    viewportModel->setBackgroundOptions(options);
                });

            p.colorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getBackgroundOptions();
                    options.outline.color = value;
                    viewportModel->setBackgroundOptions(options);
                });
        }

        ViewOutlineWidget::ViewOutlineWidget() :
            _p(new Private)
        {}

        ViewOutlineWidget::~ViewOutlineWidget()
        {}

        std::shared_ptr<ViewOutlineWidget> ViewOutlineWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewOutlineWidget>(new ViewOutlineWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewOutlineWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ViewGridWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::shared_ptr<ftk::ComboBox> cellModeComboBox;
            std::shared_ptr<ftk::IntEditSlider> cellSizeSlider;
            std::shared_ptr<ftk::IntEdit> cellCountXEdit;
            std::shared_ptr<ftk::IntEdit> cellCountYEdit;
            std::shared_ptr<ftk::HorizontalLayout> cellCountLayout;
            std::shared_ptr<ftk::IntEditSlider> lineWidthEdit;
            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::shared_ptr<ftk::ComboBox> labelsComboBox;
            std::shared_ptr<ftk::ColorSwatch> textColorSwatch;
            std::shared_ptr<ftk::ColorSwatch> overlayColorSwatch;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::ForegroundOptions> > optionsObserver;
        };

        void ViewGridWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewGridWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the grid is enabled.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.Grid.Enabled");

            p.cellModeComboBox = ftk::ComboBox::create(context, tl::getGridCellModeLabels());
            ftk::setScreenshotTag(p.cellModeComboBox, "View.Grid.CellMode");

            p.cellSizeSlider = ftk::IntEditSlider::create(context);
            p.cellSizeSlider->setRange(1, 1000);
            ftk::setScreenshotTag(p.cellSizeSlider, "View.Grid.CellSize");

            p.cellCountXEdit = ftk::IntEdit::create(context);
            p.cellCountXEdit->setRange(1, 100);

            p.cellCountYEdit = ftk::IntEdit::create(context);
            p.cellCountYEdit->setRange(1, 100);

            p.lineWidthEdit = ftk::IntEditSlider::create(context);
            p.lineWidthEdit->setRange(1, 10);

            p.colorSwatch = ftk::ColorSwatch::create(context);
            p.colorSwatch->setEditable(true);
            p.colorSwatch->setHAlign(ftk::HAlign::Left);

            p.labelsComboBox = ftk::ComboBox::create(context, tl::getGridLabelsLabels());
            ftk::setScreenshotTag(p.labelsComboBox, "View.Grid.Labels");

            p.textColorSwatch = ftk::ColorSwatch::create(context);
            p.textColorSwatch->setEditable(true);
            p.textColorSwatch->setHAlign(ftk::HAlign::Left);

            p.overlayColorSwatch = ftk::ColorSwatch::create(context);
            p.overlayColorSwatch->setEditable(true);
            p.overlayColorSwatch->setHAlign(ftk::HAlign::Left);

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Cell mode:", p.cellModeComboBox);
            p.layout->addRow("Cell size:", p.cellSizeSlider);
            p.cellCountLayout = ftk::HorizontalLayout::create(context);
            p.cellCountLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.cellCountXEdit->setParent(p.cellCountLayout);
            p.cellCountYEdit->setParent(p.cellCountLayout);
            p.layout->addRow("Cell count:", p.cellCountLayout);
            p.layout->addRow("Line width:", p.lineWidthEdit);
            p.layout->addRow("Color:", p.colorSwatch);
            p.layout->addRow("Labels:", p.labelsComboBox);
            p.layout->addRow("Text color:", p.textColorSwatch);
            p.layout->addRow("Overlay color:", p.overlayColorSwatch);

            p.optionsObserver = ftk::Observer<tl::ForegroundOptions>::create(
                viewportModel->observeForegroundOptions(),
                [this](const tl::ForegroundOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.grid.enabled);
                    p.cellModeComboBox->setCurrentIndex(static_cast<int>(value.grid.cellMode));
                    p.cellSizeSlider->setValue(value.grid.cellSize);
                    p.layout->setRowVisible(p.cellSizeSlider,
                        tl::GridCellMode::CellSize == value.grid.cellMode);
                    p.cellCountXEdit->setValue(value.grid.cellCount.x);
                    p.cellCountYEdit->setValue(value.grid.cellCount.y);
                    p.layout->setRowVisible(p.cellCountLayout,
                        tl::GridCellMode::CellCount == value.grid.cellMode);
                    p.lineWidthEdit->setValue(value.grid.lineWidth);
                    p.colorSwatch->setColor(value.grid.color);
                    p.labelsComboBox->setCurrentIndex(static_cast<int>(value.grid.labels));
                    p.textColorSwatch->setColor(value.grid.textColor);
                    p.overlayColorSwatch->setColor(value.grid.overlayColor);
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.enabled = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.cellModeComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.cellMode = static_cast<tl::GridCellMode>(value);
                    viewportModel->setForegroundOptions(options);
                });

            p.cellSizeSlider->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.cellSize = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.cellCountXEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.cellCount.x = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.cellCountYEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.cellCount.y = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.lineWidthEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.lineWidth = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.colorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.color = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.labelsComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.labels = static_cast<tl::GridLabels>(value);
                    viewportModel->setForegroundOptions(options);
                });

            p.textColorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.textColor = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.overlayColorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.grid.overlayColor = value;
                    viewportModel->setForegroundOptions(options);
                });
        }

        ViewGridWidget::ViewGridWidget() :
            _p(new Private)
        {}

        ViewGridWidget::~ViewGridWidget()
        {}

        std::shared_ptr<ViewGridWidget> ViewGridWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewGridWidget>(new ViewGridWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewGridWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ViewCenterMarkerWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::shared_ptr<ftk::IntEditSlider> sizeEdit;
            std::shared_ptr<ftk::IntEditSlider> lineWidthEdit;
            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::ForegroundOptions> > optionsObservers;
        };

        void ViewCenterMarkerWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewCenterMarkerWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the center marker is enabled.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.CenterMarker.Enabled");

            p.sizeEdit = ftk::IntEditSlider::create(context);
            p.sizeEdit->setRange(10, 100);
            ftk::setScreenshotTag(p.sizeEdit, "View.CenterMarker.Size");

            p.lineWidthEdit = ftk::IntEditSlider::create(context);
            p.lineWidthEdit->setRange(1, 10);
            ftk::setScreenshotTag(p.lineWidthEdit, "View.CenterMarker.LineWidth");

            p.colorSwatch = ftk::ColorSwatch::create(context);
            p.colorSwatch->setEditable(true);
            p.colorSwatch->setHAlign(ftk::HAlign::Left);
            ftk::setScreenshotTag(p.colorSwatch, "View.CenterMarker.Color");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Size:", p.sizeEdit);
            p.layout->addRow("Line width:", p.lineWidthEdit);
            p.layout->addRow("Color:", p.colorSwatch);

            p.optionsObservers = ftk::Observer<tl::ForegroundOptions>::create(
                viewportModel->observeForegroundOptions(),
                [this](const tl::ForegroundOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.centerMarker.enabled);
                    p.sizeEdit->setValue(value.centerMarker.size);
                    p.lineWidthEdit->setValue(value.centerMarker.width);
                    p.colorSwatch->setColor(value.centerMarker.color);
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.centerMarker.enabled = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.sizeEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.centerMarker.size = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.lineWidthEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.centerMarker.width = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.colorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.centerMarker.color = value;
                    viewportModel->setForegroundOptions(options);
                });
        }

        ViewCenterMarkerWidget::ViewCenterMarkerWidget() :
            _p(new Private)
        {}

        ViewCenterMarkerWidget::~ViewCenterMarkerWidget()
        {}

        std::shared_ptr<ViewCenterMarkerWidget> ViewCenterMarkerWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewCenterMarkerWidget>(new ViewCenterMarkerWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewCenterMarkerWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ViewDataWindowWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::shared_ptr<ftk::IntEditSlider> lineWidthEdit;
            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::ForegroundOptions> > optionsObservers;
        };

        void ViewDataWindowWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewDataWindowWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the data window outline is enabled.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.DataWindow.Enabled");

            p.lineWidthEdit = ftk::IntEditSlider::create(context);
            p.lineWidthEdit->setRange(1, 10);
            ftk::setScreenshotTag(p.lineWidthEdit, "View.DataWindow.LineWidth");

            p.colorSwatch = ftk::ColorSwatch::create(context);
            p.colorSwatch->setEditable(true);
            p.colorSwatch->setHAlign(ftk::HAlign::Left);
            ftk::setScreenshotTag(p.colorSwatch, "View.DataWindow.Color");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Line width:", p.lineWidthEdit);
            p.layout->addRow("Color:", p.colorSwatch);

            p.optionsObservers = ftk::Observer<tl::ForegroundOptions>::create(
                viewportModel->observeForegroundOptions(),
                [this](const tl::ForegroundOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.dataWindow.enabled);
                    p.lineWidthEdit->setValue(value.dataWindow.lineWidth);
                    p.colorSwatch->setColor(value.dataWindow.color);
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.dataWindow.enabled = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.lineWidthEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.dataWindow.lineWidth = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.colorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.dataWindow.color = value;
                    viewportModel->setForegroundOptions(options);
                });
        }

        ViewDataWindowWidget::ViewDataWindowWidget() :
            _p(new Private)
        {}

        ViewDataWindowWidget::~ViewDataWindowWidget()
        {}

        std::shared_ptr<ViewDataWindowWidget> ViewDataWindowWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewDataWindowWidget>(new ViewDataWindowWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewDataWindowWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ViewFrameGuideWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            tl::AspectRatio aspect;
            std::shared_ptr<ftk::LineEdit> aspectEdit;
            std::shared_ptr<ftk::FloatEditSlider> maskEdit;
            std::shared_ptr<ftk::IntEditSlider> lineWidthEdit;
            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::ForegroundOptions> > optionsObservers;
        };

        void ViewFrameGuideWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewFrameGuideWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the frame guide is enabled.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.FrameGuide.Enabled");

            p.aspectEdit = createRatioEdit(context);
            p.aspectEdit->setHStretch(ftk::Stretch::Expanding);
            p.aspectEdit->setTooltip(
                "The frame's aspect ratio, as a ratio or a number:\n"
                "16:9, 1.85, or 2.39:1 say.");
            ftk::setScreenshotTag(p.aspectEdit, "View.FrameGuide.Aspect");
            p.maskEdit = ftk::FloatEditSlider::create(context);
            p.maskEdit->setRange(0.F, 1.F);
            p.maskEdit->setDefault(.85F);
            p.maskEdit->setTooltip("How dark the picture outside the frame is.");
            ftk::setScreenshotTag(p.maskEdit, "View.FrameGuide.Mask");

            p.lineWidthEdit = ftk::IntEditSlider::create(context);
            p.lineWidthEdit->setRange(1, 10);
            ftk::setScreenshotTag(p.lineWidthEdit, "View.FrameGuide.LineWidth");

            p.colorSwatch = ftk::ColorSwatch::create(context);
            p.colorSwatch->setEditable(true);
            p.colorSwatch->setHAlign(ftk::HAlign::Left);
            ftk::setScreenshotTag(p.colorSwatch, "View.FrameGuide.Color");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Aspect:", p.aspectEdit);
            p.layout->addRow("Mask:", p.maskEdit);
            p.layout->addRow("Line width:", p.lineWidthEdit);
            p.layout->addRow("Color:", p.colorSwatch);

            p.optionsObservers = ftk::Observer<tl::ForegroundOptions>::create(
                viewportModel->observeForegroundOptions(),
                [this](const tl::ForegroundOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.frameGuide.enabled);
                    p.aspect = value.frameGuide.aspect;
                    p.aspectEdit->setText(tl::getLabel(p.aspect));
                    p.maskEdit->setValue(value.frameGuide.maskOpacity);
                    p.lineWidthEdit->setValue(value.frameGuide.lineWidth);
                    p.colorSwatch->setColor(value.frameGuide.color);
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.frameGuide.enabled = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.aspectEdit->setCallback(
                [this, viewportModel](const std::string& value)
                {
                    FTK_P();
                    tl::AspectRatio aspect = p.aspect;
                    if (tl::parseAspectRatio(value, aspect))
                    {
                        auto options = viewportModel->getForegroundOptions();
                        options.frameGuide.aspect = aspect;
                        viewportModel->setForegroundOptions(options);
                    }
                    // Not a ratio: back to the one there was.
                    p.aspectEdit->setText(tl::getLabel(p.aspect));
                });

            p.maskEdit->setCallback(
                [viewportModel](float value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.frameGuide.maskOpacity = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.lineWidthEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.frameGuide.lineWidth = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.colorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.frameGuide.color = value;
                    viewportModel->setForegroundOptions(options);
                });
        }

        ViewFrameGuideWidget::ViewFrameGuideWidget() :
            _p(new Private)
        {}

        ViewFrameGuideWidget::~ViewFrameGuideWidget()
        {}

        std::shared_ptr<ViewFrameGuideWidget> ViewFrameGuideWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewFrameGuideWidget>(new ViewFrameGuideWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewFrameGuideWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ViewSafeAreasWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::shared_ptr<ftk::FloatEditSlider> actionEdit;
            std::shared_ptr<ftk::FloatEditSlider> titleEdit;
            std::shared_ptr<ftk::IntEditSlider> lineWidthEdit;
            std::shared_ptr<ftk::ColorSwatch> colorSwatch;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::ForegroundOptions> > optionsObservers;
        };

        void ViewSafeAreasWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewSafeAreasWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the action and title safe areas are shown.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.SafeAreas.Enabled");

            p.actionEdit = ftk::FloatEditSlider::create(context);
            p.actionEdit->setRange(.5F, 1.F);
            p.actionEdit->setDefault(.93F);
            p.actionEdit->setTooltip("The action safe area, a fraction of the frame.");
            ftk::setScreenshotTag(p.actionEdit, "View.SafeAreas.Action");
            p.titleEdit = ftk::FloatEditSlider::create(context);
            p.titleEdit->setRange(.5F, 1.F);
            p.titleEdit->setDefault(.9F);
            p.titleEdit->setTooltip("The title safe area, a fraction of the frame.");
            ftk::setScreenshotTag(p.titleEdit, "View.SafeAreas.Title");

            p.lineWidthEdit = ftk::IntEditSlider::create(context);
            p.lineWidthEdit->setRange(1, 10);
            ftk::setScreenshotTag(p.lineWidthEdit, "View.SafeAreas.LineWidth");

            p.colorSwatch = ftk::ColorSwatch::create(context);
            p.colorSwatch->setEditable(true);
            p.colorSwatch->setHAlign(ftk::HAlign::Left);
            ftk::setScreenshotTag(p.colorSwatch, "View.SafeAreas.Color");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Action:", p.actionEdit);
            p.layout->addRow("Title:", p.titleEdit);
            p.layout->addRow("Line width:", p.lineWidthEdit);
            p.layout->addRow("Color:", p.colorSwatch);

            p.optionsObservers = ftk::Observer<tl::ForegroundOptions>::create(
                viewportModel->observeForegroundOptions(),
                [this](const tl::ForegroundOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.safeAreas.enabled);
                    p.actionEdit->setValue(value.safeAreas.action);
                    p.titleEdit->setValue(value.safeAreas.title);
                    p.lineWidthEdit->setValue(value.safeAreas.lineWidth);
                    p.colorSwatch->setColor(value.safeAreas.color);
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.safeAreas.enabled = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.actionEdit->setCallback(
                [viewportModel](float value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.safeAreas.action = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.titleEdit->setCallback(
                [viewportModel](float value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.safeAreas.title = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.lineWidthEdit->setCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.safeAreas.lineWidth = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.colorSwatch->setCallback(
                [viewportModel](const ftk::Color4F& value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.safeAreas.color = value;
                    viewportModel->setForegroundOptions(options);
                });
        }

        ViewSafeAreasWidget::ViewSafeAreasWidget() :
            _p(new Private)
        {}

        ViewSafeAreasWidget::~ViewSafeAreasWidget()
        {}

        std::shared_ptr<ViewSafeAreasWidget> ViewSafeAreasWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewSafeAreasWidget>(new ViewSafeAreasWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewSafeAreasWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ViewClippingWarningWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::shared_ptr<ftk::ComboBox> modeComboBox;
            std::map<std::string, std::shared_ptr<ftk::FloatEditSlider> > sliders;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<tl::ForegroundOptions> > optionsObservers;
        };

        void ViewClippingWarningWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewClippingWarningWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the clipping warning is enabled.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.ClippingWarning.Enabled");

            p.modeComboBox = ftk::ComboBox::create(context, tl::getClippingWarningModeLabels());
            p.modeComboBox->setHStretch(ftk::Stretch::Expanding);
            p.modeComboBox->setTooltip(
                "What is compared with the range.\n"
                "\n"
                "* Any Channel: flags a pixel when any of red,\n"
                "  green, and blue is outside it.\n"
                "* All Channels: flags it only when all three are.\n"
                "* Luminance: compares the brightness of the pixel.");
            ftk::setScreenshotTag(p.modeComboBox, "View.ClippingWarning.Mode");

            p.sliders["Low"] = ftk::FloatEditSlider::create(context);
            p.sliders["Low"]->setDefault(0.F);
            p.sliders["Low"]->getModel()->setRangeSoft(true);
            p.sliders["Low"]->setTooltip("Pixels at or below this are covered in magenta.");
            ftk::setScreenshotTag(p.sliders["Low"], "View.ClippingWarning.Low");
            p.sliders["High"] = ftk::FloatEditSlider::create(context);
            p.sliders["High"]->setDefault(1.F);
            p.sliders["High"]->getModel()->setRangeSoft(true);
            p.sliders["High"]->setTooltip("Pixels at or above this are covered in red.");
            ftk::setScreenshotTag(p.sliders["High"], "View.ClippingWarning.High");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.layout->addRow("Mode:", p.modeComboBox);
            p.layout->addRow("Low:", p.sliders["Low"]);
            p.layout->addRow("High:", p.sliders["High"]);

            p.optionsObservers = ftk::Observer<tl::ForegroundOptions>::create(
                viewportModel->observeForegroundOptions(),
                [this](const tl::ForegroundOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.clippingWarning.enabled);
                    p.modeComboBox->setCurrentIndex(static_cast<int>(value.clippingWarning.mode));
                    p.sliders["Low"]->setValue(value.clippingWarning.low);
                    p.sliders["High"]->setValue(value.clippingWarning.high);
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    options.clippingWarning.enabled = value;
                    viewportModel->setForegroundOptions(options);
                });

            p.modeComboBox->setIndexCallback(
                [viewportModel](int value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    const auto mode = static_cast<tl::ClippingWarningMode>(value);
                    if (mode == options.clippingWarning.mode)
                    {
                        return;
                    }
                    options.clippingWarning.enabled = true;
                    options.clippingWarning.mode = mode;
                    viewportModel->setForegroundOptions(options);
                });

            p.sliders["Low"]->setCallback(
                [viewportModel](float value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    if (value == options.clippingWarning.low)
                    {
                        return;
                    }
                    options.clippingWarning.enabled = true;
                    options.clippingWarning.low = value;
                    viewportModel->setForegroundOptions(options);
                });
            p.sliders["High"]->setCallback(
                [viewportModel](float value)
                {
                    auto options = viewportModel->getForegroundOptions();
                    if (value == options.clippingWarning.high)
                    {
                        return;
                    }
                    options.clippingWarning.enabled = true;
                    options.clippingWarning.high = value;
                    viewportModel->setForegroundOptions(options);
                });
        }

        ViewClippingWarningWidget::ViewClippingWarningWidget() :
            _p(new Private)
        {}

        ViewClippingWarningWidget::~ViewClippingWarningWidget()
        {}

        std::shared_ptr<ViewClippingWarningWidget> ViewClippingWarningWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewClippingWarningWidget>(new ViewClippingWarningWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewClippingWarningWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }

        struct ViewHUDWidget::Private
        {
            std::shared_ptr<ftk::CheckBox> enabledCheckBox;
            std::map<models::HUDItem, std::shared_ptr<ftk::ComboBox> > posComboBoxes;
            std::shared_ptr<ftk::FormLayout> layout;

            std::shared_ptr<ftk::Observer<models::HUDOptions> > hudOptionsObserver;
        };

        void ViewHUDWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::app::ViewHUDWidget", parent);
            FTK_P();

            p.enabledCheckBox = ftk::CheckBox::create(context);
            p.enabledCheckBox->setTooltip("Toggle whether the HUD is enabled.");
            ftk::setScreenshotTag(p.enabledCheckBox, "View.HUD.Enabled");

            const auto enums = models::getHUDItemEnums();
            for (const auto i : enums)
            {
                p.posComboBoxes[i] = ftk::ComboBox::create(context, models::getHUDPosLabels());
                p.posComboBoxes[i]->setHStretch(ftk::Stretch::Expanding);
            }
            ftk::setScreenshotTag(p.posComboBoxes[models::HUDItem::FileName], "View.HUD.FileName");

            p.layout = ftk::FormLayout::create(context);
            _setWidget(p.layout);
            p.layout->setMarginRole(ftk::SizeRole::Margin);
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            for (const auto i : models::getHUDItemOrder())
            {
                p.layout->addRow(
                    ftk::toSentenceCase(models::getLabel(i)) + ":",
                    p.posComboBoxes[i]);
            }

            p.hudOptionsObserver = ftk::Observer<models::HUDOptions>::create(
                viewportModel->observeHUDOptions(),
                [this](const models::HUDOptions& value)
                {
                    FTK_P();
                    p.enabledCheckBox->setChecked(value.enabled);
                    auto tmp = value;
                    for (const auto i : models::getHUDItemEnums())
                    {
                        p.posComboBoxes[i]->setCurrentIndex(static_cast<int>(tmp.items[i]));
                    }
                });

            p.enabledCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getHUDOptions();
                    options.enabled = value;
                    viewportModel->setHUDOptions(options);
                });

            for (const auto i : enums)
            {
                p.posComboBoxes[i]->setIndexCallback(
                    [viewportModel, i](int value)
                    {
                        auto options = viewportModel->getHUDOptions();
                        options.items[i] = static_cast<models::HUDPos>(value);
                        viewportModel->setHUDOptions(options);
                    });
            }
        }

        ViewHUDWidget::ViewHUDWidget() :
            _p(new Private)
        {}

        ViewHUDWidget::~ViewHUDWidget()
        {}

        std::shared_ptr<ViewHUDWidget> ViewHUDWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ViewHUDWidget>(new ViewHUDWidget);
            out->_init(context, viewportModel, parent);
            return out;
        }

        std::shared_ptr<ftk::CheckBox> ViewHUDWidget::getEnabledCheckBox() const
        {
            return _p->enabledCheckBox;
        }
    }
}
