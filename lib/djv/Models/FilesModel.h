// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <tlRender/Timeline/CompareOptions.h>

#include <opentimelineio/anyDictionary.h>

#include <ftk/Core/ObservableList.h>
#include <ftk/Core/Observable.h>
#include <ftk/Core/Path.h>

#include <optional>

namespace ftk
{
    class Settings;
}

namespace djv
{
    namespace models
    {
        //! Files model item.
        struct DJV_MODELS_API_TYPE FilesModelItem
        {
            //! Stable, unique identifier. Assigned when the file is opened so
            //! that reviews and annotations can reference the file by identity
            //! rather than by list index. See models::generateId().
            std::string              id;

            //! The file's path.
            ftk::Path                path;
            //! A separate audio file played with it, as File > Open With Audio
            //! opens one; empty for none.
            ftk::Path                audioPath;

            //! The names of the file's video layers, filled in when it is
            //! opened.
            std::vector<std::string> videoLayers;
            //! The video layer shown, an index into the layers.
            size_t                   videoLayer  = 0;

            //! The media reference keys the file's clips use, from an OTIO
            //! timeline whose clips carry several versions of their media
            //! (e.g., "Full" and "Proxy"). Filled in when the file is opened.
            std::vector<std::string> mediaReferenceKeys;

            //! Whether the keys above are known, which is once the file has
            //! been opened. Until then a key cannot be checked.
            bool                     mediaReferenceKeysKnown = false;

            //! The media reference key the file is read with. Empty, the
            //! default, leaves each clip on the reference it was authored
            //! with.
            std::string              mediaReferenceKey;

            //! The audio channel to play, or -1 for all of the channels.
            int                      audioChannel = -1;

            //! The playback speed, in frames per second, when the file last
            //! lost focus. Negative until then, and the file plays at its own
            //! speed.
            double                   speed       = -1.0;

            //! Where playback had got to, and the in/out points, when the
            //! file last lost focus. Unset until it has been played.
            std::optional<OTIO_NS::RationalTime> currentTime;
            //! The in/out points, kept the same way as the current time.
            std::optional<OTIO_NS::TimeRange>    inOutRange;

            //! The range the file turned out to have when it was opened. For
            //! an image sequence this is the frames that were found, which
            //! the path does not carry when it names a single file. Unset
            //! until the file has been opened.
            std::optional<OTIO_NS::TimeRange>    timeRange;

            //! Whether the range on the path was asked for rather than found.
            //! A stated range is used as it is; an unstated one is looked for
            //! on disk each time the file is opened, so that frames rendered
            //! since last time are picked up.
            bool                     framesStated = false;

            //! The step an image sequence is read with: of ten, every tenth
            //! frame from its first is the sequence's and the frames between
            //! are left out, as missing frames are. One reads them all.
            int                      frameStep = 1;

            //! Whether the frames on the path were just listed from disk,
            //! as the item was made: the first timeline takes them as they
            //! are rather than listing the directory a second time, which on
            //! a network share is seconds. Cleared once used, so a reopen
            //! looks again.
            bool                     framesListed = false;

            //! Whether the file has just been opened and not yet been the
            //! current file. Playback starts on a new file when the playback
            //! settings say so.
            bool                     newFile = true;

            //! Metadata carried from the playlist clip this item came from,
            //! and written back out when a playlist is saved, so what another
            //! application put on the clip survives a pass through DJV. DJV's
            //! own state lives in the fields above, never in here.
            OTIO_NS::AnyDictionary   metadata;
        };

        //! The frame in the frame store, to compare against (Compare >
        //! Store Frame): the frame, and what it is, the file and the time,
        //! for saying so. Kept as decoded, so the color settings apply to it
        //! as they do to A.
        struct DJV_MODELS_API_TYPE StoredFrame
        {
            tl::VideoFrame frame;
            std::string    label;

            bool operator == (const StoredFrame&) const = default;
        };

        //! Files model: the open files, the "A" file, which is the current one,
        //! and the "B" files it is compared with.
        class DJV_MODELS_API_TYPE FilesModel : public std::enable_shared_from_this<FilesModel>
        {
            FTK_NON_COPYABLE(FilesModel);

        protected:
            void _init(const std::shared_ptr<ftk::Settings>&);

            FilesModel();

        public:
            DJV_MODELS_API ~FilesModel();

