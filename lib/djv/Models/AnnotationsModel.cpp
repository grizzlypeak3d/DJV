// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/AnnotationsModel.h>

#include <djv/Models/Stroke.h>

#include <ftk/Core/Command.h>

#include <algorithm>
#include <cmath>
#include <set>

namespace djv
{
    namespace models
    {
        namespace
        {
            //! A command that swaps the whole annotation list.
            //!
            //! Annotations are small -- a few hundred strokes at most -- so
            //! snapshotting the list is simpler and safer than tracking
            //! incremental edits, and it makes every operation undoable the same
            //! way.
            class SnapshotCommand : public ftk::ICommand
            {
            public:
                SnapshotCommand(
                    const std::function<void(const std::vector<ReviewAnnotation>&)>& apply,
                    const std::vector<ReviewAnnotation>& before,
                    const std::vector<ReviewAnnotation>& after) :
                    _apply(apply),
                    _before(before),
                    _after(after)
                {}

                void exec() override { _apply(_after); }
                void undo() override { _apply(_before); }

            private:
                std::function<void(const std::vector<ReviewAnnotation>&)> _apply;
                std::vector<ReviewAnnotation> _before;
                std::vector<ReviewAnnotation> _after;
            };
        }

        bool LiveStroke::operator == (const LiveStroke& other) const
        {
            return
                sourceId == other.sourceId &&
                sameTime(time, other.time) &&
                stroke == other.stroke &&
                replaces == other.replaces;
        }

        bool LiveStroke::operator != (const LiveStroke& other) const
        {
            return !(*this == other);
        }

        struct AnnotationsModel::Private
        {
            //! The annotations as they are kept, at their frames' own times.
            std::vector<ReviewAnnotation> stored;
            //! The sources whose drawings are gone for good (see
            //! removeSource()): the undo history still has them.
            std::set<std::string> removed;
            tl::MediaTimeMap timeMap;
            //! The annotations as they are given, at the player's times: the
            //! same ones in the same order.
            std::shared_ptr<ftk::ObservableList<ReviewAnnotation> > annotations;
            std::shared_ptr<ftk::CommandStack> commandStack;
            std::shared_ptr<ftk::Observable<std::optional<LiveStroke> > > liveStroke;

            //! The annotation of a source and frame, by its place in both
            //! lists, or none. Found by the player's time, which is the one
            //! asked with.
            std::optional<size_t> find(
                const std::string& sourceId,
                const OTIO_NS::RationalTime& time) const
            {
                const auto& view = annotations->get();
                for (size_t i = 0; i < view.size(); ++i)
                {
                    if (view[i].sourceId == sourceId && sameTime(view[i].time, time))
                    {
                        return i;
                    }
                }
                return std::nullopt;
            }
        };

        void AnnotationsModel::_init()
        {
            FTK_P();
            p.annotations = ftk::ObservableList<ReviewAnnotation>::create();
            p.commandStack = ftk::CommandStack::create();
            p.liveStroke = ftk::Observable<std::optional<LiveStroke> >::create();
        }

        const std::optional<LiveStroke>& AnnotationsModel::getLiveStroke() const
        {
            return _p->liveStroke->get();
        }

        std::shared_ptr<ftk::IObservable<std::optional<LiveStroke> > > AnnotationsModel::observeLiveStroke() const
        {
            return _p->liveStroke;
        }

        void AnnotationsModel::setLiveStroke(const std::optional<LiveStroke>& value)
        {
            _p->liveStroke->setIfChanged(value);
        }

        AnnotationsModel::AnnotationsModel() :
            _p(new Private)
        {}

        AnnotationsModel::~AnnotationsModel()
        {}

        std::shared_ptr<AnnotationsModel> AnnotationsModel::create()
        {
            auto out = std::shared_ptr<AnnotationsModel>(new AnnotationsModel);
            out->_init();
            return out;
        }

        const std::vector<ReviewAnnotation>& AnnotationsModel::getAnnotations() const
        {
            return _p->annotations->get();
        }

        std::shared_ptr<ftk::IObservableList<ReviewAnnotation> > AnnotationsModel::observeAnnotations() const
        {
            return _p->annotations;
        }

        std::vector<ReviewStroke> AnnotationsModel::getStrokes(
            const std::string& sourceId,
            const OTIO_NS::RationalTime& time) const
        {
            FTK_P();
            for (const auto& annotation : p.annotations->get())
            {
                if (annotation.sourceId == sourceId &&
                    sameTime(annotation.time, time))
                {
                    return annotation.strokes;
                }
            }
            return {};
        }

