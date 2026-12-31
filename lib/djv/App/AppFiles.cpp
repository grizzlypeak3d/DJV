// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/App/AppPrivate.h>
#include <djv/Models/SettingsModel.h>
#include <djv/App/MainWindow.h>
#include <djv/Models/AudioModel.h>
#include <djv/Models/ExportRender.h>
#include <djv/Models/FilesModel.h>
#include <opentimelineio/externalReference.h>
#include <djv/Models/Review.h>
#include <djv/Models/TimeUnitsModel.h>

#include <djv/UI/FolderAccess.h>
#include <djv/UI/SeparateAudioDialog.h>
#include <djv/Models/Parse.h>
#include <djv/Models/Playlist.h>

#include <opentimelineio/clip.h>
#include <djv/Models/RecentFilesModel.h>

#include <tlRender/UI/ThumbnailSystem.h>
#include <tlRender/Timeline/CompareOptions.h>
#include <tlRender/Timeline/Util.h>
#include <tlRender/IO/Plugin.h>
#include <tlRender/IO/System.h>

#include <ftk/GL/Util.h>
#include <ftk/GL/Window.h>
#if defined(FTK_GPU)
#include <ftk/GPU/System.h>
#include <ftk/GPU/Texture.h>
#endif // FTK_GPU
#include <ftk/UI/Settings.h>
#include <ftk/Core/CmdLine.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/OS.h>
#include <ftk/Core/String.h>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif // __APPLE__
#include <ftk/Core/Timer.h>

#include <algorithm>
#include <ctime>
#include <ftk/Core/Path.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <optional>

#if defined(__GLIBC__)
#include <malloc.h>
#endif // __GLIBC__

namespace djv
{
    namespace app
    {
        void App::openDialog()
        {
            _openDialog(std::filesystem::path(), false);
        }

        void App::_openDialog(const std::filesystem::path& path, bool builtIn)
        {
            FTK_P();

            // More than one at a time: opening a shot and the two versions
            // beside it is one trip to the browser rather than three, and
            // each arrives as its own file the way it would have alone.
            ftk::FileBrowserOpenOptions options;
            options.multiple = true;
            options.path = path;
            options.purpose = models::fileBrowserPurpose::media;
            options.builtIn = builtIn;
            auto fileBrowserSystem = _context->getSystem<ftk::FileBrowserSystem>();
            fileBrowserSystem->open(
                p.mainWindow,
                [this, fileBrowserSystem](const std::vector<ftk::Path>& value)
                {
                    // A browser listing the frames of a sequence one by one
                    // is one to choose a frame from, so opening one opens
                    // that file rather than the sequence it belongs to.
                    const bool gatherSeq =
                        fileBrowserSystem->getModel()->getOptions().dirList.seq;
                    _withMediaFolder(
                        value,
                        [this, value, gatherSeq]
                        {
                            open(value, ftk::Path(), std::optional<ftk::RangeI64>(), gatherSeq);
                        });
                },
                options);
        }

        void App::_withMediaFolder(
            const std::vector<ftk::Path>& paths,
            const std::function<void(void)>& next)
        {
            FTK_P();
            // A timeline or review refers to its media by path, and a
            // frame's name says it has a sequence around it: on a tablet
            // those need the folder's grant, which the first such file
            // is asked for; see ui::requestFolderAccess().
            const std::vector<std::string> seqExts =
                tl::getExts(_context, static_cast<int>(tl::FileType::Seq));
            for (const auto& path : paths)
            {
                const std::string ext = ftk::toLower(path.getExt());
                const bool media = ".otio" == ext || models::reviewExtension() == ext;
                const bool seq = !path.getNum().empty() && path.testExt(seqExts);
                if (!media && !seq)
                {
                    continue;
                }
                const std::filesystem::path file = ftk::toFileSystem(path.get());
                if (ui::hasFolderAccess(file))
                {
                    continue;
                }
                ui::requestFolderAccess(
                    _context,
                    p.mainWindow,
                    file,
                    media ?
                        "{0} has external media references\n"
                        "which need additional permission to open.\n"
                        "\n"
                        "Pick the folder containing the media?" :
                        "{0} looks like a frame of an image sequence,\n"
                        "which needs additional permission to open.\n"
                        "\n"
                        "Pick the folder containing the sequence?",
                    next);
                return;
            }
            next();
        }

        void App::openPlaylist(const ftk::Path& path)
        {
            FTK_P();
            try
            {
                std::vector<std::string> report;
                const models::Playlist playlist = models::playlistOpen(
                    path.getFileName(true),
                    report);

                models::playlistApply(playlist, p.filesModel);
                // In the recent playlists rather than the recent files,
                // which open a ".otio" DJV did not save as a timeline in one
                // tab: this one opens the way it was opened (#979).
                p.recentPlaylistsModel->addRecent(path);
                p.recentDirsModel->addRecent(ftk::Path(path.getDir()));

                if (!report.empty())
                {
                    // A warning so the status bar shows it: what the file
                    // list could not carry was dropped, and saying nothing
                    // would look like it was.
                    _context->log(
                        "djv::app::App",
                        ftk::Format("{0}: {1}").
                            arg(path.getFileName()).
                            arg(ftk::join(report, ", ")),
                        ftk::LogType::Warning);
                }
            }
            catch (const std::exception& e)
            {
                _context->log("djv::app::App", e.what(), ftk::LogType::Error);
            }
        }

        void App::openPlaylistDialog()
        {
            FTK_P();
            ftk::FileBrowserOpenOptions options;
            options.title = "Open Playlist";
            options.purpose = models::fileBrowserPurpose::playlist;
            options.extensions.push_back(".otio");
            options.extensionsLabel = "Playlists";
            auto fileBrowserSystem = _context->getSystem<ftk::FileBrowserSystem>();
            fileBrowserSystem->open(
                p.mainWindow,
                [this](const ftk::Path& value)
                {
                    _withMediaFolder(
                        { value },
                        [this, value]
                        {
                            openPlaylist(value);
                        });
                },
                options);
        }

