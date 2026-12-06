// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/DrawModel.h>
#include <djv/Models/SettingsKeys.h>

#include <ftk/UI/Settings.h>

#include <ftk/Core/String.h>

#include <algorithm>

namespace djv
{
    namespace models
    {
        FTK_ENUM_IMPL(
            DrawTool,
            "Pen",
            "Eraser",
            "Line",
            "Arrow",
            "Rectangle",
            "Ellipse",
            "Text",
            "Select");

        FTK_ENUM_IMPL(
            OnionSkinMode,
            "Frames",
            "Drawings");

        std::vector<OnionSkinFrame> getOnionSkinFrames(
            const OTIO_NS::RationalTime& time,
            const std::vector<OTIO_NS::RationalTime>& drawn,
            int frames,
            OnionSkinMode mode)
        {
            std::vector<OnionSkinFrame> out;
            const int n = std::clamp(frames, 1, onionSkinFramesMax);
            // The nearest at a third, as one frame always was, the farthest
            // at a ninth of full.
            const auto alpha = [n](int distance)
            {
                return n > 1 ?
                    .35F - (.35F - .12F) * static_cast<float>(distance - 1) / static_cast<float>(n - 1) :
                    .35F;
            };
            switch (mode)
            {
            case OnionSkinMode::Frames:
                for (int i = 1; i <= n; ++i)
                {
                    const OTIO_NS::RationalTime d(i, time.rate());
                    out.push_back({ time - d, alpha(i) });
                    out.push_back({ time + d, alpha(i) });
                }
                break;
            case OnionSkinMode::Drawings:
            {
                // At the frame's rate only, as the frame's own drawings are
                // matched (see sameTime()): another source's, at another
                // rate, are not this timeline's frames.
                const double t = time.to_seconds();
                const double half = time.rate() > 0.0 ? .5 / time.rate() : 0.0;
                std::vector<OTIO_NS::RationalTime> before;
                std::vector<OTIO_NS::RationalTime> after;
                for (const auto& d : drawn)
                {
                    if (d.rate() != time.rate())
                    {
                        continue;
                    }
                    const double s = d.to_seconds();
                    if (s < t - half)
                    {
                        before.push_back(d);
                    }
                    else if (s > t + half)
                    {
                        after.push_back(d);
                    }
                }
                const auto bySeconds = [](const OTIO_NS::RationalTime& a, const OTIO_NS::RationalTime& b)
                {
                    return a.to_seconds() < b.to_seconds();
                };
                std::sort(before.begin(), before.end(), bySeconds);
                std::sort(after.begin(), after.end(), bySeconds);
                const auto unique = [](std::vector<OTIO_NS::RationalTime>& v)
                {
                    v.erase(
                        std::unique(v.begin(), v.end(),
                            [](const OTIO_NS::RationalTime& a, const OTIO_NS::RationalTime& b)
                            {
                                return a.to_seconds() == b.to_seconds();
                            }),
                        v.end());
                };
                unique(before);
                unique(after);
                for (int i = 1; i <= n && i <= static_cast<int>(before.size()); ++i)
                {
                    out.push_back({ before[before.size() - i], alpha(i) });
                }
                for (int i = 1; i <= n && i <= static_cast<int>(after.size()); ++i)
                {
                    out.push_back({ after[i - 1], alpha(i) });
                }
                break;
            }
            default: break;
            }
            return out;
        }

        float getOnionSkinAlpha(
            const std::vector<OnionSkinFrame>& frames,
            const std::optional<OTIO_NS::RationalTime>& current,
            const std::optional<OTIO_NS::RationalTime>& time)
        {
            if (sameTime(time, current))
            {
                return 1.F;
            }
            for (const auto& frame : frames)
            {
                if (sameTime(frame.time, time))
                {
                    return frame.alpha;
                }
            }
            return 0.F;
        }