        void AnnotationsModel::setAnnotations(const std::vector<ReviewAnnotation>& value)
        {
            FTK_P();
            p.commandStack->clear();
            p.removed.clear();
            std::vector<ReviewAnnotation> annotations = value;
            for (auto& annotation : annotations)
            {
                if (annotation.time.has_value())
                {
                    annotation.time = p.timeMap.toMedia(*annotation.time);
                }
            }
            _set(annotations);
        }

        const std::vector<ReviewAnnotation>& AnnotationsModel::getStoredAnnotations() const
        {
            return _p->stored;
        }

        void AnnotationsModel::setStoredAnnotations(const std::vector<ReviewAnnotation>& value)
        {
            FTK_P();
            p.commandStack->clear();
            p.removed.clear();
            _set(value);
        }

        const tl::MediaTimeMap& AnnotationsModel::getTimeMap() const
        {
            return _p->timeMap;
        }

        void AnnotationsModel::setTimeMap(const tl::MediaTimeMap& value)
        {
            FTK_P();
            if (value == p.timeMap)
                return;
            p.timeMap = value;
            _set(p.stored);
        }

        void AnnotationsModel::addStroke(
            const std::string& sourceId,
            const OTIO_NS::RationalTime& time,
            const ReviewStroke& stroke)
        {
            FTK_P();
            if (stroke.points.empty())
            {
                return;
            }
            auto annotations = p.stored;
            if (const auto i = p.find(sourceId, time))
            {
                annotations[*i].strokes.push_back(stroke);
            }
            else
            {
                ReviewAnnotation annotation;
                annotation.id = generateId();
                annotation.sourceId = sourceId;
                annotation.time = p.timeMap.toMedia(time);
                // Attributed once, when the drawing on this frame starts: the
                // strokes added to it afterwards belong to the same hand.
                annotation.author = reviewAuthor();
                annotation.created = timestamp();
                annotation.strokes.push_back(stroke);
                annotations.push_back(annotation);
            }
            _push(annotations);
        }

        void AnnotationsModel::eraseStrokes(
            const std::string& sourceId,
            const OTIO_NS::RationalTime& time,
            const ftk::V2F& pos,
            float radius,
            const TextView& view)
        {
            FTK_P();
            // Which are the frame's, by the player's time, before any are
            // taken out and the two lists stop lining up.
            const auto& given = p.annotations->get();
            std::vector<ReviewAnnotation> annotations;
            bool changed = false;
            for (size_t i = 0; i < p.stored.size(); ++i)
            {
                ReviewAnnotation annotation = p.stored[i];
                if (i < given.size() &&
                    given[i].sourceId == sourceId &&
                    sameTime(given[i].time, time))
                {
                    auto& strokes = annotation.strokes;
                    const size_t before = strokes.size();
                    strokes.erase(
                        std::remove_if(
                            strokes.begin(),
                            strokes.end(),
                            [&pos, radius, &view](const ReviewStroke& stroke)
                            {
                                return strokeHit(stroke, pos, radius, view);
                            }),
                        strokes.end());
                    changed = changed || strokes.size() != before;
                }
                // Drop annotations that no longer hold anything, so they do not
                // leave a phantom timeline marker.
                if (!annotation.strokes.empty())
                {
                    annotations.push_back(annotation);
                }
            }
            if (changed)
            {
                _push(annotations);
            }
        }

        std::optional<size_t> AnnotationsModel::findStroke(
            const std::string& sourceId,
            const OTIO_NS::RationalTime& time,
            const ftk::V2F& pos,
            float radius,
            const TextView& view) const
        {
            std::optional<size_t> out;
            const std::vector<ReviewStroke> strokes = getStrokes(sourceId, time);
            // Back to front: the last drawn is on top, and is what a click
            // on two strokes means.
            for (size_t i = strokes.size(); i > 0; --i)
            {
                if (strokeHit(strokes[i - 1], pos, radius, view))
                {
                    out = i - 1;
                    break;
                }
            }
            return out;
        }

        void AnnotationsModel::setStroke(
            const std::string& sourceId,
            const OTIO_NS::RationalTime& time,
            size_t index,
            const ReviewStroke& stroke)
        {
            FTK_P();
            auto annotations = p.stored;
            if (const auto i = p.find(sourceId, time))
            {
                auto& annotation = annotations[*i];
                if (index < annotation.strokes.size())
                {
                    if (annotation.strokes[index] == stroke)
                    {
                        return;
                    }
                    annotation.strokes[index] = stroke;
                    _push(annotations);
                }
            }
        }

