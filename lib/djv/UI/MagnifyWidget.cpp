// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/MagnifyWidget.h>

#include <djv/UI/Tooltips.h>
#include <djv/UI/Viewport.h>
#include <djv/UI/ViewportBinding.h>

#include <djv/Models/ColorModel.h>
#include <djv/Models/SettingsKeys.h>
#include <djv/Models/FilesModel.h>
#include <djv/Models/SettingsModel.h>
#include <djv/Models/ViewportModel.h>

#include <tlRender/Timeline/Player.h>

#include <ftk/UI/CheckBox.h>
#include <ftk/UI/ComboBox.h>
#include <ftk/UI/FormLayout.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/UI/Settings.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/RenderUtil.h>

#include <algorithm>
#include <cmath>
#include <array>
#include <sstream>

namespace djv
{
    namespace ui
    {
        FTK_ENUM_IMPL(
            MagnifyLevel,
            "2X",
            "4X",
            "8X",
            "16X",
            "32X",
            "64X",
            "128X");

        int getMagnifyLevel(MagnifyLevel value)
        {
            const std::array<int, static_cast<size_t>(MagnifyLevel::Count)> data =
            {
                2, 4, 8, 16, 32, 64, 128
            };
            return data[static_cast<size_t>(value)];
        }

        struct MagnifyWidget::Private
        {
            std::shared_ptr<ftk::Settings> settings;

            MagnifyLevel level = MagnifyLevel::_4X;
            bool viewPosAndZoom = true;
            ftk::V2I viewPos;
            double viewZoom = 1.0;
            std::optional<ftk::V2I> pick;
            ftk::V2I samplePos;
            //! The pixel the view is centered on, in the coordinates of the
            //! render: what was last picked in the viewport this follows,
            //! which a pick made here leaves where it is.
            ftk::V2I center;
            bool picking = false;
            bool sizeInit = true;

            std::weak_ptr<tl::ui::Viewport> source;
            std::shared_ptr<tl::ui::Viewport> viewport;
            std::shared_ptr<ViewportBinding> binding;
            std::shared_ptr<ftk::ComboBox> comboBox;
            std::shared_ptr<ftk::Label> pixelLabel;
            std::shared_ptr<ftk::CheckBox> viewPosAndZoomCheckBox;
            std::shared_ptr<ftk::Label> mouseLabel;

            std::shared_ptr<ftk::ListObserver<tl::VideoFrame> > videoObserver;
            std::shared_ptr<ftk::Observer<std::pair<ftk::V2I, double> > > viewPosAndZoomObserver;
            std::shared_ptr<ftk::Observer<std::optional<ftk::V2I> > > pickObserver;
            std::shared_ptr<ftk::Observer<ftk::V2I> > samplePosObserver;
            std::shared_ptr<ftk::Observer<int> > sampleSizeObserver;
            std::shared_ptr<ftk::Observer<models::MouseSettings> > settingsObserver;
        };

        void MagnifyWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<tl::ui::Viewport>& viewport,
            const std::shared_ptr<models::FilesModel>& filesModel,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            ftk::IContainer::_init(context, "djv::ui::MagnifyWidget", parent);
            FTK_P();

            p.settings = settings;
            std::string s;
            p.settings->get(models::settingsKeys::magnifyLevel, s);
            from_string(s, p.level);
            p.settings->get(models::settingsKeys::magnifyViewPosAndZoom, p.viewPosAndZoom);

            p.source = viewport;

            // The view is placed by the sample position rather than by the
            // mouse; the pick alone is taken, in mousePressEvent().
            p.viewport = tl::ui::Viewport::create(context);
            p.viewport->setInputEnabled(false);
            ftk::setScreenshotTag(p.viewport, "Magnify.View");

            p.comboBox = ftk::ComboBox::create(context, getMagnifyLevelLabels());
            p.comboBox->setHStretch(ftk::Stretch::Expanding);
            ftk::setScreenshotTag(p.comboBox, "Magnify.Magnify");

            p.pixelLabel = ftk::Label::create(context);
            p.pixelLabel->setFont(ftk::FontType::Mono);
            ftk::setScreenshotTag(p.pixelLabel, "Magnify.Pixel");

            p.viewPosAndZoomCheckBox = ftk::CheckBox::create(context);
            p.viewPosAndZoomCheckBox->setHStretch(ftk::Stretch::Expanding);
            p.viewPosAndZoomCheckBox->setTooltip(tooltip("Tools/MagnifyTrackView"));
            ftk::setScreenshotTag(p.viewPosAndZoomCheckBox, "Magnify.ViewPosAndZoom");

            p.mouseLabel = ftk::Label::create(context);
            ftk::setScreenshotTag(p.mouseLabel, "Magnify.Mouse");