            //! Create a new model.
            DJV_MODELS_API static std::shared_ptr<FilesModel> create(
                const std::shared_ptr<ftk::Settings>&);

            //! Save the settings.
            DJV_MODELS_API void save();

            //! Get the files.
            DJV_MODELS_API const std::vector<std::shared_ptr<FilesModelItem> >& getFiles() const;

            //! Observe the files.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<std::shared_ptr<FilesModelItem> > > observeFiles() const;

            //! Get the "A" file.
            DJV_MODELS_API const std::shared_ptr<FilesModelItem>& getA() const;

            //! Observe the "A" file.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<std::shared_ptr<FilesModelItem> > > observeA() const;

            //! Get the "A" file index.
            DJV_MODELS_API int getAIndex() const;

            //! Observe the "A" file index.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<int> > observeAIndex() const;

            //! Get the "B" files.
            DJV_MODELS_API const std::vector<std::shared_ptr<FilesModelItem> >& getB() const;

            //! Observe the "B" files.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<std::shared_ptr<FilesModelItem> > > observeB() const;

            //! Get the "B" file indexes.
            DJV_MODELS_API const std::vector<int>& getBIndexes() const;

            //! Observe the "B" file indexes.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<int> > observeBIndexes() const;

            //! Get the active files. The active files are the "A" file and
            //! "B" files.
            DJV_MODELS_API const std::vector<std::shared_ptr<FilesModelItem> >& getActive() const;

            //! Observe the active files. The active files are the "A" file
            //! and "B" files.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<std::shared_ptr<FilesModelItem> > > observeActive() const;

            //! Add a file.
            DJV_MODELS_API void add(const std::shared_ptr<FilesModelItem>&);

            //! Add files together, with the "A" file changing once at the
            //! end. Adding a list one file at a time would make each of them
            //! "A" along the way, and everything watching would open each of
            //! them along the way too.
            DJV_MODELS_API void add(const std::vector<std::shared_ptr<FilesModelItem> >&);

            //! Move a file so it ends at the given index. The "A" and "B"
            //! choices follow the file: reordering changes where things are,
            //! not what is being looked at.
            DJV_MODELS_API void move(int from, int to);

            //! Close the current "A" file.
            DJV_MODELS_API void close();

            //! Close the given file.
            DJV_MODELS_API void close(int);

            //! Close all the files.
            DJV_MODELS_API void closeAll();

            //! Set the "A" file.
            DJV_MODELS_API void setA(int index);

            //! Set the "B" files.
            DJV_MODELS_API void setB(int index, bool);

            //! Toggle a "B" file.
            DJV_MODELS_API void toggleB(int index);

            //! Clear the "B" files.
            DJV_MODELS_API void clearB();

            //! Set the "A" file to the first file.
            DJV_MODELS_API void first();

            //! Set the "A" file to the last file.
            DJV_MODELS_API void last();

            //! Set the "A" file to the next file.
            DJV_MODELS_API void next();

            //! Set the "A" file to the previous file.
            DJV_MODELS_API void prev();

            //! Set the "B" file to the first file.
            DJV_MODELS_API void firstB();

            //! Set the "B" file to the last file.
            DJV_MODELS_API void lastB();

            //! Set the "B" file to the next file.
            DJV_MODELS_API void nextB();

            //! Set the "B" file to the previous file.
            DJV_MODELS_API void prevB();

            //! Observe the layers.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<int> > observeLayers() const;

            //! Set a layer.
            DJV_MODELS_API void setLayer(const std::shared_ptr<FilesModelItem>&, int layer);

            //! Observe the media reference key of each file, in order.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<std::string> > observeMediaReferenceKeys() const;

            //! Set a file's media reference key; empty for the references the
            //! clips were authored with. A key the file does not use is
            //! ignored. A file that has not been opened yet has no keys to
            //! check against, so any key is taken, and checked when it opens
            //! (see FilesModelItem::mediaReferenceKeysKnown).
            DJV_MODELS_API void setMediaReferenceKey(
                const std::shared_ptr<FilesModelItem>&,
                const std::string&);

            //! Set the "A" file to its next media reference key. The empty
            //! key is not part of the cycle; it is chosen from the menu.
            DJV_MODELS_API void nextMediaReferenceKey();

