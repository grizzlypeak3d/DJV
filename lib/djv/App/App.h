// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/Models/Export.h>
#include <djv/Models/SettingsModel.h>

#include <tlRender/Timeline/Player.h>

#include <ftk/UI/App.h>
#include <ftk/Core/ObservableList.h>

// Whole, not forward declared: detectCuts() has a json default argument.
#include <nlohmann/json.hpp>

#include <filesystem>
#include <functional>
#include <optional>

namespace ftk
{
    class ICmdLineOption;
    class Settings;
    class SysLogModel;

    enum class FileBrowserMode;
}

namespace djv
{
    namespace models
    {
        struct FilesModelItem;
        struct Review;

        class AnnotationsModel;
        class AppInfoModel;
        class ExportQueue;
        class AudioModel;
        class ColorModel;
        class ColorTabsModel;
        class DisplaysModel;
        class CommandsModel;
        class DrawModel;
        class FilesModel;
        class MarkersModel;
        class RecentFilesModel;
        class TimeUnitsModel;
        class ToolsModel;
        class ViewportModel;
    }

    namespace ui
    {
        class StatusIndicator;
    }

    //! DJV Application
    namespace app
    {
        class MainWindow;
        class ToolWidgetFactory;

        //! Application.
        class DJV_APP_API_TYPE App : public ftk::App
        {
            FTK_NON_COPYABLE(App);

        protected:
            //! The trailing options are a derived application's own, added
            //! to this one's. Without them a suite application has nowhere
            //! to register an option: the list here is fixed, and anything
            //! it does not know falls through to the inputs argument.
            DJV_APP_API void _init(
                const std::shared_ptr<ftk::Context>&,
                std::vector<std::string>&,
                const std::shared_ptr<models::AppInfoModel>&,
                const std::vector<std::shared_ptr<ftk::ICmdLineOption> >& = {});

            DJV_APP_API App();

        public:
            DJV_APP_API ~App();

            //! Create a new application.
            DJV_APP_API static std::shared_ptr<App> create(
                const std::shared_ptr<ftk::Context>&,
                std::vector<std::string>&,
                const std::shared_ptr<models::AppInfoModel>& = nullptr);

            //! Get the application information model.
            DJV_APP_API const std::shared_ptr<models::AppInfoModel>& getAppInfoModel() const;

            //! Get the settings model.
            DJV_APP_API const std::shared_ptr<models::SettingsModel>& getSettingsModel() const;

            //! Get the system log model.
            DJV_APP_API const std::shared_ptr<ftk::SysLogModel>& getSysLogModel() const;

            //! Get the time units model.
            DJV_APP_API const std::shared_ptr<models::TimeUnitsModel>& getTimeUnitsModel() const;

            //! Get the files model.
            DJV_APP_API const std::shared_ptr<models::FilesModel>& getFilesModel() const;

            //! Get the recent files model.
            DJV_APP_API const std::shared_ptr<models::RecentFilesModel>& getRecentFilesModel() const;

            //! Get the color model.
            DJV_APP_API const std::shared_ptr<models::ColorModel>& getColorModel() const;

            //! Get the color tabs model.
            DJV_APP_API const std::shared_ptr<models::ColorTabsModel>& getColorTabsModel() const;

            //! Get the displays model: the secondary window's monitor and
            //! color.
            DJV_APP_API const std::shared_ptr<models::DisplaysModel>& getDisplaysModel() const;

            //! Get the viewport model.
            DJV_APP_API const std::shared_ptr<models::ViewportModel>& getViewportModel() const;

            //! Get the audio model.
            DJV_APP_API const std::shared_ptr<models::AudioModel>& getAudioModel() const;

            //! Get the tools model.
            DJV_APP_API const std::shared_ptr<models::ToolsModel>& getToolsModel() const;

            //! Get the commands model.
            DJV_APP_API const std::shared_ptr<models::CommandsModel>& getCommandsModel() const;

            //! Get the review markers model.
            DJV_APP_API const std::shared_ptr<models::MarkersModel>& getMarkersModel() const;

