// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/ModelsTest/FilesModelTest.h>

#include <djv/ModelsTest/ModelsTestUtil.h>

#include <djv/Models/FilesModel.h>

#include <tlRender/Timeline/CompareOptions.h>

#include <ftk/UI/Settings.h>

#include <ftk/Core/Assert.h>
#include <ftk/Core/Format.h>
#include <ftk/Core/Math.h>
#include <ftk/Core/Observable.h>
#include <ftk/Core/ObservableList.h>
#include <ftk/Core/Path.h>

#include <filesystem>
#include <memory>
#include <vector>

namespace djv
{
    namespace models_tests
    {
        namespace
        {
            std::shared_ptr<models::FilesModelItem> makeItem(const std::string& name)
            {
                auto out = std::make_shared<models::FilesModelItem>();
                out->path = ftk::Path(name);
                return out;
            }
        }

        FilesModelTest::FilesModelTest(const std::shared_ptr<ftk::Context>& context) :
            ITest(context, "models_tests::FilesModelTest")
        {}

        std::shared_ptr<FilesModelTest> FilesModelTest::create(
            const std::shared_ptr<ftk::Context>& context)
        {
            return std::shared_ptr<FilesModelTest>(new FilesModelTest(context));
        }

        void FilesModelTest::run()
        {
            _files();
            _navigation();
            _audioChannel();
            _mediaReferences();
            _compare();
            _frameStore();
            _tileCompare();
            _reviewRestore();
            _frames();
            _refresh();
            _persistence();
        }

        void FilesModelTest::_frameStore()
        {
            // The frame store: a stored frame is the comparison's B until it
            // is let go.
            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);
            FTK_CHECK(!model->getFrameStore().has_value());
            FTK_CHECK(!model->getCompareFrameStore().has_value());

            models::StoredFrame stored;
            stored.frame.time = OTIO_NS::RationalTime(3.0, 24.0);
            stored.label = "render.0003.exr 3";
            model->setFrameStore(stored);
            FTK_CHECK(stored == *model->getFrameStore());
            FTK_CHECK(model->getCompareFrameStore().has_value());
            FTK_CHECK(stored.frame == *model->getCompareFrameStore());

            model->setFrameStore(std::nullopt);
            FTK_CHECK(!model->getFrameStore().has_value());
            FTK_CHECK(!model->getCompareFrameStore().has_value());
        }

        void FilesModelTest::_files()
        {
            typedef std::vector<std::shared_ptr<models::FilesModelItem> > Items;

            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);

            // Observe the files list.
            size_t count = 0;
            auto filesObserver = ftk::ListObserver<std::shared_ptr<models::FilesModelItem> >::create(
                model->observeFiles(),
                [&count](const Items& value) { count = value.size(); });

            // Observe the "A" index. It starts at -1, no file, so that the
            // first file, at index zero, is a change that notifies.
            int aIndex = -1;
            size_t aIndexCount = 0;
            auto aIndexObserver = ftk::Observer<int>::create(
                model->observeAIndex(),
                [&aIndex, &aIndexCount](int value)
                {
                    aIndex = value;
                    ++aIndexCount;
                });

            // Empty by default.
            FTK_CHECK(model->getFiles().empty());
            FTK_CHECK(!model->getA());
            FTK_CHECK(-1 == model->getAIndex());

            // Adding a file appends it and makes it the "A" file; the
            // observers fire.
            auto item0 = makeItem("file0.exr");
            model->add(item0);
            FTK_CHECK(1 == model->getFiles().size());
            FTK_CHECK(item0 == model->getA());
            FTK_CHECK(0 == model->getAIndex());
            FTK_CHECK(1 == count);
            FTK_CHECK(0 == aIndex);
            FTK_CHECK(2 == aIndexCount);

            auto item1 = makeItem("file1.exr");
            auto item2 = makeItem("file2.exr");
            model->add(item1);
            model->add(item2);
            FTK_CHECK(3 == model->getFiles().size());
            FTK_CHECK(item2 == model->getA());
            FTK_CHECK(2 == model->getAIndex());

