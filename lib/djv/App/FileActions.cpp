// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/FileActions.h>

#include <djv/UI/Tooltips.h>

#include <ftk/UI/DialogSystem.h>

#include <djv/App/App.h>
#include <djv/App/MainWindow.h>
#include <djv/UI/Viewport.h>
#include <djv/Models/FilesModel.h>

#include <ftk/Core/Format.h>
#include <ftk/Core/Path.h>
#include <ftk/Core/String.h>


#include <algorithm>
#include <filesystem>

namespace djv
{
    namespace app
    {
        namespace
        {
            // The file a command acts on: the "A" file, or the one at the
            // index given as "file".
            std::shared_ptr<models::FilesModelItem> commandFile(
                const std::shared_ptr<App>& app,
                const nlohmann::json& args)
            {
                const auto& files = app->getFilesModel()->getFiles();
                if (args.is_object() && args.contains("file"))
                {
                    const int index = args.at("file").get<int>();
                    if (index < 0 || index >= static_cast<int>(files.size()))
                    {
                        throw std::invalid_argument(ftk::Format(
                            "No file {0}; there are {1}").arg(index).arg(files.size()));
                    }
                    return files[index];
                }
                auto a = app->getFilesModel()->getA();
                if (!a)
                {
                    throw std::invalid_argument("No file is open");
                }
                return a;
            }
        }

        struct FileActions::Private
        {
            std::shared_ptr<ftk::ListObserver<std::shared_ptr<models::FilesModelItem> > > filesObserver;
            std::shared_ptr<ftk::Observer<std::shared_ptr<models::FilesModelItem> > > aObserver;
        };

        void FileActions::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app)
        {
            IActions::_init(context, app, "File");
            FTK_P();

            // Register the commands.
            auto appWeak = std::weak_ptr<App>(app);
            _addCommand(
                "Open",
                ui::tooltip("File/Open"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->openDialog();
                    }
                });

