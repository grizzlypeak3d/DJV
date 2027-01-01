// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>

#include <djv/Models/Stroke.h>
#include <djv/Models/Wipe.h>

#include <tlRender/UI/Viewport.h>

namespace ftk
{
    class SysLogModel;
}

namespace djv
{
    namespace models
    {
        class AnnotationsModel;
        class ColorModel;
        class DrawModel;
        class FilesModel;
        class SettingsModel;
        struct TextCaret;
        class TimeUnitsModel;
        class ViewportModel;
        struct DisplayColor;
        struct ReviewStroke;
    }

    namespace ui
    {
        //! Draw the outline of the pixels the color picker averages: a
        //! thin line around the box, dark under light so that it reads on
        //! any picture.
        DJV_UI_API void drawSampleOutline(
            const std::shared_ptr<ftk::IRender>&,
            const ftk::Box2I&);

        //! Viewport.
        class DJV_UI_API_TYPE Viewport : public tl::ui::Viewport
        {
            FTK_NON_COPYABLE(Viewport);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::FilesModel>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::ViewportModel>&,
                const std::shared_ptr<models::TimeUnitsModel>&,
                const std::shared_ptr<models::SettingsModel>&,
                const std::shared_ptr<models::AnnotationsModel>&,
                const std::shared_ptr<models::DrawModel>&,
                const std::shared_ptr<ftk::SysLogModel>&,
                const std::shared_ptr<IWidget>& parent);

            Viewport();

        public:
            DJV_UI_API virtual ~Viewport();

            DJV_UI_API static std::shared_ptr<Viewport> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<models::FilesModel>&,
                const std::shared_ptr<models::ColorModel>&,
                const std::shared_ptr<models::ViewportModel>&,
                const std::shared_ptr<models::TimeUnitsModel>&,
                const std::shared_ptr<models::SettingsModel>&,
                const std::shared_ptr<models::AnnotationsModel>&,
                const std::shared_ptr<models::DrawModel>&,
                const std::shared_ptr<ftk::SysLogModel>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            DJV_UI_API void setPlayer(const std::shared_ptr<tl::Player>&) override;

            //! Set whether the toast stands in for the status bar.
            DJV_UI_API void setToastActive(bool);

            //! Show a short message in the toast's place, for a few seconds.
            //! Unlike the errors it shows even when the toast is not active:
            //! it is what to do next, e.g., how to leave presentation mode.
            DJV_UI_API void showHint(const std::string&);

            //! Set whether the pixels the color picker averages are outlined
            //! on the picture, where it averages more than one. The Color
            //! Picker tool turns this on while it is open.
            DJV_UI_API void setSampleOutline(bool);

            //! Set whether the heads up display is shown at all. Separate from
            //! the display's own options so that turning it off for
            //! presentation does not forget what was being shown.
            DJV_UI_API void setHUDActive(bool);

            //! Give this viewport an OpenColorIO display and view of its own;
            //! nothing follows the color model (see ViewportBinding).
            DJV_UI_API void setDisplayColor(const models::DisplayColor&);

            //! Give this viewport whether the picture is HDR, or nothing to
            //! follow the viewport model (see ViewportBinding).
            DJV_UI_API void setHDRTransferOverride(const std::optional<tl::HDR_EOTF>&);

            DJV_UI_API ftk::Size2I getSizeHint() const override;
            DJV_UI_API void setGeometry(const ftk::Box2I&) override;
            DJV_UI_API void drawEvent(const ftk::Box2I&, const ftk::DrawEvent&) override;
            DJV_UI_API void mouseMoveEvent(ftk::MouseMoveEvent&) override;
            DJV_UI_API void mousePressEvent(ftk::MouseClickEvent&) override;
            DJV_UI_API void mouseReleaseEvent(ftk::MouseClickEvent&) override;
            DJV_UI_API void keyPressEvent(ftk::KeyEvent&) override;
            DJV_UI_API void textEvent(ftk::TextEvent&) override;
            DJV_UI_API void keyFocusEvent(bool) override;
            DJV_UI_API void mouseEnterEvent(ftk::MouseEnterEvent&) override;
            DJV_UI_API void mouseLeaveEvent() override;

        protected:
            DJV_UI_API void _ownFrameEvent(const std::vector<tl::VideoFrame>&, bool own) override;

        private:
            //! Where a position in the viewport falls in the sources.
            struct SourceHit
            {
                //! Index into the active files, or -1 if the position is outside
                //! every source.
                int      index = -1;

                //! The position in the pixels of that source's image.
                ftk::V2F pos;

                //! Image pixels per render unit, for stroke widths.
                float    scale = 1.F;

                //! How the image is shown, for the box text covers.
                models::TextView textView;
            };