        void App::savePlaylist(const ftk::Path& path)
        {
            FTK_P();

            models::Playlist playlist;
            playlist.items = p.filesModel->getFiles();

            // The active file's position and in/out points live in the
            // player until the file loses focus, so bring its item up to
            // date before it is written.
            if (!p.activeFiles.empty())
            {
                if (auto player = p.player->get())
                {
                    p.activeFiles.front()->speed = player->getSpeed();
                    p.activeFiles.front()->currentTime = player->getCurrentTime();
                    p.activeFiles.front()->inOutRange = player->getInOutRange();
                }
            }

            playlist.aIndex = p.filesModel->getAIndex();
            playlist.bIndexes = p.filesModel->getBIndexes();
            playlist.compareOptions = p.filesModel->getCompareOptions();
            playlist.compareTime = p.filesModel->getCompareTime();

            std::string fileName = path.getFileName(true);
            if (".otio" != ftk::toLower(path.getExt()))
            {
                fileName += ".otio";
            }
            try
            {
                models::playlistSave(
                    fileName,
                    playlist,
                    p.settingsModel->getImageSeq().io.defaultSpeed);
            }
            catch (const std::exception& e)
            {
                _context->log("djv::app::App", e.what(), ftk::LogType::Error);
                return;
            }
            // The file as saved, with the extension it was given: the name
            // as typed was listed too, and opening it failed.
            p.recentPlaylistsModel->addRecent(ftk::Path(fileName));
        }

        void App::savePlaylistDialog()
        {
            FTK_P();
            ftk::FileBrowserOpenOptions options;
            options.title = "Save Playlist";
            options.purpose = models::fileBrowserPurpose::playlist;
            options.mode = ftk::FileBrowserMode::Save;
            options.fileName = "playlist.otio";
            options.extensions.push_back(".otio");
            options.extensionsLabel = "Playlists";
            // On a tablet the file is written to a temporary place and
            // moved by the picker: the place it was written to, which the
            // save recorded as a recent playlist, comes out of the list
            // once the picker has moved or discarded it, and the
            // destination goes in.
            auto written = std::make_shared<ftk::Path>();
            options.saved =
                [this, written](const ftk::Path& value)
                {
                    FTK_P();
                    std::vector<ftk::Path> recent = p.recentPlaylistsModel->getRecent();
                    recent.erase(
                        std::remove(recent.begin(), recent.end(), *written),
                        recent.end());
                    p.recentPlaylistsModel->setRecent(recent);
                    if (!value.isEmpty())
                    {
                        p.recentPlaylistsModel->addRecent(value);
                    }
                };
            auto fileBrowserSystem = _context->getSystem<ftk::FileBrowserSystem>();
            fileBrowserSystem->open(
                p.mainWindow,
                [this, written](const ftk::Path& value)
                {
                    savePlaylist(value);
                    // As recorded by the save, with the extension it adds.
                    std::string fileName = value.getFileName(true);
                    if (".otio" != ftk::toLower(value.getExt()))
                    {
                        fileName += ".otio";
                    }
                    *written = ftk::Path(fileName);
                },
                options);
        }

        void App::openSeparateAudioDialog()
        {
            FTK_P();
            p.separateAudioDialog = ui::SeparateAudioDialog::create(_context);
            p.separateAudioDialog->open(p.mainWindow);
            p.separateAudioDialog->setCallback(
                [this](const ftk::Path& value, const ftk::Path& audio)
                {
                    _p->separateAudioDialog->close();
                    _withMediaFolder(
                        { value },
                        [this, value, audio]
                        {
                            open(value, audio);
                        });
                });
            p.separateAudioDialog->setCloseCallback(
                [this]
                {
                    _p->separateAudioDialog.reset();
                });
        }

        std::vector<std::shared_ptr<models::FilesModelItem> > App::_openItems(
            const ftk::Path& path,
            const ftk::Path& audioPath,
            const std::optional<ftk::RangeI64>& frames,
            bool gatherSeq)
        {
            FTK_P();
            ftk::DirListOptions dirListOptions;
            dirListOptions.seqExts = tl::getExts(_context, static_cast<int>(tl::FileType::Seq));
            dirListOptions.seqMaxDigits = p.settingsModel->getImageSeq().maxDigits;
            // The command line's directory options are for the folders it
            // names; one opened later, from a dialog or dropped, is read as
            // it is.
            if (p.openingInputs && p.cmdLine.dirFilter->found())
            {
                dirListOptions.filter = p.cmdLine.dirFilter->getValue();
            }
            if (p.openingInputs && p.cmdLine.dirDepth->found())
            {
                dirListOptions.depth = std::max(1, p.cmdLine.dirDepth->getValue());
            }
            // Gathering a directory's frames into sequences and taking one
            // frame to name its sequence are the same thing said twice; a
            // stated range has already said what it wants. A name with a
            // frame number wildcard is a sequence whatever was asked.
            dirListOptions.seq =
                (gatherSeq || path.hasSeqWildcard()) &&
                !frames.has_value();
            const std::optional<ftk::RangeI64> inputFrames = path.getFrames();
            bool first = true;
            std::vector<std::shared_ptr<models::FilesModelItem> > items;
            for (const auto& i : tl::getPaths(_context, path, dirListOptions))
            {
                auto item = std::make_shared<models::FilesModelItem>();
                // Annotations reference their source by this identity, so it has
                // to exist from the moment the file is opened.
                item->id = models::generateId();
                item->path = i;
                if (first && frames.has_value())
                {
                    // Stated, so the frames on disk are not looked for and
                    // the range is used as it is. A directory gives several
                    // sequences and one range cannot describe them all, so
                    // only the first takes it.
                    item->path.setFrames(frames.value());
                    item->framesStated = true;
                }
                if (first &&
                    dirListOptions.seq &&
                    inputFrames.has_value() &&
                    inputFrames->min() == inputFrames->max() &&
                    i.isSeq() &&
                    i.getFrames().has_value() &&
                    i.getFrames()->min() <= inputFrames->min() &&
                    inputFrames->min() <= i.getFrames()->max() &&
                    i.getFrames().value() != inputFrames.value())
                {
                    // One image was named and the gather grew it into its
                    // sequence, so playback starts at the image that was
                    // named -- the frame someone double-clicked is the one
                    // they want to look at (#490). Sequence time is the
                    // frame number, at the sequence rate the player will
                    // use.
                    item->currentTime = OTIO_NS::RationalTime(
                        static_cast<double>(inputFrames->min()),
                        p.settingsModel->getImageSeq().io.defaultSpeed);
                }
                item->framesListed =
                    dirListOptions.seq &&
                    !frames.has_value() &&
                    i.isSeq();
                if (p.openingInputs && p.cmdLine.frameStep->found())
                {
                    item->frameStep = std::max(1, p.cmdLine.frameStep->getValue());
                }
                first = false;
                item->audioPath = audioPath;
                items.push_back(item);
            }

            // What was asked for is recorded now: a directory as itself,
            // and anything else as the files it came to. Recording a file
            // only when it is read, which for all but the current one is
            // when it is switched to, left one of several files opened
            // together in the recent files and nothing to say the rest
            // had been opened. One that turns out not to open is taken
            // back out.
            if (!items.empty())
            {
                std::error_code ec;
                if (std::filesystem::is_directory(ftk::toFileSystem(path.get()), ec))
                {
                    p.recentFilesModel->addRecent(path);
                }
                else
                {
                    for (const auto& item : items)
                    {
                        p.recentFilesModel->addRecent(item->path);
                    }
                }
            }

            return items;
        }

