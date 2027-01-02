// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/LevelsHistogramWidget.h>

#include <djv/Models/Adjustments.h>

#include <ftk/Core/FontSystem.h>
#include <ftk/Core/Mesh.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <optional>
#include <sstream>

namespace djv
{
    namespace ui
    {
        namespace
        {
            // The handles, from the left.
            enum class Handle
            {
                Low,
                Gamma,
                High,

                Count
            };

            // The channels that reach a height: all three are gray, two
            // are the color between them, and one is its own.
            const std::array<ftk::Color4F, 8> barColors =
            {
                ftk::Color4F(0.F, 0.F, 0.F, 0.F),
                ftk::Color4F(.85F, .30F, .30F), // red
                ftk::Color4F(.30F, .75F, .35F), // green
                ftk::Color4F(.80F, .75F, .25F), // red and green
                ftk::Color4F(.35F, .50F, .90F), // blue
                ftk::Color4F(.75F, .35F, .80F), // red and blue
                ftk::Color4F(.25F, .75F, .80F), // green and blue
                ftk::Color4F(.72F, .72F, .72F)  // all
            };

            const ftk::Color4F outsideColor(0.F, 0.F, 0.F, .5F);
            const ftk::Color4F labelColor(1.F, 1.F, 1.F, .6F);
            const ftk::Color4F labelBackgroundColor(0.F, 0.F, 0.F, .6F);
            const std::array<ftk::Color4F, static_cast<size_t>(Handle::Count)> handleColors =
            {
                ftk::Color4F(0.F, 0.F, 0.F),
                ftk::Color4F(.5F, .5F, .5F),
                ftk::Color4F(.95F, .95F, .95F)
            };

            // A value as a short label: three significant figures.
            std::string getLabel(float value)
            {
                std::stringstream ss;
                ss << std::setprecision(3) << (0.F == value ? 0.F : value);
                return ss.str();
            }

            // A triangle with its point at the top.
            ftk::TriMesh2F triangle(float x, float y, float w, float h)
            {
                ftk::TriMesh2F out;
                // Wound as the renderers' own meshes are: the other way
                // round it is not drawn.
                out.v.push_back(ftk::V2F(x, y));
                out.v.push_back(ftk::V2F(x - w / 2.F, y + h));
                out.v.push_back(ftk::V2F(x + w / 2.F, y + h));
                out.triangles.push_back(ftk::Triangle2(
                    ftk::Vertex2(1),
                    ftk::Vertex2(2),
                    ftk::Vertex2(3)));
                return out;
            }
        }

        struct LevelsHistogramWidget::Private
        {
            tl::ImageHistogram histogram;
            tl::Levels levels;
            std::function<void(const tl::Levels&)> callback;
            std::function<void(bool)> shownCallback;
            bool shown = false;

            std::optional<Handle> hover;
            std::optional<Handle> pressed;
            //! The low and the high handles were together where one was
            //! pressed, so which of them is being dragged is told by the
            //! way it goes: neither can pass the other.
            bool pressedEither = false;
            int pressedX = 0;
            //! The range the histogram was drawn across when a handle was
            //! pressed: it is dragged across that, whatever the picture
            //! does meanwhile.
            tl::ImageRange pressedRange;

            struct SizeData
            {
                int border = 0;
                int histogramHeight = 0;
                int handle = 0;
                int margin = 0;
                ftk::FontInfo fontInfo;
                ftk::FontMetrics fontMetrics;
            };
            SizeData size;

            //! The range the histogram is drawn across.
            tl::ImageRange getRange() const
            {
                const float width = histogram.range.max - histogram.range.min;
                return (width > 0.F && std::isfinite(width)) ?
                    histogram.range :
                    tl::ImageRange{ 0.F, 1.F };
            }

            //! The values the handles stand for.
            std::array<float, static_cast<size_t>(Handle::Count)> getValues() const
            {
                return
                {
                    levels.inLow,
                    levels.inLow +
                        (levels.inHigh - levels.inLow) *
                        models::getLevelsGammaPos(levels.gamma),
                    levels.inHigh
                };
            }
        };

