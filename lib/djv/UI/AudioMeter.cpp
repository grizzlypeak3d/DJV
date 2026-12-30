// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/AudioMeter.h>

#include <ftk/UI/DrawUtil.h>
#include <ftk/Core/FontSystem.h>
#include <ftk/Core/IRender.h>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace djv
{
    namespace ui
    {
        namespace
        {
            //! The quiet end of the scale, in decibels below full scale.
            const float minDecibels = -60.F;

            //! How fast a bar falls back, in decibels a second.
            const float fallRate = 24.F;

            //! How long the mark at the highest level stays.
            const std::chrono::milliseconds holdTime(1500);

            //! The bars shown with no audio, so the tool keeps its shape.
            const size_t emptyChannelCount = 2;

            //! The scale's labels, in decibels.
            const std::vector<int> scale = { -60, -40, -20, -10, 0 };

            float toDecibels(float level)
            {
                return level > 0.F ?
                    std::max(20.F * std::log10(level), minDecibels) :
                    minDecibels;
            }

            float decibelsToPos(float value)
            {
                return std::clamp((value - minDecibels) / -minDecibels, 0.F, 1.F);
            }
        }

        struct AudioMeter::Private
        {
            //! For each channel: where the bar is and the highest level of
            //! late, in decibels, when that was, and whether it has clipped.
            std::vector<float> bars;
            std::vector<float> holds;
            std::vector<std::chrono::steady_clock::time_point> holdTimes;
            std::vector<bool> clipped;
            std::chrono::steady_clock::time_point tickTime;

            struct SizeData
            {
                int border = 0;
                int spacing = 0;
                int bar = 0;
                int width = 0;
                ftk::FontInfo fontInfo;
                ftk::FontMetrics fontMetrics;
            };
            SizeData size;
        };

        void AudioMeter::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            IMouseWidget::_init(context, "djv::ui::AudioMeter", parent);
            setHStretch(ftk::Stretch::Expanding);
            _setMousePressEnabled(true);
            _p->tickTime = std::chrono::steady_clock::now();
        }

        AudioMeter::AudioMeter() :
            _p(new Private)
        {}

        AudioMeter::~AudioMeter()
        {}

        std::shared_ptr<AudioMeter> AudioMeter::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<AudioMeter>(new AudioMeter);
            out->_init(context, parent);
            return out;
        }

        void AudioMeter::setLevels(const std::vector<float>& value)
        {
            FTK_P();
            if (value.size() != p.bars.size())
            {
                p.bars.assign(value.size(), minDecibels);
                p.holds.assign(value.size(), minDecibels);
                p.holdTimes.assign(value.size(), std::chrono::steady_clock::time_point());
                p.clipped.assign(value.size(), false);
                setSizeUpdate();
                setDrawUpdate();
            }
            const auto now = std::chrono::steady_clock::now();
            for (size_t i = 0; i < value.size(); ++i)
            {
                const float decibels = toDecibels(value[i]);
                if (decibels > p.bars[i])
                {
                    p.bars[i] = decibels;
                    setDrawUpdate();
                }
                if (decibels > minDecibels && decibels >= p.holds[i])
                {
                    p.holds[i] = decibels;
                    p.holdTimes[i] = now;
                    setDrawUpdate();
                }
                // At full scale or past it: what an integer sample clips
                // to, and what a floating point one clips from.
                if (value[i] >= 1.F && !p.clipped[i])
                {
                    p.clipped[i] = true;
                    setDrawUpdate();
                }
            }
        }

        const std::vector<bool>& AudioMeter::getClipped() const
        {
            return _p->clipped;
        }

        void AudioMeter::reset()
        {
            FTK_P();
            std::fill(p.bars.begin(), p.bars.end(), minDecibels);
            std::fill(p.holds.begin(), p.holds.end(), minDecibels);
            std::fill(p.clipped.begin(), p.clipped.end(), false);
            setDrawUpdate();
        }

        ftk::Size2I AudioMeter::getSizeHint() const
        {
            FTK_P();
            const int count = static_cast<int>(
                !p.bars.empty() ? p.bars.size() : emptyChannelCount);
            return ftk::Size2I(
                p.size.width,
                count * p.size.bar + (count - 1) * p.size.border +
                p.size.spacing +
                p.size.fontMetrics.lineHeight);
        }

        void AudioMeter::tickEvent(
            bool parentsVisible,
            bool parentsEnabled,
            const ftk::TickEvent& event)
        {
            IMouseWidget::tickEvent(parentsVisible, parentsEnabled, event);
            FTK_P();
            const auto now = std::chrono::steady_clock::now();
            const float seconds = std::chrono::duration<float>(now - p.tickTime).count();
            p.tickTime = now;
            bool changed = false;
            for (size_t i = 0; i < p.bars.size(); ++i)
            {
                if (p.bars[i] > minDecibels)
                {
                    p.bars[i] = std::max(p.bars[i] - fallRate * seconds, minDecibels);
                    changed = true;
                }
                // The mark stays for a while, then goes back to the bar.
                if (p.holds[i] > minDecibels && now - p.holdTimes[i] > holdTime)
                {
                    p.holds[i] = minDecibels;
                    changed = true;
                }
            }
            if (changed)
            {
                setDrawUpdate();
            }
        }

        void AudioMeter::sizeHintEvent(const ftk::SizeHintEvent& event)
        {
            FTK_P();
            p.size.border = event.style->getSizeRole(ftk::SizeRole::Border, event.displayScale);
            p.size.spacing = event.style->getSizeRole(ftk::SizeRole::SpacingSmall, event.displayScale);
            p.size.fontInfo = event.style->getFont(ftk::FontType::Mono, event.displayScale);
            p.size.fontMetrics = event.fontSystem->getMetrics(p.size.fontInfo);
            p.size.bar = std::max(p.size.fontMetrics.lineHeight * 6 / 10, p.size.border * 3);
            // Room for the scale's labels side by side.
            int width = 0;
            for (int value : scale)
            {
                width += event.fontSystem->getSize(std::to_string(value), p.size.fontInfo).w +
                    p.size.spacing;
            }
            p.size.width = width + p.size.bar;
        }

        void AudioMeter::drawEvent(const ftk::Box2I& drawRect, const ftk::DrawEvent& event)
        {
            IMouseWidget::drawEvent(drawRect, event);
            FTK_P();
            const ftk::Box2I& g = getGeometry();
            const bool enabled = isEnabled() && !p.bars.empty();
            const size_t count = !p.bars.empty() ? p.bars.size() : emptyChannelCount;

            // The bars, with a square at the end of each for the clip mark.
            const int clipSize = p.size.bar;
            const int barWidth = g.w() - clipSize - p.size.border * 2;
            if (barWidth < 2)
                return;
            const ftk::Color4F wellColor = event.style->getColorRole(ftk::ColorRole::Well);
            const ftk::Color4F barColor = event.style->getColorRole(ftk::ColorRole::Checked);
            const ftk::Color4F holdColor = event.style->getColorRole(ftk::ColorRole::Text);
            const ftk::Color4F clipColor = event.style->getColorRole(ftk::ColorRole::Red);
            const ftk::Color4F textColor = event.style->getColorRole(
                enabled ? ftk::ColorRole::Text : ftk::ColorRole::TextDisabled);
            int y = g.min.y;
            for (size_t i = 0; i < count; ++i, y += p.size.bar + p.size.border)
            {
                event.render->drawRect(
                    ftk::Box2I(g.min.x, y, barWidth, p.size.bar),
                    wellColor);
                const bool clipped = i < p.clipped.size() && p.clipped[i];
                event.render->drawRect(
                    ftk::Box2I(g.max.x + 1 - clipSize, y, clipSize, p.size.bar),
                    clipped ? clipColor : wellColor);
                if (i < p.bars.size())
                {
                    const int w = static_cast<int>(std::lround(decibelsToPos(p.bars[i]) * barWidth));
                    if (w > 0)
                    {
                        event.render->drawRect(
                            ftk::Box2I(g.min.x, y, w, p.size.bar),
                            barColor);
                    }
                    if (p.holds[i] > minDecibels)
                    {
                        const int holdWidth = p.size.border * 2;
                        const int x = std::clamp(
                            g.min.x + static_cast<int>(std::lround(
                                decibelsToPos(p.holds[i]) * barWidth)) - holdWidth,
                            g.min.x,
                            g.min.x + barWidth - holdWidth);
                        event.render->drawRect(
                            ftk::Box2I(x, y, holdWidth, p.size.bar),
                            holdColor);
                    }
                }
            }

            // The scale: a label under each of its values, kept inside.
            y += p.size.spacing - p.size.border;
            for (int value : scale)
            {
                const std::string label = std::to_string(value);
                const ftk::Size2I size = event.fontSystem->getSize(label, p.size.fontInfo);
                const int pos = g.min.x + static_cast<int>(std::lround(
                    decibelsToPos(static_cast<float>(value)) * barWidth));
                const int x = std::clamp(
                    pos - size.w / 2,
                    g.min.x,
                    std::max(g.min.x, g.max.x + 1 - size.w));
                event.render->drawText(
                    event.fontSystem->getGlyphs(label, p.size.fontInfo),
                    p.size.fontMetrics,
                    ftk::V2F(x, y),
                    textColor);
            }
        }

        void AudioMeter::mousePressEvent(ftk::MouseClickEvent& event)
        {
            IMouseWidget::mousePressEvent(event);
            FTK_P();
            // A click anywhere on the meter clears the clip marks.
            if (std::find(p.clipped.begin(), p.clipped.end(), true) != p.clipped.end())
            {
                std::fill(p.clipped.begin(), p.clipped.end(), false);
                setDrawUpdate();
            }
        }
    }
}