        void App::openRecent(const ftk::Path& path)
        {
            // A file as it was recorded, range and all, and nothing
            // gathered on top of it: a recent file is already what was
            // opened. A directory is read again, its sequences gathered
            // as they were the first time.
            std::error_code ec;
            open(
                path,
                ftk::Path(),
                std::optional<ftk::RangeI64>(),
                std::filesystem::is_directory(ftk::toFileSystem(path.get()), ec));
        }

        namespace
        {
            // A review among files opened, as the command line takes one:
            // it is a whole session, opened as a review rather than read
            // as media.
            std::optional<std::filesystem::path> reviewIn(const std::vector<ftk::Path>& paths)
            {
                for (const auto& path : paths)
                {
                    if (ftk::toLower(path.getExt()) == models::reviewExtension())
                    {
                        return ftk::toFileSystem(path.get());
                    }
                }
                return std::nullopt;
            }
        }

        void App::open(
            const ftk::Path& path,
            const ftk::Path& audioPath,
            const std::optional<ftk::RangeI64>& frames,
            bool gatherSeq)
        {
            FTK_P();
            if (const auto review = reviewIn({ path }))
            {
                openReview(*review);
                return;
            }
            if (models::isPlaylist(path.get()))
            {
                openPlaylist(path);
                return;
            }
            // Added together rather than one at a time: each add makes its
            // file the current one, so a directory would be opened file by
            // file on the way to the last of them.
            p.filesModel->add(_openItems(path, audioPath, frames, gatherSeq));
        }

        void App::open(
            const std::vector<ftk::Path>& paths,
            const ftk::Path& audioPath,
            const std::optional<ftk::RangeI64>& frames,
            bool gatherSeq)
        {
            FTK_P();
            // A review dropped with other files, its media perhaps: the
            // review, which opens its media itself.
            if (const auto review = reviewIn(paths))
            {
                openReview(*review);
                return;
            }
            std::vector<std::shared_ptr<models::FilesModelItem> > items;
            std::optional<ftk::RangeI64> itemFrames = frames;
            for (const auto& path : paths)
            {
                // A playlist DJV saved opens into the file list, in its
                // place among the others (#986).
                if (models::isPlaylist(path.get()))
                {
                    p.filesModel->add(items);
                    items.clear();
                    openPlaylist(path);
                    continue;
                }
                const auto i = _openItems(path, audioPath, itemFrames, gatherSeq);
                // The range describes one sequence, so it belongs to the
                // first file named rather than to each of them.
                itemFrames.reset();
                items.insert(items.end(), i.begin(), i.end());
            }
            p.filesModel->add(items);
        }

        void App::closeFile(int index)
        {
            FTK_P();
            if (p.filesModel->getFiles().size() <= 1)
            {
                // The last one out closes the review: what is left otherwise
                // is a session with no files and a panel still full of
                // feedback about frames that are no longer open.
                closeAllFiles();
                return;
            }
            // Its markers and drawings go with it: they are about its
            // frames. Where that would lose work that is not saved, ask
            // first, the way closing the review does.
            const auto& files = p.filesModel->getFiles();
            const auto item = index >= 0 && index < static_cast<int>(files.size()) ?
                files[index] :
                p.filesModel->getA();
            const std::string id = item ? item->id : std::string();
            auto close = [this, index, id]
                {
                    FTK_P();
                    p.markersModel->removeSource(id);
                    p.annotationsModel->removeSource(id);
                    if (index >= 0)
                    {
                        p.filesModel->close(index);
                    }
                    else
                    {
                        p.filesModel->close();
                    }
                };
            if (p.markersModel->hasSource(id) || p.annotationsModel->hasSource(id))
            {
                confirmClose(close);
            }
            else
            {
                close();
            }
        }

        void App::closeAllFiles()
        {
            closeReview();
        }

        namespace
        {
            //! The clips a timeline cannot show: no media reference at all,
            //! or one naming nothing. Those frames play as black, and
            //! nothing else in the application says why.
            std::vector<std::string> missingMedia(
                const OTIO_NS::SerializableObject::Retainer<OTIO_NS::Timeline>& otio)
            {
                std::vector<std::string> out;
                if (!otio)
                {
                    return out;
                }
                for (const auto& clip : otio->find_children<OTIO_NS::Clip>())
                {
                    bool missing = false;
                    if (const auto* reference = clip->media_reference())
                    {
                        if (const auto* external =
                            dynamic_cast<const OTIO_NS::ExternalReference*>(reference))
                        {
                            missing = external->target_url().empty();
                        }
                    }
                    else
                    {
                        missing = true;
                    }
                    if (missing)
                    {
                        const std::string& name = clip->name();
                        out.push_back(!name.empty() ? name : std::string("unnamed clip"));
                    }
                }
                return out;
            }

        }

