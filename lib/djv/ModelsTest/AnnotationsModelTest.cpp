// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/AnnotationsModelTest.h>

#include <djv/Models/AnnotationsModel.h>

#include <ftk/Core/Assert.h>
#include <ftk/Core/Format.h>

namespace djv
{
    namespace models_tests
    {
        namespace
        {
            const OTIO_NS::RationalTime frame(const double value)
            {
                return OTIO_NS::RationalTime(value, 24.0);
            }

            models::ReviewStroke makeStroke(float x0, float y0, float x1, float y1)
            {
                models::ReviewStroke out;
                out.width = 4.F;
                out.points.push_back(ftk::V2F(x0, y0));
                out.points.push_back(ftk::V2F(x1, y1));
                return out;
            }
        }

        AnnotationsModelTest::AnnotationsModelTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::AnnotationsModelTest")
        {}

        std::shared_ptr<AnnotationsModelTest> AnnotationsModelTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<AnnotationsModelTest>(new AnnotationsModelTest(context));
        }

        void AnnotationsModelTest::run()
        {
            _strokes();
            _erase();
            _pick();
            _clearFrame();
            _clearSources();
            _removeSource();
            _undo();
            _serialize();
            _liveStroke();
            _timeMap();
        }

        void AnnotationsModelTest::_liveStroke()
        {
            // The stroke being drawn is shared for the other views to draw,
            // but is no annotation and no undo step until it is added.
            auto model = models::AnnotationsModel::create();
            FTK_CHECK(!model->getLiveStroke().has_value());
            int changes = 0;
            auto observer = ftk::Observer<std::optional<models::LiveStroke> >::create(
                model->observeLiveStroke(),
                [&changes](const std::optional<models::LiveStroke>&) { ++changes; });
            changes = 0;

            models::LiveStroke live{ "srcA", frame(100), makeStroke(0.F, 0.F, 10.F, 10.F), std::nullopt };
            model->setLiveStroke(live);
            FTK_CHECK(1 == changes);
            FTK_CHECK(model->getLiveStroke() == live);
            FTK_CHECK(model->getAnnotations().empty());
            FTK_CHECK(!model->observeHasUndo()->get());

            // The same again is no change; the stroke growing is one.
            model->setLiveStroke(live);
            FTK_CHECK(1 == changes);
            live.stroke.points.push_back(ftk::V2F(20.F, 20.F));
            model->setLiveStroke(live);
            FTK_CHECK(2 == changes);

            // The same frame at another rate is another frame, and a stroke
            // standing in for another differs from a new one.
            models::LiveStroke other = live;
            other.time = OTIO_NS::RationalTime(200.0, 48.0);
            FTK_CHECK(other != live);
            other = live;
            other.replaces = 0;
            FTK_CHECK(other != live);

            model->setLiveStroke(std::nullopt);
            FTK_CHECK(3 == changes);
            FTK_CHECK(!model->getLiveStroke().has_value());
            FTK_CHECK(model->getAnnotations().empty());
        }

