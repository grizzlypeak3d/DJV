// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#include <djv/Models/StrokeDraw.h>

#include <djv/Models/Stroke.h>

#include <ftk/UI/DrawUtil.h>
#include <ftk/Core/Color.h>

#include <cmath>

#include <algorithm>

namespace djv
{
    namespace models
    {
        void drawStroke(
            const std::shared_ptr<ftk::IRender>& render,
            const std::shared_ptr<ftk::FontSystem>& fontSystem,
            const models::ReviewStroke& stroke,
            const std::function<ftk::V2F(const ftk::V2F&)>& toScreen,
            float scale,
            float alpha,
            const TextCaret& caret)
        {
            if (stroke.points.empty())
            {
                return;
            }
            ftk::Color4F color = stroke.color;
            color.a *= alpha;

            std::vector<ftk::V2F> path;
            path.reserve(stroke.points.size());
            for (const auto& point : stroke.points)
            {
                path.push_back(toScreen(point));
            }
            const float width = std::max(1.F, stroke.width * scale);

            switch (stroke.kind)
            {
            case models::ReviewStrokeKind::Freehand:
            {
                // Thin the captured points before smoothing, then subdivide:
                // clustered controls are what make the spline overshoot.
                // A pen's pressure goes along, and sets the width at each
                // point: from a third of the width at the lightest touch
                // to a third over it at the hardest.
                std::vector<ftk::V2F> simplified;
                std::vector<float> simplifiedPressures;
                models::simplifyPath(path, stroke.pressures, 3.F, simplified, simplifiedPressures);
                std::vector<ftk::V2F> smoothed;
                std::vector<float> smoothedPressures;
                models::smoothPath(simplified, simplifiedPressures, 12, smoothed, smoothedPressures);
                if (!smoothed.empty() && smoothedPressures.size() == smoothed.size())
                {
                    std::vector<float> widths;
                    widths.reserve(smoothed.size());
                    for (float pressure : smoothedPressures)
                    {
                        widths.push_back(width * std::clamp(.35F + pressure, .35F, 1.35F));
                    }
                    render->drawMesh(models::strokeMesh(smoothed, widths), color);
                }
                else
                {
                    render->drawMesh(models::strokeMesh(smoothed, width), color);
                }
                break;
            }
            case models::ReviewStrokeKind::Text:
            {
                // The text is laid out at the size it has where it is drawn,
                // so it is as sharp as the interface's own.
                ftk::FontInfo fontInfo;
                fontInfo.size = std::max(1, static_cast<int>(std::round(stroke.textSize * scale)));
                const auto fontMetrics = fontSystem->getMetrics(fontInfo);
                const auto glyphs = fontSystem->getGlyphs(stroke.text, fontInfo);
                if (stroke.textBackground && !stroke.text.empty())
                {
                    // A plate behind the text, dark behind light text and
                    // light behind dark, faded as the text is.
                    const ftk::Size2I size = fontSystem->getSize(stroke.text, fontInfo);
                    const float mx = fontInfo.size * textBackgroundMarginX;
                    const float my = fontInfo.size * textBackgroundMarginY;
                    const ftk::Box2I box(
                        static_cast<int>(std::round(path.front().x - mx)),
                        static_cast<int>(std::round(path.front().y - my)),
                        static_cast<int>(std::round(size.w + mx * 2.F)),
                        static_cast<int>(std::round(
                            std::max(static_cast<float>(size.h), fontInfo.size * 1.F) + my * 2.F)));
                    ftk::Color4F plate = ftk::contrastColor(color);
                    plate.a = textBackgroundAlpha * color.a;
                    render->drawMesh(
                        ftk::rect(box, static_cast<int>(std::round(mx * .5F))),
                        plate);
                }
                if (caret.cursor >= 0)
                {
                    // The selection behind the text, then the text, then a
                    // bar where the next character goes.
                    const std::vector<ftk::Box2I> boxes = fontSystem->getBoxes(stroke.text, fontInfo);
                    if (caret.selectionMin != caret.selectionMax)
                    {
                        const float x0 = textCursorX(stroke.text, boxes, caret.selectionMin);
                        const float x1 = textCursorX(stroke.text, boxes, caret.selectionMax);
                        ftk::Color4F selection = color;
                        selection.a *= .35F;
                        render->drawRect(
                            ftk::Box2F(
                                path.front().x + x0,
                                path.front().y,
                                x1 - x0,
                                static_cast<float>(fontMetrics.lineHeight)),
                            selection);
                    }
                    render->drawText(glyphs, fontMetrics, path.front(), color);
                    render->drawRect(
                        ftk::Box2F(
                            path.front().x + textCursorX(stroke.text, boxes, caret.cursor),
                            path.front().y,
                            std::max(1.F, fontInfo.size / 12.F),
                            static_cast<float>(fontMetrics.lineHeight)),
                        color);
                }
                else
                {
                    render->drawText(glyphs, fontMetrics, path.front(), color);
                }
                break;
            }
            default:
                render->drawMesh(models::shapeMesh(stroke.kind, path, width), color);
                break;
            }
        }
    