        const std::shared_ptr<models::RecentFilesModel>& App::getRecentPlaylistsModel() const
        {
            return _p->recentPlaylistsModel;
        }

        void App::reload()
        {
            _reload(false);
        }

        std::string App::exportStill()
        {
            FTK_P();
            auto player = p.player->get();
            if (!player)
            {
                throw std::runtime_error("No file to write a still of");
            }
            // The directory checked first, as the Export tool does: an empty
            // one is an error rather than a write to wherever the
            // application happens to be running.
            const auto& settings = p.settingsModel->getExport();
            if (settings.dir.empty())
            {
                throw std::runtime_error("No export directory");
            }
            if (!std::filesystem::is_directory(ftk::toFileSystem(settings.dir)))
            {
                throw std::runtime_error(
                    ftk::Format("Directory not found: \"{0}\"").arg(settings.dir).str());
            }
            std::vector<std::string> sourceIds;
            for (const auto& item : p.filesModel->getActive())
            {
                sourceIds.push_back(item->id);
            }
            const ftk::Path path(
                settings.dir,
                models::getStillFileName(
                    player->getPath(),
                    models::getStillTimeLabel(
                        player->getCurrentTime(),
                        player->getTimeRange(),
                        p.timeUnitsModel->getTimeUnits(),
                        p.timeUnitsModel->getLabel(player->getCurrentTime())),
                    settings.imageExt));
            models::writeStill(
                _context,
                player,
                p.viewportModel,
                p.colorModel,
                p.filesModel,
                p.annotationsModel,
                sourceIds,
                settings.burnAnnotations,
                path);
            _context->log(
                "djv::app::App",
                ftk::Format("Export Still: wrote \"{0}\"").arg(path.get()));
            return path.get();
        }

        void App::_reload(bool restructured)
        {
            FTK_P();
            // One at a time: each reload opens the files again -- readers,
            // decoders, thumbnails for every clip -- before the ones it
            // replaces are gone, and a button held down on a tablet piled
            // them up until the system took the application for its
            // memory. Pressed again while the last one is still opening,
            // nothing happens; the flag clears when the player arrives.
            if (p.reloading)
            {
                return;
            }
            p.reloading = true;
            const auto activeFiles = p.activeFiles;
            const auto files = p.files;
            for (const auto& i : activeFiles)
            {
                const auto j = std::find(p.files.begin(), p.files.end(), i);
                if (j != p.files.end())
                {
                    const size_t index = j - p.files.begin();
                    p.files.erase(j);
                    p.timelines.erase(p.timelines.begin() + index);
                }
            }
            p.activeFiles.clear();
            std::optional<int64_t> frame;
            if (!activeFiles.empty())
            {
                if (auto player = p.player->get())
                {
                    activeFiles.front()->speed = player->getSpeed();
                    if (restructured)
                    {
                        // The position and the in/out range are both in
                        // timeline time, and the timeline is about to be a
                        // different length, so neither means the same thing
                        // afterwards. What does carry over is the frame being
                        // looked at, which the media names in its own time.
                        frame = player->getTimeline()->getMediaFrame(
                            player->getCurrentTime());
                        if (!frame.has_value())
                        {
                            // Sitting in a hole, where there is no clip to name
                            // the frame. The time itself is the best guess, and
                            // under Gaps it is exactly right.
                            frame = static_cast<int64_t>(
                                player->getCurrentTime().value());
                        }
                        activeFiles.front()->currentTime.reset();
                        activeFiles.front()->inOutRange.reset();
                    }
                    else
                    {
                        activeFiles.front()->currentTime = player->getCurrentTime();
                        activeFiles.front()->inOutRange = player->getInOutRange();
                    }
                }
            }

            auto thumbnailSytem = _context->getSystem<tl::ui::ThumbnailSystem>();
            thumbnailSytem->clearCache();

            _filesUpdate(files);
            _activeUpdate(activeFiles);

            // The items are the same objects holding different things now --
            // a reload finds the frames again, so the range can have changed
            // -- and the list of them did not change, so say so.
            p.filesModel->refresh();

            if (frame.has_value())
            {
                if (auto player = p.player->get())
                {
                    // Asked against the start rather than where playback was
                    // left, which may be past the end of a timeline that has
                    // just become shorter. A frame the new timeline does not
                    // hold snaps to one it does.
                    const auto& timeRange = player->getTimeRange();
                    if (const auto time =
                        player->getTimeline()->getTimelineTime(
                            timeRange.start_time(),
                            OTIO_NS::RationalTime(
                                static_cast<double>(frame.value()),
                                timeRange.duration().rate())))
                    {
                        player->seek(time.value());
                    }
                }
            }
        }