            //! Get the review annotations model.
            DJV_APP_API const std::shared_ptr<models::AnnotationsModel>& getAnnotationsModel() const;

            //! Get the export queue.
            DJV_APP_API const std::shared_ptr<models::ExportQueue>& getExportQueue() const;

            //! Ask before quitting while exports are running, cancel them if
            //! the answer is to quit, and then ask about the review as
            //! confirmClose() does.
            void confirmExit(const std::function<void()>& onProceed);


            //! Get the drawing state model.
            DJV_APP_API const std::shared_ptr<models::DrawModel>& getDrawModel() const;

            //! Observe the frames that carry a note or a drawing, sorted and
            //! deduplicated.
            //!
            //! The timeline draws them as markers and the playback bar jumps
            //! between them, so both read the same list.
            std::shared_ptr<ftk::IObservableList<int> > observeReviewMarkers() const;

            //! Seek to the review marker after (or before) the current frame,
            //! wrapping around at the ends. Does nothing without a marker.
            void seekReviewMarker(bool next);

            //! Find the cuts in the current file and mark each one, on a
            //! thread of its own with a progress dialog (see DetectCuts).
            //! Without arguments, as from the menu, a dialog asks first what
            //! the markers are called and their color; with an object, it
            //! runs straight away, with its "Name" and "Color" or else the
            //! ones last chosen.
            DJV_APP_API void detectCuts(const nlohmann::json& = nlohmann::json());

            //! Get whether the setup dialog should be hidden. The setup
            //! dialog is hidden by the "-hideSetup" command line flag, by
            //! automation (the "-command" and "-listCommands" flags), and
            //! during screenshot capture.
            DJV_APP_API bool getHideSetup() const;

            //! Open a file.
            //!
            //! The frame range, when given, is the range an image sequence is
            //! meant to cover, which need not be the frames on disk: a render
            //! in progress is watched over the range it will have when it
            //! finishes. It applies to the first file opened, since a
            //! directory holds sequences that each have their own.
            //!
            //! Set gatherSeq to false to open the file named rather than the
            //! sequence it belongs to. A path cannot say which is meant -- a
            //! frame parsed out of a file name looks exactly like a range of
            //! one -- so it is the caller that knows: a browser listing the
            //! frames one by one, or a recent file, is naming the file.
            DJV_APP_API void open(
                const ftk::Path& path,
                const ftk::Path& audioPath = ftk::Path(),
                const std::optional<ftk::RangeI64>& frames = std::optional<ftk::RangeI64>(),
                bool gatherSeq = true);

            //! Open several files as one change. Opening them one at a time
            //! would make each of them the current file on the way to the
            //! last, and the current file is what gets read.
            DJV_APP_API void open(
                const std::vector<ftk::Path>& paths,
                const ftk::Path& audioPath = ftk::Path(),
                const std::optional<ftk::RangeI64>& frames = std::optional<ftk::RangeI64>(),
                bool gatherSeq = true);

            //! Open a file dialog.
            DJV_APP_API void openDialog();

            //! Open a file and separate audio file dialog.
            DJV_APP_API void openSeparateAudioDialog();

            //! Open a playlist: the file list, not a timeline. A playlist
            //! DJV saved opens this way from open() too; any other ".otio"
            //! given to open() plays as a timeline in one tab, and this
            //! expands it into the file list instead.
            DJV_APP_API void openPlaylist(const ftk::Path&);

            //! Open a playlist dialog.
            DJV_APP_API void openPlaylistDialog();

            //! Save the file list as a playlist.
            DJV_APP_API void savePlaylist(const ftk::Path&);

            //! Save a playlist dialog.
            DJV_APP_API void savePlaylistDialog();

            //! Close a file: the one given, or the current one.
            //!
            //! The last file takes the review with it. A review is about its
            //! files, so one with none left has nothing to be about, and its
            //! notes and drawings would otherwise sit in the document
            //! pointing at frames that are no longer there. Unsaved feedback
            //! is asked about first, the same as closing the review from the
            //! menu; the file itself stays in the recent list either way.
            DJV_APP_API void closeFile(int index = -1);