        ReviewStrokeKind getStrokeKind(DrawTool value)
        {
            ReviewStrokeKind out = ReviewStrokeKind::Freehand;
            switch (value)
            {
            case DrawTool::Line: out = ReviewStrokeKind::Line; break;
            case DrawTool::Arrow: out = ReviewStrokeKind::Arrow; break;
            case DrawTool::Rectangle: out = ReviewStrokeKind::Rectangle; break;
            case DrawTool::Ellipse: out = ReviewStrokeKind::Ellipse; break;
            case DrawTool::Text: out = ReviewStrokeKind::Text; break;
            default: break;
            }
            return out;
        }

        struct DrawModel::Private
        {
            std::shared_ptr<ftk::Settings> settings;
            std::shared_ptr<ftk::Observable<bool> > enabled;
            std::shared_ptr<ftk::Observable<DrawTool> > tool;
            std::shared_ptr<ftk::Observable<ftk::Color4F> > color;
            std::shared_ptr<ftk::Observable<float> > size;
            std::shared_ptr<ftk::Observable<float> > textSize;
            std::shared_ptr<ftk::Observable<bool> > onionSkin;
            std::shared_ptr<ftk::Observable<int> > onionSkinFrames;
            std::shared_ptr<ftk::Observable<OnionSkinMode> > onionSkinMode;
            std::shared_ptr<ftk::Observable<bool> > constrain;
            std::shared_ptr<ftk::Observable<bool> > textBackground;
        };

        void DrawModel::_init(const std::shared_ptr<ftk::Settings>& settings)
        {
            FTK_P();

            p.settings = settings;

            // Drawing always starts off: it takes over the left mouse button.
            p.enabled = ftk::Observable<bool>::create(false);
            p.tool = ftk::Observable<DrawTool>::create(DrawTool::Pen);

            // A warm orange reads on both dark and bright footage; a dark
            // default would be invisible on dark shots.
            ftk::Color4F color(1.F, .365F, .02F, 1.F);
            p.settings->getT(settingsKeys::drawColor, color);
            p.color = ftk::Observable<ftk::Color4F>::create(color);

            float size = 4.F;
            p.settings->get(settingsKeys::drawSize, size);
            p.size = ftk::Observable<float>::create(size > 0.F ? size : 4.F);
            float textSize = 48.F;
            p.settings->get(settingsKeys::drawTextSize, textSize);
            p.textSize = ftk::Observable<float>::create(textSize > 0.F ? textSize : 48.F);
            bool onionSkin = false;
            p.settings->get(settingsKeys::drawOnionSkin, onionSkin);
            p.onionSkin = ftk::Observable<bool>::create(onionSkin);
            int onionSkinFrames = 1;
            p.settings->get(settingsKeys::drawOnionSkinFrames, onionSkinFrames);
            p.onionSkinFrames = ftk::Observable<int>::create(
                std::clamp(onionSkinFrames, 1, onionSkinFramesMax));
            OnionSkinMode onionSkinMode = OnionSkinMode::Frames;
            std::string onionSkinModeString;
            if (p.settings->get(settingsKeys::drawOnionSkinMode, onionSkinModeString))
            {
                from_string(onionSkinModeString, onionSkinMode);
            }
            p.onionSkinMode = ftk::Observable<OnionSkinMode>::create(onionSkinMode);
            bool constrain = false;
            p.settings->get(settingsKeys::drawConstrain, constrain);
            p.constrain = ftk::Observable<bool>::create(constrain);
            // On: text in the annotation color is lost on a busy or bright
            // picture without something behind it.
            bool textBackground = true;
            p.settings->get(settingsKeys::drawTextBackground, textBackground);
            p.textBackground = ftk::Observable<bool>::create(textBackground);
        }

        DrawModel::DrawModel() :
            _p(new Private)
        {}

        DrawModel::~DrawModel()
        {
            save();
        }

        void DrawModel::save()
        {
            FTK_P();
            p.settings->setT(settingsKeys::drawColor, p.color->get());
            p.settings->set(settingsKeys::drawSize, p.size->get());
            p.settings->set(settingsKeys::drawTextSize, p.textSize->get());
            p.settings->set(settingsKeys::drawOnionSkin, p.onionSkin->get());
            p.settings->set(settingsKeys::drawOnionSkinFrames, p.onionSkinFrames->get());
            p.settings->set(settingsKeys::drawOnionSkinMode, to_string(p.onionSkinMode->get()));
            p.settings->set(settingsKeys::drawConstrain, p.constrain->get());
            p.settings->set(settingsKeys::drawTextBackground, p.textBackground->get());
        }