        void App::_inputFilesInit()
        {
            FTK_P();
            if (!p.cmdLine.inputs->getList().empty())
            {
                ftk::PathOptions pathOptions;
                pathOptions.seqMaxDigits = p.settingsModel->getImageSeq().maxDigits;

                // A numbered image is opened as the sequence it is a frame
                // of, unless that is turned off. A name with a wildcard is
                // a sequence either way; see _openItems().
                const bool gatherSeq = !p.cmdLine.noSequences->found();

                // A review (".djvr") describes an entire session; open it and
                // ignore any other inputs.
                {
                    const std::filesystem::path firstPath = ftk::toFileSystem(
                        p.cmdLine.inputs->getList().front());
                    if (firstPath.extension() == models::reviewExtension())
                    {
                        openReview(firstPath);
                        return;
                    }
                }

                if (p.cmdLine.compareFileName->found())
                {
                    ftk::Path path(models::seqWildcard(p.cmdLine.compareFileName->getValue()));
                    if (path.hasSeqWildcard())
                    {
                        path = ftk::expandSeq(path, pathOptions);
                    }
                    {
                        Private::OpeningInputs opening(p.openingInputs);
                        open(
                            path,
                            ftk::Path(),
                            std::optional<ftk::RangeI64>(),
                            gatherSeq);
                    }
                    tl::CompareOptions options;
                    if (p.cmdLine.compare->found())
                    {
                        options.compare = p.cmdLine.compare->getValue();
                    }
                    if (p.cmdLine.wipeCenter->found())
                    {
                        options.wipeCenter = p.cmdLine.wipeCenter->getValue();
                    }
                    if (p.cmdLine.wipeRotation->found())
                    {
                        options.wipeRotation = p.cmdLine.wipeRotation->getValue();
                    }
                    p.filesModel->setCompareOptions(options);
                    p.filesModel->setB(0, true);
                }

                std::string audioFileName;
                if (p.cmdLine.audioFileName->found())
                {
                    audioFileName = p.cmdLine.audioFileName->getValue();
                }

                std::optional<ftk::RangeI64> frameRange;
                if (p.cmdLine.frameRange->found())
                {
                    frameRange = models::parseFrameRange(p.cmdLine.frameRange->getValue());
                }

                std::vector<ftk::Path> paths;
                for (const auto& input : p.cmdLine.inputs->getList())
                {
                    ftk::Path path(models::seqWildcard(input));
                    if (path.hasSeqWildcard())
                    {
                        path = ftk::expandSeq(path, pathOptions);
                    }
                    paths.push_back(path);
                }

                // Opened as one change: a file becomes the current one
                // as it is added, and the current file is the one that
                // gets read, so opening them one at a time would read
                // every one of them on the way to the last.
                const size_t filesBefore = p.filesModel->getFiles().size();
                {
                    Private::OpeningInputs opening(p.openingInputs);
                    open(paths, ftk::Path(audioFileName), frameRange, gatherSeq);
                }
                if (p.cmdLine.mediaReference->found())
                {
                    // Set on each file rather than on the player, so that it
                    // stays with the file. One that has not been opened yet
                    // is checked when it is.
                    const std::string key = p.cmdLine.mediaReference->getValue();
                    const auto& files = p.filesModel->getFiles();
                    for (size_t i = filesBefore; i < files.size(); ++i)
                    {
                        const auto& item = files[i];
                        if (!item->mediaReferenceKeysKnown)
                        {
                            p.filesModel->setMediaReferenceKey(item, key);
                        }
                        else if (const auto found = models::findMediaReferenceKey(*item, key))
                        {
                            p.filesModel->setMediaReferenceKey(item, found.value());
                        }
                        else
                        {
                            _mediaReferenceWarning(*item, key);
                        }
                    }
                }

                if (auto player = p.player->get())
                {
                    if (p.cmdLine.speed->found())
                    {
                        player->setSpeed(p.cmdLine.speed->getValue());
                    }
                    // The times given are the file's own, at its rate rather
                    // than the speed it is played at: frame 100 is the same
                    // frame at any speed.
                    const double rate = player->getTimeRange().duration().rate();
                    const tl::TimeUnits timeUnits = p.timeUnitsModel->getTimeUnits();

                    if (p.cmdLine.inPoint->found())
                    {
                        const auto inOutRange = OTIO_NS::TimeRange::range_from_start_end_time_inclusive(
                            models::parseTime(
                                "in point",
                                p.cmdLine.inPoint->getValue(),
                                rate,
                                timeUnits),
                            player->getInOutRange().end_time_inclusive());
                        player->setInOutRange(inOutRange);
                        player->seek(inOutRange.start_time());
                    }
                    if (p.cmdLine.outPoint->found())
                    {
                        const auto inOutRange = OTIO_NS::TimeRange::range_from_start_end_time_inclusive(
                            player->getInOutRange().start_time(),
                            models::parseTime(
                                "out point",
                                p.cmdLine.outPoint->getValue(),
                                rate,
                                timeUnits));
                        player->setInOutRange(inOutRange);
                        player->seek(inOutRange.start_time());
                    }
                    if (p.cmdLine.seek->found())
                    {
                        player->seek(models::parseTime(
                            "seek time",
                            p.cmdLine.seek->getValue(),
                            rate,
                            timeUnits));
                    }
                    if (p.cmdLine.loop->found())
                    {
                        player->setLoop(p.cmdLine.loop->getValue());
                    }
                    if (p.cmdLine.playback->found())
                    {
                        player->setPlayback(p.cmdLine.playback->getValue());
                    }
                }
            }
        }

        void App::_filesUpdate(const std::vector<std::shared_ptr<models::FilesModelItem> >& files)
        {
            FTK_P();

            std::vector<std::shared_ptr<tl::Timeline> > timelines(files.size());
            for (size_t i = 0; i < files.size(); ++i)
            {
                const auto j = std::find(p.files.begin(), p.files.end(), files[i]);
                if (j != p.files.end())
                {
                    timelines[i] = p.timelines[j - p.files.begin()];
                }
            }

#if defined(__GLIBC__)
            // Closing a file frees its memory, but glibc keeps what was
            // freed in the allocator rather than returning it to the
            // system, so the process still appears to be holding it. Ask
            // for it back once the closed file's teardown has settled.
            if (files.size() < p.files.size())
            {
                if (!p.trimTimer)
                {
                    p.trimTimer = ftk::Timer::create(_context);
                }
                p.trimTimer->start(
                    std::chrono::seconds(2),
                    []
                    {
                        malloc_trim(0);
                    });
            }
#endif // __GLIBC__

            p.files = files;
            p.timelines = timelines;
            _colorModelUpdate();

            // A file that could not be opened should not sit in the tab bar
            // and the files tool as though it had.
            _closeFailedLater();
        }

        namespace
        {
            //! Refuse a picture larger than the GPU can draw. A timeline is
            //! opened whatever its clips are: one that cannot be drawn is
            //! black, and the others are shown.
            void checkSize(const ftk::Path& path, const tl::IOInfo& info)
            {
                const std::string ext = ftk::toLower(path.getExt());
                if (".otio" == ext || ".otioz" == ext)
                {
                    return;
                }
#if defined(FTK_GPU)
                const int max = ftk::gpu::isEnabled() ?
                    ftk::gpu::getMaxTextureSize() :
                    ftk::gl::getMaxTextureSize();
#else // FTK_GPU
                const int max = ftk::gl::getMaxTextureSize();
#endif // FTK_GPU
                for (const auto& video : info.video)
                {
                    if (std::max(video.size.w, video.size.h) > max)
                    {
                        throw std::runtime_error(ftk::Format(
                            "{0}x{1} is larger than the GPU can display ({2}): \"{3}\"").
                            arg(video.size.w).
                            arg(video.size.h).
                            arg(max).
                            arg(path.get()));
                    }
                }
            }
        }

