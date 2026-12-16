// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/MarkersModel.h>

#include <algorithm>
#include <cmath>

namespace djv
{
    namespace models
    {
        std::vector<OTIO_NS::RationalTime> getMarkerFrames(
            const std::vector<ReviewMarker>& markers,
            const OTIO_NS::TimeRange& range)
        {
            std::vector<OTIO_NS::RationalTime> out;
            const double rate = range.duration().rate();
            if (rate <= 0.0)
            {
                return out;
            }
            const double first = range.start_time().value();
            const double last = range.end_time_inclusive().value();
            std::vector<int64_t> frames;
            for (const auto& marker : markers)
            {
                if (marker.range.has_value())
                {
                    const double frame = std::round(
                        marker.range->start_time().rescaled_to(rate).value());
                    if (frame >= first && frame <= last)
                    {
                        frames.push_back(static_cast<int64_t>(frame));
                    }
                }
            }
            std::sort(frames.begin(), frames.end());
            frames.erase(std::unique(frames.begin(), frames.end()), frames.end());
            for (const int64_t frame : frames)
            {
                out.push_back(OTIO_NS::RationalTime(static_cast<double>(frame), rate));
            }
            return out;
        }

        OTIO_NS::TimeRange moveMarkerRange(
            const OTIO_NS::TimeRange& range,
            const OTIO_NS::RationalTime& time,
            bool start,
            const std::optional<OTIO_NS::TimeRange>& bounds)
        {
            const double rate = range.duration().rate();
            const OTIO_NS::RationalTime frame(1.0, rate);
            const OTIO_NS::RationalTime t = time.rescaled_to(rate).round();
            std::optional<OTIO_NS::RationalTime> first;
            std::optional<OTIO_NS::RationalTime> last;
            if (bounds.has_value())
            {
                first = bounds->start_time().rescaled_to(rate).round();
                last = bounds->end_time_inclusive().rescaled_to(rate).round();
            }
            if (start)
            {
                const OTIO_NS::RationalTime duration = range.duration();
                OTIO_NS::RationalTime s = t;
                if (last.has_value())
                {
                    s = std::min(s, *last - duration + frame);
                }
                if (first.has_value())
                {
                    s = std::max(s, *first);
                }
                return OTIO_NS::TimeRange(s, duration);
            }
            OTIO_NS::RationalTime e = t;
            if (last.has_value())
            {
                e = std::min(e, *last);
            }
            e = std::max(e, range.start_time() + frame);
            return OTIO_NS::TimeRange::range_from_start_end_time_inclusive(
                range.start_time(), e);
        }

        struct MarkersModel::Private
        {
            //! Every file's markers as they are kept, at their frames' own
            //! times.
            std::vector<ReviewMarker> stored;
            //! The file that is playing.
            std::string source;
            tl::MediaTimeMap timeMap;
            //! The markers as they are given: the ones of the file that is
            //! playing, at the player's times.
            std::shared_ptr<ftk::ObservableList<ReviewMarker> > markers;

            //! Whether a marker is given: it is about every file, or about
            //! the one that is playing.
            bool shown(const ReviewMarker& marker) const
            {
                return marker.sourceId.empty() || marker.sourceId == source;
            }
        };

        void MarkersModel::_init()
        {
            FTK_P();
            p.markers = ftk::ObservableList<ReviewMarker>::create();
        }

        MarkersModel::MarkersModel() :
            _p(new Private)
        {}

        MarkersModel::~MarkersModel()
        {}

        std::shared_ptr<MarkersModel> MarkersModel::create()
        {
            auto out = std::shared_ptr<MarkersModel>(new MarkersModel);
            out->_init();
            return out;
        }

        const std::vector<ReviewMarker>& MarkersModel::getMarkers() const
        {
            return _p->markers->get();
        }

        std::shared_ptr<ftk::IObservableList<ReviewMarker> > MarkersModel::observeMarkers() const
        {
            return _p->markers;
        }