        void AnnotationsModelTest::_strokes()
        {
            auto model = models::AnnotationsModel::create();
            FTK_CHECK(model->getAnnotations().empty());

            // Strokes on the same source and frame join one annotation.
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 10.F, 10.F));
            model->addStroke("srcA", frame(100), makeStroke(20.F, 20.F, 30.F, 30.F));
            FTK_CHECK(1 == model->getAnnotations().size());
            FTK_CHECK(2 == model->getStrokes("srcA", frame(100)).size());

            // A different frame, or a different source, is a separate annotation:
            // a drawing is visible on its own frame only.
            model->addStroke("srcA", frame(200), makeStroke(0.F, 0.F, 5.F, 5.F));
            model->addStroke("srcB", frame(100), makeStroke(0.F, 0.F, 5.F, 5.F));
            FTK_CHECK(3 == model->getAnnotations().size());
            FTK_CHECK(model->getStrokes("srcA", frame(999)).empty());

            const bool ok =
                3 == model->getAnnotations().size() &&
                2 == model->getStrokes("srcA", frame(100)).size() &&
                1 == model->getStrokes("srcB", frame(100)).size() &&
                model->getStrokes("srcA", frame(999)).empty();
            _print(ftk::Format("  strokes grouped per source and frame -> {0}").arg(ok ? "ok" : "FAILED"));
            if (!ok)
            {
                _error("Annotation stroke grouping failed");
            }
        }

        void AnnotationsModelTest::_erase()
        {
            auto model = models::AnnotationsModel::create();
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 10.F, 0.F));
            model->addStroke("srcA", frame(100), makeStroke(0.F, 100.F, 10.F, 100.F));

            // The eraser deletes whole strokes it touches, and leaves the others.
            model->eraseStrokes("srcA", frame(100), ftk::V2F(5.F, 0.F), 2.F);
            const bool erasedOne = 1 == model->getStrokes("srcA", frame(100)).size();

            // Far from any stroke, nothing is erased.
            model->eraseStrokes("srcA", frame(100), ftk::V2F(500.F, 500.F), 2.F);
            const bool untouched = 1 == model->getStrokes("srcA", frame(100)).size();

            // Erasing the last stroke drops the annotation, so no phantom marker
            // is left behind in the timeline.
            model->eraseStrokes("srcA", frame(100), ftk::V2F(5.F, 100.F), 2.F);
            const bool dropped = model->getAnnotations().empty();

            // A shape is erased on its outline and not from its middle.
            models::ReviewStroke rect;
            rect.kind = models::ReviewStrokeKind::Rectangle;
            rect.width = 2.F;
            rect.points = { ftk::V2F(0.F, 0.F), ftk::V2F(100.F, 50.F) };
            model->addStroke("srcA", frame(100), rect);
            model->eraseStrokes("srcA", frame(100), ftk::V2F(50.F, 25.F), 2.F);
            FTK_CHECK(1 == model->getStrokes("srcA", frame(100)).size());
            model->eraseStrokes("srcA", frame(100), ftk::V2F(50.F, 0.F), 2.F);
            FTK_CHECK(model->getAnnotations().empty());

            FTK_CHECK(erasedOne);
            FTK_CHECK(untouched);
            FTK_CHECK(dropped);
            const bool ok = erasedOne && untouched && dropped;
            _print(ftk::Format("  eraser removes touched strokes only -> {0}").arg(ok ? "ok" : "FAILED"));
            if (!ok)
            {
                _error("Annotation erase failed");
            }
        }

        void AnnotationsModelTest::_pick()
        {
            auto model = models::AnnotationsModel::create();
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 100.F, 0.F));
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 100.F, 0.F));
            model->addStroke("srcA", frame(100), makeStroke(0.F, 50.F, 100.F, 50.F));

            // The stroke on top is found where two overlap; nothing is found
            // away from any; a frame with no drawing finds nothing.
            FTK_CHECK(1 == model->findStroke("srcA", frame(100), ftk::V2F(50.F, 0.F), 2.F).value_or(99));
            FTK_CHECK(2 == model->findStroke("srcA", frame(100), ftk::V2F(50.F, 50.F), 2.F).value_or(99));
            FTK_CHECK(!model->findStroke("srcA", frame(100), ftk::V2F(50.F, 25.F), 2.F).has_value());
            FTK_CHECK(!model->findStroke("srcA", frame(101), ftk::V2F(50.F, 0.F), 2.F).has_value());

            // A stroke replaced is one undo step; one that is the same is
            // nothing.
            models::ReviewStroke moved = makeStroke(0.F, 80.F, 100.F, 80.F);
            model->setStroke("srcA", frame(100), 2, moved);
            FTK_CHECK(moved == model->getStrokes("srcA", frame(100))[2]);
            FTK_CHECK(2 == model->findStroke("srcA", frame(100), ftk::V2F(50.F, 80.F), 2.F).value_or(99));
            model->setStroke("srcA", frame(100), 2, moved);
            model->undo();
            FTK_CHECK(2 == model->findStroke("srcA", frame(100), ftk::V2F(50.F, 50.F), 2.F).value_or(99));
            model->redo();
            FTK_CHECK(2 == model->findStroke("srcA", frame(100), ftk::V2F(50.F, 80.F), 2.F).value_or(99));

            // An index past the end does nothing.
            model->setStroke("srcA", frame(100), 5, moved);
            model->removeStroke("srcA", frame(100), 5);
            FTK_CHECK(3 == model->getStrokes("srcA", frame(100)).size());

            // Removing takes the one asked for, and the last one takes the
            // annotation with it.
            model->removeStroke("srcA", frame(100), 0);
            FTK_CHECK(2 == model->getStrokes("srcA", frame(100)).size());
            model->removeStroke("srcA", frame(100), 0);
            model->removeStroke("srcA", frame(100), 0);
            FTK_CHECK(model->getAnnotations().empty());
        }

        void AnnotationsModelTest::_clearFrame()
        {
            auto model = models::AnnotationsModel::create();
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 10.F, 10.F));
            model->addStroke("srcB", frame(100), makeStroke(20.F, 20.F, 30.F, 30.F));
            model->addStroke("srcA", frame(101), makeStroke(40.F, 40.F, 50.F, 50.F));

            // A compared frame clears both sources at once, and only that
            // frame.
            model->clearFrame({ "srcA", "srcB" }, frame(100));
            FTK_CHECK(model->getStrokes("srcA", frame(100)).empty());
            FTK_CHECK(model->getStrokes("srcB", frame(100)).empty());
            FTK_CHECK(1 == model->getStrokes("srcA", frame(101)).size());

            // One undo step brings both sources back.
            model->undo();
            FTK_CHECK(1 == model->getStrokes("srcA", frame(100)).size());
            FTK_CHECK(1 == model->getStrokes("srcB", frame(100)).size());

            // Clearing a frame with no strokes is not an undo step.
            model->redo();
            model->clearFrame({ "srcA", "srcB" }, frame(200));
            model->undo();
            FTK_CHECK(1 == model->getStrokes("srcA", frame(100)).size());
        }

        void AnnotationsModelTest::_clearSources()
        {
            auto model = models::AnnotationsModel::create();
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 10.F, 10.F));
            model->addStroke("srcA", frame(101), makeStroke(40.F, 40.F, 50.F, 50.F));
            model->addStroke("srcB", frame(100), makeStroke(20.F, 20.F, 30.F, 30.F));

            // A file's drawings on every frame go; another file's stay.
            model->clearSources({ "srcA" });
            FTK_CHECK(model->getStrokes("srcA", frame(100)).empty());
            FTK_CHECK(model->getStrokes("srcA", frame(101)).empty());
            FTK_CHECK(1 == model->getStrokes("srcB", frame(100)).size());

            // One undo step brings them all back.
            model->undo();
            FTK_CHECK(1 == model->getStrokes("srcA", frame(100)).size());
            FTK_CHECK(1 == model->getStrokes("srcA", frame(101)).size());

            // A file with no drawings is not an undo step.
            model->redo();
            model->clearSources({ "srcC" });
            model->undo();
            FTK_CHECK(1 == model->getStrokes("srcA", frame(100)).size());
        }

        void AnnotationsModelTest::_removeSource()
        {
            // A closed file's drawings go for good: no undo step, and the
            // changes made before, undone and redone, do not bring them
            // back. The other files' history stays.
            auto model = models::AnnotationsModel::create();
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 10.F, 10.F));
            model->addStroke("srcB", frame(100), makeStroke(20.F, 20.F, 30.F, 30.F));
            model->addStroke("srcA", frame(101), makeStroke(40.F, 40.F, 50.F, 50.F));
            model->addStroke("srcB", frame(101), makeStroke(60.F, 60.F, 70.F, 70.F));
            FTK_CHECK(model->hasSource("srcA"));
            FTK_CHECK(!model->hasSource("srcC"));

            int changes = 0;
            auto observer = ftk::ListObserver<models::ReviewAnnotation>::create(
                model->observeAnnotations(),
                [&changes](const std::vector<models::ReviewAnnotation>&) { ++changes; });
            changes = 0;
            model->removeSource("srcA");
            FTK_CHECK(1 == changes);
            FTK_CHECK(!model->hasSource("srcA"));
            FTK_CHECK(2 == model->getAnnotations().size());
            FTK_CHECK(2 == model->getStoredAnnotations().size());

            // The last change was the other file's second stroke.
            model->undo();
            FTK_CHECK(model->getStrokes("srcB", frame(101)).empty());
            FTK_CHECK(1 == model->getStrokes("srcB", frame(100)).size());
            FTK_CHECK(!model->hasSource("srcA"));
            // Before it, the closed file's: nothing to show for it.
            model->undo();
            FTK_CHECK(!model->hasSource("srcA"));
            FTK_CHECK(1 == model->getStrokes("srcB", frame(100)).size());
            model->redo();
            model->redo();
            FTK_CHECK(!model->hasSource("srcA"));
            FTK_CHECK(1 == model->getStrokes("srcB", frame(101)).size());

            // A review opened afterwards is its own: the same id is a file
            // again.
            models::ReviewAnnotation annotation;
            annotation.id = "a";
            annotation.sourceId = "srcA";
            annotation.time = frame(100);
            annotation.strokes.push_back(makeStroke(0.F, 0.F, 10.F, 10.F));
            model->setStoredAnnotations({ annotation });
            FTK_CHECK(model->hasSource("srcA"));
        }

        void AnnotationsModelTest::_undo()
        {
            auto model = models::AnnotationsModel::create();

            bool hasUndo = false;
            auto undoObserver = ftk::Observer<bool>::create(
                model->observeHasUndo(),
                [&hasUndo](bool value) { hasUndo = value; });

            FTK_CHECK(!hasUndo);
            model->addStroke("srcA", frame(100), makeStroke(0.F, 0.F, 10.F, 10.F));
            model->addStroke("srcA", frame(100), makeStroke(20.F, 20.F, 30.F, 30.F));
            FTK_CHECK(hasUndo);
            FTK_CHECK(2 == model->getStrokes("srcA", frame(100)).size());

            // Undo is multi-level: each stroke is its own step.
            model->undo();
            const bool oneLeft = 1 == model->getStrokes("srcA", frame(100)).size();
            model->undo();
            const bool noneLeft = model->getAnnotations().empty();

            // And redo brings them back.
            model->redo();
            const bool redone = 1 == model->getStrokes("srcA", frame(100)).size();

            FTK_CHECK(oneLeft);
            FTK_CHECK(noneLeft);
            FTK_CHECK(redone);
            const bool ok = oneLeft && noneLeft && redone;
            _print(ftk::Format("  multi-level undo and redo -> {0}").arg(ok ? "ok" : "FAILED"));
            if (!ok)
            {
                _error("Annotation undo/redo failed");
            }
        }

        void AnnotationsModelTest::_serialize()
        {
            // Annotations must survive the review file, points included.
            models::ReviewAnnotation annotation;
            annotation.id = "abc123";
            annotation.sourceId = "src456";
            annotation.time = frame(218);
            annotation.strokes.push_back(makeStroke(812.5F, 430.F, 815.F, 433.5F));

            const nlohmann::json json = annotation;
            const auto out = json.get<models::ReviewAnnotation>();

            FTK_CHECK(annotation == out);
            const bool ok = annotation == out;
            _print(ftk::Format("  annotation JSON round trip -> {0}").arg(ok ? "ok" : "FAILED"));
            if (!ok)
            {
                _error("ReviewAnnotation JSON round trip failed");
            }
        }
        void AnnotationsModelTest::_timeMap()
        {
            // A drawing is kept at its frame's own time and asked for at the
            // player's: with missing frames left out, frames 120, 156, 187,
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
            auto model = models::AnnotationsModel::create();
            model->setTimeMap(map);
            model->addStroke("srcA", frame(122), makeStroke(0.F, 0.F, 10.F, 10.F));
            model->addStroke("srcA", frame(122), makeStroke(20.F, 20.F, 30.F, 30.F));
            model->addStroke("srcA", frame(124), makeStroke(0.F, 0.F, 10.F, 10.F));
            FTK_CHECK(2 == model->getAnnotations().size());
            FTK_CHECK(2 == model->getStrokes("srcA", frame(122)).size());
            FTK_CHECK(1 == model->getStrokes("srcA", frame(124)).size());
            FTK_CHECK(model->getStrokes("srcA", frame(187)).empty());
            // Kept at the frames' own times, given at the player's.
            FTK_CHECK(2 == model->getStoredAnnotations().size());
            if (2 == model->getStoredAnnotations().size())
            {
                FTK_CHECK(models::sameTime(model->getStoredAnnotations()[0].time, frame(187)));
                FTK_CHECK(models::sameTime(model->getStoredAnnotations()[1].time, frame(924)));
                FTK_CHECK(models::sameTime(model->getAnnotations()[0].time, frame(122)));
                FTK_CHECK(models::sameTime(model->getAnnotations()[1].time, frame(124)));
            }

            // Changed, removed, erased and cleared by the player's time.
            const models::ReviewStroke moved = makeStroke(5.F, 5.F, 15.F, 15.F);
            model->setStroke("srcA", frame(122), 0, moved);
            FTK_CHECK(moved == model->getStrokes("srcA", frame(122))[0]);
            model->removeStroke("srcA", frame(122), 1);
            FTK_CHECK(1 == model->getStrokes("srcA", frame(122)).size());
            model->eraseStrokes("srcA", frame(124), ftk::V2F(5.F, 5.F), 3.F);
            FTK_CHECK(model->getStrokes("srcA", frame(124)).empty());
            FTK_CHECK(1 == model->getAnnotations().size());
            // Undone, one step at a time, in what is kept.
            model->undo();
            FTK_CHECK(1 == model->getStrokes("srcA", frame(124)).size());
            FTK_CHECK(2 == model->getStoredAnnotations().size());
            model->clearFrame({ "srcA" }, frame(124));
            FTK_CHECK(1 == model->getStoredAnnotations().size());
            FTK_CHECK(models::sameTime(model->getStoredAnnotations()[0].time, frame(187)));

            // The file played with every frame in its place again: the
            // drawing is at its frame, 187, and nowhere else.
            int changes = 0;
            auto observer = ftk::ListObserver<models::ReviewAnnotation>::create(
                model->observeAnnotations(),
                [&changes](const std::vector<models::ReviewAnnotation>&) { ++changes; });
            changes = 0;
            model->setTimeMap(tl::MediaTimeMap());
            FTK_CHECK(1 == changes);
            FTK_CHECK(1 == model->getStrokes("srcA", frame(187)).size());
            FTK_CHECK(model->getStrokes("srcA", frame(122)).empty());
            FTK_CHECK(model->getAnnotations() == model->getStoredAnnotations());

            // Replaced at the player's times, and at the frames' own.
            model->setTimeMap(map);
            auto annotations = model->getAnnotations();
            FTK_CHECK(models::sameTime(annotations[0].time, frame(122)));
            annotations[0].time = frame(121);
            model->setAnnotations(annotations);
            FTK_CHECK(models::sameTime(model->getStoredAnnotations()[0].time, frame(156)));
            model->setStoredAnnotations(annotations);
            FTK_CHECK(models::sameTime(model->getStoredAnnotations()[0].time, frame(121)));
            // Frame 121 of the file was left out: the frame showing before
            // it is 120.
            FTK_CHECK(models::sameTime(model->getAnnotations()[0].time, frame(120)));
        }
    }
}
