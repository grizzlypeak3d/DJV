// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ColorTool.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>
#include <djv/UI/Viewport.h>
#include <djv/App/DisplaysTool.h>

#include <djv/Models/Adjustments.h>
#include <djv/Models/ColorModel.h>
#include <djv/Models/ColorTabsModel.h>
#include <djv/Models/DisplaysModel.h>
#include <djv/Models/OCIOModel.h>
#include <djv/Models/ViewportModel.h>
#include <djv/UI/ColorTabsWidget.h>
#include <djv/UI/ColorWidgets.h>

#include <tlRender/Timeline/Player.h>

#include <ftk/UI/CheckBox.h>
#include <ftk/UI/Divider.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/PushButton.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/UI/ToolButton.h>

#include <algorithm>
#include <set>

namespace djv
{
    namespace app
    {
        struct ColorTool::Private
        {
            std::map<std::string, std::shared_ptr<ftk::Bellows> > bellows;
            std::map<std::string, std::shared_ptr<ftk::Label> > values;
            std::shared_ptr<ftk::CheckBox> adjustCheckBox;
            std::shared_ptr<ftk::ToolButton> adjustResetButton;
            std::shared_ptr<ftk::PushButton> resetButton;

#if defined(TLRENDER_OCIO)
            std::shared_ptr<models::ColorModel> colorModel;
            std::shared_ptr<models::OCIOModel> ocioModel;
            models::ColorChain chain;
            tl::HDR_EOTF hdrTransfer = tl::HDR_EOTF::SDR;
            // The media of the frame shown, for a timeline, whose clips are
            // each resolved from their own.
            std::vector<std::pair<std::string, ftk::ImageTags> > media;

            std::shared_ptr<ftk::Observer<tl::OCIOOptions> > optionsObserver;
            std::shared_ptr<ftk::Observer<tl::OCIOOptions> > optionsObserver2;
            std::shared_ptr<ftk::Observer<models::OCIOModelData> > dataObserver;
            std::shared_ptr<ftk::Observer<std::map<std::string, std::string> > > extObserver;
            std::shared_ptr<ftk::Observer<models::ColorChain> > chainObserver;
            std::shared_ptr<ftk::Observer<tl::HDR_EOTF> > hdrTransferObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
            std::shared_ptr<ftk::ListObserver<tl::VideoFrame> > videoObserver;
#endif // TLRENDER_OCIO
            std::shared_ptr<ftk::Observer<tl::DisplayOptions> > displayOptionsObserver;
        };

        void ColorTool::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            IToolWidget::_init(
                context,
                app,
                mainWindow,
                "Color",
                "ColorControls",
                "djv::app::ColorTool",
                parent);
            FTK_P();

            auto layout = ftk::VerticalLayout::create(context);
            layout->setSpacingRole(ftk::SizeRole::Border);

            auto tabsModel = app->getColorTabsModel();
            ui::ColorTabsWidget::create(context, tabsModel, layout);
            auto addTabButton = ftk::ToolButton::create(context);
            addTabButton->setIcon("Add");
            addTabButton->setTooltip(ui::tooltip("Color/NewTab"));
            ftk::setScreenshotTag(addTabButton, "Color.Tabs.Add");
            addTabButton->setClickedCallback(
                [tabsModel]
                {
                    tabsModel->add();
                });
            _addHeaderWidget(addTabButton);

#if defined(TLRENDER_OCIO)
            p.colorModel = app->getColorModel();
            p.ocioModel = models::OCIOModel::create(context);
            auto colorModel = p.colorModel;
            p.optionsObserver = ftk::Observer<tl::OCIOOptions>::create(
                colorModel->observeOCIOOptions(),
                [this](const tl::OCIOOptions& value)
                {
                    _p->ocioModel->setOptions(value);
                });
            p.optionsObserver2 = ftk::Observer<tl::OCIOOptions>::create(
                p.ocioModel->observeOptions(),
                [colorModel](const tl::OCIOOptions& value)
                {
                    colorModel->setOCIOOptions(value);
                });

            auto configWidget = ui::OCIOConfigWidget::create(context, p.ocioModel);
            _addSection("OCIO", configWidget, layout)->setCheckWidget(
                configWidget->getEnabledCheckBox());
            _addSection(
                "Input",
                ui::ColorInputWidget::create(context, colorModel, p.ocioModel),
                layout);
            _addSection(
                "Look",
                ui::LookWidget::create(context, colorModel, p.ocioModel),
                layout);
#endif // TLRENDER_OCIO

