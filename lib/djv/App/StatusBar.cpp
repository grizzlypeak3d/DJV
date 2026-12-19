// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/StatusBar.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/Models/HUD.h>
#include <djv/Models/SettingsModel.h>
#include <djv/Models/ToolsModel.h>

#include <ftk/UI/DrawUtil.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/SysLogModel.h>
#include <ftk/Core/Context.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/String.h>
#include <ftk/Core/Timer.h>

namespace djv
{
    namespace app
    {
        struct StatusBar::Private
        {
            std::weak_ptr<App> app;

            std::shared_ptr<ftk::Label> messagesLabel;
            std::shared_ptr<ftk::Label> infoLabel;
            std::string message;
            std::string hint;
            std::shared_ptr<ftk::HorizontalLayout> layout;
            std::string hoverTool;
            int cornerRadius = 0;

            std::shared_ptr<ftk::Timer> messagesTimer;

            std::shared_ptr<tl::Player> player;

            std::shared_ptr<ftk::ListObserver<ftk::LogItem> > messagesObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
            std::shared_ptr<ftk::Observer<std::string> > mediaReferenceKeyObserver;
            std::shared_ptr<ftk::Observer<int> > videoLayerObserver;
            //! The size the picture shown was decoded at, when smaller than
            //! the media's; see models::getHUDDecodedSize().
            ftk::Size2I decodedSize;
            std::shared_ptr<ftk::ListObserver<tl::VideoFrame> > videoObserver;
        };