        void AnnotationsModel::removeStroke(
            const std::string& sourceId,
            const OTIO_NS::RationalTime& time,
            size_t index)
        {
            FTK_P();
            auto annotations = p.stored;
            if (const auto found = p.find(sourceId, time))
            {
                const auto i = annotations.begin() + *found;
                if (index < i->strokes.size())
                {
                    i->strokes.erase(i->strokes.begin() + index);
                    // The last stroke takes the annotation with it, as the
                    // eraser does.
                    if (i->strokes.empty())
                    {
                        annotations.erase(i);
                    }
                    _push(annotations);
                }
            }
        }

        void AnnotationsModel::clearFrame(
            const std::vector<std::string>& sourceIds,
            const OTIO_NS::RationalTime& time)
        {
            FTK_P();
            const auto& given = p.annotations->get();
            std::vector<ReviewAnnotation> annotations;
            const size_t before = p.stored.size();
            for (size_t i = 0; i < p.stored.size(); ++i)
            {
                const bool frame =
                    i < given.size() &&
                    sameTime(given[i].time, time) &&
                    std::find(
                        sourceIds.begin(),
                        sourceIds.end(),
                        given[i].sourceId) != sourceIds.end();
                if (!frame)
                {
                    annotations.push_back(p.stored[i]);
                }
            }
            if (annotations.size() != before)
            {
                _push(annotations);
            }
        }

        void AnnotationsModel::clearSources(const std::vector<std::string>& sourceIds)
        {
            FTK_P();
            auto annotations = p.stored;
            const size_t before = annotations.size();
            annotations.erase(
                std::remove_if(
                    annotations.begin(),
                    annotations.end(),
                    [&sourceIds](const ReviewAnnotation& value)
                    {
                        return std::find(
                            sourceIds.begin(),
                            sourceIds.end(),
                            value.sourceId) != sourceIds.end();
                    }),
                annotations.end());
            if (annotations.size() != before)
            {
                _push(annotations);
            }
        }

        bool AnnotationsModel::hasSource(const std::string& sourceId) const
        {
            FTK_P();
            return std::any_of(
                p.stored.begin(),
                p.stored.end(),
                [&sourceId](const ReviewAnnotation& value)
                {
                    return value.sourceId == sourceId;
                });
        }

        void AnnotationsModel::removeSource(const std::string& sourceId)
        {
            FTK_P();
            if (sourceId.empty())
                return;
            // The undo history is whole lists, the source's drawings among
            // them: _set() leaves them out from here on.
            p.removed.insert(sourceId);
            _set(p.stored);
        }

        void AnnotationsModel::clear()
        {
            FTK_P();
            p.commandStack->clear();
            p.removed.clear();
            _set({});
        }

        std::shared_ptr<ftk::IObservable<bool> > AnnotationsModel::observeHasUndo() const
        {
            return _p->commandStack->observeHasUndo();
        }

        std::shared_ptr<ftk::IObservable<bool> > AnnotationsModel::observeHasRedo() const
        {
            return _p->commandStack->observeHasRedo();
        }

        void AnnotationsModel::undo()
        {
            _p->commandStack->undo();
        }

        void AnnotationsModel::redo()
        {
            _p->commandStack->redo();
        }

        void AnnotationsModel::_set(const std::vector<ReviewAnnotation>& value)
        {
            FTK_P();
            p.stored = value;
            if (!p.removed.empty())
            {
                p.stored.erase(
                    std::remove_if(
                        p.stored.begin(),
                        p.stored.end(),
                        [&p](const ReviewAnnotation& annotation)
                        {
                            return p.removed.find(annotation.sourceId) != p.removed.end();
                        }),
                    p.stored.end());
            }
            // Given at the player's times, one for one.
            std::vector<ReviewAnnotation> given = p.stored;
            if (!p.timeMap.isIdentity())
            {
                for (auto& annotation : given)
                {
                    if (annotation.time.has_value())
                    {
                        annotation.time = p.timeMap.fromMedia(*annotation.time);
                    }
                }
            }
            p.annotations->setIfChanged(given);
        }

        void AnnotationsModel::_push(const std::vector<ReviewAnnotation>& value)
        {
            FTK_P();
            p.commandStack->push(std::make_shared<SnapshotCommand>(
                [this](const std::vector<ReviewAnnotation>& v) { _set(v); },
                p.stored,
                value));
        }
    }
}
