// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/UI/ScopeWidget.h>

#include <ftk/UI/DrawUtil.h>
#include <ftk/Core/FontSystem.h>
#include <ftk/Core/IRender.h>

#include <algorithm>
#include <cmath>

namespace djv
{
    namespace ui
    {
        namespace
        {
            // The sizes the scopes are drawn at, and stretched from to
            // the widget's.
            const ftk::Size2I scopeSize(512, 256);
            const ftk::Size2I vectorscopeSize(384, 384);

            const ftk::Color4F lineColor(1.F, 1.F, 1.F, .2F);
            const ftk::Color4F labelColor(1.F, 1.F, 1.F, .6F);
        }

        struct ScopeWidget::Private
        {
            tl::Scope scope = tl::Scope::Waveform;
            tl::ScopeGraticule graticule;
            std::shared_ptr<ftk::Image> picture;
            std::shared_ptr<ftk::Image> image;

            struct SizeData
            {
                int sizeHint = 0;
                int margin = 0;
                ftk::FontInfo fontInfo;
                ftk::FontMetrics fontMetrics;
            };
            SizeData size;
        };

        void ScopeWidget::_init(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            IWidget::_init(context, "djv::ui::ScopeWidget", parent);
            setStretch(ftk::Stretch::Expanding);
            _p->graticule = tl::getScopeGraticule(_p->scope);
        }

        ScopeWidget::ScopeWidget() :
            _p(new Private)
        {}

        ScopeWidget::~ScopeWidget()
        {}

        std::shared_ptr<ScopeWidget> ScopeWidget::create(
            const std::shared_ptr<ftk::Context>& context,
            const std::shared_ptr<IWidget>& parent)
        {
            auto out = std::shared_ptr<ScopeWidget>(new ScopeWidget);
            out->_init(context, parent);
            return out;
        }

        tl::Scope ScopeWidget::getScope() const
        {
            return _p->scope;
        }

        void ScopeWidget::setScope(tl::Scope value)
        {
            FTK_P();
            if (value == p.scope)
                return;
            p.scope = value;
            p.graticule = tl::getScopeGraticule(p.scope);
            _scopeUpdate();
        }

        void ScopeWidget::setPicture(const std::shared_ptr<ftk::Image>& value)
        {
            _p->picture = value;
            _scopeUpdate();
        }

        ftk::Size2I ScopeWidget::getSizeHint() const
        {
            return ftk::Size2I(_p->size.sizeHint, _p->size.sizeHint);
        }

        void ScopeWidget::sizeHintEvent(const ftk::SizeHintEvent& event)
        {
            FTK_P();
            p.size.sizeHint = event.style->getSizeRole(
                ftk::SizeRole::ScrollArea,
                event.displayScale);
            p.size.margin = event.style->getSizeRole(
                ftk::SizeRole::MarginInside,
                event.displayScale);
            p.size.fontInfo = event.style->getFont(
                ftk::FontType::Mono,
                event.displayScale);
            p.size.fontMetrics = event.fontSystem->getMetrics(p.size.fontInfo);
        }

        void ScopeWidget::drawEvent(const ftk::Box2I& drawRect, const ftk::DrawEvent& event)
        {
            IWidget::drawEvent(drawRect, event);
            FTK_P();
            const ftk::Box2I& g = getGeometry();
            event.render->drawRect(g, ftk::Color4F(0.F, 0.F, 0.F));

            // Where the scope is: all of the widget, or the square in its
            // middle.
            ftk::Box2I box = g;
            if (p.graticule.square)
            {
                const int s = std::min(g.w(), g.h());
                box = ftk::Box2I(
                    g.min.x + (g.w() - s) / 2,
                    g.min.y + (g.h() - s) / 2,
                    s,
                    s);
            }
            if (box.w() < 2 || box.h() < 2)
                return;

            if (p.image)
            {
                event.render->drawImage(p.image, box);
            }

            const auto toWidget = [&box](const ftk::V2F& pos)
            {
                return ftk::V2F(
                    box.min.x + pos.x * (box.w() - 1),
                    box.min.y + pos.y * (box.h() - 1));
            };
            std::vector<std::pair<ftk::V2F, ftk::V2F> > lines;
            lines.reserve(p.graticule.lines.size());
            for (const auto& line : p.graticule.lines)
            {
                lines.push_back({ toWidget(line.first), toWidget(line.second) });
            }
            event.render->drawLines(lines, lineColor);

            // The labels, beside their positions and kept inside.
            for (const auto& label : p.graticule.labels)
            {
                const ftk::Size2I size = event.fontSystem->getSize(label.second, p.size.fontInfo);
                const ftk::V2F pos = toWidget(label.first);
                const int x = std::clamp(
                    static_cast<int>(pos.x) + p.size.margin,
                    box.min.x + p.size.margin,
                    std::max(box.min.x + p.size.margin, box.max.x - p.size.margin - size.w));
                const int y = std::clamp(
                    static_cast<int>(pos.y) - size.h,
                    box.min.y,
                    std::max(box.min.y, box.max.y - size.h));
                event.render->drawText(
                    event.fontSystem->getGlyphs(label.second, p.size.fontInfo),
                    p.size.fontMetrics,
                    ftk::V2F(x, y),
                    labelColor);
            }
        }

        void ScopeWidget::_scopeUpdate()
        {
            FTK_P();
            p.image = tl::drawScope(
                p.picture,
                tl::Scope::Vectorscope == p.scope ? vectorscopeSize : scopeSize,
                p.scope);
            setDrawUpdate();
        }
    }
}