        void MarkersModel::setMarkers(const std::vector<ReviewMarker>& value)
        {
            FTK_P();
            std::vector<ReviewMarker> markers;
            for (const auto& marker : p.stored)
            {
                if (!p.shown(marker))
                {
                    markers.push_back(marker);
                }
            }
            for (auto marker : value)
            {
                if (marker.range.has_value())
                {
                    marker.range = p.timeMap.toMedia(*marker.range);
                }
                markers.push_back(marker);
            }
            _set(markers);
        }

        const std::vector<ReviewMarker>& MarkersModel::getStoredMarkers() const
        {
            return _p->stored;
        }

        void MarkersModel::setStoredMarkers(const std::vector<ReviewMarker>& value)
        {
            _set(value);
        }

        const tl::MediaTimeMap& MarkersModel::getTimeMap() const
        {
            return _p->timeMap;
        }

        void MarkersModel::setTimeMap(const tl::MediaTimeMap& value)
        {
            FTK_P();
            if (value == p.timeMap)
                return;
            p.timeMap = value;
            _markersUpdate();
        }

        const std::string& MarkersModel::getSource() const
        {
            return _p->source;
        }

        void MarkersModel::setSource(const std::string& value)
        {
            FTK_P();
            if (value == p.source)
                return;
            p.source = value;
            _markersUpdate();
        }

        void MarkersModel::setSource(const std::string& source, const tl::MediaTimeMap& timeMap)
        {
            FTK_P();
            if (source == p.source && timeMap == p.timeMap)
                return;
            p.source = source;
            p.timeMap = timeMap;
            _markersUpdate();
        }

        bool MarkersModel::hasSource(const std::string& value) const
        {
            FTK_P();
            return !value.empty() && std::any_of(
                p.stored.begin(),
                p.stored.end(),
                [&value](const ReviewMarker& marker) { return marker.sourceId == value; });
        }

        void MarkersModel::removeSource(const std::string& value)
        {
            FTK_P();
            if (!hasSource(value))
                return;
            auto markers = p.stored;
            markers.erase(
                std::remove_if(
                    markers.begin(),
                    markers.end(),
                    [&value](const ReviewMarker& marker) { return marker.sourceId == value; }),
                markers.end());
            _set(markers);
        }

        std::string MarkersModel::add(
            const std::optional<OTIO_NS::TimeRange>& range,
            const std::string& name,
            const std::string& text)
        {
            FTK_P();
            ReviewMarker marker;
            marker.id = generateId();
            marker.name = name;
            if (range.has_value())
            {
                // About frames of the file that is playing. One about no
                // frame in particular speaks about the whole review.
                marker.sourceId = p.source;
                marker.range = p.timeMap.toMedia(*range);
            }
            marker.text = text;
            marker.created = timestamp();
            marker.author = reviewAuthor();
            auto markers = p.stored;
            markers.push_back(marker);
            _set(markers);
            return marker.id;
        }

        void MarkersModel::update(const std::string& id, const std::string& text)
        {
            FTK_P();
            auto markers = p.stored;
            const auto i = std::find_if(
                markers.begin(),
                markers.end(),
                [id](const ReviewMarker& marker) { return marker.id == id; });
            if (i != markers.end())
            {
                i->text = text;
                _set(markers);
            }
        }

        void MarkersModel::updateColor(const std::string& id, const ftk::Color4F& color)
        {
            FTK_P();
            auto markers = p.stored;
            const auto i = std::find_if(
                markers.begin(),
                markers.end(),
                [id](const ReviewMarker& marker) { return marker.id == id; });
            if (i != markers.end())
            {
                i->color = color;
                _set(markers);
            }
        }

        void MarkersModel::setName(const std::string& id, const std::string& name)
        {
            FTK_P();
            const size_t first = name.find_first_not_of(" \t");
            const size_t last = name.find_last_not_of(" \t");
            const std::string trimmed = first != std::string::npos ?
                name.substr(first, last - first + 1) :
                std::string();
            auto markers = p.stored;
            const auto i = std::find_if(
                markers.begin(),
                markers.end(),
                [id](const ReviewMarker& marker) { return marker.id == id; });
            if (i != markers.end())
            {
                i->name = trimmed;
                _set(markers);
            }
        }

