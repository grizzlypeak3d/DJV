// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/BottomToolBar.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/AudioActions.h>
#include <djv/App/ExportIndicator.h>
#include <djv/App/FrameActions.h>
#include <djv/App/PlaybackActions.h>
#include <djv/App/ReviewActions.h>
#include <djv/UI/AudioPopup.h>
#include <djv/UI/SpeedPopup.h>
#include <djv/UI/StatusIndicator.h>
#include <djv/Models/AudioModel.h>
#include <djv/Models/TimeUnitsModel.h>

#include <tlRender/UI/ItemOptions.h>
#include <tlRender/UI/PlaybackLoopWidget.h>
#include <tlRender/UI/TimeEdit.h>
#include <tlRender/UI/TimeLabel.h>
#include <tlRender/UI/TimeUnitsWidget.h>
#include <tlRender/Timeline/Player.h>

#include <ftk/UI/Divider.h>
#include <ftk/UI/DoubleModel.h>
#include <ftk/UI/Label.h>
#include <ftk/UI/RowLayout.h>
#include <ftk/UI/ScreenshotTag.h>
#include <ftk/UI/ShuttleWidget.h>
#include <ftk/UI/Spacer.h>
#include <ftk/UI/ToolBar.h>
#include <ftk/UI/ToolButton.h>
#include <ftk/Core/Format.h>

#include <algorithm>
#include <cmath>

namespace djv
{
    namespace app
    {
        struct BottomToolBar::Private
        {
            std::weak_ptr<App> app;
            std::shared_ptr<tl::Player> player;
            std::shared_ptr<ftk::DoubleModel> speedModel;
            // Where the frame shuttle started, unset until it is grabbed.
            std::optional<OTIO_NS::RationalTime> startTime;

            std::map<std::string, std::shared_ptr<ftk::ToolButton> > buttons;
            std::shared_ptr<tl::ui::PlaybackLoopWidget> loopWidget;
            std::shared_ptr<ftk::ShuttleWidget> playbackShuttle;
            std::shared_ptr<ftk::ShuttleWidget> frameShuttle;
            std::shared_ptr<tl::ui::TimeEdit> currentTimeEdit;
            std::shared_ptr<ftk::Spacer> durationSpacer;
            std::shared_ptr<tl::ui::TimeLabel> durationLabel;
            std::shared_ptr<tl::ui::TimeUnitsWidget> timeUnitsWidget;
            std::shared_ptr<ftk::ToolButton> speedButton;
            std::shared_ptr<ui::SpeedPopup> speedPopup;
            std::shared_ptr<ftk::ToolButton> audioButton;
            std::shared_ptr<ui::AudioPopup> audioPopup;
            std::shared_ptr<ExportIndicator> exportIndicator;
            std::shared_ptr<ui::StatusIndicator> indicator;
            std::shared_ptr<ftk::ToolBar> reviewToolBar;
            std::shared_ptr<ftk::ToolBar> indicatorToolBar;
            std::shared_ptr<ftk::HorizontalLayout> groupsLayout;
            std::shared_ptr<ftk::HorizontalLayout> layout;
            // Compact, in steps, where the width has no room for the
            // whole bar: the shuttles and the indicator go first, then the
            // time units, a preference set once, then the duration, which
            // the ruler shows too, and last the speed, a control reached
            // for in review; the transport, the frame buttons, the current
            // time and the audio stay. The width the whole bar wants and
            // what each step saves are remembered from when it was whole,
            // so that going compact changes nothing it is measured by.
            int compact = 0;
            int fullWidth = 0;
            int stepWidths[4] = { 0, 0, 0, 0 };

            // Whether media time means anything across the whole timeline,
            // which it only does when the timeline plays one media through.
            bool mediaTime = false;

            std::shared_ptr<ftk::ListObserver<int> > reviewMarkersObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
            std::shared_ptr<ftk::Observer<double> > speedObserver;
            std::shared_ptr<ftk::Observer<double> > actualSpeedObserver;
            std::shared_ptr<ftk::Observer<double> > speedObserver2;
            std::shared_ptr<ftk::Observer<tl::Loop> > loopObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::RationalTime> > currentTimeObserver;
            std::shared_ptr<ftk::Observer<OTIO_NS::TimeRange> > inOutRangeObserver;
            std::shared_ptr<ftk::Observer<bool> > timeUnitsObserver;
            std::shared_ptr<ftk::Observer<float> > volumeObserver;
            std::shared_ptr<ftk::Observer<bool> > muteObserver;
        };

