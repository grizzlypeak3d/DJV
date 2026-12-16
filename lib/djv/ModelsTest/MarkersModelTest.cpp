// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/MarkersModelTest.h>

#include <djv/Models/MarkersModel.h>

#include <ftk/Core/Assert.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/String.h>

#include <nlohmann/json.hpp>

namespace djv
{
    namespace models_tests
    {
        MarkersModelTest::MarkersModelTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::MarkersModelTest")
        {}

        std::shared_ptr<MarkersModelTest> MarkersModelTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<MarkersModelTest>(new MarkersModelTest(context));
        }

        void MarkersModelTest::run()
        {
            _markers();
            _serialize();
            _cuts();
            _move();
            _timeMap();
            _source();
        }

        void MarkersModelTest::_markers()
        {
            auto model = models::MarkersModel::create();

            size_t count = 0;
            auto observer = ftk::ListObserver<models::ReviewMarker>::create(
                model->observeMarkers(),
                [&count](const std::vector<models::ReviewMarker>& value) { count = value.size(); });

            FTK_CHECK(model->getMarkers().empty());

            // Adding fills in the identifier and the creation time; the caller
            // only supplies the rest. Deliberately added out of time order.
            model->add(
                OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(256.0, 24.0),
                    OTIO_NS::RationalTime(1.0, 24.0)),
                std::string(),
                "Second marker.");
            model->add(
                OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(128.0, 24.0),
                    OTIO_NS::RationalTime(48.0, 24.0)),
                "Intro",
                std::string());
            model->add(std::nullopt, std::string(), "About the whole review.");
            FTK_CHECK(3 == model->getMarkers().size());
            FTK_CHECK(3 == count);

            // The model keeps time order, with the markers about no frame in
            // particular first.
            const auto& markers = model->getMarkers();
            FTK_CHECK(!markers[0].range.has_value());
            FTK_CHECK(128.0 == markers[1].range->start_time().value());
            FTK_CHECK(256.0 == markers[2].range->start_time().value());
            FTK_CHECK(!markers[0].id.empty());
            FTK_CHECK(!markers[0].created.empty());
            FTK_CHECK(markers[0].id != markers[1].id);
            FTK_CHECK("Intro" == markers[1].name);

            // Updating replaces the text and nothing else: a note added on
            // top of a named span keeps the name.
            const std::string id = markers[1].id;
            model->update(id, "Pacing feels slow here.");
            FTK_CHECK("Pacing feels slow here." == model->getMarkers()[1].text);
            FTK_CHECK("Intro" == model->getMarkers()[1].name);

            // Removing by identifier leaves the other markers alone.
            model->remove(id);
            FTK_CHECK(2 == model->getMarkers().size());

            // Removing an unknown identifier is a no-op.
            model->remove("does-not-exist");
            FTK_CHECK(2 == model->getMarkers().size());

            model->clear();
            FTK_CHECK(model->getMarkers().empty());

            const bool ok =
                0 == model->getMarkers().size() &&
                0 == count;
            _print(ftk::Format("  markers add/update/remove/clear -> {0}").arg(ok ? "ok" : "FAILED"));
            if (!ok)
            {
                _error("MarkersModel add/update/remove/clear failed");
            }
        }

        void MarkersModelTest::_cuts()
        {
            // Cuts marked beside a marker written by hand, one of them on
            // the hand written marker's frame, which keeps it alone; found
            // again, only the new cut is added.
            auto model = models::MarkersModel::create();
            const std::string mine = model->add(
                OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(48.0, 24.0),
                    OTIO_NS::RationalTime(1.0, 24.0)),
                "",
                "Too dark");
            FTK_CHECK(2 == model->addCuts({
                OTIO_NS::RationalTime(24.0, 24.0),
                OTIO_NS::RationalTime(48.0, 24.0),
                OTIO_NS::RationalTime(96.0, 24.0) }));
            auto markers = model->getMarkers();
            FTK_CHECK(3 == markers.size());
            // No name, and the cut color, by default.
            FTK_CHECK(markers[0].name.empty());
            FTK_CHECK(24.0 == markers[0].range->start_time().value());
            FTK_CHECK(1.0 == markers[0].range->duration().value());
            FTK_CHECK(models::cutMarkerColor() == markers[0].color);
            FTK_CHECK(mine == markers[1].id);
            FTK_CHECK(markers[2].name.empty());
            FTK_CHECK(1 == model->addCuts({
                OTIO_NS::RationalTime(24.0, 24.0),
                OTIO_NS::RationalTime(120.0, 24.0) }));
            FTK_CHECK(4 == model->getMarkers().size());
            FTK_CHECK(0 == model->addCuts({}));
            {
                // Named and colored as asked; the options survive JSON.
                models::CutMarkerOptions options;
                options.name = "Cut";
                options.color = ftk::Color4F(1.F, 1.F, 0.F);
                FTK_CHECK(1 == model->addCuts({ OTIO_NS::RationalTime(150.0, 24.0) }, options));
                const auto& last = model->getMarkers().back();
                FTK_CHECK("Cut" == last.name);
                FTK_CHECK(options.color == last.color);
                nlohmann::json json = options;
                FTK_CHECK(options == json.get<models::CutMarkerOptions>());
                FTK_CHECK(models::CutMarkerOptions() ==
                    nlohmann::json::object().get<models::CutMarkerOptions>());
                model->remove(last.id);
            }

            // A cut a frame early, moved: the list keeps its time order.
            const std::string cut = model->getMarkers()[0].id;
            model->setRange(cut, OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(60.0, 24.0),
                OTIO_NS::RationalTime(1.0, 24.0)));
            markers = model->getMarkers();
            FTK_CHECK(mine == markers[0].id);
            FTK_CHECK(cut == markers[1].id);
            FTK_CHECK(60.0 == markers[1].range->start_time().value());
            FTK_CHECK(1.0 == markers[1].range->duration().value());
            const std::string range = model->add(
                OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(200.0, 24.0),
                    OTIO_NS::RationalTime(10.0, 24.0)),
                "Sky",
                "");
            model->setRange(range, OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(0.0, 24.0),
                OTIO_NS::RationalTime(20.0, 24.0)));
            FTK_CHECK(range == model->getMarkers()[0].id);
            FTK_CHECK(20.0 == model->getMarkers()[0].range->duration().value());
            // An empty range, about no frame, or unknown: nothing.
            model->setRange(range, OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(5.0, 24.0),
                OTIO_NS::RationalTime(0.0, 24.0)));
            FTK_CHECK(20.0 == model->getMarkers()[0].range->duration().value());
            const std::string whole = model->add(std::nullopt, "", "General");
            model->setRange(whole, OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(5.0, 24.0),
                OTIO_NS::RationalTime(1.0, 24.0)));
            FTK_CHECK(!model->getMarkers()[0].range.has_value());
            model->setRange("no such marker", OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(5.0, 24.0),
                OTIO_NS::RationalTime(1.0, 24.0)));
        }

        void MarkersModelTest::_move()
        {
            {
                // The frames a still is exported for: the first frame of
                // each marker that starts in the range, in order, each
                // once; a marker about no frame has none (#1001).
                const auto marker = [](double start, double duration, double rate = 24.0)
                {
                    models::ReviewMarker out;
                    out.range = OTIO_NS::TimeRange(
                        OTIO_NS::RationalTime(start, rate),
                        OTIO_NS::RationalTime(duration, rate));
                    return out;
                };
                const OTIO_NS::TimeRange range(
                    OTIO_NS::RationalTime(10.0, 24.0),
                    OTIO_NS::RationalTime(40.0, 24.0));
                FTK_CHECK(models::getMarkerFrames({}, range).empty());
                const auto frames = models::getMarkerFrames(
                    {
                        marker(30.0, 1.0),
                        marker(5.0, 10.0),
                        marker(10.0, 1.0),
                        marker(30.0, 5.0),
                        models::ReviewMarker(),
                        marker(49.0, 1.0),
                        marker(50.0, 1.0),
                        marker(40.0, 1.0, 48.0)
                    },
                    range);
                FTK_CHECK(4 == frames.size());
                if (4 == frames.size())
                {
                    FTK_CHECK(OTIO_NS::RationalTime(10.0, 24.0) == frames[0]);
                    FTK_CHECK(OTIO_NS::RationalTime(20.0, 24.0) == frames[1]);
                    FTK_CHECK(OTIO_NS::RationalTime(30.0, 24.0) == frames[2]);
                    FTK_CHECK(OTIO_NS::RationalTime(49.0, 24.0) == frames[3]);
                }
            }
            {
                // Named, renamed, and the name taken off again; the order
                // is by time, so a name does not move a marker.
                auto model = models::MarkersModel::create();
                const std::string id = model->add(
                    OTIO_NS::TimeRange(
                        OTIO_NS::RationalTime(5.0, 24.0),
                        OTIO_NS::RationalTime(1.0, 24.0)),
                    "Cut",
                    "");
                model->setName(id, "  Sc 12 ");
                FTK_CHECK("Sc 12" == model->getMarkers()[0].name);
                model->setName(id, "   ");
                FTK_CHECK(model->getMarkers()[0].name.empty());
                model->setName("no such marker", "Sc 13");
                FTK_CHECK(1 == model->getMarkers().size());
            }

            auto time = [](double value) { return OTIO_NS::RationalTime(value, 24.0); };
            auto range = [](double start, double duration)
            {
                return OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(start, 24.0),
                    OTIO_NS::RationalTime(duration, 24.0));
            };
            const auto bounds = range(0.0, 100.0);
            // The start moves the range, keeping its length.
            FTK_CHECK(range(10.0, 5.0) == models::moveMarkerRange(range(3.0, 5.0), time(10.0), true, bounds));
            // Stopping at either end of the timeline.
            FTK_CHECK(range(0.0, 5.0) == models::moveMarkerRange(range(3.0, 5.0), time(-4.0), true, bounds));
            FTK_CHECK(range(95.0, 5.0) == models::moveMarkerRange(range(3.0, 5.0), time(98.0), true, bounds));
            FTK_CHECK(range(99.0, 1.0) == models::moveMarkerRange(range(3.0, 1.0), time(150.0), true, bounds));
            // The end changes the length, stopping at the timeline's end and
            // a frame after the start.
            FTK_CHECK(range(3.0, 8.0) == models::moveMarkerRange(range(3.0, 5.0), time(10.0), false, bounds));
            FTK_CHECK(range(3.0, 97.0) == models::moveMarkerRange(range(3.0, 5.0), time(200.0), false, bounds));
            FTK_CHECK(range(3.0, 2.0) == models::moveMarkerRange(range(3.0, 5.0), time(1.0), false, bounds));
            // Without the timeline's frames, only the start stops the end.
            FTK_CHECK(range(-4.0, 5.0) == models::moveMarkerRange(range(3.0, 5.0), time(-4.0), true));
            FTK_CHECK(range(3.0, 198.0) == models::moveMarkerRange(range(3.0, 5.0), time(200.0), false));
            // Rounded to the marker's frames, from another rate.
            FTK_CHECK(range(12.0, 5.0) == models::moveMarkerRange(
                range(3.0, 5.0), OTIO_NS::RationalTime(0.51, 1.0), true, bounds));
        }

        void MarkersModelTest::_serialize()
        {
            // A marker must survive a round trip through the review file,
            // since that is how it is persisted.
            models::ReviewMarker marker;
            marker.id = "abc123";
            marker.sourceId = "file1";
            marker.name = "Intro";
            marker.range = OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(218.0, 24.0),
                OTIO_NS::RationalTime(24.0, 24.0));
            marker.color = ftk::Color4F(1.F, 0.F, 0.F, 1.F);
            marker.text = "Line one.\nLine two.";
            marker.author = "reviewer";
            marker.created = "2026-07-26T18:05:00Z";

            const nlohmann::json json = marker;
            const auto out = json.get<models::ReviewMarker>();

            FTK_CHECK(marker == out);

            const bool ok = marker == out;
            _print(ftk::Format("  marker JSON round trip -> {0}").arg(ok ? "ok" : "FAILED"));
            if (!ok)
            {
                _error("ReviewMarker JSON round trip failed");
            }
        }
        void MarkersModelTest::_timeMap()
        {
            // A marker is kept at its frames' own times and given at the
            // player's. A sequence read with its missing frames left out
            // plays the frames it has end to end: here frames 120, 156, 187,
            // 923 and 924 of the file are the player's 120 to 124.
            tl::MediaTimeMap map;
            map.rate = 24.0;
            map.pieces =
            {
                { 120, 120, 1 },
                { 121, 156, 1 },
                { 122, 187, 1 },
                { 123, 923, 2 }
            };
            const auto range = [](double start, double duration = 1.0)
            {
                return OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(start, 24.0),
                    OTIO_NS::RationalTime(duration, 24.0));
            };
            const auto marker = [&range](const std::string& id, double start, double duration = 1.0)
            {
                models::ReviewMarker out;
                out.id = id;
                out.range = range(start, duration);
                return out;
            };
            auto model = models::MarkersModel::create();
            models::ReviewMarker whole;
            whole.id = "whole";
            model->setStoredMarkers({
                whole,
                marker("a", 156.0),
                marker("b", 500.0),
                marker("c", 923.0, 2.0) });
            // With nothing to map, as they are kept.
            FTK_CHECK(model->getMarkers() == model->getStoredMarkers());

            int changes = 0;
            auto observer = ftk::ListObserver<models::ReviewMarker>::create(
                model->observeMarkers(),
                [&changes](const std::vector<models::ReviewMarker>&) { ++changes; });
            changes = 0;
            model->setTimeMap(map);
            FTK_CHECK(1 == changes);
            model->setTimeMap(map);
            FTK_CHECK(1 == changes);

            // Each at its frame's place; the one whose frame was left out,
            // at the frame showing before it; the one about no frame, as it
            // was. What is kept does not change.
            const auto& given = model->getMarkers();
            FTK_CHECK(4 == given.size());
            if (4 == given.size())
            {
                FTK_CHECK(!given[0].range.has_value());
                FTK_CHECK("a" == given[1].id && range(121.0) == *given[1].range);
                FTK_CHECK("b" == given[2].id && range(122.0) == *given[2].range);
                FTK_CHECK("c" == given[3].id && range(123.0, 2.0) == *given[3].range);
            }
            FTK_CHECK(range(156.0) == *model->getStoredMarkers()[1].range);
            FTK_CHECK(range(500.0) == *model->getStoredMarkers()[2].range);

            // What is added, moved, or found as a cut is at the player's
            // time, and kept at the frame's.
            const std::string id = model->add(range(122.0), "", "");
            const auto find = [&model](const std::string& id)
            {
                for (const auto& i : model->getStoredMarkers())
                {
                    if (i.id == id)
                    {
                        return i;
                    }
                }
                return models::ReviewMarker();
            };
            FTK_CHECK(range(187.0) == *find(id).range);
            model->setRange(id, range(123.0));
            FTK_CHECK(range(923.0) == *find(id).range);
            model->setRange(id, range(120.0, 2.0));
            FTK_CHECK(range(120.0, 37.0) == *find(id).range);
            // A marker at the player's 121 is there already, at frame 156.
            FTK_CHECK(0 == model->addCuts({ OTIO_NS::RationalTime(121.0, 24.0) }));
            FTK_CHECK(1 == model->addCuts({ OTIO_NS::RationalTime(124.0, 24.0) }));
            bool found = false;
            for (const auto& i : model->getStoredMarkers())
            {
                found = found || (i.range.has_value() && range(924.0) == *i.range);
            }
            FTK_CHECK(found);
            // Replaced at the player's times.
            model->setMarkers({ marker("d", 121.0) });
            FTK_CHECK(range(156.0) == *model->getStoredMarkers()[0].range);
            FTK_CHECK(range(121.0) == *model->getMarkers()[0].range);

            // The file played with every frame in its place again.
            model->setTimeMap(tl::MediaTimeMap());
            FTK_CHECK(range(156.0) == *model->getMarkers()[0].range);
            FTK_CHECK(model->getMarkers() == model->getStoredMarkers());
        }

        void MarkersModelTest::_source()
        {
            // A marker about frames belongs to the file it was made on: the
            // markers given are those of the file that is playing, with the
            // ones about every file.
            const auto range = [](double start, double duration = 1.0)
            {
                return OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(start, 24.0),
                    OTIO_NS::RationalTime(duration, 24.0));
            };
            const auto ids = [](const std::vector<models::ReviewMarker>& markers)
            {
                std::vector<std::string> out;
                for (const auto& marker : markers)
                {
                    out.push_back(marker.name);
                }
                return ftk::join(out, ' ');
            };
            auto model = models::MarkersModel::create();
            model->setSource("movie");
            FTK_CHECK("movie" == model->getSource());
            model->add(range(10.0), "m10", "");
            model->add(range(20.0), "m20", "");
            // One about no frame in particular speaks about the whole
            // review, whichever file is playing.
            model->add(std::nullopt, "whole", "");
            FTK_CHECK("movie" == model->getStoredMarkers()[1].sourceId);
            FTK_CHECK(model->getStoredMarkers()[0].sourceId.empty());
            FTK_CHECK("whole m10 m20" == ids(model->getMarkers()));
            FTK_CHECK(model->hasSource("movie"));
            FTK_CHECK(!model->hasSource("stills"));
            FTK_CHECK(!model->hasSource(""));

            // Another file has none of them, and its own.
            int changes = 0;
            auto observer = ftk::ListObserver<models::ReviewMarker>::create(
                model->observeMarkers(),
                [&changes](const std::vector<models::ReviewMarker>&) { ++changes; });
            changes = 0;
            model->setSource("stills");
            FTK_CHECK(1 == changes);
            FTK_CHECK("whole" == ids(model->getMarkers()));
            model->add(range(15.0), "s15", "");
            FTK_CHECK("whole s15" == ids(model->getMarkers()));
            FTK_CHECK("whole m10 s15 m20" == ids(model->getStoredMarkers()));

            // The cuts are the file's: a frame another file has a marker on
            // is not taken as marked.
            models::CutMarkerOptions options;
            options.name = "cut";
            FTK_CHECK(2 == model->addCuts(
                {
                    OTIO_NS::RationalTime(10.0, 24.0),
                    OTIO_NS::RationalTime(15.0, 24.0),
                    OTIO_NS::RationalTime(30.0, 24.0)
                },
                options));
            FTK_CHECK("whole cut s15 cut" == ids(model->getMarkers()));
            for (const auto& marker : model->getMarkers())
            {
                FTK_CHECK(!marker.range.has_value() || "stills" == marker.sourceId);
            }

            // Replacing the ones given leaves the other file's.
            auto markers = model->getMarkers();
            markers.erase(markers.begin() + 1);
            model->setMarkers(markers);
            FTK_CHECK("whole s15 cut" == ids(model->getMarkers()));
            model->setSource("movie");
            FTK_CHECK("whole m10 m20" == ids(model->getMarkers()));

            // A file and its time map together, given once: the stills play
            // their frames end to end.
            tl::MediaTimeMap map;
            map.rate = 24.0;
            map.pieces = { { 0, 15, 1 }, { 1, 30, 1 } };
            changes = 0;
            model->setSource("stills", map);
            FTK_CHECK(1 == changes);
            const auto& given = model->getMarkers();
            FTK_CHECK(3 == given.size());
            if (3 == given.size())
            {
                FTK_CHECK(range(0.0) == *given[1].range);
                FTK_CHECK(range(1.0) == *given[2].range);
            }
            model->setSource("stills", map);
            FTK_CHECK(1 == changes);

            // A marker with no file is about every file, as the markers of
            // a review from before DJV 3.9 are.
            model->setSource("movie", tl::MediaTimeMap());
            models::ReviewMarker every;
            every.id = "every";
            every.name = "every";
            every.range = range(5.0);
            auto stored = model->getStoredMarkers();
            stored.push_back(every);
            model->setStoredMarkers(stored);
            FTK_CHECK("whole every m10 m20" == ids(model->getMarkers()));
            model->setSource("stills");
            FTK_CHECK("whole every s15 cut" == ids(model->getMarkers()));
            model->setSource("");
            FTK_CHECK("whole every" == ids(model->getMarkers()));

            // Closing a file takes its markers, and no others.
            model->setSource("movie");
            model->removeSource("stills");
            FTK_CHECK(!model->hasSource("stills"));
            FTK_CHECK("whole every m10 m20" == ids(model->getStoredMarkers()));
            model->removeSource("");
            FTK_CHECK(4 == model->getStoredMarkers().size());
            model->clear();
            FTK_CHECK(model->getStoredMarkers().empty());
        }
    }
}