        std::shared_ptr<tl::Timeline> App::_getTimeline(size_t index)
        {
            FTK_P();
            if (index >= p.files.size() || index >= p.timelines.size())
            {
                return nullptr;
            }
            if (p.timelines[index])
            {
                return p.timelines[index];
            }
            const auto& item = p.files[index];
            try
            {
                tl::Options options;
                const models::ImageSeqSettings imageSeq = p.settingsModel->getImageSeq();
                options.imageSeqAudio = imageSeq.audio;
                options.imageSeqAudioExts = imageSeq.audioExts;
                options.imageSeqAudioFileName = imageSeq.audioFileName;
                const models::OTIOSettings otio = p.settingsModel->getOTIO();
                options.spatial = otio.spatial;
                options.compat = otio.compat;
                options.ioOptions = p.settingsModel->getIOOptions();
                options.pathOptions.seqMaxDigits = imageSeq.maxDigits;
                options.readThreadCount = imageSeq.readThreadCount;
                if (item->frameStep > 1)
                {
                    options.ioOptions["SeqIO/Step"] =
                        ftk::Format("{0}").arg(item->frameStep);
                }

                // A range that was asked for is used as it is. One that was
                // not is looked for on disk again here, so that reopening
                // picks up frames rendered since -- the path holds the frames
                // that were there when it was opened, and findSeq() is what
                // goes and looks.
                ftk::Path path = item->path;
                if (!item->framesStated && !item->framesListed && path.isSeq())
                {
                    const auto seq = ftk::findSeq(path, options.pathOptions);
                    if (!seq.empty())
                    {
                        // Only when something was found: a sequence that has
                        // gone from disk keeps the range it had rather than
                        // becoming a timeline of nothing.
                        path.setSeq(seq);
                    }
                }
                item->framesListed = false;
                auto timeline = tl::Timeline::create(
                    _context,
                    path,
                    item->audioPath,
                    options);
                checkSize(item->path, timeline->getIOInfo());
                p.timelines[index] = timeline;

                // What the file turned out to be, which is worth more than
                // the information request's answer: the range here is the
                // one the timeline composed, so a still paired with an audio
                // file lasts as long as the audio.
                const std::optional<OTIO_NS::TimeRange> prevTimeRange =
                    item->timeRange;
                item->timeRange = timeline->getTimeRange();

                // An in/out range that was the whole file follows the file:
                // it was never narrowed, only saved when the file last lost
                // focus. Restoring it as it is would stop a reloaded sequence
                // at where it used to end, which reads as the reload not
                // finding the new frames at all. A narrowed range is kept;
                // those are the user's marks.
                if (item->inOutRange.has_value() &&
                    prevTimeRange.has_value() &&
                    tl::compareExact(
                        item->inOutRange.value(),
                        prevTimeRange.value()) &&
                    !tl::compareExact(
                        prevTimeRange.value(),
                        item->timeRange.value()))
                {
                    item->inOutRange.reset();
                }

                // Replaced rather than added to: a file that is reopened
                // comes back through here with its layers already listed
                // from the time before.
                item->videoLayers.clear();
                for (const auto& video : timeline->getIOInfo().video)
                {
                    item->videoLayers.push_back(video.name);
                }
                if (item->videoLayer >= item->videoLayers.size())
                {
                    item->videoLayer = 0;
                }
                item->mediaReferenceKeys = timeline->getMediaReferenceKeys();
                item->mediaReferenceKeysKnown = true;
                // Only a timeline with a choice to make has keys worth
                // listing: one whose clips all use the one reference lists
                // that reference's key, which is no choice at all.
                if (item->mediaReferenceKeys.size() < 2)
                {
                    item->mediaReferenceKeys.clear();
                }
                // A key from a review, a playlist, or the command line
                // that the file does not use.
                if (!item->mediaReferenceKey.empty())
                {
                    if (const auto found = models::findMediaReferenceKey(*item, item->mediaReferenceKey))
                    {
                        item->mediaReferenceKey = found.value();
                    }
                    else
                    {
                        _mediaReferenceWarning(*item, item->mediaReferenceKey);
                        item->mediaReferenceKey.clear();
                    }
                }
                // The item became the current file before it was opened, so
                // whatever was shown of it was shown without these. Say so
                // once the caller is done: from here is inside the update
                // that asked for the timeline.
                p.filesChanged = true;

                // What was opened and what it turned out to be. The log
                // otherwise records the systems that were created and not a
                // single thing the person at the keyboard did, so a report
                // of "it went wrong after I opened the third one" has
                // nothing to match against.
                {
                    const auto& ioInfo = timeline->getIOInfo();
                    std::string what;
                    if (!ioInfo.video.empty())
                    {
                        what = ftk::Format("{0} {1}").
                            arg(ioInfo.video[0].size).
                            arg(ioInfo.video[0].type);
                    }
                    if (ioInfo.audio.isValid())
                    {
                        what += ftk::Format("{0}{1} channels {2} {3}Hz").
                            arg(what.empty() ? "" : ", ").
                            arg(ioInfo.audio.channelCount).
                            arg(ioInfo.audio.type).
                            arg(ioInfo.audio.sampleRate);
                    }
                    _context->log(
                        "djv::app::App",
                        ftk::Format("Opened \"{0}\": {1}, {2}").
                            arg(item->path.get()).
                            arg(what.empty() ? "no video or audio" : what).
                            arg(item->timeRange.has_value() ?
                                ftk::Format("{0}").arg(*item->timeRange).str() :
                                std::string("no time range")));
                }

                ++p.filesOpened;

                // A timeline can be read perfectly and still have nothing to
                // show for some of its frames.
                if (const auto missing = missingMedia(timeline->getOTIOTimeline());
                    !missing.empty())
                {
                    _context->log(
                        "djv::app::App",
                        ftk::Format("\"{0}\": {1} of {2} clips have no media and play as black: {3}").
                            arg(item->path.get()).
                            arg(missing.size()).
                            arg(timeline->getOTIOTimeline()->find_children<OTIO_NS::Clip>().size()).
                            arg(ftk::join(missing, ", ")),
                        ftk::LogType::Warning);
                }

                // Recorded again now that it has been read, which makes
                // the file being looked at the most recent.
                p.recentFilesModel->addRecent(item->path);
                // Its directory as well, which is what the file browser
                // offers: a file opened from the command line or dropped on
                // the window never went through the browser.
                p.recentDirsModel->addRecent(ftk::Path(item->path.getDir()));
            }
            catch (const std::exception& e)
            {
                _context->log("djv::app::App", e.what(), ftk::LogType::Error);
                // Only a file that has just been opened is taken back out.
                // Reloading runs through here too, and a file that has become
                // unreadable since it was opened -- a share that went away,
                // say -- should stay put rather than disappear from the
                // session.
                if (item->newFile)
                {
                    p.recentFilesModel->removeRecent(item->path);
                    p.failedFiles.push_back(item);
                    _closeFailedLater();
                }
            }
            return p.timelines[index];
        }

