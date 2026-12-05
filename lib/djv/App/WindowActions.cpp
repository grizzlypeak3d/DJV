// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/WindowActions.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>

namespace djv
{
    namespace app
    {
        struct WindowActions::Private
        {
            std::shared_ptr<ftk::Observer<bool> > fullScreenObserver;
            std::shared_ptr<ftk::Observer<bool> > presentModeObserver;
            std::shared_ptr<ftk::Observer<bool> > floatOnTopObserver;
            std::shared_ptr<ftk::Observer<bool> > secondaryObserver;
            std::shared_ptr<ftk::Observer<models::WindowSettings> > settingsObserver;
        };

        void WindowActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            IActions::_init(context, app, "Window");
            FTK_P();

            auto appWeak = std::weak_ptr<App>(app);

            // Register the commands.
            _addCheckCommand(
                "FullScreen",
                ui::tooltip("Window/FullScreen"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        app->getMainWindow()->setFullScreen(value);
                    }
                });

            _addCheckCommand(
                "PresentMode",
                ui::tooltip("Window/PresentMode"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        app->getMainWindow()->setPresentMode(value);
                    }
                });

            _addCheckCommand(
                "FloatOnTop",
                ui::tooltip("Window/FloatOnTop"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        app->getMainWindow()->setFloatOnTop(value);
                    }
                });

            _addCheckCommand(
                "Secondary",
                ui::tooltip("Window/Secondary"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        app->setSecondaryWindow(value);
                    }
                });

            _addCheckCommand(
                "FileToolBar",
                ui::tooltip("Window/FileToolBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.fileToolBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "CompareToolBar",
                ui::tooltip("Window/CompareToolBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.compareToolBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "WindowToolBar",
                ui::tooltip("Window/WindowToolBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.windowToolBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "ViewToolBar",
                ui::tooltip("Window/ViewToolBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.viewToolBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "ToolsToolBar",
                ui::tooltip("Window/ToolsToolBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.toolsToolBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "TabBar",
                ui::tooltip("Window/TabBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.tabBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "Timeline",
                ui::tooltip("Window/Timeline"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.timeline = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "BottomToolBar",
                ui::tooltip("Window/BottomToolBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.bottomToolBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "StatusToolBar",
                ui::tooltip("Window/StatusToolBar"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.statusToolBar = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            _addCheckCommand(
                "Tools",
                ui::tooltip("Window/Tools"),
                [appWeak](const nlohmann::json& args)
                {
                    const bool value = args.at("value").get<bool>();
                    if (auto app = appWeak.lock())
                    {
                        auto options = app->getSettingsModel()->getWindow();
                        options.tools = value;
                        app->getSettingsModel()->setWindow(options);
                    }
                });

            // Create the actions.
            _actions["FullScreen"] = ftk::Action::create(
                "Full Screen",
                "WindowFullScreen",
                _checkCommand("FullScreen"));
            _actions["PresentMode"] = ftk::Action::create(
                "Presentation",
                _checkCommand("PresentMode"));
            _actions["FloatOnTop"] = ftk::Action::create(
                "Float On Top",
                _checkCommand("FloatOnTop"));
            _actions["Secondary"] = ftk::Action::create(
                "Secondary",
                "WindowSecondary",
                _checkCommand("Secondary"));
            _actions["FileToolBar"] = ftk::Action::create(
                "File Tool Bar",
                _checkCommand("FileToolBar"));
            _actions["CompareToolBar"] = ftk::Action::create(
                "Compare Tool Bar",
                _checkCommand("CompareToolBar"));
            _actions["WindowToolBar"] = ftk::Action::create(
                "Window Tool Bar",
                _checkCommand("WindowToolBar"));
            _actions["ViewToolBar"] = ftk::Action::create(
                "View Tool Bar",
                _checkCommand("ViewToolBar"));
            _actions["ToolsToolBar"] = ftk::Action::create(
                "Tools Tool Bar",
                _checkCommand("ToolsToolBar"));
            _actions["TabBar"] = ftk::Action::create(
                "Tab Bar",
                _checkCommand("TabBar"));
            _actions["Timeline"] = ftk::Action::create(
                "Timeline",
                _checkCommand("Timeline"));
            _actions["BottomToolBar"] = ftk::Action::create(
                "Bottom Tool Bar",
                _checkCommand("BottomToolBar"));
            _actions["Tools"] = ftk::Action::create(
                "Tools",
                _checkCommand("Tools"));
            _actions["StatusToolBar"] = ftk::Action::create(
                "Status Tool Bar",
                _checkCommand("StatusToolBar"));

            // Register the shortcuts.
            _addShortcut("FullScreen");
            _addShortcut("PresentMode", "Presentation Mode");
            _addShortcut("FloatOnTop");
            _addShortcut("Secondary");
            _addShortcut("FileToolBar");
            _addShortcut("CompareToolBar");
            _addShortcut("WindowToolBar");
            _addShortcut("ViewToolBar");
            _addShortcut("ToolsToolBar");
            _addShortcut("TabBar");
            _addShortcut("Timeline");
            _addShortcut("BottomToolBar");
            _addShortcut("StatusToolBar");
            _addShortcut("Tools", "Tools Panel");

            _shortcutsUpdate(app->getSettingsModel()->getShortcuts());

            p.fullScreenObserver = ftk::Observer<bool>::create(
                mainWindow->observeFullScreen(),
                [this](bool value)
                {
                    _actions["FullScreen"]->setChecked(value);
                });

            p.presentModeObserver = ftk::Observer<bool>::create(
                mainWindow->observePresentMode(),
                [this](bool value)
                {
                    _actions["PresentMode"]->setChecked(value);
                });

            p.floatOnTopObserver = ftk::Observer<bool>::create(
                mainWindow->observeFloatOnTop(),
                [this](bool value)
                {
                    _actions["FloatOnTop"]->setChecked(value);
                });

            p.secondaryObserver = ftk::Observer<bool>::create(
                app->observeSecondaryWindow(),
                [this](bool value)
                {
                    _actions["Secondary"]->setChecked(value);
                });

            p.settingsObserver = ftk::Observer<models::WindowSettings>::create(
                app->getSettingsModel()->observeWindow(),
                [this](const models::WindowSettings& value)
                {
                    _actions["FileToolBar"]->setChecked(value.fileToolBar);
                    _actions["CompareToolBar"]->setChecked(value.compareToolBar);
                    _actions["WindowToolBar"]->setChecked(value.windowToolBar);
                    _actions["ViewToolBar"]->setChecked(value.viewToolBar);
                    _actions["ToolsToolBar"]->setChecked(value.toolsToolBar);
                    _actions["TabBar"]->setChecked(value.tabBar);
                    _actions["Timeline"]->setChecked(value.timeline);
                    _actions["BottomToolBar"]->setChecked(value.bottomToolBar);
                    _actions["StatusToolBar"]->setChecked(value.statusToolBar);
                    _actions["Tools"]->setChecked(value.tools);
                });
        }

        WindowActions::WindowActions() :
            _p(new Private)
        {}

        WindowActions::~WindowActions()
        {}

        std::shared_ptr<WindowActions> WindowActions::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            auto out = std::shared_ptr<WindowActions>(new WindowActions);
            out->_init(context, app, mainWindow);
            return out;
        }
    }
}