            // Moving a file changes where it sits, not what is being looked
            // at: the "A" and "B" choices follow their items, only the
            // indexes move. Adding a batch changes "A" once, at the end.
            model->add({ makeItem("file3.exr"), makeItem("file4.exr") });
            FTK_CHECK(5 == model->getFiles().size());
            FTK_CHECK(4 == model->getAIndex());
            model->setA(0);
            model->setB(1, true);
            model->move(0, 4);
            FTK_CHECK(item0 == model->getFiles()[4]);
            FTK_CHECK(item1 == model->getFiles()[0]);
            FTK_CHECK(item0 == model->getA());
            FTK_CHECK(4 == model->getAIndex());
            FTK_CHECK(std::vector<int>{ 0 } == model->getBIndexes());
            model->move(4, 0);
            FTK_CHECK(item0 == model->getFiles()[0]);
            FTK_CHECK(0 == model->getAIndex());
            FTK_CHECK(std::vector<int>{ 1 } == model->getBIndexes());
            // Out of range does nothing.
            model->move(0, 5);
            model->move(-1, 0);
            FTK_CHECK(item0 == model->getFiles()[0]);
            model->clearB();
            model->close(4);
            model->close(3);

            // Closing a file removes it and re-clamps the "A" index.
            model->close(1);
            FTK_CHECK(2 == model->getFiles().size());