            auto viewportModel = app->getViewportModel();
            auto adjustWidget = ui::AdjustWidget::create(context, app->getSettings(), viewportModel);
            adjustWidget->setViewport(mainWindow->getViewport());
            auto adjustBellows = _addSection("Adjust", adjustWidget, layout);
            p.adjustCheckBox = ftk::CheckBox::create(context);
            p.adjustCheckBox->setTooltip(ui::tooltip("Color/AdjustEnabled"));
            ftk::setScreenshotTag(p.adjustCheckBox, "Color.Adjust.Enabled");
            adjustBellows->setCheckWidget(p.adjustCheckBox);
            p.adjustResetButton = ftk::ToolButton::create(context);
            p.adjustResetButton->setIcon("Reset");
            p.adjustResetButton->setTooltip(ui::tooltip("Color/AdjustReset"));
            ftk::setScreenshotTag(p.adjustResetButton, "Color.Adjust.Reset");
            adjustBellows->setToolWidget(p.adjustResetButton);

#if defined(TLRENDER_OCIO)
            _addSection(
                "Display",
                ui::ColorDisplayWidget::create(context, colorModel, p.ocioModel),
                layout);
#endif // TLRENDER_OCIO

            // The sections' labels share one width, so they line up as one
            // form would.
            ftk::setFormGroup(layout, ftk::FormGroup::create());

            // Reset where the settings being reset are, as well as in the
            // menu: the tool is where somebody looks for it (DJV #687). The
            // same dialog either way.
            p.resetButton = ftk::PushButton::create(context, "Reset");
            p.resetButton->setTooltip(
                ui::tooltip("Color/ResetButton"));

            // No scroll area of its own, so the tool stays the height of
            // its sections rather than taking the panel; the panel scrolls.
            auto toolLayout = ftk::VerticalLayout::create(context);
            toolLayout->setSpacingRole(ftk::SizeRole::None);
            layout->setParent(toolLayout);
            ftk::Divider::create(context, ftk::Orientation::Vertical, toolLayout);
            auto hLayout = ftk::HorizontalLayout::create(context, toolLayout);
            hLayout->setMarginRole(ftk::SizeRole::MarginSmall);
            hLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            hLayout->addSpacer(ftk::Stretch::Expanding);
            p.resetButton->setParent(hLayout);
            _setWidget(toolLayout);

            std::weak_ptr<App> appWeak(app);
            p.resetButton->setClickedCallback(
                [appWeak]
                {
                    if (auto app = appWeak.lock())
                    {
                        app->colorResetDialog();
                    }
                });

            p.adjustCheckBox->setCheckedCallback(
                [viewportModel](bool value)
                {
                    auto options = viewportModel->getDisplayOptions();
                    models::setAdjustmentsEnabled(options, value);
                    viewportModel->setDisplayOptions(options);
                });
            p.adjustResetButton->setClickedCallback(
                [viewportModel]
                {
                    auto options = viewportModel->getDisplayOptions();
                    models::resetAdjustments(options);
                    viewportModel->setDisplayOptions(options);
                });
            p.displayOptionsObserver = ftk::Observer<tl::DisplayOptions>::create(
                viewportModel->observeDisplayOptions(),
                [this](const tl::DisplayOptions& value)
                {
                    FTK_P();
                    const bool adjusted = models::isAdjusted(value);
                    const std::string label = models::getAdjustmentsLabel(value);
                    _setValue("Adjust", label.empty() && adjusted ? "Off" : label);
                    p.adjustCheckBox->setChecked(models::areAdjustmentsEnabled(value));
                    // Nothing to turn on or to reset.
                    p.adjustCheckBox->setEnabled(adjusted);
                    p.adjustResetButton->setVisible(adjusted);
                });

#if defined(TLRENDER_OCIO)
            p.dataObserver = ftk::Observer<models::OCIOModelData>::create(
                p.ocioModel->observeData(),
                [this](const models::OCIOModelData&)
                {
                    _chainUpdate();
                });
            p.extObserver = ftk::Observer<std::map<std::string, std::string> >::create(
                colorModel->observeExtColorSpaces(),
                [this](const std::map<std::string, std::string>&)
                {
                    _chainUpdate();
                });
            // The path the picture takes to the viewport, as the Displays
            // tool's Viewport section says it.
            p.chainObserver = ftk::Observer<models::ColorChain>::create(
                app->getDisplaysModel()->observeViewportChain(),
                [this](const models::ColorChain& value)
                {
                    _p->chain = value;
                    _chainUpdate();
                });
            p.hdrTransferObserver = ftk::Observer<tl::HDR_EOTF>::create(
                viewportModel->observeHDRTransfer(),
                [this](tl::HDR_EOTF value)
                {
                    _p->hdrTransfer = value;
                    _chainUpdate();
                });
            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    FTK_P();
                    p.videoObserver.reset();
                    p.media.clear();
                    if (value)
                    {
                        p.videoObserver = ftk::ListObserver<tl::VideoFrame>::create(
                            value->observeCurrentVideo(),
                            [this](const std::vector<tl::VideoFrame>& value)
                            {
                                _mediaUpdate(value);
                            });
                    }
                    _chainUpdate();
                });