        void App::_closeFailedLater()
        {
            FTK_P();
            if (p.failedFiles.empty())
            {
                return;
            }
            if (!p.closeFailedTimer)
            {
                p.closeFailedTimer = ftk::Timer::create(_context);
            }
            p.closeFailedTimer->start(
                std::chrono::milliseconds(0),
                [this] { _closeFailed(); });
        }

        void App::_closeFailed()
        {
            FTK_P();
            auto failed = p.failedFiles;
            p.failedFiles.clear();
            for (const auto& item : failed)
            {
                const auto& files = p.filesModel->getFiles();
                const auto i = std::find(files.begin(), files.end(), item);
                if (i != files.end())
                {
                    p.filesModel->close(static_cast<int>(i - files.begin()));
                }
            }
        }

        void App::_reloadUpdate(const std::shared_ptr<models::FilesModelItem>& item)
        {
            FTK_P();
            if (!item)
            {
                return;
            }

            // Keep where playback had got to. _activeUpdate saves this for a
            // file that is losing focus, which this one is not.
            if (!p.activeFiles.empty() && p.activeFiles.front() == item)
            {
                if (auto player = p.player->get())
                {
                    item->speed = player->getSpeed();
                    item->currentTime = player->getCurrentTime();
                }
            }
            if (item->path.getFrames().has_value() &&
                item->currentTime.has_value())
            {
                const ftk::RangeI64& frames = item->path.getFrames().value();
                item->currentTime = OTIO_NS::RationalTime(
                    ftk::clamp(
                        item->currentTime->value(),
                        static_cast<double>(frames.min()),
                        static_cast<double>(frames.max())),
                    item->currentTime->rate());
            }

            const auto i = std::find(p.files.begin(), p.files.end(), item);
            if (i != p.files.end())
            {
                p.timelines[i - p.files.begin()].reset();
            }

            // Both updates decide what can be kept by comparing item
            // pointers, and the pointer has not changed, so the timeline and
            // the player it belongs to have to be taken out of the way first.
            p.activeFiles.clear();
            _filesUpdate(p.filesModel->getFiles());
            _activeUpdate(p.filesModel->getActive());

            // The item is the same object holding different things now -- its
            // range and its layers were filled in by the update above -- and
            // the list of them never changed, so say so, or the tools go on
            // showing what was there before the file was reopened.
            p.filesModel->refresh();
        }