        void LevelsHistogramWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            IMouseWidget::_init(context, "djv::ui::LevelsHistogramWidget", parent);
            setHStretch(ftk::Stretch::Expanding);
            _setMouseHoverEnabled(true);
            _setMousePressEnabled(true);
        }

        LevelsHistogramWidget::LevelsHistogramWidget() :
            _p(new Private)
        {}

        LevelsHistogramWidget::~LevelsHistogramWidget()
        {}

        std::shared_ptr<LevelsHistogramWidget> LevelsHistogramWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<LevelsHistogramWidget>(new LevelsHistogramWidget);
            out->_init(context, parent);
            return out;
        }

        const tl::ImageHistogram& LevelsHistogramWidget::getHistogram() const
        {
            return _p->histogram;
        }

        void LevelsHistogramWidget::setHistogram(const tl::ImageHistogram& value)
        {
            FTK_P();
            if (value == p.histogram)
                return;
            p.histogram = value;
            setDrawUpdate();
        }

        const tl::Levels& LevelsHistogramWidget::getLevels() const
        {
            return _p->levels;
        }

        void LevelsHistogramWidget::setLevels(const tl::Levels& value)
        {
            FTK_P();
            if (value == p.levels)
                return;
            p.levels = value;
            setDrawUpdate();
        }

        void LevelsHistogramWidget::setCallback(const std::function<void(const tl::Levels&)>& value)
        {
            _p->callback = value;
        }

        void LevelsHistogramWidget::setShownCallback(const std::function<void(bool)>& value)
        {
            _p->shownCallback = value;
        }

        void LevelsHistogramWidget::clipEvent(const ftk::Box2I& clipRect, bool clipped)
        {
            IMouseWidget::clipEvent(clipRect, clipped);
            FTK_P();
            if (!clipped != p.shown)
            {
                p.shown = !clipped;
                if (p.shownCallback)
                {
                    p.shownCallback(p.shown);
                }
            }
        }

        ftk::Size2I LevelsHistogramWidget::getSizeHint() const
        {
            FTK_P();
            return ftk::Size2I(
                p.size.handle * 8,
                p.size.histogramHeight + p.size.handle + p.size.border * 2);
        }

        void LevelsHistogramWidget::sizeHintEvent(const ftk::SizeHintEvent& event)
        {
            FTK_P();
            p.size.border = event.style->getSizeRole(
                ftk::SizeRole::Border,
                event.displayScale);
            p.size.margin = event.style->getSizeRole(
                ftk::SizeRole::MarginInside,
                event.displayScale);
            p.size.fontInfo = event.style->getFont(
                ftk::FontType::Mono,
                event.displayScale);
            p.size.fontMetrics = event.fontSystem->getMetrics(p.size.fontInfo);
            // Tall enough to read a shape in, and short enough to leave
            // the sliders under it in view.
            p.size.histogramHeight = p.size.fontMetrics.lineHeight * 4;
            p.size.handle = std::max(2, (p.size.fontMetrics.lineHeight * 3 / 4) | 1);
        }

        namespace
        {
            // Where the histogram and the handles are in the widget. The
            // histogram is in from the sides by half a handle, so that one
            // at an end is all in the widget.
            struct Layout
            {
                ftk::Box2I histogram;
                int handleY = 0;
            };

            Layout getLayout(const ftk::Box2I& g, int border, int histogramHeight, int handle)
            {
                Layout out;
                out.histogram = ftk::Box2I(
                    g.min.x + handle / 2 + border,
                    g.min.y + border,
                    std::max(1, g.w() - handle - border * 2),
                    histogramHeight);
                out.handleY = out.histogram.max.y + 1 + border;
                return out;
            }

            // A value's place across the histogram, from zero to one.
            float toPos(float value, const tl::ImageRange& range)
            {
                return (value - range.min) / (range.max - range.min);
            }
        }

        void LevelsHistogramWidget::drawEvent(
            const ftk::Box2I& drawRect,
            const ftk::DrawEvent& event)
        {
            IMouseWidget::drawEvent(drawRect, event);
            FTK_P();
            const Layout layout = getLayout(
                getGeometry(),
                p.size.border,
                p.size.histogramHeight,
                p.size.handle);
            const ftk::Box2I& h = layout.histogram;
            const tl::ImageRange range = p.pressed.has_value() ? p.pressedRange : p.getRange();

            // The frame and the ground.
            event.render->drawRect(
                ftk::margin(h, p.size.border),
                event.style->getColorRole(ftk::ColorRole::Border));
            event.render->drawRect(h, event.style->getColorRole(ftk::ColorRole::Base));

            // The bars: a column for each pixel across, as tall as the
            // most of the steps it covers. The heights are the square
            // roots of the counts, which keeps a picture that is mostly
            // one value from flattening the rest, against the tallest
            // inside the ends: what is clipped piles up there.
            const size_t steps = p.histogram.channels[0].size();
            if (steps > 0)
            {
                uint32_t tallest = 0;
                for (const auto& channel : p.histogram.channels)
                {
                    for (size_t i = 1; i + 1 < channel.size(); ++i)
                    {
                        tallest = std::max(tallest, channel[i]);
                    }
                }
                if (0 == tallest)
                {
                    for (const auto& channel : p.histogram.channels)
                    {
                        for (const uint32_t count : channel)
                        {
                            tallest = std::max(tallest, count);
                        }
                    }
                }
                if (tallest > 0)
                {
                    std::array<std::vector<ftk::Box2I>, 8> rects;
                    const float scale = 1.F / std::sqrt(static_cast<float>(tallest));
                    for (int x = 0; x < h.w(); ++x)
                    {
                        const size_t i0 = std::min(steps - 1, static_cast<size_t>(x) * steps / h.w());
                        const size_t i1 = std::max(
                            i0 + 1,
                            std::min(steps, static_cast<size_t>(x + 1) * steps / h.w()));
                        std::array<int, 3> heights = { 0, 0, 0 };
                        for (size_t c = 0; c < 3; ++c)
                        {
                            uint32_t count = 0;
                            for (size_t i = i0; i < i1; ++i)
                            {
                                count = std::max(count, p.histogram.channels[c][i]);
                            }
                            heights[c] = static_cast<int>(std::lround(
                                std::min(1.F, std::sqrt(static_cast<float>(count)) * scale) *
                                h.h()));
                        }
                        // From the bottom up, a piece for each height,
                        // colored by the channels that reach it.
                        std::array<int, 3> order = { 0, 1, 2 };
                        std::sort(
                            order.begin(),
                            order.end(),
                            [&heights](int a, int b) { return heights[a] < heights[b]; });
                        int y = 0;
                        int mask = 7;
                        for (const int c : order)
                        {
                            if (heights[c] > y)
                            {
                                rects[mask].push_back(ftk::Box2I(
                                    h.min.x + x,
                                    h.max.y + 1 - heights[c],
                                    1,
                                    heights[c] - y));
                                y = heights[c];
                            }
                            mask &= ~(1 << c);
                        }
                    }
                    for (size_t i = 1; i < rects.size(); ++i)
                    {
                        if (!rects[i].empty())
                        {
                            event.render->drawRects(rects[i], barColors[i]);
                        }
                    }
                }
            }

            // What the input low and high leave out is in shadow.
            const auto values = p.getValues();
            const auto toX = [&h, &range](float value)
            {
                return h.min.x + static_cast<int>(std::lround(
                    std::clamp(toPos(value, range), 0.F, 1.F) * (h.w() - 1)));
            };
            const int lowX = toX(values[static_cast<size_t>(Handle::Low)]);
            const int highX = toX(values[static_cast<size_t>(Handle::High)]);
            if (lowX > h.min.x)
            {
                event.render->drawRect(
                    ftk::Box2I(h.min.x, h.min.y, lowX - h.min.x, h.h()),
                    outsideColor);
            }
            if (highX < h.max.x)
            {
                event.render->drawRect(
                    ftk::Box2I(highX + 1, h.min.y, h.max.x - highX, h.h()),
                    outsideColor);
            }

            // The ends of the range, which say what the width stands for.
            const auto drawLabel = [&p, &h, &event](const std::string& text, bool right)
            {
                const ftk::Size2I size = event.fontSystem->getSize(text, p.size.fontInfo);
                if (size.w + p.size.margin * 2 > h.w() / 2)
                    return;
                const int x = right ?
                    (h.max.x + 1 - p.size.margin - size.w) :
                    (h.min.x + p.size.margin);
                const int y = h.min.y + p.size.margin;
                event.render->drawRect(
                    ftk::Box2I(x, y, size.w, size.h),
                    labelBackgroundColor);
                event.render->drawText(
                    event.fontSystem->getGlyphs(text, p.size.fontInfo),
                    p.size.fontMetrics,
                    ftk::V2F(x, y),
                    labelColor);
            };
            drawLabel(getLabel(range.min), false);
            drawLabel(getLabel(range.max), true);

            // The handles. One whose value is past the end of the range is
            // at the end and hollow.
            const ftk::Color4F outline = event.style->getColorRole(ftk::ColorRole::Text);
            const ftk::Color4F active = event.style->getColorRole(ftk::ColorRole::Checked);
            const ftk::Color4F ground = event.style->getColorRole(ftk::ColorRole::Window);
            for (size_t i = 0; i < values.size(); ++i)
            {
                const Handle handle = static_cast<Handle>(i);
                const float pos = toPos(values[i], range);
                const bool outside = pos < 0.F || pos > 1.F;
                const float x = toX(values[i]) + .5F;
                const float y = static_cast<float>(layout.handleY);
                const float s = static_cast<float>(p.size.handle);
                const bool lit = p.pressed == handle || (!p.pressed.has_value() && p.hover == handle);
                ftk::Color4F edge = lit ? active : outline;
                if (outside && !lit)
                {
                    // Fainter as well as hollow: the low handle is as dark
                    // as the ground inside.
                    edge.a = .45F;
                }
                event.render->drawMesh(triangle(x, y, s, s), edge);
                const float inset = static_cast<float>(std::max(1, p.size.border));
                event.render->drawMesh(
                    triangle(x, y + inset * 2.F, s - inset * 3.F, s - inset * 3.F),
                    outside ? ground : handleColors[i]);
            }
        }

        namespace
        {
            // The handle nearest a position: any distance away over the
            // histogram, and within a handle's width in the strip of
            // handles under it.
            std::optional<Handle> handleAt(
                const ftk::V2I& pos,
                const Layout& layout,
                const std::array<int, static_cast<size_t>(Handle::Count)>& xs,
                int handle)
            {
                std::optional<Handle> out;
                int nearest = 0;
                // The low and the high before the gamma: where it is
                // under one of them, as at an end of the range, theirs is
                // the value to move first.
                for (const Handle handle : { Handle::Low, Handle::High, Handle::Gamma })
                {
                    const int d = std::abs(pos.x - xs[static_cast<size_t>(handle)]);
                    if (!out.has_value() || d < nearest)
                    {
                        out = handle;
                        nearest = d;
                    }
                }
                if (out.has_value() && pos.y >= layout.handleY && nearest > handle)
                {
                    out.reset();
                }
                return out;
            }
        }

        void LevelsHistogramWidget::mouseEnterEvent(ftk::MouseEnterEvent& event)
        {
            IMouseWidget::mouseEnterEvent(event);
        }

        void LevelsHistogramWidget::mouseLeaveEvent()
        {
            IMouseWidget::mouseLeaveEvent();
            FTK_P();
            if (p.hover.has_value())
            {
                p.hover.reset();
                setDrawUpdate();
            }
        }

        void LevelsHistogramWidget::mouseMoveEvent(ftk::MouseMoveEvent& event)
        {
            IMouseWidget::mouseMoveEvent(event);
            FTK_P();
            const Layout layout = getLayout(
                getGeometry(),
                p.size.border,
                p.size.histogramHeight,
                p.size.handle);
            const ftk::Box2I& h = layout.histogram;
            if (p.pressed.has_value() && p.pressedEither && event.pos.x != p.pressedX)
            {
                p.pressed = event.pos.x < p.pressedX ? Handle::Low : Handle::High;
                p.pressedEither = false;
            }
            if (p.pressed.has_value() && !p.pressedEither)
            {
                // The value under the pointer, across the range as it was
                // when the handle was pressed, and kept inside it.
                const float pos = std::clamp(
                    (event.pos.x - h.min.x) / static_cast<float>(std::max(1, h.w() - 1)),
                    0.F,
                    1.F);
                const float value =
                    p.pressedRange.min + pos * (p.pressedRange.max - p.pressedRange.min);
                tl::Levels levels = p.levels;
                // A thousandth of the range is kept between the low and
                // the high, which cannot cross.
                const float gap = (p.pressedRange.max - p.pressedRange.min) * .001F;
                switch (p.pressed.value())
                {
                case Handle::Low:
                    levels.inLow = std::min(value, levels.inHigh - gap);
                    break;
                case Handle::High:
                    levels.inHigh = std::max(value, levels.inLow + gap);
                    break;
                case Handle::Gamma:
                {
                    const float width = levels.inHigh - levels.inLow;
                    if (width > 0.F)
                    {
                        levels.gamma = models::getLevelsGamma(
                            (value - levels.inLow) / width);
                    }
                    break;
                }
                default: break;
                }
                if (levels != p.levels)
                {
                    p.levels = levels;
                    setDrawUpdate();
                    if (p.callback)
                    {
                        p.callback(levels);
                    }
                }
            }
            else
            {
                const tl::ImageRange range = p.getRange();
                const auto values = p.getValues();
                std::array<int, static_cast<size_t>(Handle::Count)> xs;
                for (size_t i = 0; i < values.size(); ++i)
                {
                    xs[i] = h.min.x + static_cast<int>(std::lround(
                        std::clamp(toPos(values[i], range), 0.F, 1.F) * (h.w() - 1)));
                }
                const auto hover = handleAt(event.pos, layout, xs, p.size.handle);
                if (hover != p.hover)
                {
                    p.hover = hover;
                    setDrawUpdate();
                }
            }
        }

        void LevelsHistogramWidget::mousePressEvent(ftk::MouseClickEvent& event)
        {
            IMouseWidget::mousePressEvent(event);
            FTK_P();
            // The left button's alone: another is not taken, and goes on
            // to whatever it is for, such as the context menu, without a
            // handle going with it.
            if (!_isMousePressed())
                return;
            const Layout layout = getLayout(
                getGeometry(),
                p.size.border,
                p.size.histogramHeight,
                p.size.handle);
            const ftk::Box2I& h = layout.histogram;
            const tl::ImageRange range = p.getRange();
            const auto values = p.getValues();
            std::array<int, static_cast<size_t>(Handle::Count)> xs;
            for (size_t i = 0; i < values.size(); ++i)
            {
                xs[i] = h.min.x + static_cast<int>(std::lround(
                    std::clamp(toPos(values[i], range), 0.F, 1.F) * (h.w() - 1)));
            }
            const auto pressed = handleAt(event.pos, layout, xs, p.size.handle);
            p.pressed = pressed;
            p.pressedEither =
                pressed.has_value() &&
                Handle::Gamma != pressed.value() &&
                std::abs(
                    xs[static_cast<size_t>(Handle::Low)] -
                    xs[static_cast<size_t>(Handle::High)]) <= p.size.handle / 2;
            p.pressedX = event.pos.x;
            p.pressedRange = range;
            if (p.pressed.has_value())
            {
                setDrawUpdate();
            }
        }

        void LevelsHistogramWidget::mouseReleaseEvent(ftk::MouseClickEvent& event)
        {
            IMouseWidget::mouseReleaseEvent(event);
            FTK_P();
            if (p.pressed.has_value())
            {
                p.pressed.reset();
                p.pressedEither = false;
                setDrawUpdate();
            }
        }
    }
}
