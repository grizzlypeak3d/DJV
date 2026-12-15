// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <djv/Models/Review.h>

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

            //! Get the markers.
            DJV_MODELS_API const std::vector<ReviewMarker>& getMarkers() const;

            //! Observe the markers.
            DJV_MODELS_API std::shared_ptr<ftk::IObservableList<ReviewMarker> > observeMarkers() const;

            //! Replace all the markers, e.g. when a review is opened.
            DJV_MODELS_API void setMarkers(const std::vector<ReviewMarker>&);

            //! Add a marker, returning its identifier. The identifier,
            //! creation time and author are filled in here, so callers only
            //! provide the rest.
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

            //! Remove all the markers.
            DJV_MODELS_API void clear();

            //! Mark the cuts at the given times, as Detect Cuts finds them: an
            //! ordinary one-frame marker at each, with the given name and
            //! color, and none at a frame that has a marker already, so
            //! finding the cuts again adds only the new ones and leaves what
            //! anybody wrote alone. Returns how many were added.
            DJV_MODELS_API size_t addCuts(
                const std::vector<OTIO_NS::RationalTime>&,
                const CutMarkerOptions& = CutMarkerOptions());

        private:
            //! Sort into time order, then set.
            DJV_MODELS_API void _set(std::vector<ReviewMarker>);

            FTK_PRIVATE();
        };
    }
}
