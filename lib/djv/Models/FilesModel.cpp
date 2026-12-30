// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/FilesModel.h>
#include <djv/Models/SettingsKeys.h>

#include <opentimelineio/clip.h>

#include <ftk/UI/Settings.h>
#include <ftk/Core/Math.h>

#include <algorithm>

namespace djv
{
    namespace models
    {
        struct FilesModel::Private
        {
            std::shared_ptr<ftk::Settings> settings;

            std::shared_ptr<ftk::ObservableList<std::shared_ptr<FilesModelItem> > > files;
            std::shared_ptr<ftk::Observable<std::shared_ptr<FilesModelItem> > > a;
            std::shared_ptr<ftk::Observable<int> > aIndex;
            std::shared_ptr<ftk::ObservableList<std::shared_ptr<FilesModelItem> > > b;
            std::shared_ptr<ftk::ObservableList<int> > bIndexes;
            std::shared_ptr<ftk::ObservableList<std::shared_ptr<FilesModelItem> > > active;
            std::shared_ptr<ftk::ObservableList<int> > layers;
            std::shared_ptr<ftk::ObservableList<std::string> > mediaReferenceKeys;
            std::shared_ptr<ftk::Observable<int> > audioChannel;
            std::shared_ptr<ftk::Observable<std::shared_ptr<FilesModelItem> > > reload;
            std::shared_ptr<ftk::Observer<std::shared_ptr<FilesModelItem> > > aObserver;
            std::shared_ptr<ftk::Observable<tl::CompareOptions> > compareOptions;
            std::shared_ptr<ftk::Observable<tl::CompareTime> > compareTime;
            std::shared_ptr<ftk::Observable<bool> > wipeHandles;
            std::shared_ptr<ftk::Observable<std::optional<StoredFrame> > > storedFrame;
        };

        void FilesModel::_init(const std::shared_ptr<ftk::Settings>& settings)
        {
            FTK_P();

            p.settings = settings;

            p.files = ftk::ObservableList<std::shared_ptr<FilesModelItem> >::create();
            p.a = ftk::Observable<std::shared_ptr<FilesModelItem> >::create();
            p.reload = ftk::Observable<std::shared_ptr<FilesModelItem> >::create();
            // -1 is what _getIndex() reports with no A file; starting at the
            // default of zero reads as "the first file" and swallows the
            // notification when the first file arrives at index zero.
            p.aIndex = ftk::Observable<int>::create(-1);
            p.b = ftk::ObservableList<std::shared_ptr<FilesModelItem> >::create();
            p.bIndexes = ftk::ObservableList<int>::create();
            p.active = ftk::ObservableList<std::shared_ptr<FilesModelItem> >::create();
            p.layers = ftk::ObservableList<int>::create();
            p.mediaReferenceKeys = ftk::ObservableList<std::string>::create();
            p.audioChannel = ftk::Observable<int>::create(-1);
            // Followed from the "A" file itself rather than set alongside it,
            // since every way of changing the "A" file has to carry it along.
            p.aObserver = ftk::Observer<std::shared_ptr<FilesModelItem> >::create(
                p.a,
                [this](const std::shared_ptr<FilesModelItem>& value)
                {
                    _p->audioChannel->setIfChanged(value ? value->audioChannel : -1);
                });
            tl::CompareOptions compareOptions;
            p.settings->getT(settingsKeys::filesCompareWipeCenter, compareOptions.wipeCenter);
            p.settings->getT(settingsKeys::filesCompareWipeRotation, compareOptions.wipeRotation);
            p.settings->getT(settingsKeys::filesCompareOverlay, compareOptions.overlay);
            p.settings->getT(
                settingsKeys::filesCompareDifferenceGain, compareOptions.differenceGain);
            p.settings->getT(settingsKeys::filesCompareSameSize, compareOptions.sameSize);
            p.compareOptions = ftk::Observable<tl::CompareOptions>::create(compareOptions);
            std::string s;
            p.settings->get(settingsKeys::filesCompareTime, s);
            tl::CompareTime compareTime = tl::CompareTime::First;
            from_string(s, compareTime);
            p.compareTime = ftk::Observable<tl::CompareTime>::create(compareTime);
            bool wipeHandles = true;
            p.settings->getT(settingsKeys::filesCompareWipeHandles, wipeHandles);
            p.wipeHandles = ftk::Observable<bool>::create(wipeHandles);
            p.storedFrame = ftk::Observable<std::optional<StoredFrame> >::create();
        }