            auto layout = ftk::VerticalLayout::create(context);
            layout->setSpacingRole(ftk::SizeRole::None);
            p.viewport->setParent(layout);
            auto formLayout = ftk::FormLayout::create(context, layout);
            formLayout->setMarginRole(ftk::SizeRole::Margin);
            formLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            formLayout->addRow("Magnify:", p.comboBox);
            formLayout->addRow("Pixel:", p.pixelLabel);
            formLayout->addRow("Track view:", p.viewPosAndZoomCheckBox);
            formLayout->addRow("Mouse:", p.mouseLabel);
            // The magnified view has no natural size of its own, so this
            // takes what room is left rather than a band of its own.
            setVStretch(ftk::Stretch::Expanding);
            layout->setHStretch(ftk::Stretch::Expanding);
            layout->setVStretch(ftk::Stretch::Expanding);
            _setWidget(layout);

            p.comboBox->setIndexCallback(
                [this](int value)
                {
                    FTK_P();
                    p.level = static_cast<MagnifyLevel>(value);
                    // Written when it changes; the destructor is a backstop.
                    p.settings->set(models::settingsKeys::magnifyLevel, to_string(p.level));
                    _widgetUpdate();
                });

            p.viewPosAndZoomCheckBox->setCheckedCallback(
                [this](bool value)
                {
                    FTK_P();
                    p.viewPosAndZoom = value;
                    p.settings->set(models::settingsKeys::magnifyViewPosAndZoom, p.viewPosAndZoom);
                    if (value)
                    {
                        _widgetUpdate();
                    }
                });

            p.viewPosAndZoomObserver = ftk::Observer<std::pair<ftk::V2I, double> >::create(
                viewport->observeViewPosAndZoom(),
                [this](const std::pair<ftk::V2I, double>& value)
                {
                    FTK_P();
                    p.viewPos = value.first;
                    p.viewZoom = value.second;
                    if (p.viewPosAndZoom)
                    {
                        _widgetUpdate();
                    }
                });

            // The position before the pick: the first tells where the view
            // is centered, and the pick that follows it says it is kept.
            p.samplePosObserver = ftk::Observer<ftk::V2I>::create(
                viewport->observeSamplePos(),
                [this](const ftk::V2I& value)
                {
                    FTK_P();
                    p.samplePos = value;
                    // Away from the picture there is no pixel to change,
                    // and the view follows the position as it did.
                    if (!p.pick.has_value())
                    {
                        _centerUpdate();
                    }
                    _widgetUpdate();
                });

            p.pickObserver = ftk::Observer<std::optional<ftk::V2I> >::create(
                viewport->observePick(),
                [this](const std::optional<ftk::V2I>& value)
                {
                    FTK_P();
                    p.pick = value;
                    _centerUpdate();
                    _widgetUpdate();
                });

            p.sampleSizeObserver = ftk::Observer<int>::create(
                viewport->observeSampleSize(),
                [this](int)
                {
                    setDrawUpdate();
                });

            p.binding = ViewportBinding::create(
                filesModel,
                colorModel,
                viewportModel,
                p.viewport);


            p.settingsObserver = ftk::Observer<models::MouseSettings>::create(
                settingsModel->observeMouse(),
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

        MagnifyWidget::MagnifyWidget() :
            _p(new Private)
        {}

        MagnifyWidget::~MagnifyWidget()
        {
            FTK_P();
            p.settings->set(models::settingsKeys::magnifyLevel, to_string(p.level));
            p.settings->set(models::settingsKeys::magnifyViewPosAndZoom, p.viewPosAndZoom);
        }

        std::shared_ptr<MagnifyWidget> MagnifyWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<ftk::Settings>& settings,
            const std::shared_ptr<tl::ui::Viewport>& viewport,
            const std::shared_ptr<models::FilesModel>& filesModel,
            const std::shared_ptr<models::ColorModel>& colorModel,
            const std::shared_ptr<models::ViewportModel>& viewportModel,
            const std::shared_ptr<models::SettingsModel>& settingsModel,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<MagnifyWidget>(new MagnifyWidget);
            out->_init(
                context,
                settings,
                viewport,
                filesModel,
                colorModel,
                viewportModel,
                settingsModel,
                parent);
            return out;
        }

        void MagnifyWidget::setPlayer(const std::shared_ptr<tl::Player>& value)
        {
            FTK_P();
            p.viewport->setPlayer(value);
            if (value)
            {
                p.videoObserver = ftk::ListObserver<tl::VideoFrame>::create(
                    value->observeCurrentVideo(),
                    [this](const std::vector<tl::VideoFrame>& value)
                    {
                        _p->binding->setVideoFramesSize(value.size());
                    });
            }
            else
            {
                p.videoObserver.reset();
                p.binding->setVideoFramesSize(0);
            }
        }

        void MagnifyWidget::setGeometry(const ftk::Box2I& value)
        {
            ftk::IContainer::setGeometry(value);
            FTK_P();
            if (p.sizeInit)
            {
                p.sizeInit = false;
                _widgetUpdate();
            }
        }

