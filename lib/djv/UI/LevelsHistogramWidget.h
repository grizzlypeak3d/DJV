// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>

#include <tlRender/Timeline/DisplayOptions.h>

#include <tlRender/Core/ImageRange.h>

#include <ftk/UI/IMouseWidget.h>

namespace djv
{
    namespace ui
    {
        //! Levels histogram widget: a histogram of a picture's red, green
        //! and blue, with a handle under it for each of the levels' input
        //! low, gamma and input high, which are dragged to set them.
        //!
        //! The histogram is drawn across its own range, so a handle whose
        //! value is outside it is kept at the end and drawn hollow.
        class DJV_UI_API_TYPE LevelsHistogramWidget : public ftk::IMouseWidget
        {
            FTK_NON_COPYABLE(LevelsHistogramWidget);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<IWidget>& parent);

            LevelsHistogramWidget();

        public:
            DJV_UI_API virtual ~LevelsHistogramWidget();

            DJV_UI_API static std::shared_ptr<LevelsHistogramWidget> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Get the histogram.
            DJV_UI_API const tl::ImageHistogram& getHistogram() const;

            //! Set the histogram. One with nothing counted is drawn empty,
            //! across zero to one.
            DJV_UI_API void setHistogram(const tl::ImageHistogram&);

            //! Get the levels.
            DJV_UI_API const tl::Levels& getLevels() const;

            //! Set the levels the handles are at.
            DJV_UI_API void setLevels(const tl::Levels&);

            //! Set the callback for a handle being dragged: the levels
            //! with the value the handle stands for changed.
            DJV_UI_API void setCallback(const std::function<void(const tl::Levels&)>&);

            //! Set the callback for the widget coming into view and going
            //! out of it, so that the histogram is made only while it is
            //! seen.
            DJV_UI_API void setShownCallback(const std::function<void(bool)>&);

            DJV_UI_API ftk::Size2I getSizeHint() const override;
            DJV_UI_API void sizeHintEvent(const ftk::SizeHintEvent&) override;
            DJV_UI_API void clipEvent(const ftk::Box2I&, bool) override;
            DJV_UI_API void drawEvent(const ftk::Box2I&, const ftk::DrawEvent&) override;
            DJV_UI_API void mouseEnterEvent(ftk::MouseEnterEvent&) override;
            DJV_UI_API void mouseLeaveEvent() override;
            DJV_UI_API void mouseMoveEvent(ftk::MouseMoveEvent&) override;
            DJV_UI_API void mousePressEvent(ftk::MouseClickEvent&) override;
            DJV_UI_API void mouseReleaseEvent(ftk::MouseClickEvent&) override;

        private:
            FTK_PRIVATE();
        };
    }
}
