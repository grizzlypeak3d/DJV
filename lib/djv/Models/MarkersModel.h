// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <djv/Models/Review.h>

#include <tlRender/Timeline/MediaTimeMap.h>

#include <ftk/Core/ObservableList.h>

namespace djv
{
    namespace models
    {
        //! A marker's frames with its start or its end moved to a time, as
        //! its time fields move it, inside the timeline's frames when they
        //! are given. Moving the start keeps the length, stopping where the
        //! range meets either end of the timeline. Moving the end makes the
        //! range longer or shorter, stopping at the timeline's end, and a
        //! frame after the start: a range stays a range. The time is
        //! rounded to the marker's frames.
        DJV_MODELS_API OTIO_NS::TimeRange moveMarkerRange(
            const OTIO_NS::TimeRange& range,
            const OTIO_NS::RationalTime& time,
            bool start,
            const std::optional<OTIO_NS::TimeRange>& bounds = std::nullopt);

        //! The first frame of each marker that starts within a range, at
        //! the range's rate, in order, each once: the frames a still is
        //! exported for (#1001). A marker about no frame in particular has
        //! none.
        DJV_MODELS_API std::vector<OTIO_NS::RationalTime> getMarkerFrames(
            const std::vector<ReviewMarker>&,
            const OTIO_NS::TimeRange& range);

        //! The review markers.
        //!
        //! Markers are session state: they live in the review file, not in
        //! the application settings. The list is kept in time order with the
        //! markers about no frame in particular first, so every reader shows
        //! the same feedback in the same order.
        //!
        //! A marker is about frames of a file, and belongs to that file:
        //! the markers given here are those of the file that is playing
        //! (see setSource()), with the ones about every file. All of them,
        //! every file's, are what a review file holds (see
        //! getStoredMarkers()).
        //!
        //! A marker is kept at its frames' own times, so that it stays with
        //! them however the file is being played: a sequence read with its
        //! missing frames left out plays only the frames it has, and its
        //! 25th is not frame 25. The times given and taken here are the
        //! player's, converted with the time map of what is playing (see
        //! setTimeMap()).
        class DJV_MODELS_API_TYPE MarkersModel : public std::enable_shared_from_this<MarkersModel>
        {
            FTK_NON_COPYABLE(MarkersModel);

        protected:
            DJV_MODELS_API void _init();

            MarkersModel();

        public:
            DJV_MODELS_API ~MarkersModel();

            //! Create a new model.
            DJV_MODELS_API static std::shared_ptr<MarkersModel> create();

            //! Get the markers of the file that is playing, and the ones
            //! about every file.
            DJV_MODELS_API const std::vector<ReviewMarker>& getMarkers() const;

            //! Observe the markers.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<ReviewMarker> > observeMarkers() const;

            //! Replace the markers of the file that is playing, and the ones
            //! about every file, with these, at the player's times. Other
            //! files' markers stay. Each belongs to the file its
            //! ReviewMarker::sourceId says, as given: see getSource().
            DJV_MODELS_API void setMarkers(const std::vector<ReviewMarker>&);

            //! Get every file's markers as they are kept, at their frames'
            //! own times: what a review file holds.
            DJV_MODELS_API const std::vector<ReviewMarker>& getStoredMarkers() const;

            //! Replace every file's markers with ones at their frames' own
            //! times, e.g. when a review is opened.
            DJV_MODELS_API void setStoredMarkers(const std::vector<ReviewMarker>&);

            //! Get the file that is playing, by ReviewFile::id.
            DJV_MODELS_API const std::string& getSource() const;

            //! Set the file that is playing, by ReviewFile::id: the markers
            //! given are its own, and new ones belong to it.
            DJV_MODELS_API void setSource(const std::string&);

            //! Set the file that is playing and its time map together, so
            //! that the markers are given once.
            DJV_MODELS_API void setSource(const std::string&, const tl::MediaTimeMap&);

            //! Get whether a file has markers of its own.
            DJV_MODELS_API bool hasSource(const std::string&) const;

            //! Remove a file's markers, e.g. when it is closed.
            DJV_MODELS_API void removeSource(const std::string&);

            //! Get the time map.
            DJV_MODELS_API const tl::MediaTimeMap& getTimeMap() const;

            //! Set how the player's times correspond to the frames' own: the
            //! time map of the timeline that is playing. The markers are
            //! given again at their new places.
            DJV_MODELS_API void setTimeMap(const tl::MediaTimeMap&);

            //! Add a marker, returning its identifier. The identifier,
            //! creation time and author are filled in here, so callers only
            //! provide the rest. A marker about frames belongs to the file
            //! that is playing.
            DJV_MODELS_API std::string add(
                const std::optional<OTIO_NS::TimeRange>&,
                const std::string& name,
                const std::string& text);

            //! Replace the text of the marker with the given identifier. The
            //! creation time and author stay: they say who raised the point
            //! and when, not who last touched the wording.
            DJV_MODELS_API void update(const std::string& id, const std::string& text);

            //! Replace the color of the marker with the given identifier.
            DJV_MODELS_API void updateColor(const std::string& id, const ftk::Color4F&);

            //! Set the name of the marker with the given identifier: the
            //! short label the list and the timeline show, where a marker
            //! without one shows its frames. Leading and trailing spaces
            //! are dropped, so a name of only spaces is none.
            DJV_MODELS_API void setName(const std::string& id, const std::string&);

            //! Set the frames of the marker with the given identifier: how a
            //! marker a frame out is put right, a cut that Detect Cuts found
            //! a frame early included, or a range made longer. Nothing for a
            //! marker about no frame in particular, or an empty range.
            DJV_MODELS_API void setRange(const std::string& id, const OTIO_NS::TimeRange&);

            //! Remove the marker with the given identifier.
            DJV_MODELS_API void remove(const std::string& id);

            //! Remove all the markers, every file's.
            DJV_MODELS_API void clear();

            //! Mark the cuts at the given times, as Detect Cuts finds them: an
            //! ordinary one-frame marker at each, with the given name and
            //! color, and none at a frame that has a marker already, so
            //! finding the cuts again adds only the new ones and leaves what
            //! anybody wrote alone. They belong to the file that is playing.
            //! Returns how many were added.
            DJV_MODELS_API size_t addCuts(
                const std::vector<OTIO_NS::RationalTime>&,
                const CutMarkerOptions& = CutMarkerOptions());

        private:
            //! Sort into time order, then set.
            DJV_MODELS_API void _set(std::vector<ReviewMarker>);

            //! Give the markers of the file that is playing.
            DJV_MODELS_API void _markersUpdate();

            FTK_PRIVATE();
        };
    }
}