        void MagnifyWidget::drawOverlayEvent(
            const ftk::Box2I& drawRect,
            const ftk::DrawEvent& event)
        {
            ftk::IContainer::drawOverlayEvent(drawRect, event);
            FTK_P();
            // The pixels the color picker reads, which the view is
            // centered on.
            auto source = p.source.lock();
            if (!source || !source->observePick()->get().has_value())
                return;
            if (const auto block = source->getSampleBlock())
            {
                const ftk::Box2I& g = p.viewport->getGeometry();
                const ftk::V2I a = p.viewport->fromRenderPos(block->min);
                const ftk::V2I b = p.viewport->fromRenderPos(
                    ftk::V2I(block->max.x + 1, block->max.y + 1));
                const ftk::ClipRectEnabledState clipRectEnabledState(event.render);
                const ftk::ClipRectState clipRectState(event.render);
                event.render->setClipRectEnabled(true);
                event.render->setClipRect(ftk::intersect(g, clipRectState.getClipRect()));
                drawSampleOutline(
                    event.render,
                    ftk::Box2I(
                        g.min.x + a.x,
                        g.min.y + a.y,
                        std::max(1, b.x - a.x),
                        std::max(1, b.y - a.y)));
            }
        }

        void MagnifyWidget::mousePressEvent(ftk::MouseClickEvent& event)
        {
            ftk::IContainer::mousePressEvent(event);
            FTK_P();
            // The pick mouse action picks the pixel under the pointer in
            // the viewport this follows, as it does there, and follows a
            // drag. The view does not center on what is picked here.
            auto source = p.source.lock();
            if (!source || !ftk::contains(p.viewport->getGeometry(), event.pos))
                return;
            const auto binding = source->getPickBinding();
            if (binding.first != ftk::MouseButton::None &&
                binding.first == event.button &&
                ftk::checkKeyModifier(binding.second, event.modifiers))
            {
                event.accept = true;
                p.picking = true;
                _pick(event.pos);
            }
        }

        void MagnifyWidget::mouseMoveEvent(ftk::MouseMoveEvent& event)
        {
            ftk::IContainer::mouseMoveEvent(event);
            FTK_P();
            if (p.picking)
            {
                event.accept = true;
                _pick(event.pos);
            }
        }

        void MagnifyWidget::mouseReleaseEvent(ftk::MouseClickEvent& event)
        {
            ftk::IContainer::mouseReleaseEvent(event);
            FTK_P();
            if (p.picking)
            {
                event.accept = true;
                p.picking = false;
            }
        }

        void MagnifyWidget::_centerUpdate()
        {
            FTK_P();
            // What is picked here is already in the view, which stays
            // where it is so that the pointer stays on what it picked.
            if (p.picking)
                return;
            if (auto source = p.source.lock())
            {
                p.center = source->toRenderPos(p.samplePos);
            }
        }

        void MagnifyWidget::_pick(const ftk::V2I& pos)
        {
            FTK_P();
            // Kept to the view: past its edge the pixel under the pointer
            // is one that is not shown here.
            const ftk::Box2I& g = p.viewport->getGeometry();
            if (!g.isValid())
                return;
            const ftk::V2I clamped(
                std::clamp(pos.x, g.min.x, g.max.x),
                std::clamp(pos.y, g.min.y, g.max.y));
            if (auto source = p.source.lock())
            {
                source->pickRender(p.viewport->toRenderPos(
                    p.viewport->toViewportPos(clamped)));
            }
        }

        void MagnifyWidget::_widgetUpdate()
        {
            FTK_P();
            const ftk::Box2I& g = p.viewport->getGeometry();
            const int level = getMagnifyLevel(p.level);
            ftk::V2I magnifyPos;
            double magnifyZoom = 1.0;
            if (p.viewPosAndZoom)
            {
                magnifyZoom = p.viewZoom * level;
            }
            else
            {
                magnifyZoom = level;
            }
            // The middle of the pixel the view is centered on, at the
            // middle of the view.
            const ftk::V2I c = center(g) - g.min;
            magnifyPos.x = c.x - static_cast<int>(std::round((p.center.x + .5) * magnifyZoom));
            magnifyPos.y = c.y - static_cast<int>(std::round((p.center.y + .5) * magnifyZoom));
            p.viewport->setViewPosAndZoom(magnifyPos, magnifyZoom);
            setDrawUpdate();

            p.comboBox->setCurrentIndex(static_cast<int>(p.level));

            p.viewPosAndZoomCheckBox->setChecked(p.viewPosAndZoom);

            std::string pixelText = "-";
            if (p.pick.has_value())
            {
                pixelText = ftk::Format("{0}").arg(p.pick.value());
            }
            p.pixelLabel->setText(pixelText);
        }
    }
}