            //! Where a source's image is in render space, for mapping to
            //! and from its pixels.
            models::ImageMapping _imageMapping(int index) const;

            //! The width of the picture the selected stroke is on, for the
            //! drawing sizes; zero with nothing selected.
            int _selectionPictureWidth() const;

            //! A widget-local position in render space.
            ftk::V2F _widgetToRender(const ftk::V2I& widgetPos) const;

            //! Map a widget-local position to a source and its image pixels.
            SourceHit _hitTest(const ftk::V2I& widgetPos) const;

            //! Map a widget-local position to the image pixels of a given
            //! source, held inside the image: a drag that leaves the picture
            //! goes on at its edge rather than stopping there.
            std::optional<ftk::V2F> _imagePosClamped(int index, const ftk::V2I& widgetPos) const;

            //! Map a position in a source's image pixels back to widget-local
            //! coordinates.
            ftk::V2F _imageToWidget(int index, const ftk::V2F& imagePos) const;

            //! The boxes of the sources in render space, as used for drawing.
            std::vector<ftk::Box2I> _sourceBoxes() const;

            //! Whether a source's image is drawn in the current compare
            //! mode. Ink follows its image: strokes draw and hit-test only
            //! on sources that are shown.
            bool _sourceShown(int index) const;

            void _mouseBindingsUpdate();
            void _drawBegin(const ftk::V2I& widgetPos, bool pen, float pressure);
            void _drawContinue(const ftk::V2I& widgetPos, int modifiers, float pressure);
            void _drawEnd();
            void _erase(const ftk::V2I& widgetPos);
            float _displayScale();
            void _textInputAreaUpdate();
            float _reach();
            bool _isConstrained(int modifiers) const;

            //! Text is typed into the viewport where it was clicked, until
            //! Return commits it or Escape lets it go.
            void _textBegin(const ftk::V2I& widgetPos);
            void _textEnd(bool commit);

            //! The text being typed, from its editing model, drawn again.
            void _textSync();

            //! What this view is drawing, moving or typing, given to the
            //! annotations model for the other views to draw as it changes.
            void _liveStrokeUpdate();

            //! A press on the text being typed puts the caret there, and
            //! a drag from it selects. False if the press is not on it.
            bool _textPress(const ftk::V2I& widgetPos);
            void _textDrag(const ftk::V2I& widgetPos);

            //! The select tool: a press picks the stroke under it and starts
            //! moving it, a press on nothing lets the selection go.
            void _selectPress(const ftk::V2I& widgetPos);
            //! The handle of the selected shape at a position, or -1.
            int _selectHandleAt(const ftk::V2I& widgetPos);
            //! The stroke at a position: its index among the strokes of the
            //! source the position is on.
            std::optional<size_t> _selectStrokeAt(const SourceHit&);
            //! The stroke the pointer is over with the select tool, which is
            //! drawn with a faint frame.
            void _selectHoverUpdate();
            void _selectMove(const ftk::V2I& widgetPos, int modifiers);
            void _selectRelease(bool cancel);
            void _selectionClear();
            //! Type the selected text again, in place.
            void _selectionEditText();
            //! Apply a change of color or size to the selected stroke.
            void _selectionUpdate(const std::function<void(models::ReviewStroke&)>&);

            //! Draw the frame of the stroke the pointer is over.
            void _drawHover(
                const ftk::DrawEvent&,
                int index,
                const models::ReviewStroke&,
                float scale);

            //! Draw the frame around the selected stroke.
            void _drawSelection(
                const ftk::DrawEvent&,
                int index,
                const models::ReviewStroke&,
                float scale);

            //! Draw one stroke of a source, with the alpha the onion skin
            //! asks for.
            void _drawStroke(
                const ftk::DrawEvent&,
                int index,
                const models::ReviewStroke&,
                float scale,
                float alpha,
                const models::TextCaret&);

            //! The cursor follows the drawing mode while the pointer is
            //! inside and drawing is enabled: a crosshair for the tools that
            //! draw, and a hand for the select tool.
            void _cursorUpdate();

            //! The wipe's line and handles, in window coordinates, while
            //! wiping; and dragging them.
            std::optional<models::WipeWidget> _wipeWidget();
            models::WipeHandle _wipeHandle(const ftk::V2I& windowPos);
            void _wipeMove(const ftk::V2I& windowPos, int modifiers = 0);
            void _wipeShow();
            void _wipeFade();

            void _toastUpdate();
            void _frameStoreUpdate();
            void _compareUpdate();
            void _hudUpdate();
            void _videoFramesUpdate(const std::vector<tl::VideoFrame>&);
            void _hudLayout();

            FTK_PRIVATE();
        };
    }
}