        void MarkersModel::setRange(const std::string& id, const OTIO_NS::TimeRange& value)
        {
            FTK_P();
            if (value.duration().value() <= 0.0)
            {
                return;
            }
            const OTIO_NS::TimeRange range = p.timeMap.toMedia(value);
            auto markers = p.stored;
            const auto i = std::find_if(
                markers.begin(),
                markers.end(),
                [id](const ReviewMarker& marker) { return marker.id == id; });
            if (i != markers.end() && i->range.has_value())
            {
                if (range != i->range.value())
                {
                    i->range = range;
                    // Sorted again: it may now come before or after others.
                    _set(markers);
                }
            }
        }

        void MarkersModel::remove(const std::string& id)
        {
            FTK_P();
            auto markers = p.stored;
            const auto i = std::find_if(
                markers.begin(),
                markers.end(),
                [id](const ReviewMarker& marker) { return marker.id == id; });
            if (i != markers.end())
            {
                markers.erase(i);
                _set(markers);
            }
        }

        void MarkersModel::clear()
        {
            _set({});
        }

        size_t MarkersModel::addCuts(
            const std::vector<OTIO_NS::RationalTime>& times,
            const CutMarkerOptions& options)
        {
            FTK_P();
            auto markers = p.stored;
            const std::string created = timestamp();
            const std::string author = reviewAuthor();
            size_t out = 0;
            for (const auto& playerTime : times)
            {
                const OTIO_NS::RationalTime time = p.timeMap.toMedia(playerTime);
                const auto i = std::find_if(
                    markers.begin(),
                    markers.end(),
                    [&p, &time](const ReviewMarker& marker)
                    {
                        return p.shown(marker) &&
                            marker.range.has_value() &&
                            marker.range->start_time().rescaled_to(time.rate()).round() ==
                                time.round();
                    });
                if (i != markers.end())
                {
                    continue;
                }
                ReviewMarker marker;
                marker.id = generateId();
                marker.sourceId = p.source;
                marker.name = options.name;
                marker.color = options.color;
                marker.range = OTIO_NS::TimeRange(
                    time,
                    OTIO_NS::RationalTime(1.0, time.rate()));
                marker.created = created;
                marker.author = author;
                markers.push_back(marker);
                ++out;
            }
            if (out > 0)
            {
                _set(markers);
            }
            return out;
        }

        void MarkersModel::_set(std::vector<ReviewMarker> value)
        {
            FTK_P();
            // Sorting here rather than in the panel keeps every reader of the
            // model in the same order, and survives a load from a hand-edited
            // review file. The markers about no frame in particular come
            // first: they speak about the whole review.
            std::stable_sort(
                value.begin(),
                value.end(),
                [](const ReviewMarker& a, const ReviewMarker& b)
                {
                    if (a.range.has_value() != b.range.has_value())
                    {
                        return !a.range.has_value();
                    }
                    if (!a.range.has_value())
                    {
                        return false;
                    }
                    return a.range->start_time() < b.range->start_time();
                });
            p.stored = value;
            _markersUpdate();
        }

        void MarkersModel::_markersUpdate()
        {
            FTK_P();
            // Those of the file that is playing, at the player's times. The
            // order is the same: the frames' times and the player's increase
            // together.
            std::vector<ReviewMarker> markers;
            for (const auto& marker : p.stored)
            {
                if (p.shown(marker))
                {
                    markers.push_back(marker);
                    if (markers.back().range.has_value() && !p.timeMap.isIdentity())
                    {
                        markers.back().range = p.timeMap.fromMedia(*markers.back().range);
                    }
                }
            }
            p.markers->setIfChanged(markers);
        }
    }
}