        FilesModel::FilesModel() :
            _p(new Private)
        {}

        FilesModel::~FilesModel()
        {
            save();
        }

        void FilesModel::save()
        {
            FTK_P();
            auto compareOptions = p.compareOptions->get();
            p.settings->setT(settingsKeys::filesCompareWipeCenter, compareOptions.wipeCenter);
            p.settings->setT(settingsKeys::filesCompareWipeRotation, compareOptions.wipeRotation);
            p.settings->setT(settingsKeys::filesCompareOverlay, compareOptions.overlay);
            p.settings->setT(
                settingsKeys::filesCompareDifferenceGain, compareOptions.differenceGain);
            p.settings->setT(settingsKeys::filesCompareSameSize, compareOptions.sameSize);
            p.settings->set(settingsKeys::filesCompareTime, to_string(p.compareTime->get()));
            p.settings->setT(settingsKeys::filesCompareWipeHandles, p.wipeHandles->get());
        }

        std::shared_ptr<FilesModel> FilesModel::create(const std::shared_ptr<ftk::Settings>& settings)
        {
            auto out = std::shared_ptr<FilesModel>(new FilesModel);
            out->_init(settings);
            return out;
        }

        const std::vector<std::shared_ptr<FilesModelItem> >& FilesModel::getFiles() const
        {
            return _p->files->get();
        }

        std::shared_ptr<ftk::IObservableList<std::shared_ptr<FilesModelItem> > > FilesModel::observeFiles() const
        {
            return _p->files;
        }

        const std::shared_ptr<FilesModelItem>& FilesModel::getA() const
        {
            return _p->a->get();
        }

        std::shared_ptr<ftk::IObservable<std::shared_ptr<FilesModelItem> > > FilesModel::observeA() const
        {
            return _p->a;
        }

        int FilesModel::getAIndex() const
        {
            return _p->aIndex->get();
        }

        std::shared_ptr<ftk::IObservable<int> > FilesModel::observeAIndex() const
        {
            return _p->aIndex;
        }

        const std::vector<std::shared_ptr<FilesModelItem> >& FilesModel::getB() const
        {
            return _p->b->get();
        }

        std::shared_ptr<ftk::IObservableList<std::shared_ptr<FilesModelItem> > > FilesModel::observeB() const
        {
            return _p->b;
        }

        const std::vector<int>& FilesModel::getBIndexes() const
        {
            return _p->bIndexes->get();
        }

        std::shared_ptr<ftk::IObservableList<int> > FilesModel::observeBIndexes() const
        {
            return _p->bIndexes;
        }

        const std::vector<std::shared_ptr<FilesModelItem> >& FilesModel::getActive() const
        {
            return _p->active->get();
        }

        std::shared_ptr<ftk::IObservableList<std::shared_ptr<FilesModelItem> > > FilesModel::observeActive() const
        {
            return _p->active;
        }