        namespace
        {
            //! The hover's light and dark, for each of the copies that make
            //! it, and how far out they go, in pixels at a display scale of
            //! one.
            const float hoverLight = .05F;
            const float hoverDark = .02F;
            const float hoverLightSize = 3.F;
            const float hoverDarkSize = 4.5F;

            //! What a stroke covers on the screen, with a little room.
            ftk::Box2F coverBox(
                const std::shared_ptr<ftk::FontSystem>& fontSystem,
                const models::ReviewStroke& stroke,
                const std::function<ftk::V2F(const ftk::V2F&)>& toScreen,
                float scale)
            {
                // What the stroke covers on the screen.
                float minX = 0.F, minY = 0.F, maxX = 0.F, maxY = 0.F;
                bool first = true;
                auto add = [&](const ftk::V2F& point)
                {
                    const ftk::V2F s = toScreen(point);
                    if (first)
                    {
                        minX = maxX = s.x;
                        minY = maxY = s.y;
                        first = false;
                    }
                    minX = std::min(minX, s.x);
                    minY = std::min(minY, s.y);
                    maxX = std::max(maxX, s.x);
                    maxY = std::max(maxY, s.y);
                };
                const float s = std::max(.001F, scale);
                if (models::ReviewStrokeKind::Text == stroke.kind)
                {
                    // Measured on the screen, where the text is drawn: taken
                    // back to the image and out again, it came out short where
                    // the view stretches the image one way more than the other
                    // (a pixel aspect, or an aspect ratio set in the view).
                    ftk::FontInfo fontInfo;
                    fontInfo.size = std::max(1, static_cast<int>(std::round(stroke.textSize * s)));
                    const ftk::Size2I size = fontSystem->getSize(stroke.text, fontInfo);
                    const ftk::V2F a = toScreen(stroke.points.front());
                    minX = maxX = a.x;
                    minY = maxY = a.y;
                    maxX += size.w;
                    maxY += std::max(static_cast<float>(size.h), fontInfo.size * 1.F);
                    if (stroke.textBackground && !stroke.text.empty())
                    {
                        const float mx = fontInfo.size * textBackgroundMarginX;
                        const float my = fontInfo.size * textBackgroundMarginY;
                        minX -= mx;
                        maxX += mx;
                        minY -= my;
                        maxY += my;
                    }
                }
                else
                {
                    for (const auto& point : models::shapePath(stroke.kind, stroke.points))
                    {
                        add(point);
                    }
                }
                const float pad = stroke.width * s / 2.F + 6.F;
                return ftk::Box2F(minX - pad, minY - pad, maxX - minX + pad * 2.F, maxY - minY + pad * 2.F);
            }