            // Closing all empties the list and clears the "A" file.
            model->closeAll();
            FTK_CHECK(model->getFiles().empty());
            FTK_CHECK(!model->getA());
        }

        void FilesModelTest::_navigation()
        {
            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);
            model->add(makeItem("file0.exr"));
            model->add(makeItem("file1.exr"));
            model->add(makeItem("file2.exr"));

            // "A" navigation. next()/prev() wrap around the ends.
            model->setA(0);
            FTK_CHECK(0 == model->getAIndex());
            model->next();
            FTK_CHECK(1 == model->getAIndex());
            model->next();
            model->next();                     // wraps from the last to the first
            FTK_CHECK(0 == model->getAIndex());
            model->prev();                     // wraps from the first to the last
            FTK_CHECK(2 == model->getAIndex());
            model->first();
            FTK_CHECK(0 == model->getAIndex());
            model->last();
            FTK_CHECK(2 == model->getAIndex());

            // "B" files (compare). In the default single-buffer compare mode,
            // selecting a "B" file replaces any previous one; toggling the same
            // index again removes it. (Multiple simultaneous "B" files are only
            // allowed in tile mode, whose transition behavior is left to a
            // dedicated compare-options test.)
            model->setA(0);
            model->toggleB(1);
            FTK_CHECK(std::vector<int>({ 1 }) == model->getBIndexes());
            model->toggleB(2);                 // replaces (single-buffer mode)
            FTK_CHECK(std::vector<int>({ 2 }) == model->getBIndexes());
            model->toggleB(2);                 // toggle off
            FTK_CHECK(model->getBIndexes().empty());

            // clearB() removes all "B" files.
            model->toggleB(1);
            FTK_CHECK(!model->getBIndexes().empty());
            model->clearB();
            FTK_CHECK(model->getBIndexes().empty());
        }

        void FilesModelTest::_audioChannel()
        {
            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);

            int channel = 0;
            auto channelObserver = ftk::Observer<int>::create(
                model->observeAudioChannel(),
                [&channel](int value) { channel = value; });
            FTK_CHECK(-1 == channel);

            // Each file keeps its own channel, and the observable follows the
            // "A" file.
            auto item0 = makeItem("file0.mov");
            auto item1 = makeItem("file1.mov");
            model->add(item0);
            model->add(item1);
            model->setAudioChannel(item1, 5);
            FTK_CHECK(5 == item1->audioChannel);
            FTK_CHECK(5 == model->getAudioChannel());
            FTK_CHECK(5 == channel);
            model->setA(0);
            FTK_CHECK(-1 == channel);
            model->setAudioChannel(item0, 1);
            FTK_CHECK(1 == channel);
            model->setA(1);
            FTK_CHECK(5 == channel);

            // Setting a file other than "A" leaves the observable alone.
            model->setAudioChannel(item0, 0);
            FTK_CHECK(0 == item0->audioChannel);
            FTK_CHECK(5 == channel);

            // Below -1 is all of the channels.
            model->setAudioChannel(item1, -5);
            FTK_CHECK(-1 == channel);

            // A file opened again is a new item, with all of the channels.
            model->setAudioChannel(item1, 5);
            model->closeAll();
            FTK_CHECK(-1 == channel);
            model->add(makeItem("file1.mov"));
            FTK_CHECK(-1 == channel);
        }

        void FilesModelTest::_mediaReferences()
        {
            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);

            std::vector<std::string> keys;
            auto keysObserver = ftk::ListObserver<std::string>::create(
                model->observeMediaReferenceKeys(),
                [&keys](const std::vector<std::string>& value) { keys = value; });

            // Each file keeps its own key, as authored to begin with.
            auto item0 = makeItem("shot.otio");
            item0->mediaReferenceKeys = { "Full", "Proxy" };
            item0->mediaReferenceKeysKnown = true;
            auto item1 = makeItem("shot.otioz");
            item1->mediaReferenceKeys = { "Full", "Proxy" };
            item1->mediaReferenceKeysKnown = true;
            model->add(item0);
            model->add(item1);
            FTK_CHECK(std::vector<std::string>({ "", "" }) == keys);

            model->setMediaReferenceKey(item0, "Proxy");
            FTK_CHECK("Proxy" == item0->mediaReferenceKey);
            FTK_CHECK(std::vector<std::string>({ "Proxy", "" }) == keys);

            // A key the file does not use is ignored.
            model->setMediaReferenceKey(item1, "Half");
            FTK_CHECK(item1->mediaReferenceKey.empty());

            // The cycle is the "A" file's, and goes from the authored
            // references to the first key and around.
            model->setA(1);
            model->nextMediaReferenceKey();
            FTK_CHECK("Full" == item1->mediaReferenceKey);
            model->nextMediaReferenceKey();
            FTK_CHECK("Proxy" == item1->mediaReferenceKey);
            model->nextMediaReferenceKey();
            FTK_CHECK("Full" == item1->mediaReferenceKey);
            FTK_CHECK("Proxy" == item0->mediaReferenceKey);

            // A file not opened yet takes any key, to be checked when it is.
            auto item2 = makeItem("other.otio");
            model->add(item2);
            model->setMediaReferenceKey(item2, "Half");
            FTK_CHECK("Half" == item2->mediaReferenceKey);

            // Back to the authored references.
            model->setMediaReferenceKey(item1, "");
            FTK_CHECK(std::vector<std::string>({ "Proxy", "", "Half" }) == keys);
        }

        void FilesModelTest::_compare()
        {
            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);

            // Compare time (an enum; the default is Relative).
            tl::CompareTime compareTime = tl::CompareTime::First;
            auto compareTimeObserver = ftk::Observer<tl::CompareTime>::create(
                model->observeCompareTime(),
                [&compareTime](const tl::CompareTime& value) { compareTime = value; });
            FTK_CHECK(tl::CompareTime::Relative == model->getCompareTime());
            model->setCompareTime(tl::CompareTime::Absolute);
            FTK_CHECK(tl::CompareTime::Absolute == model->getCompareTime());
            FTK_CHECK(tl::CompareTime::Absolute == compareTime);

            // Compare options.
            bool observed = false;
            auto compareOptionsObserver = ftk::Observer<tl::CompareOptions>::create(
                model->observeCompareOptions(),
                [&observed](const tl::CompareOptions&) { observed = true; });
            observed = false;
            tl::CompareOptions options;
            options.overlay = 0.75F;
            model->setCompareOptions(options);
            FTK_CHECK(ftk::fuzzyCompare(0.75F, model->getCompareOptions().overlay));
            FTK_CHECK(observed);
        }

        void FilesModelTest::_tileCompare()
        {
            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);
            model->add(makeItem("file0.exr"));
            model->add(makeItem("file1.exr"));
            model->add(makeItem("file2.exr"));
            model->add(makeItem("file3.exr"));
            model->setA(0);

            // Tile mode is the only mode that keeps several "B" files, so a
            // review can hold more than two sources there.
            tl::CompareOptions options;
            options.compare = tl::Compare::Tile;
            model->setCompareOptions(options);
            model->clearB();
            model->setB(1, true);
            model->setB(2, true);
            model->setB(3, true);
            FTK_CHECK(std::vector<int>({ 1, 2, 3 }) == model->getBIndexes());

            // "A" stays the master source: it is the first active file, ahead of
            // every "B", whatever the mode.
            FTK_CHECK(4 == model->getActive().size());
            FTK_CHECK(model->getA() == model->getActive()[0]);

            // Switching to a single-buffer mode truncates "B" down to one file;
            // "A" is never dropped.
            options.compare = tl::Compare::Horizontal;
            model->setCompareOptions(options);
            FTK_CHECK(1 == model->getBIndexes().size());
            FTK_CHECK(0 == model->getAIndex());
            FTK_CHECK(model->getA() == model->getActive()[0]);

            // Turning the tiles on shows every file that is open: from the
            // one "B" of another mode, the others in their order (#997).
            options.compare = tl::Compare::Tile;
            model->setCompareOptions(options);
            FTK_CHECK(std::vector<int>({ 1, 2, 3 }) == model->getBIndexes());
            FTK_CHECK(4 == model->getActive().size());

            // And from no comparison and no "B", whichever file is "A".
            options.compare = tl::Compare::None;
            model->setCompareOptions(options);
            model->clearB();
            model->setA(2);
            options.compare = tl::Compare::Tile;
            model->setCompareOptions(options);
            FTK_CHECK(2 == model->getAIndex());
            FTK_CHECK(std::vector<int>({ 0, 1, 3 }) == model->getBIndexes());

            // Once on, the "B" files are the ones chosen: another option
            // changing does not bring the rest back.
            model->setB(0, false);
            model->setB(3, false);
            FTK_CHECK(std::vector<int>({ 1 }) == model->getBIndexes());
            options.wipeCenter = ftk::V2F(.25F, .5F);
            model->setCompareOptions(options);
            FTK_CHECK(std::vector<int>({ 1 }) == model->getBIndexes());

            // Two files open are two tiles, and one is itself.
            {
                auto two = models::FilesModel::create(settings);
                two->add(makeItem("file0.exr"));
                two->add(makeItem("file1.exr"));
                two->setA(0);
                tl::CompareOptions tile;
                tile.compare = tl::Compare::Tile;
                two->setCompareOptions(tile);
                FTK_CHECK(std::vector<int>({ 1 }) == two->getBIndexes());
                auto one = models::FilesModel::create(settings);
                one->add(makeItem("file0.exr"));
                one->setCompareOptions(tile);
                FTK_CHECK(one->getBIndexes().empty());
            }
        }

        void FilesModelTest::_reviewRestore()
        {
            // Replay the order used when a review is opened (see
            // App::_applyReview):
            // add every file, set the compare options, clear "B", rebuild "B",
            // then set "A" last. This must hold for every compare mode.
            const std::vector<tl::Compare> modes =
            {
                tl::Compare::None,
                tl::Compare::B,
                tl::Compare::Wipe,
                tl::Compare::Butterfly,
                tl::Compare::Overlay,
                tl::Compare::Difference,
                tl::Compare::Horizontal,
                tl::Compare::Vertical,
                tl::Compare::Tile
            };
            for (const auto mode : modes)
            {
                auto settings = createTestSettings(_context);
                auto model = models::FilesModel::create(settings);
                for (int i = 0; i < 4; ++i)
                {
                    model->add(makeItem("file" + std::to_string(i) + ".exr"));
                }

                // A review saved with "A" = file0 and "B" = the other three.
                tl::CompareOptions options;
                options.compare = mode;
                model->setCompareOptions(options);
                model->clearB();
                model->setB(1, true);
                model->setB(2, true);
                model->setB(3, true);
                model->setA(0);

                // "A" is restored as saved in every mode, and remains the first
                // active file -- the master the player and the timeline follow.
                FTK_CHECK(0 == model->getAIndex());
                FTK_CHECK(!model->getActive().empty());
                FTK_CHECK(model->getA() == model->getActive()[0]);

                // Only tile mode keeps all three "B" files; the others collapse
                // to the last one selected.
                const size_t expectedB = tl::Compare::Tile == mode ? 3 : 1;
                FTK_CHECK(expectedB == model->getBIndexes().size());

                // FTK_ASSERT is compiled out in Release builds, so report the
                // observed state explicitly to keep this meaningful there too.
                const bool aOk =
                    0 == model->getAIndex() &&
                    !model->getActive().empty() &&
                    model->getA() == model->getActive()[0];
                const bool bOk = expectedB == model->getBIndexes().size();
                _print(ftk::Format("  {0}: A index {1}, B count {2} (expected {3}) -> {4}").
                    arg(tl::getLabel(mode)).
                    arg(model->getAIndex()).
                    arg(model->getBIndexes().size()).
                    arg(expectedB).
                    arg(aOk && bOk ? "ok" : "FAILED"));
                if (!aOk || !bOk)
                {
                    _error(ftk::Format("Review restore failed for compare mode {0}").
                        arg(tl::getLabel(mode)));
                }
            }
        }
        void FilesModelTest::_frames()
        {
            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);

            auto item = makeItem("/tmp/render.0050.exr");
            item->path.setFrames(ftk::RangeI64(50, 52));
            item->currentTime = OTIO_NS::RationalTime(51.0, 24.0);
            item->inOutRange = OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(50.0, 24.0),
                OTIO_NS::RationalTime(3.0, 24.0));
            model->add(item);

            std::shared_ptr<models::FilesModelItem> reloaded;
            auto observer = ftk::Observer<std::shared_ptr<models::FilesModelItem> >::create(
                model->observeReload(),
                [&reloaded](const std::shared_ptr<models::FilesModelItem>& value)
                {
                    reloaded = value;
                },
                ftk::ObserverAction::Suppress);

            // Stating a wider range reopens the file, and drops the in/out
            // range, which was in the old range's terms.
            model->setFrames(item, ftk::RangeI64(1, 100));
            FTK_CHECK(reloaded == item);
            FTK_CHECK(item->path.getFrames().has_value());
            FTK_CHECK(ftk::RangeI64(1, 100) == item->path.getFrames().value());
            FTK_CHECK(!item->inOutRange.has_value());

            // The same range again is not a reopen.
            reloaded.reset();
            model->setFrames(item, ftk::RangeI64(1, 100));
            FTK_CHECK(!reloaded);

            // A range stated against what the file was opened as, not
            // against the frame parsed out of its name. Opening one file of a
            // sequence leaves the path knowing only that frame, so narrowing
            // the range down to it is still a change.
            {
                auto opened = makeItem("/tmp/shot.0001.exr");
                FTK_CHECK(ftk::RangeI64(1, 1) == opened->path.getFrames().value());
                opened->timeRange = OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(1.0, 24.0),
                    OTIO_NS::RationalTime(5.0, 24.0));
                model->add(opened);

                reloaded.reset();
                model->setFrames(opened, ftk::RangeI64(1, 1));
                FTK_CHECK(reloaded == opened);
                FTK_CHECK(ftk::RangeI64(1, 1) == opened->path.getFrames().value());

                // And the range it was opened as is not a change.
                opened->timeRange = OTIO_NS::TimeRange(
                    OTIO_NS::RationalTime(1.0, 24.0),
                    OTIO_NS::RationalTime(1.0, 24.0));
                reloaded.reset();
                model->setFrames(opened, ftk::RangeI64(1, 1));
                FTK_CHECK(!reloaded);
            }

            // A file the model does not hold is ignored. Parsing the number
            // out of its name already gave it a range of that one frame, so
            // what is checked is that the range did not move.
            auto other = makeItem("/tmp/other.0001.exr");
            FTK_CHECK(ftk::RangeI64(1, 1) == other->path.getFrames().value());
            model->setFrames(other, ftk::RangeI64(1, 10));
            FTK_CHECK(!reloaded);
            FTK_CHECK(ftk::RangeI64(1, 1) == other->path.getFrames().value());
        }

        void FilesModelTest::_refresh()
        {
            // The items are shared objects written to in place: the frame
            // range and the layers are filled in once a file has been
            // opened, and the list of items does not change when they are.
            // refresh() is what says so, and it is what the tools rebuild
            // from -- without it a file that was reopened goes on being shown
            // as it was before.
            typedef std::vector<std::shared_ptr<models::FilesModelItem> > Items;

            auto settings = createTestSettings(_context);
            auto model = models::FilesModel::create(settings);

            size_t count = 0;
            Items observed;
            auto observer = ftk::ListObserver<std::shared_ptr<models::FilesModelItem> >::create(
                model->observeFiles(),
                [&count, &observed](const Items& value)
                {
                    ++count;
                    observed = value;
                },
                ftk::ObserverAction::Suppress);

            auto item = makeItem("/tmp/render.0001.exr");
            model->add(item);
            FTK_CHECK(1 == count);
            FTK_CHECK(Items({ item }) == observed);

            // The list is the same list, and it is announced again.
            item->timeRange = OTIO_NS::TimeRange(
                OTIO_NS::RationalTime(1.0, 24.0),
                OTIO_NS::RationalTime(10.0, 24.0));
            model->refresh();
            FTK_CHECK(2 == count);
            FTK_CHECK(Items({ item }) == observed);

            // Adding and removing carry on saying so on their own.
            auto second = makeItem("/tmp/other.0001.exr");
            model->add(second);
            FTK_CHECK(3 == count);
            FTK_CHECK(Items({ item, second }) == observed);

            model->refresh();
            FTK_CHECK(4 == count);
            FTK_CHECK(Items({ item, second }) == observed);

            model->close(1);
            FTK_CHECK(5 == count);
            FTK_CHECK(Items({ item }) == observed);

            model->closeAll();
            FTK_CHECK(6 == count);
            FTK_CHECK(observed.empty());

            // With nothing open there is still a list to announce.
            model->refresh();
            FTK_CHECK(7 == count);
            FTK_CHECK(observed.empty());
        }

        void FilesModelTest::_persistence()
        {
            // FilesModel persists the compare options and compare time (not the
            // open files, which are session state). A temporary file lets the
            // state survive across model instances.
            const std::filesystem::path path =
                std::filesystem::temp_directory_path() / "djv-FilesModelTest.json";
            std::filesystem::remove(path);

            {
                auto settings = ftk::Settings::create(_context, path, true);
                auto model = models::FilesModel::create(settings);
                model->setCompareTime(tl::CompareTime::Absolute);
                tl::CompareOptions options;
                options.overlay = 0.75F;
                model->setCompareOptions(options);
            }

            {
                auto settings = ftk::Settings::create(_context, path, false);
                auto model = models::FilesModel::create(settings);
                FTK_CHECK(tl::CompareTime::Absolute == model->getCompareTime());
                FTK_CHECK(ftk::fuzzyCompare(0.75F, model->getCompareOptions().overlay));
            }

            std::filesystem::remove(path);
        }
    }
}