            //! Set the frame range of an image sequence. This is the range the
            //! sequence is meant to cover, which need not be the frames that
            //! are on disk: a render in progress is watched over the range it
            //! will have when it finishes. The file is reopened, since
            //! everything about a timeline is derived from its path.
            DJV_MODELS_API void setFrames(
                const std::shared_ptr<FilesModelItem>&,
                const ftk::RangeI64&);

            //! Observe files that have to be reopened.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<std::shared_ptr<FilesModelItem> > > observeReload() const;

            //! Announce the files again, for a change to what an item holds
            //! rather than to which items there are. The items are shared and
            //! written to in place -- the frame range and the layers are
            //! filled in once the file has been opened -- and the list itself
            //! does not change when they are, so nothing else says so.
            //!
            //! The "A" file is announced again too, for the observers that
            //! take it directly rather than through the list.
            DJV_MODELS_API void refresh();

            //! Set the "A" file to the next layer.
            DJV_MODELS_API void nextLayer();

            //! Set the "A" file to the previous layer.
            DJV_MODELS_API void prevLayer();

            //! Get the "A" file's audio channel, or -1 for all of the channels.
            DJV_MODELS_API int getAudioChannel() const;

            //! Observe the "A" file's audio channel.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<int> > observeAudioChannel() const;

            //! Set a file's audio channel, or -1 for all of the channels.
            DJV_MODELS_API void setAudioChannel(const std::shared_ptr<FilesModelItem>&, int);

            //! Get the compare options.
            DJV_MODELS_API const tl::CompareOptions& getCompareOptions() const;

            //! Observe the compare options.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<tl::CompareOptions> > observeCompareOptions() const;

            //! Set the compare options.
            DJV_MODELS_API void setCompareOptions(const tl::CompareOptions&);

            //! Get the compare time mode.
            DJV_MODELS_API tl::CompareTime getCompareTime() const;

            //! Observe the compare time mode.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<tl::CompareTime> > observeCompareTime() const;

            //! Set the compare time mode.
            DJV_MODELS_API void setCompareTime(tl::CompareTime);

            //! Whether the wipe's handles are shown over the picture: the
            //! dot that moves it and the ring that turns it. Hidden, the
            //! wipe is moved with the mouse binding and the Files tool.
            DJV_MODELS_API bool getWipeHandles() const;
            //! Observe whether the wipe's handles are shown.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<bool> > observeWipeHandles() const;
            //! Set whether the wipe's handles are shown.
            DJV_MODELS_API void setWipeHandles(bool);

            //! Get the stored frame.
            DJV_MODELS_API const std::optional<StoredFrame>& getFrameStore() const;

            //! Observe the stored frame.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<std::optional<StoredFrame> > > observeFrameStore() const;

            //! Store a frame, or none. A stored frame is the comparison's B, in
            //! place of the B files, whatever the time or the file; with no
            //! compare mode, A alone is shown and the frame stays stored.
            DJV_MODELS_API void setFrameStore(const std::optional<StoredFrame>&);

            //! The stored frame's video, or none.
            DJV_MODELS_API std::optional<tl::VideoFrame> getCompareFrameStore() const;

        private:
            int _getIndex(const std::shared_ptr<FilesModelItem>&) const;
            std::vector<int> _getBIndexes() const;
            std::vector<std::shared_ptr<FilesModelItem> > _getActive() const;
            std::vector<int> _getLayers() const;
            std::vector<std::string> _getMediaReferenceKeys() const;

            FTK_PRIVATE();
        };

        //! Labels for the comparison time, as shown to the user. The
        //! enumeration's own labels name the setting where it is stored and in
        //! the keyboard shortcuts, so they say what the values are rather than
        //! what they do, and are not these.
        DJV_MODELS_API std::vector<std::string> getCompareTimeLabels();

        //! Get the name a media reference key is shown with: "As Authored"
        //! for the empty key, "Default" for OTIO's default key, and the key
        //! itself otherwise.
        DJV_MODELS_API std::string getMediaReferenceLabel(const std::string&);

        //! Find the media reference key a file uses by the key itself or the
        //! name it is shown with; "" or "As Authored" is the empty key.
        //! Nothing when the file does not use it.
        DJV_MODELS_API std::optional<std::string> findMediaReferenceKey(
            const FilesModelItem&,
            const std::string&);

        //! Find a layer of a file by its name or its index as a number.
        //! Nothing when the file does not have it.
        DJV_MODELS_API std::optional<size_t> findLayer(
            const FilesModelItem&,
            const std::string&);

    }
}
