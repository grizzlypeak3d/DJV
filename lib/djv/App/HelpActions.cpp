// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/HelpActions.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>

#include <djv/Models/AppInfoModel.h>

#include <ftk/Core/OS.h>

namespace djv
{
    namespace app
    {
        struct HelpActions::Private
        {
        };

        void HelpActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            IActions::_init(context, app, "Help");
            FTK_P();

            std::weak_ptr<MainWindow> mainWindowWeak(mainWindow);

            // Installed beside the application rather than on the web, so
            // that what it describes is the version that is running.
            const std::string docsURL = app->getAppInfoModel()->getDocsURL();

            // Register the commands.
            _addCommand(
                "Documentation",
                "Open the documentation in a web browser.",
                [docsURL](const nlohmann::json&)
                {
                    if (docsURL.empty())
                        return;
                    try
                    {
                        ftk::openURL(docsURL);
                    }
                    catch (const std::exception&)
                    {}
                });

            // Tagged so the site's analytics can tell visits from the Help
            // menu apart: a browser opened by an application sends no
            // referrer, and they would otherwise count as direct.
            std::string studioURL = app->getAppInfoModel()->getStudioURL();
            if (!studioURL.empty())
            {
                studioURL += "?utm_source=djv-app&utm_medium=help-menu&utm_campaign=djv-studio";
                _addCommand(
                    "Studio",
                    "Open the DJV Studio web site in a web browser.",
                    [studioURL](const nlohmann::json&)
                    {
                        try
                        {
                            ftk::openURL(studioURL);
                        }
                        catch (const std::exception&)
                        {}
                    });
            }

            _addCommand(
                "About",
                "Show the about dialog.",
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->showAboutDialog();
                    }
                });

            _addCommand(
                "SysInfo",
                "Show the system information dialog.",
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->showSysInfoDialog();
                    }
                });

            _addCommand(
                "Tour",
                "Show the tour of the window: each part of it, what it does, and how it is worked.",
                [mainWindowWeak](const nlohmann::json&)
                {
                    if (auto mainWindow = mainWindowWeak.lock())
                    {
                        mainWindow->showTour();
                    }
                });

            // Create the actions.
            _actions["Tour"] = ftk::Action::create(
                "Tour",
                _command("Tour"));
            _actions["Documentation"] = ftk::Action::create(
                "Documentation",
                _command("Documentation"));
            if (docsURL.empty())
            {
                // A build that was not installed has none. Saying so is
                // better than a menu item that does nothing when it is
                // clicked.
                // After the description, under "Not available:", which
                // the actions reference leaves out: the reference describes
                // the item, not the build it was made from.
                _actions["Documentation"]->setEnabled(false);
                _tooltips["Documentation"] =
                    "Open the documentation in a web browser.\n"
                    "\n"
                    "Not available: the documentation is only included with\n"
                    "installed builds.";
            }
            if (!studioURL.empty())
            {
                // Named rather than described -- "the commercial version" is
                // not a thing anyone can look up afterwards -- and with a
                // verb, so the item reads as somewhere to go rather than as
                // a heading. The tooltip says what it is.
                _actions["Studio"] = ftk::Action::create(
                    "Get DJV Studio",
                    _command("Studio"));
                // In the tooltips map rather than set on the action, so
                // the shortcuts update does not put the command's plainer
                // wording back over it.
                _tooltips["Studio"] =
                    "Open the web site for DJV Studio,\n"
                    "the commercial version of DJV.";
            }
            _actions["About"] = ftk::Action::create(
                "About",
                _command("About"));
            _actions["SysInfo"] = ftk::Action::create(
                "System Information",
                _command("SysInfo"));

            // Seed the tooltips, like the other action classes: the base
            // class observer fired before these actions existed.
            _shortcutsUpdate(app->getSettingsModel()->getShortcuts());
        }

        HelpActions::HelpActions() :
            _p(new Private)
        {}

        HelpActions::~HelpActions()
        {}

        std::shared_ptr<HelpActions> HelpActions::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::shared_ptr<MainWindow>& mainWindow)
        {
            auto out = std::shared_ptr<HelpActions>(new HelpActions);
            out->_init(context, app, mainWindow);
            return out;
        }
    }
}