        std::shared_ptr<DrawModel> DrawModel::create(
            const std::shared_ptr<ftk::Settings>& settings)
        {
            auto out = std::shared_ptr<DrawModel>(new DrawModel);
            out->_init(settings);
            return out;
        }

        bool DrawModel::isEnabled() const
        {
            return _p->enabled->get();
        }

        std::shared_ptr<ftk::IObservable<bool> > DrawModel::observeEnabled() const
        {
            return _p->enabled;
        }

        void DrawModel::setEnabled(bool value)
        {
            _p->enabled->setIfChanged(value);
        }

        DrawTool DrawModel::getTool() const
        {
            return _p->tool->get();
        }

        std::shared_ptr<ftk::IObservable<DrawTool> > DrawModel::observeTool() const
        {
            return _p->tool;
        }

        void DrawModel::setTool(DrawTool value)
        {
            _p->tool->setIfChanged(value);
        }

        const ftk::Color4F& DrawModel::getColor() const
        {
            return _p->color->get();
        }

        std::shared_ptr<ftk::IObservable<ftk::Color4F> > DrawModel::observeColor() const
        {
            return _p->color;
        }

        void DrawModel::setColor(const ftk::Color4F& value)
        {
            _p->color->setIfChanged(value);
        }

        float DrawModel::getSize() const
        {
            return _p->size->get();
        }

        std::shared_ptr<ftk::IObservable<float> > DrawModel::observeSize() const
        {
            return _p->size;
        }

        void DrawModel::setSize(float value)
        {
            // A zero width would draw nothing.
            _p->size->setIfChanged(std::max(.5F, value));
        }

        float DrawModel::getTextSize() const
        {
            return _p->textSize->get();
        }

        std::shared_ptr<ftk::IObservable<float> > DrawModel::observeTextSize() const
        {
            return _p->textSize;
        }

        void DrawModel::setTextSize(float value)
        {
            _p->textSize->setIfChanged(std::max(4.F, value));
        }

        bool DrawModel::isOnionSkin() const
        {
            return _p->onionSkin->get();
        }

        std::shared_ptr<ftk::IObservable<bool> > DrawModel::observeOnionSkin() const
        {
            return _p->onionSkin;
        }

        void DrawModel::setOnionSkin(bool value)
        {
            _p->onionSkin->setIfChanged(value);
        }

        int DrawModel::getOnionSkinFrames() const
        {
            return _p->onionSkinFrames->get();
        }

        std::shared_ptr<ftk::IObservable<int> > DrawModel::observeOnionSkinFrames() const
        {
            return _p->onionSkinFrames;
        }

        void DrawModel::setOnionSkinFrames(int value)
        {
            _p->onionSkinFrames->setIfChanged(std::clamp(value, 1, onionSkinFramesMax));
        }

        OnionSkinMode DrawModel::getOnionSkinMode() const
        {
            return _p->onionSkinMode->get();
        }

        std::shared_ptr<ftk::IObservable<OnionSkinMode> > DrawModel::observeOnionSkinMode() const
        {
            return _p->onionSkinMode;
        }

        void DrawModel::setOnionSkinMode(OnionSkinMode value)
        {
            _p->onionSkinMode->setIfChanged(value);
        }

        bool DrawModel::isConstrain() const
        {
            return _p->constrain->get();
        }

        std::shared_ptr<ftk::IObservable<bool> > DrawModel::observeConstrain() const
        {
            return _p->constrain;
        }

        void DrawModel::setConstrain(bool value)
        {
            _p->constrain->setIfChanged(value);
        }

        bool DrawModel::isTextBackground() const
        {
            return _p->textBackground->get();
        }

        std::shared_ptr<ftk::IObservable<bool> > DrawModel::observeTextBackground() const
        {
            return _p->textBackground;
        }

        void DrawModel::setTextBackground(bool value)
        {
            _p->textBackground->setIfChanged(value);
        }
    }
}