            //! Close every file, which is to say close the review.
            DJV_APP_API void closeAllFiles();

            //! \name Reviews
            //! A review (".djvr") is a saved session: the open files, the active
            //! tab, the comparison setup, and the viewport, color and interface
            //! state, together with its notes and drawings.
            ///@{

            //! Open a review, replacing the current session.
            void openReview(const std::filesystem::path&);

            //! Open a review file dialog.
            void openReviewDialog();

            //! Open the color reset dialog: which sections of the color
            //! settings to return to their defaults.
            DJV_APP_API void colorResetDialog();

            //! Open a file or directory from the recent files.
            DJV_APP_API void openRecent(const ftk::Path&);

            //! Open the recent files dialog: the recent files as a list to
            //! search and open from, and where the recent lists are
            //! cleared.
            DJV_APP_API void recentFilesDialog();

            //! Forget the recent files, playlists, reviews and
            //! directories.
            DJV_APP_API void clearRecent();

            //! Save the current session to the active review, prompting for a
            //! location if none is set.
            void saveReview();

            //! Save the current session to the given review path.
            void saveReview(const std::filesystem::path&);

            //! Save the current session to a new review, always prompting.
            void saveReviewAs();

            //! Import a timeline as a review, asking which: it becomes the
            //! review's "A" by reference and its markers become feedback.
            void importReviewDialog();

            //! Export the review's markers to an OTIO file, asking where.
            void exportReviewMarkers();

            //! Close the current review and reset to the empty startup state,
            //! prompting to save first if there are unsaved changes.
            void closeReview();

            //! Get the path of the active review, or empty if none.
            const std::filesystem::path& getReviewPath() const;

            //! Get the recent reviews model.
            const std::shared_ptr<models::RecentFilesModel>& getRecentReviewsModel() const;

            //! Get the recent playlists model.
            DJV_APP_API const std::shared_ptr<models::RecentFilesModel>& getRecentPlaylistsModel() const;

            //! If the review has unsaved changes, prompt the user to save,
            //! discard, or cancel; otherwise proceed immediately. The proceed
            //! callback runs when it is safe to close.
            void confirmClose(const std::function<void()>& onProceed);

            //! Quit asks about unsaved review changes first: this override is
            //! what the window system's quit (e.g. Command-Q) reaches.
            DJV_APP_API void exit() override;

            ///@}

            //! Reload the active files.
            DJV_APP_API void reload();

            //! Write a still of the current frame, as the viewport shows it,
            //! into the Export tool's directory in its image format, named
            //! after the file and the time (models::getStillFileName()).
            //! Returns the path written; throws when it cannot.
            DJV_APP_API std::string exportStill();

            //! Observe the timeline player.
            DJV_APP_API std::shared_ptr<ftk::IObservable<std::shared_ptr<tl::Player> > > observePlayer() const;

            //! Get the tool widget factory.
            DJV_APP_API const std::shared_ptr<ToolWidgetFactory>& getToolWidgetFactory() const;

            //! Create the status indicator.
            DJV_APP_API virtual std::shared_ptr<ui::StatusIndicator> createIndicator();

            //! Whether the first start's tour may be shown when the main
            //! window is made. True by default. An application with
            //! something to settle first -- a question that has to be
            //! answered before anything else -- returns false and calls
            //! MainWindow::showFirstStart() once it is settled, so the two
            //! are not on screen together, and a first run that ends before
            //! then still has its tour to come.
            DJV_APP_API virtual bool isSetupReady() const;

            //! Get the main window.
            DJV_APP_API const std::shared_ptr<MainWindow>& getMainWindow() const;

            //! Observe whether the secondary window is active.
            DJV_APP_API std::shared_ptr<ftk::IObservable<bool> > observeSecondaryWindow() const;

            //! Set whether the secondary window is active.
            DJV_APP_API void setSecondaryWindow(bool);

            //! Get system information.
            DJV_APP_API std::vector<std::string> getSysInfo() const;

            DJV_APP_API void run() override;

        protected:
            DJV_APP_API virtual void _modelsInit();
            DJV_APP_API virtual void _observersInit();
            DJV_APP_API virtual void _inputFilesInit();
            DJV_APP_API virtual void _uiInit();
            DJV_APP_API virtual void _mainWindowInit();

