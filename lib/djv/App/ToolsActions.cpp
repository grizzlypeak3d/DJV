// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/ToolsActions.h>

#include <djv/UI/Tooltips.h>

#include <djv/App/App.h>
#include <djv/Models/AnnotationsModel.h>
#include <djv/Models/SettingsModel.h>
#include <djv/Models/ToolsModel.h>

#include <algorithm>

#include <ftk/Core/Format.h>

namespace djv
{
    namespace app
    {
        struct ToolsActions::Private
        {
            //! The panel tools; undo and redo also live in this group
            //! but are not panels.
            std::vector<std::string> toolNames;

            std::vector<std::string> openTools;
            bool panel = true;

            std::shared_ptr<ftk::ListObserver<std::string> > openObserver;
            std::shared_ptr<ftk::Observer<models::WindowSettings> > windowObserver;
        };

        void ToolsActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app)
        {
            IActions::_init(context, app, "Tools");
            FTK_P();

            auto appWeak = std::weak_ptr<App>(app);
            for (const auto& tool : app->getToolsModel()->getTools())
            {
                // Register the command.
                _addCheckCommand(
                    tool.name,
                    ftk::Format(ui::tooltip("Tools/Toggle")).arg(tool.name),
                    [appWeak, tool](const nlohmann::json& args)
                    {
                        const bool value = args.at("value").get<bool>();
                        if (auto app = appWeak.lock())
                        {
                            app->getToolsModel()->setToolOpen(tool.name, value);
                            if (value)
                            {
                                // Opening a tool while the panel is hidden
                                // would otherwise do nothing that can be
                                // seen, which reads as the button being
                                // broken.
                                auto window =
                                    app->getSettingsModel()->getWindow();
                                if (!window.tools)
                                {
                                    window.tools = true;
                                    app->getSettingsModel()->setWindow(window);
                                }
                            }
                        }
                    });

                // Create the action.
                _actions[tool.name] = ftk::Action::create(
                    tool.name,
                    tool.icon,
                    _checkCommand(tool.name));

                // Register the shortcut.
                _addShortcut(tool.name, tool.name, tool.shortcut);

                p.toolNames.push_back(tool.name);
            }

            _shortcutsUpdate(app->getSettingsModel()->getShortcuts());

            p.openObserver = ftk::ListObserver<std::string>::create(
                app->getToolsModel()->observeOpenTools(),
                [this](const std::vector<std::string>& value)
                {
                    _p->openTools = value;
                    _checkedUpdate();
                });

            p.windowObserver = ftk::Observer<models::WindowSettings>::create(
                app->getSettingsModel()->observeWindow(),
                [this](const models::WindowSettings& value)
                {
                    _p->panel = value.tools;
                    _checkedUpdate();
                });
        }

        void ToolsActions::_checkedUpdate()
        {
            FTK_P();
            // Checked is the tool being shown: open, and the panel not
            // hidden. With the panel hidden a tool that was left open looked
            // on with nothing to see, and its button closed it unseen;
            // unchecked, the button brings the panel back with the tool in
            // it.
            for (const auto& name : p.toolNames)
            {
                _actions[name]->setChecked(
                    p.panel &&
                    std::find(p.openTools.begin(), p.openTools.end(), name) !=
                    p.openTools.end());
            }
        }

        ToolsActions::ToolsActions() :
            _p(new Private)
        {}

        ToolsActions::~ToolsActions()
        {}

        std::shared_ptr<ToolsActions> ToolsActions::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app)
        {
            auto out = std::shared_ptr<ToolsActions>(new ToolsActions);
            out->_init(context, app);
            return out;
        }
    }
}