        void FilesModel::add(const std::shared_ptr<FilesModelItem>& item)
        {
            FTK_P();

            p.files->pushBack(item);

            p.a->setIfChanged(p.files->getItem(p.files->getSize() - 1));
            p.aIndex->setIfChanged(_getIndex(p.a->get()));

            p.active->setIfChanged(_getActive());
            p.layers->setIfChanged(_getLayers());
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        void FilesModel::add(const std::vector<std::shared_ptr<FilesModelItem> >& items)
        {
            FTK_P();
            if (items.empty())
            {
                return;
            }

            auto files = p.files->get();
            files.insert(files.end(), items.begin(), items.end());
            p.files->setIfChanged(files);

            p.a->setIfChanged(p.files->getItem(p.files->getSize() - 1));
            p.aIndex->setIfChanged(_getIndex(p.a->get()));

            p.active->setIfChanged(_getActive());
            p.layers->setIfChanged(_getLayers());
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        void FilesModel::close()
        {
            FTK_P();
            if (p.a->get())
            {
                close(_getIndex(p.a->get()));
            }
        }

        void FilesModel::move(int from, int to)
        {
            FTK_P();
            auto files = p.files->get();
            const int size = static_cast<int>(files.size());
            if (from >= 0 && from < size &&
                to >= 0 && to < size &&
                from != to)
            {
                auto item = files[from];
                files.erase(files.begin() + from);
                files.insert(files.begin() + to, item);
                p.files->setIfChanged(files);

                // The "A" and "B" items are unchanged, so nothing reopens;
                // only where they sit in the list has moved.
                p.aIndex->setIfChanged(_getIndex(p.a->get()));
                p.bIndexes->setIfChanged(_getBIndexes());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::close(int index)
        {
            FTK_P();
            auto files = p.files->get();
            if (index >= 0 && index < static_cast<int>(files.size()))
            {
                const int aPrevIndex = _getIndex(p.a->get());

                files.erase(files.begin() + index);
                p.files->setIfChanged(files);

                if (aPrevIndex == index)
                {
                    const int aNewIndex = ftk::clamp(aPrevIndex, 0, static_cast<int>(files.size()) - 1);
                    p.a->setIfChanged(aNewIndex != -1 ? files[aNewIndex] : nullptr);
                }
                p.aIndex->setIfChanged(_getIndex(p.a->get()));

                auto b = p.b->get();
                auto j = b.begin();
                while (j != b.end())
                {
                    const auto k = std::find(files.begin(), files.end(), *j);
                    if (k == files.end())
                    {
                        j = b.erase(j);
                    }
                    else
                    {
                        ++j;
                    }
                }
                p.b->setIfChanged(b);
                p.bIndexes->setIfChanged(_getBIndexes());

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());

                if (files.size() <= 1)
                {
                    auto compareOptions = p.compareOptions->get();
                    compareOptions.compare = tl::Compare::None;
                    p.compareOptions->setIfChanged(compareOptions);
                }
            }
        }

        void FilesModel::closeAll()
        {
            FTK_P();

            p.files->clear();

            p.a->setIfChanged(nullptr);
            p.aIndex->setIfChanged(-1);

            p.b->clear();
            p.bIndexes->setIfChanged(_getBIndexes());

            p.active->setIfChanged(_getActive());
            p.layers->setIfChanged(_getLayers());
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        void FilesModel::setA(int index)
        {
            FTK_P();
            const int prevIndex = _getIndex(p.a->get());
            if (index >= 0 && index < static_cast<int>(p.files->getSize()) && index != prevIndex)
            {
                p.a->setIfChanged(p.files->getItem(index));
                p.aIndex->setIfChanged(_getIndex(p.a->get()));

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::setB(int index, bool value)
        {
            FTK_P();
            if (index >= 0 && index < static_cast<int>(p.files->getSize()))
            {
                auto b = p.b->get();
                const auto bIndexes = _getBIndexes();
                const auto i = std::find(bIndexes.begin(), bIndexes.end(), index);
                if (value && i == bIndexes.end())
                {
                    b.push_back(p.files->getItem(index));
                    switch (p.compareOptions->get().compare)
                    {
                    case tl::Compare::None:
                    case tl::Compare::B:
                    case tl::Compare::Wipe:
                    case tl::Compare::Butterfly:
                    case tl::Compare::Overlay:
                    case tl::Compare::Difference:
                    case tl::Compare::Horizontal:
                    case tl::Compare::Vertical:
                        if (b.size() > 1)
                        {
                            b.erase(b.begin());
                        }
                        break;
                    default: break;
                    }
                }
                else if (!value && i != bIndexes.end())
                {
                    b.erase(b.begin() + (i - bIndexes.begin()));
                }
                p.b->setIfChanged(b);
                p.bIndexes->setIfChanged(_getBIndexes());

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::toggleB(int index)
        {
            FTK_P();
            if (index >= 0 && index < static_cast<int>(p.files->getSize()))
            {
                const auto& item = p.files->getItem(index);
                setB(index, p.b->indexOf(item) == ftk::ObservableListInvalidIndex);
            }
        }

        void FilesModel::clearB()
        {
            FTK_P();
            if (!p.b->isEmpty())
            {
                p.b->clear();
                p.bIndexes->setIfChanged(_getBIndexes());

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::first()
        {
            FTK_P();
            const int prevIndex = _getIndex(p.a->get());
            if (!p.files->isEmpty() && prevIndex != 0)
            {
                p.a->setIfChanged(p.files->getItem(0));
                p.aIndex->setIfChanged(_getIndex(p.a->get()));

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::last()
        {
            FTK_P();
            const int index = static_cast<int>(p.files->getSize()) - 1;
            const int prevIndex = _getIndex(p.a->get());
            if (!p.files->isEmpty() && index != prevIndex)
            {
                p.a->setIfChanged(p.files->getItem(index));
                p.aIndex->setIfChanged(_getIndex(p.a->get()));

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::next()
        {
            FTK_P();
            if (!p.files->isEmpty())
            {
                const int prevIndex = _getIndex(p.a->get());
                int index = prevIndex + 1;
                if (index >= static_cast<int>(p.files->getSize()))
                {
                    index = 0;
                }
                p.a->setIfChanged(p.files->getItem(index));
                p.aIndex->setIfChanged(_getIndex(p.a->get()));

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::prev()
        {
            FTK_P();
            if (!p.files->isEmpty())
            {
                const int prevIndex = _getIndex(p.a->get());
                int index = prevIndex - 1;
                if (index < 0)
                {
                    index = p.files->getSize() - 1;
                }
                p.a->setIfChanged(p.files->getItem(index));
                p.aIndex->setIfChanged(_getIndex(p.a->get()));

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::firstB()
        {
            FTK_P();

            p.b->clear();
            if (!p.files->isEmpty())
            {
                p.b->pushBack(p.files->getItem(0));
            }
            p.bIndexes->setIfChanged(_getBIndexes());

            p.active->setIfChanged(_getActive());
            p.layers->setIfChanged(_getLayers());
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        void FilesModel::lastB()
        {
            FTK_P();

            p.b->clear();
            if (!p.files->isEmpty())
            {
                p.b->pushBack(p.files->getItem(p.files->getSize() - 1));
            }
            p.bIndexes->setIfChanged(_getBIndexes());

            p.active->setIfChanged(_getActive());
            p.layers->setIfChanged(_getLayers());
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        void FilesModel::nextB()
        {
            FTK_P();

            int index = 0;
            const auto bIndexes = _getBIndexes();
            if (!bIndexes.empty())
            {
                index = bIndexes[bIndexes.size() - 1];
                ++index;
            }
            if (index >= static_cast<int>(p.files->getSize()))
            {
                index = 0;
            }
            p.b->clear();
            if (index >= 0 && index < static_cast<int>(p.files->getSize()))
            {
                p.b->pushBack(p.files->getItem(index));
            }
            p.bIndexes->setIfChanged(_getBIndexes());

            p.active->setIfChanged(_getActive());
            p.layers->setIfChanged(_getLayers());
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        void FilesModel::prevB()
        {
            FTK_P();

            int index = 0;
            const auto bIndexes = _getBIndexes();
            if (!bIndexes.empty())
            {
                index = bIndexes[0];
                --index;
            }
            if (index < 0)
            {
                index = static_cast<int>(p.files->getSize()) - 1;
            }
            p.b->clear();
            if (index >= 0 && index < static_cast<int>(p.files->getSize()))
            {
                p.b->pushBack(p.files->getItem(index));
            }
            p.bIndexes->setIfChanged(_getBIndexes());

            p.active->setIfChanged(_getActive());
            p.layers->setIfChanged(_getLayers());
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        std::shared_ptr<ftk::IObservableList<int> > FilesModel::observeLayers() const
        {
            return _p->layers;
        }

        void FilesModel::setFrames(
            const std::shared_ptr<FilesModelItem>& item,
            const ftk::RangeI64& value)
        {
            FTK_P();
            const int index = _getIndex(item);
            if (index != -1)
            {
                const auto& file = p.files->getItem(index);

                // What the file covers now. Until a range has been stated for
                // it that is the range it was opened as, not the one on the
                // path: a path that names one file carries the single frame
                // parsed out of its name, so comparing against that takes a
                // range matching the file name as no change at all.
                ftk::RangeI64 current;
                if (file->timeRange.has_value())
                {
                    const int64_t start = static_cast<int64_t>(
                        file->timeRange->start_time().value());
                    current = ftk::RangeI64(
                        start,
                        start + static_cast<int64_t>(
                            file->timeRange->duration().value()) - 1);
                }
                else if (file->path.getFrames().has_value())
                {
                    current = file->path.getFrames().value();
                }

                if (current != value || !file->framesStated)
                {
                    file->path.setFrames(value);
                    file->framesStated = true;

                    // In timeline time, so the range moving out from under it
                    // makes it meaningless. The current time is brought back
                    // inside the range when the file is reopened, where the
                    // live playback position is known.
                    file->inOutRange.reset();

                    p.reload->setAlways(file);
                }
            }
        }

        void FilesModel::refresh()
        {
            FTK_P();
            p.files->setAlways(p.files->get());

            // The "A" file is one of those items, and the observers that take
            // it directly rather than through the list need saying to as
            // well. It is only ever set when it changes, and this is the case
            // where it has not: the same item holding different things. The
            // layers menu is built from what the item holds, and the layers
            // are not known until the file has been opened, which is after
            // the item became the "A" one.
            p.a->setAlways(p.a->get());

            // Opening a file can drop a media reference key it turns out not
            // to use, which came from a review or a playlist.
            p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
        }

        std::shared_ptr<ftk::IObservable<std::shared_ptr<FilesModelItem> > > FilesModel::observeReload() const
        {
            return _p->reload;
        }

        void FilesModel::setLayer(const std::shared_ptr<FilesModelItem>& item, int layer)
        {
            FTK_P();
            const int index = _getIndex(item);
            if (index != -1 && layer >= 0)
            {
                const auto& file = p.files->getItem(index);
                if (static_cast<size_t>(layer) < file->videoLayers.size() &&
                    static_cast<size_t>(layer) != file->videoLayer)
                {
                    file->videoLayer = layer;
                    p.layers->setIfChanged(_getLayers());
                    p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
                }
            }
        }

        std::shared_ptr<ftk::IObservableList<std::string> > FilesModel::observeMediaReferenceKeys() const
        {
            return _p->mediaReferenceKeys;
        }

        void FilesModel::setMediaReferenceKey(
            const std::shared_ptr<FilesModelItem>& item,
            const std::string& key)
        {
            FTK_P();
            const int index = _getIndex(item);
            if (index != -1)
            {
                const auto& file = p.files->getItem(index);
                if (key != file->mediaReferenceKey &&
                    (key.empty() ||
                     !file->mediaReferenceKeysKnown ||
                     std::find(
                         file->mediaReferenceKeys.begin(),
                         file->mediaReferenceKeys.end(),
                         key) != file->mediaReferenceKeys.end()))
                {
                    file->mediaReferenceKey = key;
                    p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
                }
            }
        }

        void FilesModel::nextMediaReferenceKey()
        {
            FTK_P();
            const int index = _getIndex(p.a->get());
            if (index != -1)
            {
                const auto& file = p.files->getItem(index);
                const auto& keys = file->mediaReferenceKeys;
                if (!keys.empty())
                {
                    // Starting from the one in use; from the authored
                    // references, which are not in the list, that is the
                    // first key.
                    const auto i = std::find(keys.begin(), keys.end(), file->mediaReferenceKey);
                    const size_t next = i != keys.end() ?
                        ((i - keys.begin()) + 1) % keys.size() :
                        0;
                    setMediaReferenceKey(file, keys[next]);
                }
            }
        }

        void FilesModel::nextLayer()
        {
            FTK_P();
            const int index = _getIndex(p.a->get());
            if (index != -1)
            {
                auto item = p.files->getItem(index);
                int layer = item->videoLayer + 1;
                if (layer >= static_cast<int>(item->videoLayers.size()))
                {
                    layer = 0;
                }
                item->videoLayer = layer;
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        void FilesModel::prevLayer()
        {
            FTK_P();
            const int index = _getIndex(p.a->get());
            if (index != -1)
            {
                auto item = p.files->getItem(index);
                int layer = item->videoLayer - 1;
                if (layer < 0)
                {
                    layer = static_cast<int>(item->videoLayers.size()) - 1;
                }
                item->videoLayer = std::max(layer, 0);
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        int FilesModel::getAudioChannel() const
        {
            return _p->audioChannel->get();
        }

        std::shared_ptr<ftk::IObservable<int> > FilesModel::observeAudioChannel() const
        {
            return _p->audioChannel;
        }

        void FilesModel::setAudioChannel(const std::shared_ptr<FilesModelItem>& item, int value)
        {
            FTK_P();
            const int index = _getIndex(item);
            if (index != -1)
            {
                const auto& file = p.files->getItem(index);
                file->audioChannel = std::max(-1, value);
                if (file == p.a->get())
                {
                    p.audioChannel->setIfChanged(file->audioChannel);
                }
            }
        }

        const tl::CompareOptions& FilesModel::getCompareOptions() const
        {
            return _p->compareOptions->get();
        }

        std::shared_ptr<ftk::IObservable<tl::CompareOptions> > FilesModel::observeCompareOptions() const
        {
            return _p->compareOptions;
        }

        void FilesModel::setCompareOptions(const tl::CompareOptions& value)
        {
            FTK_P();
            const tl::Compare previous = p.compareOptions->get().compare;
            if (p.compareOptions->setIfChanged(value))
            {
                auto b = p.b->get();
                // Turning the tiles on shows every file that is open: all of
                // the others become "B" files, in their order, where there
                // was the one the other modes compare with or none. Only two
                // were tiled before, with the rest left to add by hand (#997).
                // What is restored with several "B" files of its own -- a
                // review, a playlist -- sets them after this.
                if (tl::Compare::Tile == value.compare &&
                    previous != tl::Compare::Tile &&
                    b.size() <= 1 &&
                    p.files->getSize() > 1)
                {
                    b.clear();
                    const auto& a = p.a->get();
                    for (const auto& file : p.files->get())
                    {
                        if (file != a)
                        {
                            b.push_back(file);
                        }
                    }
                }
                switch (value.compare)
                {
                case tl::Compare::None:
                case tl::Compare::B:
                case tl::Compare::Wipe:
                case tl::Compare::Butterfly:
                case tl::Compare::Overlay:
                case tl::Compare::Difference:
                case tl::Compare::Horizontal:
                case tl::Compare::Vertical:
                {
                    while (b.size() > 1)
                    {
                        b.pop_back();
                    }
                    break;
                }
                default: break;
                }
                switch (value.compare)
                {
                case tl::Compare::B:
                case tl::Compare::Wipe:
                case tl::Compare::Butterfly:
                case tl::Compare::Overlay:
                case tl::Compare::Difference:
                case tl::Compare::Horizontal:
                case tl::Compare::Vertical:
                case tl::Compare::Tile:
                {
                    if (b.empty() && p.files->getSize() > 1)
                    {
                        int index = _getIndex(p.a->get());
                        if (index != -1)
                        {
                            index = index - 1;
                            if (index < 0)
                            {
                                index = p.files->getSize() - 1;
                            }
                            b.push_back(p.files->getItem(index));
                        }
                    }
                    break;
                }
                default: break;
                }
                if (p.b->setIfChanged(b))
                {
                    p.bIndexes->setIfChanged(_getBIndexes());
                }

                p.active->setIfChanged(_getActive());
                p.layers->setIfChanged(_getLayers());
                p.mediaReferenceKeys->setIfChanged(_getMediaReferenceKeys());
            }
        }

        tl::CompareTime FilesModel::getCompareTime() const
        {
            return _p->compareTime->get();
        }

        std::shared_ptr<ftk::IObservable<tl::CompareTime> > FilesModel::observeCompareTime() const
        {
            return _p->compareTime;
        }

        void FilesModel::setCompareTime(tl::CompareTime value)
        {
            FTK_P();
            p.compareTime->setIfChanged(value);
        }

        bool FilesModel::getWipeHandles() const
        {
            return _p->wipeHandles->get();
        }

        std::shared_ptr<ftk::IObservable<bool> > FilesModel::observeWipeHandles() const
        {
            return _p->wipeHandles;
        }

        void FilesModel::setWipeHandles(bool value)
        {
            _p->wipeHandles->setIfChanged(value);
        }

        const std::optional<StoredFrame>& FilesModel::getFrameStore() const
        {
            return _p->storedFrame->get();
        }

        std::shared_ptr<ftk::IObservable<std::optional<StoredFrame> > > FilesModel::observeFrameStore() const
        {
            return _p->storedFrame;
        }

        void FilesModel::setFrameStore(const std::optional<StoredFrame>& value)
        {
            _p->storedFrame->setIfChanged(value);
        }

        std::optional<tl::VideoFrame> FilesModel::getCompareFrameStore() const
        {
            FTK_P();
            std::optional<tl::VideoFrame> out;
            if (p.storedFrame->get().has_value())
            {
                out = p.storedFrame->get()->frame;
            }
            return out;
        }

        int FilesModel::_getIndex(const std::shared_ptr<FilesModelItem>& item) const
        {
            FTK_P();
            const size_t index = p.files->indexOf(item);
            return index != ftk::ObservableListInvalidIndex ? index : -1;
        }

        std::vector<int> FilesModel::_getBIndexes() const
        {
            FTK_P();
            std::vector<int> out;
            for (const auto& b : p.b->get())
            {
                out.push_back(_getIndex(b));
            }
            return out;
        }

        std::vector<std::shared_ptr<FilesModelItem> > FilesModel::_getActive() const
        {
            FTK_P();
            std::vector<std::shared_ptr<FilesModelItem> > out;
            if (p.a->get())
            {
                out.push_back(p.a->get());
            }
            switch (p.compareOptions->get().compare)
            {
            case tl::Compare::None:
                if (!p.b->isEmpty())
                {
                    out.push_back(p.b->getItem(0));
                }
                break;
            case tl::Compare::B:
            case tl::Compare::Wipe:
            case tl::Compare::Butterfly:
            case tl::Compare::Overlay:
            case tl::Compare::Difference:
            case tl::Compare::Horizontal:
            case tl::Compare::Vertical:
            case tl::Compare::Tile:
                for (const auto& b : p.b->get())
                {
                    out.push_back(b);
                }
                break;
            default: break;
            }
            return out;
        }

        std::vector<int> FilesModel::_getLayers() const
        {
            FTK_P();
            std::vector<int> out;
            for (const auto& f : p.files->get())
            {
                out.push_back(f->videoLayer);
            }
            return out;
        }

        std::vector<std::string> FilesModel::_getMediaReferenceKeys() const
        {
            FTK_P();
            std::vector<std::string> out;
            for (const auto& f : p.files->get())
            {
                out.push_back(f->mediaReferenceKey);
            }
            return out;
        }

        std::string getMediaReferenceLabel(const std::string& key)
        {
            std::string out = key;
            if (key.empty())
            {
                out = "As Authored";
            }
            // OTIO's name for a clip's only reference, spelled like a
            // constant; it is the widest thing in a menu of short names.
            else if (OTIO_NS::Clip::default_media_key == key)
            {
                out = "Default";
            }
            return out;
        }

        std::optional<std::string> findMediaReferenceKey(
            const FilesModelItem& item,
            const std::string& value)
        {
            std::optional<std::string> out;
            if (value.empty() || getMediaReferenceLabel(std::string()) == value)
            {
                out = std::string();
            }
            else
            {
                for (const auto& key : item.mediaReferenceKeys)
                {
                    if (key == value || getMediaReferenceLabel(key) == value)
                    {
                        out = key;
                        break;
                    }
                }
            }
            return out;
        }

        std::optional<size_t> findLayer(
            const FilesModelItem& item,
            const std::string& value)
        {
            std::optional<size_t> out;
            const auto i = std::find(item.videoLayers.begin(), item.videoLayers.end(), value);
            if (i != item.videoLayers.end())
            {
                out = i - item.videoLayers.begin();
            }
            else if (!value.empty() && value.size() < 10 &&
                std::all_of(value.begin(), value.end(), [](char c) { return c >= '0' && c <= '9'; }))
            {
                const size_t index = std::stoul(value);
                if (index < item.videoLayers.size())
                {
                    out = index;
                }
            }
            return out;
        }

        std::vector<std::string> getCompareTimeLabels()
        {
            return { "Start of File", "Timecode" };
        }

    }
}