            DJV_APP_API std::shared_ptr<ftk::Capture> _createCapture(
                const std::filesystem::path& manifest,
                const std::string& shotId,
                const std::filesystem::path& outputDir) override;

            void _setAudioDeviceMute(bool);

            DJV_APP_API virtual void _viewUpdate(const ftk::V2I& pos, double zoom, bool frame);

            //! Add to the live model state that Debug/State writes. The base
            //! class puts in the models it owns; an application with models
            //! of its own adds them here.
            DJV_APP_API virtual void _debugState(nlohmann::json&);

        private:
            void _debugStateCommand(const nlohmann::json&);
            void _exportMovieCommand(const nlohmann::json&);
            void _saveSettings();
            void _closeFailed();
            void _secondaryWindowOpen(bool);
            void _secondaryWindowRestore();
            void _secondaryWindowCreate(int screen, const ftk::Size2I&, bool fullScreen);
            void _secondaryMonitorUpdate();
            void _filesUpdate(const std::vector<std::shared_ptr<models::FilesModelItem> >&);
            void _activeUpdate(const std::vector<std::shared_ptr<models::FilesModelItem> >&);
            // The timeline for a file in the list, opened the first time
            // it is asked for: only the current file and the files compared
            // with it need one.
            std::shared_ptr<tl::Timeline> _getTimeline(size_t index);
            // The files a path names, without adding them to the model, so
            // that several paths can be added together.
            std::vector<std::shared_ptr<models::FilesModelItem> > _openItems(
                const ftk::Path& path,
                const ftk::Path& audioPath,
                const std::optional<ftk::RangeI64>& frames,
                bool gatherSeq);
            // Close the files that could not be read, on a later tick.
            void _closeFailedLater();
            void _colorModelUpdate();
            // Reopen the active files. When the timeline is about to be a
            // different shape, the position and the in/out range cannot be
            // carried over as they are, since both are in timeline time.
            void _reload(bool restructured);
            void _reloadUpdate(const std::shared_ptr<models::FilesModelItem>&);
            void _layersUpdate(const std::vector<int>&);
            void _mediaReferenceKeysUpdate(const std::vector<std::string>&);
            void _mediaReferenceWarning(const models::FilesModelItem&, const std::string&);
            void _audioUpdate();

            void _reviewFileDialog(
                ftk::FileBrowserMode,
                const std::string& title,
                const std::function<void(const std::filesystem::path&)>&);
            void _saveReviewAs(const std::function<void()>& onSaved);
            models::Review _buildReview(const std::filesystem::path& base);
            void _applyReview(
                const models::Review&,
                const std::filesystem::path& base,
                const std::filesystem::path& reviewPath,
                const std::filesystem::path& substituteRoot);
            void _logUnreadSections(
                const models::Review&,
                const std::filesystem::path& reviewPath);
            void _closeReview();
            //! Where the previous run's log was moved to; see ftk::App.
            std::filesystem::path _previousLogPath() const;
            //! What the session amounted to, written to the log as it ends.
            void _openDialog(const std::filesystem::path&, bool builtIn);
            //! On a tablet a timeline or review refers to media, and a
            //! frame to the rest of its sequence, that the system has not
            //! granted: the file's folder is asked for first, and the
            //! continuation runs after, or at once where nothing is needed.
            void _withMediaFolder(
                const std::vector<ftk::Path>&,
                const std::function<void(void)>&);
            void _logSessionSummary();
            void _importReviewTimeline(const std::filesystem::path&);
            void _exportReviewMarkers(const std::filesystem::path&);
            void _applyReviewView();

            std::filesystem::path _autosavePath();
            void _writeAutosave();
            void _deleteAutosave();
            void _recoverAutosave();
            void _markModified();
            void _timeMapUpdate(const std::shared_ptr<tl::Player>&);
            void _updateWindowTitle();
            void _markersUpdate();
            void _timelineMarkersUpdate();

            FTK_PRIVATE();
        };
    }
}