            //! The frame around what a stroke covers on the screen.
            void drawFrame(
                const std::shared_ptr<ftk::IRender>& render,
                const std::shared_ptr<ftk::FontSystem>& fontSystem,
                const models::ReviewStroke& stroke,
                const std::function<ftk::V2F(const ftk::V2F&)>& toScreen,
                float scale)
            {
                const ftk::Box2F box = coverBox(fontSystem, stroke, toScreen, scale);
                const ftk::Color4F color(1.F, 1.F, 1.F, .85F);
                const ftk::Color4F shadow(0.F, 0.F, 0.F, .5F);
                for (int pass = 0; pass < 2; ++pass)
                {
                    const float t = pass ? 1.F : 3.F;
                    const float o = pass ? 0.F : 1.F;
                    const ftk::Color4F& c = pass ? color : shadow;
                    render->drawRect(ftk::Box2F(box.min.x - o, box.min.y - o, box.w() + o * 2.F, t), c);
                    render->drawRect(ftk::Box2F(box.min.x - o, box.max.y - t + o + 1.F, box.w() + o * 2.F, t), c);
                    render->drawRect(ftk::Box2F(box.min.x - o, box.min.y - o, t, box.h() + o * 2.F), c);
                    render->drawRect(ftk::Box2F(box.max.x - t + o + 1.F, box.min.y - o, t, box.h() + o * 2.F), c);
                }
            }
        }

        void drawSelection(
            const std::shared_ptr<ftk::IRender>& render,
            const std::shared_ptr<ftk::FontSystem>& fontSystem,
            const models::ReviewStroke& stroke,
            const std::function<ftk::V2F(const ftk::V2F&)>& toScreen,
            float scale,
            float displayScale)
        {
            if (stroke.points.empty())
            {
                return;
            }
            // The two points of a shape, as handles to drag.
            for (const auto& point : models::strokeHandles(stroke))
            {
                const ftk::V2F p = toScreen(point);
                const float h = selectionHandleSize * displayScale;
                render->drawRect(
                    ftk::Box2F(p.x - h / 2.F - 1.F, p.y - h / 2.F - 1.F, h + 2.F, h + 2.F),
                    ftk::Color4F(0.F, 0.F, 0.F, .6F));
                render->drawRect(
                    ftk::Box2F(p.x - h / 2.F, p.y - h / 2.F, h, h),
                    ftk::Color4F(1.F, 1.F, 1.F, .95F));
            }
            drawFrame(render, fontSystem, stroke, toScreen, scale);
        }

        void drawHover(
            const std::shared_ptr<ftk::IRender>& render,
            const std::shared_ptr<ftk::FontSystem>& fontSystem,
            const models::ReviewStroke& stroke,
            const std::function<ftk::V2F(const ftk::V2F&)>& toScreen,
            float scale,
            float displayScale)
        {
            if (stroke.points.empty())
            {
                return;
            }
            // As faint as the hover of a button: a little light around the
            // stroke, strongest beside it, with a trace of dark further out
            // for a picture that is light itself.
            const ftk::Color4F light(1.F, 1.F, 1.F, hoverLight);
            const ftk::Color4F dark(0.F, 0.F, 0.F, hoverDark);
            if (models::ReviewStrokeKind::Text == stroke.kind)
            {
                // Text is a block: a plate over what it covers.
                const ftk::Box2F box = coverBox(fontSystem, stroke, toScreen, scale);
                const float e = displayScale;
                render->drawRect(
                    ftk::Box2F(box.min.x - e, box.min.y - e, box.w() + e * 2.F, box.h() + e * 2.F),
                    ftk::Color4F(0.F, 0.F, 0.F, hoverDark * 3.F));
                render->drawRect(box, ftk::Color4F(1.F, 1.F, 1.F, hoverLight * 3.F));
                return;
            }
            // The stroke again, moved a little each way around where it
            // is. Drawn wider instead, an arrow's head grew with the width.
            const auto around = [&](float distance, const ftk::Color4F& color)
            {
                models::ReviewStroke copy = stroke;
                copy.color = color;
                const int count = 16;
                for (int i = 0; i < count; ++i)
                {
                    const float a = i * 6.2831853F / count;
                    const ftk::V2F offset(std::cos(a) * distance, std::sin(a) * distance);
                    drawStroke(
                        render,
                        fontSystem,
                        copy,
                        [&toScreen, &offset](const ftk::V2F& point)
                        {
                            const ftk::V2F out = toScreen(point);
                            return ftk::V2F(out.x + offset.x, out.y + offset.y);
                        },
                        scale);
                }
            };
            around(hoverDarkSize * displayScale, dark);
            around(hoverLightSize * displayScale, light);
        }
    }
}