            _addCommand(
                "OpenAudio",
                ui::tooltip("File/OpenAudio"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->openSeparateAudioDialog();
                    }
                });

            _addCommand(
                "RecentFiles",
                ui::tooltip("File/RecentFiles"),
                "With \"clear\" set to true the recent files, playlists, "
                "reviews and directories are forgotten instead.",
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (args.is_object() &&
                            args.contains("clear") &&
                            args.at("clear").get<bool>())
                        {
                            app->clearRecent();
                        }
                        else
                        {
                            app->recentFilesDialog();
                        }
                    }
                });

            _addCommand(
                "OpenPlaylist",
                ui::tooltip("File/OpenPlaylist"),
                "Takes an optional \"fileName\"; without one a file browser is "
                "shown.",
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (args.contains("fileName"))
                        {
                            app->openPlaylist(ftk::Path(
                                args.at("fileName").get<std::string>()));
                        }
                        else
                        {
                            app->openPlaylistDialog();
                        }
                    }
                });

            _addCommand(
                "SavePlaylist",
                ui::tooltip("File/SavePlaylist"),
                "Takes an optional \"fileName\"; without one a file browser is "
                "shown.",
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        if (args.contains("fileName"))
                        {
                            app->savePlaylist(ftk::Path(
                                args.at("fileName").get<std::string>()));
                        }
                        else
                        {
                            app->savePlaylistDialog();
                        }
                    }
                });

            _addCommand(
                "Close",
                ui::tooltip("File/Close"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->closeFile();
                    }
                });

            _addCommand(
                "CloseAll",
                ui::tooltip("File/CloseAll"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->closeAllFiles();
                    }
                });

            _addCommand(
                "Reload",
                ui::tooltip("File/Reload"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->reload();
                    }
                });

            _addCommand(
                "ExportStill",
                ui::tooltip("File/ExportStill"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        try
                        {
                            // Said where it can be seen, since nothing else
                            // changes: the name in the viewport's toast, the
                            // whole path in the log.
                            const ftk::Path path(app->exportStill());
                            std::error_code ec;
                            app->getContext()->log(
                                "djv::app::FileActions",
                                ftk::Format("Exported still: {0}").arg(path.get()));
                            if (auto mainWindow = app->getMainWindow())
                            {
                                // The folder by its name, which says where
                                // to look; the toast has no room for more.
                                std::filesystem::path dir =
                                    ftk::toFileSystem(path.getDir());
                                if (!dir.empty() && !dir.has_filename())
                                {
                                    dir = dir.parent_path();
                                }
                                std::string folder = ftk::fromFileSystem(dir.filename());
                                if (std::filesystem::equivalent(
                                    dir, ftk::getUserPath(ftk::UserPath::Home), ec))
                                {
                                    folder = "Home";
                                }
                                mainWindow->getViewport()->showHint(
                                    folder.empty() ?
                                    ftk::Format("Exported {0}").arg(path.getFileName()).str() :
                                    ftk::Format("Exported {0} to {1}").
                                        arg(path.getFileName()).
                                        arg(folder).str());
                            }
                        }
                        catch (const std::exception& e)
                        {
                            auto context = app->getContext();
                            context->log("djv::app::FileActions", e.what(), ftk::LogType::Error);
                            context->getSystem<ftk::DialogSystem>()->message(
                                "Export Still",
                                e.what(),
                                app->getMainWindow());
                        }
                    }
                });

            _addCommand(
                "Next",
                ui::tooltip("File/Next"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getFilesModel()->next();
                    }
                });

            _addCommand(
                "Prev",
                ui::tooltip("File/Prev"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getFilesModel()->prev();
                    }
                });

            _addCommand(
                "NextMediaReference",
                ui::tooltip("File/NextMediaReference"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getFilesModel()->nextMediaReferenceKey();
                    }
                });

            // By name, for scripts: the cycle above depends on which keys a
            // timeline happens to use.
            _addCommand(
                "MediaReference",
                ui::tooltip("File/MediaReference"),
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        auto item = commandFile(app, args);
                        const std::string key = args.is_object() && args.contains("key") ?
                            args.at("key").get<std::string>() :
                            std::string();
                        // A file that has not been opened yet takes the key
                        // as it is, and checks it when it opens.
                        if (!item->mediaReferenceKeysKnown)
                        {
                            app->getFilesModel()->setMediaReferenceKey(item, key);
                            return;
                        }
                        if (item->mediaReferenceKeys.empty() && !key.empty())
                        {
                            throw std::invalid_argument(ftk::Format(
                                "{0} has only the one media reference").
                                arg(item->path.getFileName()));
                        }
                        const auto found = models::findMediaReferenceKey(*item, key);
                        if (!found.has_value())
                        {
                            std::vector<std::string> names;
                            for (const auto& i : item->mediaReferenceKeys)
                            {
                                names.push_back(models::getMediaReferenceLabel(i));
                            }
                            throw std::invalid_argument(ftk::Format(
                                "{0} has no media reference \"{1}\"; it has {2}").
                                arg(item->path.getFileName()).
                                arg(key).
                                arg(ftk::join(names, ", ")));
                        }
                        app->getFilesModel()->setMediaReferenceKey(item, found.value());
                    }
                });

            _addCommand(
                "Layer",
                ui::tooltip("File/Layer"),
                [appWeak](const nlohmann::json& args)
                {
                    if (auto app = appWeak.lock())
                    {
                        auto item = commandFile(app, args);
                        if (!args.is_object() || !args.contains("layer"))
                        {
                            throw std::invalid_argument("No \"layer\" given");
                        }
                        const auto& value = args.at("layer");
                        const std::string layer = value.is_number_integer() ?
                            std::to_string(value.get<int64_t>()) :
                            value.get<std::string>();
                        const auto found = models::findLayer(*item, layer);
                        if (!found.has_value())
                        {
                            throw std::invalid_argument(ftk::Format(
                                "{0} has no layer \"{1}\"; it has {2}").
                                arg(item->path.getFileName()).
                                arg(layer).
                                arg(ftk::join(item->videoLayers, ", ")));
                        }
                        app->getFilesModel()->setLayer(item, static_cast<int>(found.value()));
                    }
                });

            _addCommand(
                "NextLayer",
                ui::tooltip("File/NextLayer"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getFilesModel()->nextLayer();
                    }
                });

            _addCommand(
                "PrevLayer",
                ui::tooltip("File/PrevLayer"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        app->getFilesModel()->prevLayer();
                    }
                });

            _addCommand(
                "Exit",
                ui::tooltip("File/Exit"),
                [appWeak](const nlohmann::json&)
                {
                    if (auto app = appWeak.lock())
                    {
                        // exit() prompts about an unsaved review itself, for
                        // every way of quitting.
                        app->exit();
                    }
                });

            // Create the actions.
            _actions["Open"] = ftk::Action::create(
                "Open",
                "FileOpen",
                _command("Open"));
            _actions["OpenAudio"] = ftk::Action::create(
                "Open With Audio",
                "FileOpenAudio",
                _command("OpenAudio"));
            _actions["RecentFiles"] = ftk::Action::create(
                "Recent Files",
                _command("RecentFiles"));
            _tooltips["RecentFiles"] =
                ui::tooltip("File/RecentFilesMenu");
            // The file types are in the labels for someone handed a file who
            // does not know which item opens it (#930).
            _actions["OpenPlaylist"] = ftk::Action::create(
                "Open Playlist (.otio)",
                _command("OpenPlaylist"));
            // In the tooltips map rather than set on the action, so the
            // shortcuts update does not put the command's plainer wording
            // back over it.
            _tooltips["OpenPlaylist"] =
                ui::tooltip("File/OpenPlaylistMenu");
            _actions["SavePlaylist"] = ftk::Action::create(
                "Save Playlist (.otio)",
                _command("SavePlaylist"));
            _tooltips["SavePlaylist"] =
                ui::tooltip("File/SavePlaylistMenu");
            _actions["Close"] = ftk::Action::create(
                "Close",
                "FileClose",
                _command("Close"));
            _actions["CloseAll"] = ftk::Action::create(
                "Close All",
                "FileCloseAll",
                _command("CloseAll"));
            _actions["Reload"] = ftk::Action::create(
                "Reload",
                "FileReload",
                _command("Reload"));
            _actions["ExportStill"] = ftk::Action::create(
                "Export Still",
                "ExportStill",
                _command("ExportStill"));
            _tooltips["ExportStill"] =
                ui::tooltip("File/ExportStillMenu");
            _actions["Next"] = ftk::Action::create(
                "Next",
                "Next",
                _command("Next"));
            _actions["Prev"] = ftk::Action::create(
                "Previous",
                "Prev",
                _command("Prev"));
            _actions["NextMediaReference"] = ftk::Action::create(
                "Next Media Reference",
                "Next",
                _command("NextMediaReference"));
            _actions["NextLayer"] = ftk::Action::create(
                "Next Layer",
                "Next",
                _command("NextLayer"));
            _actions["PrevLayer"] = ftk::Action::create(
                "Previous Layer",
                "Prev",
                _command("PrevLayer"));
            _actions["Exit"] = ftk::Action::create(
                "Exit",
                _command("Exit"));

            // Register the shortcuts.
            _addShortcut("Open");
            _addShortcut("OpenAudio");
            _addShortcut("RecentFiles");
            _addShortcut("OpenPlaylist", "Open playlist");
            _addShortcut("SavePlaylist", "Save playlist");
            _addShortcut("Close");
            _addShortcut("CloseAll");
            _addShortcut("Reload");
            _addShortcut("ExportStill");
            _addShortcut("Next");
            _addShortcut("Prev");
            _addShortcut("NextMediaReference");
            _addShortcut("NextLayer");
            _addShortcut("PrevLayer");
            _addShortcut("Exit");

            _shortcutsUpdate(app->getSettingsModel()->getShortcuts());

            p.filesObserver = ftk::ListObserver<std::shared_ptr<models::FilesModelItem> >::create(
                app->getFilesModel()->observeFiles(),
                [this](const std::vector<std::shared_ptr<models::FilesModelItem> >& value)
                {
                    FTK_P();
                    _actions["SavePlaylist"]->setEnabled(!value.empty());
                    _actions["Close"]->setEnabled(!value.empty());
                    _actions["CloseAll"]->setEnabled(!value.empty());
                    _actions["Reload"]->setEnabled(!value.empty());
                    _actions["ExportStill"]->setEnabled(!value.empty());
                    _actions["Next"]->setEnabled(value.size() > 1);
                    _actions["Prev"]->setEnabled(value.size() > 1);
                });

            p.aObserver = ftk::Observer<std::shared_ptr<models::FilesModelItem> >::create(
                app->getFilesModel()->observeA(),
                [this](const std::shared_ptr<models::FilesModelItem>& value)
                {
                    _actions["NextLayer"]->setEnabled(value ? value->videoLayers.size() > 1 : false);
                    _actions["PrevLayer"]->setEnabled(value ? value->videoLayers.size() > 1 : false);
                    // The keys are only listed when there is a choice.
                    _actions["NextMediaReference"]->setEnabled(
                        value ? !value->mediaReferenceKeys.empty() : false);
                });

        }

        FileActions::FileActions() :
            _p(new Private)
        {}

        FileActions::~FileActions()
        {}

        std::shared_ptr<FileActions> FileActions::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<App>& app)
        {
            auto out = std::shared_ptr<FileActions>(new FileActions);
            out->_init(context, app);
            return out;
        }
    }
}