        void App::_activeUpdate(const std::vector<std::shared_ptr<models::FilesModelItem> >& activeFiles)
        {
            FTK_P();

            if (!p.activeFiles.empty())
            {
                if (auto player = p.player->get())
                {
                    p.activeFiles.front()->speed = player->getSpeed();
                    p.activeFiles.front()->currentTime = player->getCurrentTime();
                    p.activeFiles.front()->inOutRange = player->getInOutRange();
                }
            }

            std::shared_ptr<tl::Player> player;
            if (!activeFiles.empty())
            {
                if (!p.activeFiles.empty() && activeFiles[0] == p.activeFiles[0])
                {
                    player = p.player->get();
                }
                else
                {
                    auto i = std::find(p.files.begin(), p.files.end(), activeFiles[0]);
                    if (i != p.files.end())
                    {
                        if (auto timeline = _getTimeline(i - p.files.begin()))
                        {
                            try
                            {
                                tl::PlayerOptions playerOptions;
                                playerOptions.audioDevice = p.audioModel->getDevice();
                                playerOptions.cache = p.settingsModel->getCache();
                                playerOptions.audioBufferFrameCount =
                                    p.settingsModel->getAudio().bufferFrameCount;
#if defined(__APPLE__) && TARGET_OS_IPHONE
                                // A second of cache before the clock runs,
                                // at the start and after a seek: the picture
                                // moves when it does, rather than standing
                                // while the playhead runs ahead of a reader
                                // that cannot keep up. Running, such a
                                // reader drops frames instead.
                                playerOptions.preroll = 1.F;
#endif // TARGET_OS_IPHONE
                                player = tl::Player::create(_context, timeline, playerOptions);
                            }
                            catch (const std::exception& e)
                            {
                                _context->log("djv::app::App", e.what(), ftk::LogType::Error);
                            }
                        }
                    }
                }
            }
            if (player)
            {
                player->setPlayEveryFrame(
                    p.settingsModel->getPlayback().playEveryFrame);
                // What is for playing alone, the size pictures are decoded
                // at, is the player's and not the timeline's: an export
                // and a thumbnail read the timeline at its own size.
                player->setIOOptions(p.settingsModel->getPlayerIOOptions());
                const double speed = activeFiles.front()->speed;
                if (speed >= 0.0)
                {
                    player->setSpeed(speed);
                }
                // Copied rather than referenced: the calls below are observed
                // back into the item they came from.
                const std::optional<OTIO_NS::TimeRange> inOutRange =
                    activeFiles.front()->inOutRange;
                if (inOutRange.has_value())
                {
                    player->setInOutRange(*inOutRange);
                }
                const std::optional<OTIO_NS::RationalTime> currentTime =
                    activeFiles.front()->currentTime;
                if (currentTime.has_value())
                {
                    player->seek(*currentTime);
                }
                std::vector<std::shared_ptr<tl::Timeline> > compare;
                for (size_t i = 1; i < activeFiles.size(); ++i)
                {
                    auto j = std::find(p.files.begin(), p.files.end(), activeFiles[i]);
                    if (j != p.files.end())
                    {
                        if (auto timeline = _getTimeline(j - p.files.begin()))
                        {
                            compare.push_back(timeline);
                        }
                    }
                }
                player->setCompare(compare);
                player->setCompareTime(p.filesModel->getCompareTime());
                if (p.settingsModel->getPlayback().startPlayback &&
                    activeFiles.front()->newFile)
                {
                    player->forward();
                }
            }

            for (auto& file : p.files)
            {
                file->newFile = false;
            }

            p.activeFiles = activeFiles;
            // Before the old one goes: dropped frames are counted by the
            // player, and a session that switched files would otherwise end
            // reporting only the last one's.
            if (auto previous = p.player->get(); previous && previous != player)
            {
                p.droppedFrames += previous->getDroppedFrames();
            }
            // Timecode is drop frame where the file's says so (#922). Before
            // the player change, so the times shown for it are right first.
            bool dropFrame = false;
            if (player)
            {
                const ftk::ImageTags& tags = player->getIOInfo().tags;
                const auto i = tags.find("timecode");
                dropFrame = i != tags.end() && tl::isDropFrame(i->second);
            }
            p.timeUnitsModel->setDropFrame(dropFrame);
            // And where its times count from, for showing them from zero.
            p.timeUnitsModel->setStart(player ?
                std::optional<OTIO_NS::RationalTime>(player->getTimeRange().start_time()) :
                std::nullopt);
            // And where its frames are, for the markers and the drawings.
            _timeMapUpdate(player);
            // The drawings marked on the timeline are those of the files
            // showing.
            _markersUpdate();
            p.player->setIfChanged(player);
            p.reloading = false;

            // A file that is not being shown keeps its timeline, so coming
            // back to it does not open it again, but not its readers: each
            // holds a decoder, about half a gigabyte for a UHD movie. After
            // the player change, so the player that was reading them is gone.
            for (size_t i = 0; i < p.files.size() && i < p.timelines.size(); ++i)
            {
                if (p.timelines[i] &&
                    std::find(activeFiles.begin(), activeFiles.end(), p.files[i]) == activeFiles.end())
                {
                    p.timelines[i]->closeReaders();
                }
            }
            _colorModelUpdate();

            _layersUpdate(p.filesModel->observeLayers()->get());
            _mediaReferenceKeysUpdate(p.filesModel->observeMediaReferenceKeys()->get());
            _audioUpdate();

            // Opening a timeline above filled in what its item holds -- the
            // frame range and the layers -- and the list of items did not
            // change, so nothing else says so. Announced from here rather
            // than from where it was filled in, which is partway through
            // this update.
            if (p.filesChanged)
            {
                p.filesChanged = false;
                p.filesModel->refresh();
            }
        }

        void App::_layersUpdate(const std::vector<int>& value)
        {
            FTK_P();
            if (auto player = p.player->get())
            {
                int videoLayer = 0;
                std::vector<int> compareVideoLayers;
                if (!value.empty() && value.size() == p.files.size() && !p.activeFiles.empty())
                {
                    auto i = std::find(p.files.begin(), p.files.end(), p.activeFiles.front());
                    if (i != p.files.end())
                    {
                        videoLayer = value[i - p.files.begin()];
                    }
                    for (size_t j = 1; j < p.activeFiles.size(); ++j)
                    {
                        i = std::find(p.files.begin(), p.files.end(), p.activeFiles[j]);
                        if (i != p.files.end())
                        {
                            compareVideoLayers.push_back(value[i - p.files.begin()]);
                        }
                    }
                }
                player->setVideoLayer(videoLayer);
                player->setCompareVideoLayers(compareVideoLayers);
            }
        }

        void App::_mediaReferenceWarning(
            const models::FilesModelItem& item,
            const std::string& key)
        {
            // A warning so the status bar shows it: the file is shown as
            // authored, which is not what was asked for.
            std::vector<std::string> names;
            for (const auto& i : item.mediaReferenceKeys)
            {
                names.push_back(models::getMediaReferenceLabel(i));
            }
            _context->log(
                "djv::app::App",
                names.empty() ?
                    ftk::Format("{0}: no media reference \"{1}\"; it has only the one").
                        arg(item.path.getFileName()).
                        arg(key).str() :
                    ftk::Format("{0}: no media reference \"{1}\"; it has {2}").
                        arg(item.path.getFileName()).
                        arg(key).
                        arg(ftk::join(names, ", ")).str(),
                ftk::LogType::Warning);
        }

        void App::_mediaReferenceKeysUpdate(const std::vector<std::string>& value)
        {
            FTK_P();
            if (auto player = p.player->get())
            {
                // The same way as the layers: the "A" file's key for the
                // player, and each "B" file's own for its comparison.
                std::string key;
                std::vector<std::string> compareKeys;
                if (value.size() == p.files.size() && !p.activeFiles.empty())
                {
                    auto i = std::find(p.files.begin(), p.files.end(), p.activeFiles.front());
                    if (i != p.files.end())
                    {
                        key = value[i - p.files.begin()];
                    }
                    for (size_t j = 1; j < p.activeFiles.size(); ++j)
                    {
                        i = std::find(p.files.begin(), p.files.end(), p.activeFiles[j]);
                        if (i != p.files.end())
                        {
                            compareKeys.push_back(value[i - p.files.begin()]);
                        }
                    }
                }
                player->setMediaReferenceKey(key);
                player->setCompareMediaReferenceKeys(compareKeys);
            }
        }
    }
}
