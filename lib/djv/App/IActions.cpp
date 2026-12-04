// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/IActions.h>

#include <ftk/Core/Assert.h>

#include <djv/App/App.h>

#include <ftk/Core/Format.h>

#include <sstream>

namespace djv
{
    namespace app
    {
        namespace
        {
            // A command's doc is one line: the line breaks of a tooltip
            // would split it in the command list.
            std::string oneLine(const std::string& value)
            {
                std::istringstream ss(value);
                std::string out;
                std::string word;
                while (ss >> word)
                {
                    if (!out.empty())
                    {
                        out += ' ';
                    }
                    out += word;
                }
                return out;
            }
        }

        struct IActions::Private
        {
            std::shared_ptr<models::SettingsModel> settingsModel;
            std::shared_ptr<models::CommandsModel> commandsModel;
            std::vector<std::string> commands;

            std::shared_ptr<ftk::Observer<models::ShortcutsSettings> > shortcutsSettingsObserver;
        };

        void IActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app,
            const std::string& name)
        {
            FTK_P();

            _name = name;

            p.settingsModel = app->getSettingsModel();
            p.commandsModel = app->getCommandsModel();

            p.shortcutsSettingsObserver = ftk::Observer<models::ShortcutsSettings>::create(
                app->getSettingsModel()->observeShortcuts(),
                [this](const models::ShortcutsSettings& value)
                {
                    _shortcutsUpdate(value);
                });
        }

        IActions::IActions() :
            _p(new Private)
        {}

        IActions::~IActions()
        {
            FTK_P();
            if (p.commandsModel)
            {
                for (const auto& command : p.commands)
                {
                    p.commandsModel->remove(command);
                }
            }
        }

        void IActions::_addCommand(
            const std::string& name,
            const std::string& doc,
            const models::CommandFunc& func)
        {
            _addCommand(name, doc, std::string(), func);
        }

        void IActions::_addCommand(
            const std::string& name,
            const std::string& doc,
            const std::string& arguments,
            const models::CommandFunc& func)
        {
            FTK_P();
            const std::string commandName = ftk::Format("{0}/{1}").arg(_name).arg(name);
            p.commandsModel->add(
                commandName,
                oneLine(arguments.empty() ? doc : doc + " " + arguments),
                func);
            p.commands.push_back(commandName);
            _tooltips[name] = doc;
            if (!arguments.empty())
            {
                _arguments[name] = arguments;
            }
        }

        void IActions::_addCheckCommand(
            const std::string& name,
            const std::string& doc,
            const models::CommandFunc& func)
        {
            _addCheckCommand(name, doc, std::string(), func);
        }

        void IActions::_addCheckCommand(
            const std::string& name,
            const std::string& doc,
            const std::string& arguments,
            const models::CommandFunc& func)
        {
            FTK_P();
            const std::string commandName = ftk::Format("{0}/{1}").arg(_name).arg(name);
            std::string commandDoc = oneLine(arguments.empty() ? doc : doc + " " + arguments);
            if (!commandDoc.empty() && '.' == commandDoc.back())
            {
                commandDoc.pop_back();
            }
            commandDoc += "; e.g., { \"value\": true }.";
            p.commandsModel->add(commandName, commandDoc, func);
            p.commands.push_back(commandName);
            _tooltips[name] = doc;
            if (!arguments.empty())
            {
                _arguments[name] = arguments;
            }
        }

        std::function<void(void)> IActions::_command(const std::string& name)
        {
            FTK_P();
            const std::string commandName = ftk::Format("{0}/{1}").arg(_name).arg(name);
            std::weak_ptr<models::CommandsModel> weak = p.commandsModel;
            return [weak, commandName]
            {
                if (auto commandsModel = weak.lock())
                {
                    commandsModel->exec(commandName);
                }
            };
        }

        void IActions::_addShortcut(const std::string& name)
        {
            // Without an action there is no name to take, and the shortcut
            // would be listed under the key instead -- which reads like a
            // label without being one.
            const auto i = _actions.find(name);
            FTK_ASSERT(i != _actions.end());
            _addShortcut(name, i != _actions.end() ? i->second->getText() : name);
        }

        void IActions::_addShortcut(
            const std::string& name,
            const std::string& label)
        {
            FTK_P();
            const std::string fullName = ftk::Format("{0}/{1}").arg(_name).arg(name);
            const models::Shortcut defaults = models::getDefaultShortcut(fullName);
            p.settingsModel->addShortcuts(
            {
                models::Shortcut(fullName, label, defaults.primary, defaults.secondary)
            });
        }

        void IActions::_addShortcut(
            const std::string& name,
            const std::string& label,
            const ftk::KeyShortcut& primary)
        {
            FTK_P();
            p.settingsModel->addShortcuts(
            {
                models::Shortcut(ftk::Format("{0}/{1}").arg(_name).arg(name), label, primary)
            });
        }

        std::function<void(bool)> IActions::_checkCommand(const std::string& name)
        {
            FTK_P();
            const std::string commandName = ftk::Format("{0}/{1}").arg(_name).arg(name);
            std::weak_ptr<models::CommandsModel> weak = p.commandsModel;
            return [weak, commandName](bool value)
            {
                if (auto commandsModel = weak.lock())
                {
                    commandsModel->exec(commandName, { { "value", value } });
                }
            };
        }

        const std::string& IActions::getName() const
        {
            return _name;
        }

        const std::map<std::string, std::shared_ptr<ftk::Action> >& IActions::getActions() const
        {
            return _actions;
        }

        const std::map<std::string, std::string>& IActions::getArguments() const
        {
            return _arguments;
        }

        void IActions::_shortcutsUpdate(const models::ShortcutsSettings& value)
        {
            for (const auto& i : _actions)
            {
                const std::string name = ftk::Format("{0}/{1}").arg(_name).arg(i.first);
                const auto j = std::find_if(
                    value.shortcuts.begin(),
                    value.shortcuts.end(),
                    [name](const models::Shortcut& value)
                    {
                        return name == value.name;
                    });
                std::vector<std::string> tmp;
                if (j != value.shortcuts.end())
                {
                    i.second->setShortcuts({ j->primary, j->secondary });
                    if (j->primary != ftk::Key::Unknown)
                    {
                        tmp.push_back(ftk::getShortcutLabel(j->primary.key, j->primary.modifiers));
                    }
                    if (j->secondary != ftk::Key::Unknown)
                    {
                        tmp.push_back(ftk::getShortcutLabel(j->secondary.key, j->secondary.modifiers));
                    }
                }
                // Applied whether or not the action has a shortcut: an
                // action outside the shortcut settings -- About, say --
                // still has a tooltip to show. With no key bound the
                // tooltip is the text alone: a trailing "Shortcut:" with
                // nothing after it reads as a mistake. Set either way, so
                // unbinding a key takes the suffix off again.
                if (const auto k = _tooltips.find(i.first);
                    k != _tooltips.end())
                {
                    i.second->setTooltip(tmp.empty() ? k->second :
                        std::string(ftk::Format(
                            "{0}\n"
                            "\n"
                            "Shortcut: {1}").
                            arg(k->second).
                            arg(ftk::join(tmp, ", "))));
                }
            }
        }
    }
}
