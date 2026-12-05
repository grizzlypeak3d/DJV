// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/FrameActions.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>

namespace djv
{
    namespace app
    {
        struct FrameActions::Private
        {

            std::shared_ptr<ftk::Observer<std::shared_ptr<tl::Player> > > playerObserver;
        };

        void FrameActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            IActions::_init(context, app, "Frame");
            FTK_P();

            // Register the commands.
            auto appWeak = std::weak_ptr<App>(app);
            _addCommand(
                "Start",
                ui::tooltip("Frame/Start"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->gotoStart();
                        }
                    }
                });

            _addCommand(
                "End",
                ui::tooltip("Frame/End"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->gotoEnd();
                        }
                    }
                });

            _addCommand(
                "Prev",
                ui::tooltip("Frame/Prev"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->framePrev();
                        }
                    }
                });

            _addCommand(
                "PrevX10",
                ui::tooltip("Frame/PrevX10"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->timeAction(tl::TimeAction::FramePrevX10);
                        }
                    }
                });

            _addCommand(
                "PrevX100",
                ui::tooltip("Frame/PrevX100"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->timeAction(tl::TimeAction::FramePrevX100);
                        }
                    }
                });

            _addCommand(
                "Next",
                ui::tooltip("Frame/Next"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->frameNext();
                        }
                    }
                });

            _addCommand(
                "NextX10",
                ui::tooltip("Frame/NextX10"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->timeAction(tl::TimeAction::FrameNextX10);
                        }
                    }
                });

            _addCommand(
                "NextX100",
                ui::tooltip("Frame/NextX100"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (auto player = app->observePlayer()->get())
                        {
                            player->timeAction(tl::TimeAction::FrameNextX100);
                        }
                    }
                });

            auto mainWindowWeak = std::weak_ptr<MainWindow>(mainWindow);
            _addCommand(
                "FocusCurrent",
                ui::tooltip("Frame/FocusCurrent"),
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->focusCurrentFrame();
                    }
                });

            // Create the actions.
            _actions["Start"] = ftk::Action::create(
                "Go To Start",
                "FrameStart",
                _command("Start"));
            _actions["End"] = ftk::Action::create(
                "Go To End",
                "FrameEnd",
                _command("End"));
            _actions["Prev"] = ftk::Action::create(
                "Previous Frame",
                "FramePrev",
                _command("Prev"));
            _actions["PrevX10"] = ftk::Action::create(
                "Previous Frame X10",
                _command("PrevX10"));
            _actions["PrevX100"] = ftk::Action::create(
                "Previous Frame X100",
                _command("PrevX100"));
            _actions["Next"] = ftk::Action::create(
                "Next Frame",
                "FrameNext",
                _command("Next"));
            _actions["NextX10"] = ftk::Action::create(
                "Next Frame X10",
                _command("NextX10"));
            _actions["NextX100"] = ftk::Action::create(
                "Next Frame X100",
                _command("NextX100"));
            _actions["FocusCurrent"] = ftk::Action::create(
                "Focus Current Frame",
                _command("FocusCurrent"));

            // Register the shortcuts.
            _addShortcut("Start", "Start");
            _addShortcut("End", "End");
            _addShortcut("Prev", "Previous");
            _addShortcut("PrevX10", "Previous X10");
            _addShortcut("PrevX100", "Previous X100");
            _addShortcut("Next", "Next");
            _addShortcut("NextX10", "Next X10");
            _addShortcut("NextX100", "Next X100");
            _addShortcut("FocusCurrent", "Focus Current");

            _shortcutsUpdate(app->getSettingsModel()->getShortcuts());

            p.playerObserver = ftk::Observer<std::shared_ptr<tl::Player> >::create(
                app->observePlayer(),
                [this](const std::shared_ptr<tl::Player>& value)
                {
                    // A file with no video is timed in audio samples, so a
                    // frame is one sample and stepping by frames goes
                    // nowhere anyone can hear. Jumping by seconds is what
                    // serves those; the ends of the file still do.
                    const bool player = value.get();
                    const bool frames =
                        player && !value->getIOInfo().video.empty();
                    _actions["Start"]->setEnabled(player);
                    _actions["End"]->setEnabled(player);
                    _actions["Prev"]->setEnabled(frames);
                    _actions["PrevX10"]->setEnabled(frames);
                    _actions["PrevX100"]->setEnabled(frames);
                    _actions["Next"]->setEnabled(frames);
                    _actions["NextX10"]->setEnabled(frames);
                    _actions["NextX100"]->setEnabled(frames);
                    _actions["FocusCurrent"]->setEnabled(player);
                });
        }

        FrameActions::FrameActions() :
            _p(new Private)
        {}

        FrameActions::~FrameActions()
        {}

        std::shared_ptr<FrameActions> FrameActions::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            auto out = std::shared_ptr<FrameActions>(new FrameActions);
            out->_init(context, app, mainWindow);
            return out;
        }
    }
}
