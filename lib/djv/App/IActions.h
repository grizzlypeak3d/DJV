// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/Models/CommandsModel.h>
#include <djv/Models/Export.h>
#include <djv/Models/SettingsModel.h>

#include <ftk/UI/Action.h>

namespace djv
{
    namespace app
    {
        class App;

        //! Base class for action groups.
        class DJV_APP_API_TYPE IActions : public std::enable_shared_from_this<IActions>
        {
            FTK_NON_COPYABLE(IActions);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::string& name);

            IActions();

        public:
            DJV_APP_API ~IActions();

            //! Get the group's name, the first part of its commands' names
            //! ("File" for "File/Open").
            DJV_APP_API const std::string& getName() const;

            DJV_APP_API const std::map<std::string, std::shared_ptr<ftk::Action> >& getActions() const;

            //! Get the arguments of the actions' commands, by action name,
            //! for those that take more than a checked state: what the
            //! command documentation adds to the tooltip.
            DJV_APP_API const std::map<std::string, std::string>& getArguments() const;

        protected:
            //! Register a command named "<group>/<name>" with the commands
            //! model. The documentation is also used as the action tooltip.
            //! Commands are removed when the action group is destroyed.
            void _addCommand(
                const std::string& name,
                const std::string& doc,
                const models::CommandFunc&);

            //! Register a command that takes arguments. They are described
            //! in the command documentation after the doc, which alone is
            //! the action tooltip.
            void _addCommand(
                const std::string& name,
                const std::string& doc,
                const std::string& arguments,
                const models::CommandFunc&);

            //! Register a command like _addCommand() that receives a checked
            //! state as { "value": <bool> }. An example of the arguments is
            //! appended to the command documentation.
            void _addCheckCommand(
                const std::string& name,
                const std::string& doc,
                const models::CommandFunc&);

            //! Register a command like _addCheckCommand() that also takes
            //! other arguments, described as for _addCommand().
            void _addCheckCommand(
                const std::string& name,
                const std::string& doc,
                const std::string& arguments,
                const models::CommandFunc&);

            //! Get a callback that executes the command named
            //! "<group>/<name>", suitable for use as an action callback.
            std::function<void(void)> _command(const std::string& name);

            //! Get a callback that executes the command named
            //! "<group>/<name>" with the checked state as
            //! { "value": <bool> }, suitable for use as a checkable action
            //! callback.
            std::function<void(bool)> _checkCommand(const std::string& name);

            //! Register a keyboard shortcut named "<group>/<name>" with the
            //! settings model, listed under the name of the action it runs.
            //! Its default keys are the models' (models::getDefaultShortcuts()),
            //! which the iPad's keyboard uses as well; any saved key binding
            //! overrides them.
            void _addShortcut(const std::string& name);

            //! Register a shortcut listed under a name of its own, for where
            //! that should differ from the action's: the shortcuts are grouped
            //! by area, so the group says what a menu has to spell out --
            //! "Frame > Next" rather than "Frame > Next Frame".
            void _addShortcut(
                const std::string& name,
                const std::string& label);

            //! Register a shortcut whose default key comes from a model of
            //! its own rather than the default table: the tools', which
            //! models::ToolsModel lists with their keys.
            void _addShortcut(
                const std::string& name,
                const std::string& label,
                const ftk::KeyShortcut& primary);

            void _shortcutsUpdate(const models::ShortcutsSettings&);

            std::string _name;
            std::map<std::string, std::shared_ptr<ftk::Action> > _actions;
            std::map<std::string, std::string> _tooltips;
            std::map<std::string, std::string> _arguments;

        private:
            FTK_PRIVATE();
        };
    }
}