#endif // TLRENDER_OCIO

            _loadSettings(p.bellows);
        }

        std::shared_ptr<ftk::Bellows> ColorTool::_addSection(
            const std::string& name,
            const std::shared_ptr<ftk::IWidget>& widget,
            const std::shared_ptr<ftk::IWidget>& parent)
        {
            FTK_P();
            auto out = ftk::Bellows::create(getContext(), name, parent);
            out->setWidget(widget);
            ftk::setScreenshotTag(out, "Color." + name);
            auto label = ftk::Label::create(getContext());
            label->setElide(true);
            ftk::setScreenshotTag(label, "Color." + name + ".Value");
            out->setValueWidget(label);
            p.bellows[name] = out;
            p.values[name] = label;
            return out;
        }

        void ColorTool::_setValue(const std::string& name, const std::string& value)
        {
            FTK_P();
            // What is not doing anything is quieter than what is.
            const bool none = value.empty() || "Off" == value;
            auto label = p.values[name];
            label->setText(value.empty() ? "None" : value);
            label->setTooltip(none ? std::string() : value);
            label->setTextRole(none ? ftk::ColorRole::TextDisabled : ftk::ColorRole::Text);
        }

        void ColorTool::_mediaUpdate(const std::vector<tl::VideoFrame>& value)
        {
#if defined(TLRENDER_OCIO)
            FTK_P();
            std::vector<std::pair<std::string, ftk::ImageTags> > media;
            if (!value.empty())
            {
                for (const auto& layer : value.front().layers)
                {
                    if (layer.image)
                    {
                        media.push_back({ layer.path, layer.image->getTags() });
                    }
                }
            }
            // By path: the tags can have a frame's own, such as its
            // timecode, and this is for every frame played.
            const bool same = std::equal(
                media.begin(), media.end(),
                p.media.begin(), p.media.end(),
                [](const auto& a, const auto& b) { return a.first == b.first; });
            if (!same)
            {
                p.media = media;
                _chainUpdate();
            }
#endif // TLRENDER_OCIO
        }

        void ColorTool::_chainUpdate()
        {
#if defined(TLRENDER_OCIO)
            FTK_P();
            const bool managed = p.chain.managed;
            _setValue(
                "OCIO",
                managed ? p.ocioModel->observeData()->get().name : "Off");

            // Without OpenColorIO there is no input to convert from and no
            // display to convert to.
            p.bellows["Input"]->setVisible(managed);
            p.bellows["Display"]->setVisible(managed);

            std::string input = p.chain.input;
            if ("Per clip" == input && !p.media.empty())
            {
                // The current clip's. With several tracks making up the
                // frame, only when they agree.
                std::set<std::string> inputs;
                for (const auto& i : p.media)
                {
                    inputs.insert(p.colorModel->resolveInputLabel(i.first, i.second));
                }
                if (1 == inputs.size() && !inputs.begin()->empty())
                {
                    input = *inputs.begin();
                }
            }
            if (p.chain.unresolved)
            {
                input += ", not color managed";
            }
            _setValue("Input", input);

            _setValue("Look", models::getLookLabel(p.chain));

            models::ColorChain chain = p.chain;
            chain.hdr = DisplaysTool::getHDRLabel(p.hdrTransfer);
            _setValue("Display", models::getDisplayLabel(chain));
#endif // TLRENDER_OCIO
        }

        ColorTool::ColorTool() :
            _p(new Private)
        {}

        ColorTool::~ColorTool()
        {
            _saveSettings(_p->bellows);
        }

        std::shared_ptr<ColorTool> ColorTool::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ColorTool>(new ColorTool);
            out->_init(context, app, mainWindow, parent);
            return out;
        }
    }
}