        void StatusBar::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<IWidget>& parent)
        {
            IMouseWidget::_init(
                context,
                "djv::app::StatusBar",
                parent);
            FTK_P();

            setHStretch(ftk::Stretch::Expanding);
            _setMouseHoverEnabled(true);
            _setMousePressEnabled(true);

            p.app = app;

            p.messagesLabel = ftk::Label::create(context);
            p.messagesLabel->setMarginRole(ftk::SizeRole::MarginSmall, ftk::SizeRole::MarginInside);
            p.messagesLabel->setHStretch(ftk::Stretch::Expanding);
            p.messagesLabel->setClipText(true);
            p.messagesLabel->setTooltip(
                ui::tooltip("Window/Messages"));

            p.infoLabel = ftk::Label::create(context);
            p.infoLabel->setMarginRole(ftk::SizeRole::MarginSmall, ftk::SizeRole::MarginInside);
            p.infoLabel->setClipText(true);

            p.layout = ftk::HorizontalLayout::create(context, shared_from_this());
            p.layout->setSpacingRole(ftk::SizeRole::SpacingTool);
            p.messagesLabel->setParent(p.layout);
            p.infoLabel->setParent(p.layout);

            p.messagesTimer = ftk::Timer::create(context);

            p.messagesObserver = ftk::ListObserver<ftk::LogItem>::create(
                app->getSysLogModel()->observeMessages(),
                [this](const std::vector<ftk::LogItem>& value)
                {
                    FTK_P();
                    std::string text;
                    if (!value.empty())
                    {
                        // The message alone: it has just appeared, so the time
                        // it appeared at says nothing. The messages tool has
                        // the timestamps.
                        text = ftk::getLabel(value.back(), ftk::LogLabel::Message);
                    }
                    p.message = text;
                    _messagesUpdate();
                    if (!value.empty())
                    {
                        p.messagesTimer->start(
                            std::chrono::seconds(5),
                            [this]
                            {
                                _p->message = std::string();
                                _messagesUpdate();
                            });
                    }
                });

            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& player)
                {
                    FTK_P();
                    p.player = player;
                    p.mediaReferenceKeyObserver.reset();
                    p.videoLayerObserver.reset();
                    p.videoObserver.reset();
                    p.decodedSize = ftk::Size2I();
                    if (player)
                    {
                        // The information describes the media reference being
                        // read, so it is refreshed when the key changes. The
                        // observer also reports the current key, which covers
                        // the new player.
                        p.mediaReferenceKeyObserver = ftk::Observer<std::string>::create(
                            player->observeMediaReferenceKey(),
                            [this](const std::string&)
                            {
                                FTK_P();
                                _infoUpdate(
                                    p.player->getPath(),
                                    p.player->getIOInfo(),
                                    p.player->getVideoLayer());
                            });

                        // And on the layer: what is reported is the layer
                        // being shown, and a file can hold layers of
                        // different types.
                        p.videoLayerObserver = ftk::Observer<int>::create(
                            player->observeVideoLayer(),
                            [this](int value)
                            {
                                FTK_P();
                                _infoUpdate(
                                    p.player->getPath(),
                                    p.player->getIOInfo(),
                                    value);
                            });

                        // And when the picture is decoded smaller than the
                        // media, or stops being: said beside the size, as
                        // the HUD says it.
                        p.videoObserver = ftk::ListObserver<tl::VideoFrame>::create(
                            player->observeCurrentVideo(),
                            [this](const std::vector<tl::VideoFrame>& value)
                            {
                                FTK_P();
                                const ftk::Size2I decodedSize = models::getHUDDecodedSize(value);
                                if (decodedSize != p.decodedSize)
                                {
                                    p.decodedSize = decodedSize;
                                    _infoUpdate(
                                        p.player->getPath(),
                                        p.player->getIOInfo(),
                                        p.player->getVideoLayer());
                                }
                            });
                    }
                    else
                    {
                        _infoUpdate(ftk::Path(), tl::IOInfo(), 0);
                    }
                });
        }

        StatusBar::StatusBar() :
            _p(new Private)
        {}

        StatusBar::~StatusBar()
        {}

        std::shared_ptr<StatusBar> StatusBar::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<StatusBar>(new StatusBar);
            out->_init(context, app, parent);
            return out;
        }

            void StatusBar::showMessage(const std::string& value)
        {
            FTK_P();
            p.message = value;
            _messagesUpdate();
            p.messagesTimer->start(
                std::chrono::seconds(5),
                [this]
                {
                    _p->message = std::string();
                    _messagesUpdate();
                });
        }

        void StatusBar::setHint(const std::string& value)
        {
            FTK_P();
            if (value == p.hint)
                return;
            p.hint = value;
            _messagesUpdate();
        }

        void StatusBar::_messagesUpdate()
        {
            FTK_P();
            const std::string& text = !p.hint.empty() ? p.hint : p.message;
            // The first line only: the bar is one line tall, and a message
            // of several made it grow and the whole window resize with it.
            // The tooltip keeps all of it.
            p.messagesLabel->setText(text.substr(0, text.find_first_of("\r\n")));
            p.messagesLabel->setTooltip(text);
        }

    ftk::Size2I StatusBar::getSizeHint() const
        {
            return _p->layout->getSizeHint();
        }

        void StatusBar::setGeometry(const ftk::Box2I & value)
        {
            IMouseWidget::setGeometry(value);
            _p->layout->setGeometry(value);
        }

        void StatusBar::sizeHintEvent(const ftk::SizeHintEvent& event)
        {
            IMouseWidget::sizeHintEvent(event);
            _p->cornerRadius = event.style->getSizeRole(
                ftk::SizeRole::CornerRadius,
                event.displayScale);
        }

        void StatusBar::drawEvent(
            const ftk::Box2I& drawRect,
            const ftk::DrawEvent& event)
        {
            IMouseWidget::drawEvent(drawRect, event);
            FTK_P();
            // The message and the file information open their tools, so
            // they light up like flat buttons: nothing else in the bar says
            // they can be clicked.
            if (!p.hoverTool.empty())
            {
                event.render->drawMesh(
                    ftk::rect(_getToolBox(p.hoverTool), p.cornerRadius),
                    event.style->getColorRole(_isMousePressed() ?
                        ftk::ColorRole::Pressed :
                        ftk::ColorRole::Hover));
            }
        }

        void StatusBar::mouseLeaveEvent()
        {
            IMouseWidget::mouseLeaveEvent();
            FTK_P();
            if (!p.hoverTool.empty())
            {
                p.hoverTool = std::string();
                setDrawUpdate();
            }
        }

        void StatusBar::mouseMoveEvent(ftk::MouseMoveEvent& event)
        {
            IMouseWidget::mouseMoveEvent(event);
            FTK_P();
            const std::string tool = _getTool(event.pos);
            if (tool != p.hoverTool)
            {
                p.hoverTool = tool;
                setDrawUpdate();
            }
        }

        void StatusBar::mousePressEvent(ftk::MouseClickEvent& event)
        {
            IMouseWidget::mousePressEvent(event);
            event.accept = true;
            setDrawUpdate();
        }

        void StatusBar::mouseReleaseEvent(ftk::MouseClickEvent& event)
        {
            IMouseWidget::mouseReleaseEvent(event);
            FTK_P();
            event.accept = true;
            setDrawUpdate();
            // A cancelled press (a touch gesture took it) opens nothing.
            const std::string tool = event.cancel ? std::string() : _getTool(event.pos);
            if (!tool.empty())
            {
                if (auto app = p.app.lock())
                {
                    auto toolsModel = app->getToolsModel();
                    const bool open = !toolsModel->isToolOpen(tool);
                    toolsModel->setToolOpen(tool, open);
                    if (open)
                    {
                        // See the note in ToolsActions: a tool opened while
                        // the panel is hidden has to bring it back.
                        auto window = app->getSettingsModel()->getWindow();
                        if (!window.tools)
                        {
                            window.tools = true;
                            app->getSettingsModel()->setWindow(window);
                        }
                    }
                }
            }
        }

        void StatusBar::_infoUpdate(
            const ftk::Path& path,
            const tl::IOInfo& info,
            int videoLayer)
        {
            FTK_P();
            const std::string tooltipFormat =
                "{0}\n\n" + ui::tooltip("Window/InformationClick");
            const std::string tooltipDefault = ui::tooltip("Window/Information");

            std::vector<std::string> s;
            s.push_back(ftk::elide(path.getFileName()));
            const std::string decoded = p.decodedSize.isValid() ?
                std::string(ftk::Format(" (decoded at {0}x{1})").
                    arg(p.decodedSize.w).arg(p.decodedSize.h)) :
                std::string();
            if (!info.video.empty())
            {
                s.push_back(std::string(
                    ftk::Format("V: {0}{1}").
                    arg(ftk::getLabel(tl::getVideoInfo(info, videoLayer))).
                    arg(decoded)));
            }
            if (info.audio.isValid())
            {
                s.push_back(std::string(
                    ftk::Format("A: {0}").
                    arg(tl::getLabel(info.audio, true))));
            }
            p.infoLabel->setText(ftk::join(s, ", "));

            s.clear();
            s.push_back(path.get());
            if (!info.video.empty())
            {
                s.push_back(std::string(
                    ftk::Format("Video: {0}{1}").
                    arg(ftk::getLabel(tl::getVideoInfo(info, videoLayer))).
                    arg(decoded)));
            }
            if (info.audio.isValid())
            {
                s.push_back(std::string(
                    ftk::Format("Audio: {0}").
                    arg(tl::getLabel(info.audio))));
            }
            const std::string tooltip = ftk::join(s, "\n");
            p.infoLabel->setTooltip(ftk::Format(tooltipFormat).
                arg(!tooltip.empty() ? tooltip : tooltipDefault));
        }


        std::string StatusBar::_getTool(const ftk::V2I& pos) const
        {
            std::string out;
            for (const char* tool : { "Messages", "Information" })
            {
                const ftk::Box2I box = _getToolBox(tool);
                if (box.isValid() && ftk::contains(box, pos))
                {
                    out = tool;
                    break;
                }
            }
            return out;
        }

        ftk::Box2I StatusBar::_getToolBox(const std::string& tool) const
        {
            // Only the text: the message label stretches across the bar,
            // and an empty stretch of it is not something to click.
            FTK_P();
            ftk::Box2I out;
            const auto& label = "Messages" == tool ? p.messagesLabel : p.infoLabel;
            if (!label->getText().empty())
            {
                const ftk::Box2I& g = label->getGeometry();
                const ftk::Size2I hint = label->getSizeHint();
                const int w = std::min(hint.w, g.w());
                out = ftk::Box2I(
                    ftk::HAlign::Right == label->getHAlign() ? g.max.x + 1 - w : g.min.x,
                    g.min.y,
                    w,
                    g.h());
            }
            return out;
        }
    }
}