        void BottomToolBar::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<PlaybackActions>& playbackActions,
            const std::shared_ptr<FrameActions>& frameActions,
            const std::shared_ptr<ReviewActions>& reviewActions,
            const std::shared_ptr<AudioActions>& audioActions,
            const std::shared_ptr<IWidget>& parent)
        {
            IWidget::_init(
                context,
                "djv::app::BottomToolBar",
                parent);
            FTK_P();

            p.app = app;

            p.speedModel = ftk::DoubleModel::create();
            p.speedModel->setRange(ftk::RangeD(0.0, 1000000.0));
            p.speedModel->setStep(1.F);
            p.speedModel->setLargeStep(10.F);

            auto actions = playbackActions->getActions();
            p.buttons["Stop"] = ftk::ToolButton::create(context, actions["Stop"]);
            p.buttons["Forward"] = ftk::ToolButton::create(context, actions["Forward"]);
            p.buttons["Reverse"] = ftk::ToolButton::create(context, actions["Reverse"]);

            p.loopWidget = tl::ui::PlaybackLoopWidget::create(context);
            ftk::setScreenshotTag(p.loopWidget, "Playback.Loop");

            p.playbackShuttle = ftk::ShuttleWidget::create(context);
            p.playbackShuttle->setTooltip(ui::tooltip("Window/PlaybackShuttle"));
            ftk::setScreenshotTag(p.playbackShuttle, "Playback.PlaybackShuttle");

            actions = frameActions->getActions();
            p.buttons["Start"] = ftk::ToolButton::create(context, actions["Start"]);
            p.buttons["End"] = ftk::ToolButton::create(context, actions["End"]);
            p.buttons["Prev"] = ftk::ToolButton::create(context, actions["Prev"]);
            p.buttons["Prev"]->setRepeatClick(true);
            p.buttons["Next"] = ftk::ToolButton::create(context, actions["Next"]);
            p.buttons["Next"]->setRepeatClick(true);

            actions = reviewActions->getActions();
            p.buttons["PrevReview"] = ftk::ToolButton::create(context, actions["PrevFrame"]);
            p.buttons["NextReview"] = ftk::ToolButton::create(context, actions["NextFrame"]);

            p.frameShuttle = ftk::ShuttleWidget::create(context);
            p.frameShuttle->setTooltip(ui::tooltip("Window/FrameShuttle"));
            ftk::setScreenshotTag(p.frameShuttle, "Playback.FrameShuttle");

            auto timeUnitsModel = app->getTimeUnitsModel();
            p.currentTimeEdit = tl::ui::TimeEdit::create(context, timeUnitsModel);
            p.currentTimeEdit->setTooltip(ui::tooltip("Window/CurrentTime"));
            ftk::setScreenshotTag(p.currentTimeEdit, "Playback.CurrentFrame");

            p.durationLabel = tl::ui::TimeLabel::create(context, timeUnitsModel);
            p.durationLabel->setMarginRole(ftk::SizeRole::MarginSmall);
            ftk::setScreenshotTag(p.durationLabel, "Playback.Duration");

            p.timeUnitsWidget = tl::ui::TimeUnitsWidget::create(context, timeUnitsModel);
            p.timeUnitsWidget->setTooltip(ui::tooltip("Window/TimeUnits"));
            ftk::setScreenshotTag(p.timeUnitsWidget, "Playback.TimeUnits");

            p.speedButton = ftk::ToolButton::create(context);
            p.speedButton->setPopupIcon(true);
            p.speedButton->setTooltip(ui::tooltip("Window/Speed"));
            ftk::setScreenshotTag(p.speedButton, "Playback.Speed");

            // The volume is the button's text rather than a label beside it:
            // one control, and all of it opens the audio controls. Monospace,
            // so that the button keeps its width as the volume changes.
            p.audioButton = ftk::ToolButton::create(context);
            p.audioButton->setIcon("Volume");
            p.audioButton->setFont(ftk::FontType::Mono);
            p.audioButton->setPopupIcon(true);
            p.audioButton->setTooltip(ui::tooltip("Window/AudioButton"));

            p.exportIndicator = ExportIndicator::create(context, app);
            ftk::setScreenshotTag(p.exportIndicator, "Status.Export");
            p.indicator = app->createIndicator();

            p.layout = ftk::HorizontalLayout::create(context);

            _setWidget(p.layout);
            p.layout->setMargins(ftk::RowMargins(ftk::SizeRole::MarginSmall, ftk::SizeRole::MarginInside));
            p.layout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            // Grouped like the top tool bar, with dividers.
            auto hLayout = ftk::HorizontalLayout::create(context, p.layout);
            hLayout->setSpacingRole(ftk::SizeRole::SpacingSmall);
            p.groupsLayout = hLayout;
            ftk::setScreenshotTag(hLayout, "Playback.Controls");
            auto transport = ftk::ToolBar::create(context, ftk::Orientation::Horizontal, hLayout);
            transport->setSpacingRole(ftk::SizeRole::None);
            ftk::setScreenshotTag(transport, "Playback.PlaybackControls");
            transport->addWidget(p.buttons["Reverse"]);
            transport->addWidget(p.buttons["Stop"]);
            transport->addWidget(p.buttons["Forward"]);
            transport->addWidget(p.loopWidget);
            transport->addWidget(p.playbackShuttle);
            ftk::Divider::create(context, ftk::Orientation::Horizontal, hLayout);
            auto frames = ftk::ToolBar::create(context, ftk::Orientation::Horizontal, hLayout);
            frames->setSpacingRole(ftk::SizeRole::None);
            ftk::setScreenshotTag(frames, "Playback.FrameControls");
            frames->addWidget(p.buttons["Start"]);
            frames->addWidget(p.buttons["Prev"]);
            frames->addWidget(p.buttons["Next"]);
            frames->addWidget(p.buttons["End"]);
            frames->addWidget(p.frameShuttle);
            // The review jumps sit with the frame navigation: they are the same
            // gesture, on the frames that carry a note or a drawing -- and the
            // group is only there when such a frame exists.
            ftk::Divider::create(context, ftk::Orientation::Horizontal, hLayout);
            p.reviewToolBar = ftk::ToolBar::create(context, ftk::Orientation::Horizontal, hLayout);
            p.reviewToolBar->setSpacingRole(ftk::SizeRole::None);
            ftk::setScreenshotTag(p.reviewToolBar, "Playback.ReviewControls");
            p.reviewToolBar->addWidget(p.buttons["PrevReview"]);
            p.reviewToolBar->addWidget(p.buttons["NextReview"]);
            ftk::Divider::create(context, ftk::Orientation::Horizontal, hLayout);
            auto time = ftk::ToolBar::create(context, ftk::Orientation::Horizontal, hLayout);
            time->setSpacingRole(ftk::SizeRole::None);
            ftk::setScreenshotTag(time, "Playback.TimeControls");
            time->addWidget(p.currentTimeEdit);
            // Set off from the current time's buttons, which the duration is
            // not a part of.
            p.durationSpacer = ftk::Spacer::create(context, ftk::Orientation::Horizontal);
            p.durationSpacer->setSpacingRole(ftk::SizeRole::SpacingSmall);
            time->addWidget(p.durationSpacer);
            time->addWidget(p.durationLabel);
            time->addWidget(p.timeUnitsWidget);
            time->addWidget(p.speedButton);
            auto spacer = ftk::Spacer::create(context, ftk::Orientation::Horizontal, p.layout);
            spacer->setHStretch(ftk::Stretch::Expanding);
            auto audio = ftk::ToolBar::create(context, ftk::Orientation::Horizontal, p.layout);
            audio->setSpacingRole(ftk::SizeRole::None);
            audio->addWidget(p.audioButton);
            ftk::Divider::create(context, ftk::Orientation::Horizontal, p.layout);
            p.indicatorToolBar = ftk::ToolBar::create(context, ftk::Orientation::Horizontal, p.layout);
            p.indicatorToolBar->setSpacingRole(ftk::SizeRole::None);
            p.indicatorToolBar->addWidget(p.exportIndicator);
            p.indicatorToolBar->addWidget(p.indicator);

            p.loopWidget->setCallback(
                [this](tl::Loop value)
                {
                    FTK_P();
                    if (p.player)
                    {
                        p.player->setLoop(value);
                    }
                });

            p.playbackShuttle->setActiveCallback(
                [this](bool value)
                {
                    FTK_P();
                    if (p.player)
                    {
                        if (value)
                        {
                            if (p.player->isStopped())
                            {
                                p.player->forward();
                            }
                        }
                        else
                        {
                            p.player->setSpeedMult(1.0);
                        }
                    }
                });
            p.playbackShuttle->setCallback(
                [this](int value)
                {
                    FTK_P();
                    if (p.player)
                    {
                        // Not to zero or below: dragged that far, the audio
                        // played at full speed, and the playback with it.
                        p.player->setSpeedMult(std::max(0.1, 1.0 + value / 10.0));
                    }
                });

            p.frameShuttle->setActiveCallback(
                [this](bool)
                {
                    FTK_P();
                    if (p.player)
                    {
                        p.player->stop();
                        p.startTime = p.player->getCurrentTime();
                    }
                });
            p.frameShuttle->setCallback(
                [this](int value)
                {
                    FTK_P();
                    if (p.player && p.startTime.has_value())
                    {
                        p.player->seek(OTIO_NS::RationalTime(
                            p.startTime->value() + value,
                            p.startTime->rate()));
                    }
                });

            p.currentTimeEdit->setCallback(
                [this](const OTIO_NS::RationalTime& value)
                {
                    FTK_P();
                    if (p.player)
                    {
                        p.player->stop();
                        p.player->seek(value);
                        p.currentTimeEdit->setValue(p.player->getCurrentTime());
                    }
                });

            p.speedButton->setPressedCallback(
                [this]
                {
                    _showSpeedPopup();
                });

            p.audioButton->setPressedCallback(
                [this]
                {
                    _showAudioPopup();
                });

            p.reviewMarkersObserver = ftk::ListObserver<int>::create(
                app->observeReviewMarkers(),
                [this](const std::vector<int>& value)
                {
                    FTK_P();
                    p.reviewToolBar->setVisible(!value.empty());
                    ftk::updateDividers(p.groupsLayout);
                });

            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    _playerUpdate(value);
                });

            // The duration's tooltip has a time in it.
            p.timeUnitsObserver = ftk::Observer<bool>::create(
                timeUnitsModel->observeTimeUnitsChanged(),
                [this](bool)
                {
                    _durationUpdate();
                });

            p.speedObserver2 = ftk::Observer<double>::create(
                p.speedModel->observeValue(),
                [this](double value)
                {
                    FTK_P();
                    if (p.player)
                    {
                        p.player->setSpeed(value);
                    }
                });

            p.volumeObserver = ftk::Observer<float>::create(
                app->getAudioModel()->observeVolume(),
                [this](float value)
                {
                    FTK_P();
                    p.audioButton->setText(ftk::Format("{0}%").
                        arg(static_cast<int>(std::round(value * 100.F)), 3));
                });

            p.muteObserver = ftk::Observer<bool>::create(
                app->getAudioModel()->observeMute(),
                [this](bool value)
                {
                    FTK_P();
                    p.audioButton->setIcon(value ? "Mute" : "Volume");
                });
        }

        BottomToolBar::BottomToolBar() :
            _p(new Private)
        {}

        BottomToolBar::~BottomToolBar()
        {}

        std::shared_ptr<BottomToolBar> BottomToolBar::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<PlaybackActions>& playbackActions,
            const std::shared_ptr<FrameActions>& frameActions,
            const std::shared_ptr<ReviewActions>& reviewActions,
            const std::shared_ptr<AudioActions>& audioActions,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<BottomToolBar>(new BottomToolBar);
            out->_init(context, app, playbackActions, frameActions, reviewActions, audioActions, parent);
            return out;
        }

        void BottomToolBar::setGeometry(const ftk::Box2I& value)
        {
            FTK_P();
            int compact = 0;
            if (p.fullWidth > 0)
            {
                int need = p.fullWidth;
                while (compact < 4 && value.w() < need)
                {
                    need -= p.stepWidths[compact];
                    ++compact;
                }
            }
            if (compact != p.compact)
            {
                p.compact = compact;
                p.playbackShuttle->setVisible(compact < 1);
                p.frameShuttle->setVisible(compact < 1);
                p.indicatorToolBar->setVisible(compact < 1);
                p.timeUnitsWidget->setVisible(compact < 2);
                p.durationSpacer->setVisible(compact < 3);
                p.durationLabel->setVisible(compact < 3);
                p.speedButton->setVisible(compact < 4);
                ftk::updateDividers(p.layout);
            }
            IContainer::setGeometry(value);
        }

        void BottomToolBar::sizeHintEvent(const ftk::SizeHintEvent& event)
        {
            FTK_P();
            IContainer::sizeHintEvent(event);
            if (0 == p.compact)
            {
                p.fullWidth = p.layout->getSizeHint().w;
                p.stepWidths[0] =
                    p.playbackShuttle->getSizeHint().w +
                    p.frameShuttle->getSizeHint().w +
                    p.indicatorToolBar->getSizeHint().w;
                p.stepWidths[1] = p.timeUnitsWidget->getSizeHint().w;
                p.stepWidths[2] =
                    p.durationSpacer->getSizeHint().w +
                    p.durationLabel->getSizeHint().w;
                p.stepWidths[3] = p.speedButton->getSizeHint().w;
            }
        }

        void BottomToolBar::setExportFinishedCallback(const std::function<void(const std::string&)>& value)
        {
            _p->exportIndicator->setFinishedCallback(value);
        }

        void BottomToolBar::focusCurrentFrame()
        {
            if (_p->currentTimeEdit->isEnabled())
            {
                _p->currentTimeEdit->takeKeyFocus();
                _p->currentTimeEdit->selectAll();
            }
        }

        OTIO_NS::RationalTime BottomToolBar::_mediaDuration(
            const OTIO_NS::TimeRange& value) const
        {
            FTK_P();
            OTIO_NS::RationalTime out = value.duration();
            if (p.player && p.mediaTime && value.duration().value() > 0)
            {
                // Counted in the media's frames rather than the player's, so
                // that a sequence with frames left out still reads as the
                // range it covers. Both ends are mapped because the in/out
                // range may be a part of it.
                const auto& timeline = p.player->getTimeline();
                const auto first = timeline->getMediaTime(value.start_time());
                const auto last =
                    timeline->getMediaTime(value.end_time_inclusive());
                if (first && last)
                {
                    out = OTIO_NS::RationalTime(
                        last->value() - first->value() + 1.0,
                        last->rate());
                }
            }
            return out;
        }

        void BottomToolBar::_durationUpdate()
        {
            FTK_P();
            std::optional<OTIO_NS::RationalTime> duration;
            std::optional<ftk::Color4F> color;
            std::string tooltip = ui::tooltip("Window/Duration");
            if (p.player)
            {
                const OTIO_NS::TimeRange& range = p.player->getInOutRange();
                const OTIO_NS::TimeRange& timeRange = p.player->getTimeRange();
                duration = _mediaDuration(range);
                if (!tl::compareExact(range, timeRange))
                {
                    // A tint of the color the timeline marks the range
                    // with, light enough for the text to keep its own.
                    color = tl::ui::getInOutColor();
                    color->a = .4F;
                    const auto& timeUnitsModel =
                        p.durationLabel->getTimeUnitsModel();
                    tooltip = ftk::Format(ui::tooltip("Window/InOutDuration")).
                        arg(tl::timeToText(
                            _mediaDuration(timeRange),
                            timeUnitsModel->getTimeUnits(),
                            timeUnitsModel->isDropFrame()));
                }
            }
            p.durationLabel->setValue(duration);
            p.durationLabel->setBackgroundColor(color);
            p.durationLabel->setTooltip(tooltip);
        }

        void BottomToolBar::_playerUpdate(const std::shared_ptr<tl::Player>& value)
        {
            FTK_P();

            p.player = value;
            p.mediaTime = p.player ?
                p.player->getTimeline()->isMediaTimeContinuous() :
                false;

            if (p.player)
            {
                // The counter names the frame in the media's own time, which
                // is not the player's when frames have been left out.
                //
                // Only where that is one number for the whole timeline. On a
                // cut list it is a position inside whichever clip is playing:
                // it restarts at every cut, and a clip whose media runs at a
                // different rate than the timeline repeats it from one frame
                // to the next. The counter is a place on the timeline as well
                // as a readout, so it counts the timeline there.
                tl::ui::TimeMap timeMap;
                if (p.mediaTime)
                {
                    timeMap.toMedia =
                        [this](const OTIO_NS::RationalTime& value)
                        {
                            FTK_P();
                            if (p.player)
                            {
                                if (const auto time =
                                    p.player->getTimeline()->getMediaTime(value))
                                {
                                    return *time;
                                }
                            }
                            return value;
                        };
                    timeMap.fromMedia =
                        [this](const OTIO_NS::RationalTime& value)
                        {
                            FTK_P();
                            if (p.player)
                            {
                                // Read against where playback is, which is the
                                // clip the person typing is looking at.
                                if (const auto time =
                                    p.player->getTimeline()->getTimelineTime(
                                        p.player->getCurrentTime(), value))
                                {
                                    return *time;
                                }
                            }
                            return value;
                        };
                }
                p.currentTimeEdit->setTimeMap(timeMap);
                // Wide enough for the last frame from the start, rather
                // than growing as playback crosses a digit (#959).
                p.currentTimeEdit->setRange(p.player->getTimeRange());

                p.speedObserver = ftk::Observer<double>::create(
                    p.player->observeSpeed(),
                    [this](double value)
                    {
                        _p->speedModel->setValue(value);
                    });

                p.actualSpeedObserver = ftk::Observer<double>::create(
                    p.player->observeActualSpeed(),
                    [this](double value)
                    {
                        FTK_P();
                        p.speedButton->setText(
                            !p.player->getIOInfo().video.empty() ?
                            ftk::Format("{0}").arg(value, 2).str() :
                            std::string());
                    });

                p.loopObserver = ftk::Observer<tl::Loop>::create(
                    p.player->observeLoop(),
                    [this](tl::Loop value)
                    {
                        _p->loopWidget->setLoop(value);
                    });

                p.currentTimeObserver = ftk::Observer<OTIO_NS::RationalTime>::create(
                    p.player->observeCurrentTime(),
                    [this](const OTIO_NS::RationalTime& value)
                    {
                        _p->currentTimeEdit->setValue(value);
                    });

                p.inOutRangeObserver = ftk::Observer<OTIO_NS::TimeRange>::create(
                    p.player->observeInOutRange(),
                    [this](const OTIO_NS::TimeRange&)
                    {
                        _durationUpdate();
                    });
            }
            else
            {
                p.loopWidget->setLoop(tl::Loop::Loop);
                p.currentTimeEdit->setValue(std::nullopt);
                p.currentTimeEdit->setRange(std::nullopt);
                _durationUpdate();
                p.speedModel->setValue(0.0);
                p.speedButton->setText(ftk::Format("{0}").arg(0.0, 2));

                p.speedObserver.reset();
                p.actualSpeedObserver.reset();
                p.loopObserver.reset();
                p.currentTimeObserver.reset();
                p.inOutRangeObserver.reset();
            }

            // A file with no video is timed in audio samples, so what would
            // be shown as a speed is the sample rate and there are no frames
            // to shuttle through. The jumps by seconds are what move around
            // one of those.
            const bool video =
                p.player && !p.player->getIOInfo().video.empty();
            p.loopWidget->setEnabled(p.player.get());
            p.playbackShuttle->setEnabled(p.player.get());
            p.frameShuttle->setEnabled(video);
            p.currentTimeEdit->setEnabled(p.player.get());
            p.durationLabel->setEnabled(p.player.get());
            p.speedButton->setEnabled(video);
        }

        void BottomToolBar::_showSpeedPopup()
        {
            FTK_P();
            if (!p.speedPopup)
            {
                const double defaultSpeed =
                    p.player ?
                    p.player->getDefaultSpeed() :
                    0.0;
                p.speedPopup = ui::SpeedPopup::create(getContext(), p.speedModel, defaultSpeed);
                p.speedPopup->open(getWindow(), p.speedButton->getGeometry());
                std::weak_ptr<BottomToolBar> weak(std::dynamic_pointer_cast<BottomToolBar>(shared_from_this()));
                p.speedPopup->setCallback(
                    [weak](double value)
                    {
                        if (auto widget = weak.lock())
                        {
                            if (widget->_p->player)
                            {
                                widget->_p->player->setSpeed(value);
                            }
                            widget->_p->speedPopup->close();
                        }
                    });
                p.speedPopup->setCloseCallback(
                    [weak]
                    {
                        if (auto widget = weak.lock())
                        {
                            widget->_p->speedPopup.reset();
                        }
                    });
            }
            else
            {
                p.speedPopup->close();
                p.speedPopup.reset();
            }
        }

        void BottomToolBar::_showAudioPopup()
        {
            FTK_P();
            if (!p.audioPopup)
            {
                p.audioPopup = ui::AudioPopup::create(getContext(), p.app.lock()->getAudioModel());
                p.audioPopup->open(getWindow(), p.audioButton->getGeometry());
                std::weak_ptr<BottomToolBar> weak(std::dynamic_pointer_cast<BottomToolBar>(shared_from_this()));
                p.audioPopup->setCloseCallback(
                    [weak]
                    {
                        if (auto widget = weak.lock())
                        {
                            widget->_p->audioPopup.reset();
                        }
                    });
            }
            else
            {
                p.audioPopup->close();
                p.audioPopup.reset();
            }
        }
    }
}
