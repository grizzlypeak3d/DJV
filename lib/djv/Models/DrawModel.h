// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/Models/Export.h>

#include <djv/Models/Review.h>

#include <ftk/Core/Observable.h>
#include <ftk/Core/Color.h>

#include <optional>
#include <vector>

namespace ftk
{
    class Settings;
}

namespace djv
{
    namespace models
    {
        //! Drawing tools.
        enum class DrawTool
        {
            Pen,
            Eraser,
            Line,
            Arrow,
            Rectangle,
            Ellipse,
            Text,
            Select,

            Count,
            First = Pen
        };
        FTK_ENUM(DJV_MODELS_API, DrawTool);

        //! The kind of stroke a tool makes. The eraser and the select tool
        //! make none and give freehand.
        DJV_MODELS_API ReviewStrokeKind getStrokeKind(DrawTool);

        //! Which drawings the onion skin shows beside the frame's: those on
        //! the frames before and after, or those on the nearest frames with
        //! drawings, however far: reviewers draw on a frame here and there,
        //! and the frames either side were mostly empty.
        enum class OnionSkinMode
        {
            Frames,
            Drawings,

            Count,
            First = Frames
        };
        FTK_ENUM(DJV_MODELS_API, OnionSkinMode);

        //! The most frames the onion skin shows on either side.
        const int onionSkinFramesMax = 5;

        //! A frame the onion skin shows, and how strongly its drawings are.
        struct OnionSkinFrame
        {
            OTIO_NS::RationalTime time;
            float alpha = 1.F;
        };

        //! The frames whose drawings the onion skin shows with the frame at
        //! a time, not the frame itself: so many on either side, frames or
        //! drawn frames by the mode, given the times with drawings, the
        //! nearest strongest. One frame is shown at a third of full; more
        //! fade out from there, so the order of them reads.
        DJV_MODELS_API std::vector<OnionSkinFrame> getOnionSkinFrames(
            const OTIO_NS::RationalTime& time,
            const std::vector<OTIO_NS::RationalTime>& drawn,
            int frames,
            OnionSkinMode);

        //! How strongly the drawings at a time are drawn with the frame at
        //! another: full for the frame itself, the onion skin's for one it
        //! shows, and zero for the rest.
        DJV_MODELS_API float getOnionSkinAlpha(
            const std::vector<OnionSkinFrame>&,
            const std::optional<OTIO_NS::RationalTime>& current,
            const std::optional<OTIO_NS::RationalTime>&);

        //! The drawing state: whether drawing is active, and with what.
        //!
        //! These are preferences rather than review contents, so they are kept
        //! in the settings and not in the review file.
        class DJV_MODELS_API_TYPE DrawModel : public std::enable_shared_from_this<DrawModel>
        {
            FTK_NON_COPYABLE(DrawModel);

        protected:
            DJV_MODELS_API void _init(const std::shared_ptr<ftk::Settings>&);

            DrawModel();

        public:
            DJV_MODELS_API ~DrawModel();

            //! Put the settings in the settings object, which writes them.
            //! Done when the model goes too, which an application that is
            //! stopped rather than quit, as an iPad's is, never reaches.
            DJV_MODELS_API void save();

            //! Create a new model.
            DJV_MODELS_API static std::shared_ptr<DrawModel> create(
                const std::shared_ptr<ftk::Settings>&);

            //! Is drawing active? While it is, the viewport draws instead of
            //! shuttling frames with the left mouse button.
            DJV_MODELS_API bool isEnabled() const;
            //! Observe whether drawing is active.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<bool> > observeEnabled() const;
            DJV_MODELS_API void setEnabled(bool);

            //! The current tool.
            DJV_MODELS_API DrawTool getTool() const;
            //! Observe the current tool.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<DrawTool> > observeTool() const;
            DJV_MODELS_API void setTool(DrawTool);

            //! The stroke colour.
            DJV_MODELS_API const ftk::Color4F& getColor() const;
            //! Observe the stroke color.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<ftk::Color4F> > observeColor() const;
            DJV_MODELS_API void setColor(const ftk::Color4F&);

            //! The stroke width, on an HD picture; pictureDrawSize() gives it
            //! in the pixels of the picture drawn on.
            DJV_MODELS_API float getSize() const;
            //! Observe the stroke width.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<float> > observeSize() const;
            DJV_MODELS_API void setSize(float);

            //! The height of text, on an HD picture, as the width is.
            DJV_MODELS_API float getTextSize() const;
            //! Observe the height of text.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<float> > observeTextSize() const;
            DJV_MODELS_API void setTextSize(float);

            //! Whether the drawings on the frames before and after are shown,
            //! faded, behind this frame's: where the last frame's note was is
            //! what a note about motion is drawn against.
            DJV_MODELS_API bool isOnionSkin() const;
            //! Observe whether the drawings on the frames before and after are
            //! shown.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<bool> > observeOnionSkin() const;
            DJV_MODELS_API void setOnionSkin(bool);

            //! How many frames the onion skin shows on either side, from one
            //! to onionSkinFramesMax.
            DJV_MODELS_API int getOnionSkinFrames() const;
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<int> > observeOnionSkinFrames() const;
            DJV_MODELS_API void setOnionSkinFrames(int);

            //! Whether the onion skin counts frames or frames with drawings.
            DJV_MODELS_API OnionSkinMode getOnionSkinMode() const;
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<OnionSkinMode> > observeOnionSkinMode() const;
            DJV_MODELS_API void setOnionSkinMode(OnionSkinMode);

            //! Whether a shape is held square or round, and a line or an
            //! arrow to a multiple of forty-five degrees, as Shift holds it:
            //! for a touch screen, which has no Shift to hold.
            DJV_MODELS_API bool isConstrain() const;
            //! Observe whether shapes and lines are constrained.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<bool> > observeConstrain() const;
            DJV_MODELS_API void setConstrain(bool);

            //! Whether new text is drawn on a background plate, so it reads
            //! over any picture. On by default.
            DJV_MODELS_API bool isTextBackground() const;
            //! Observe whether new text is drawn on a background plate.
            DJV_MODELS_API std::shared_ptr<ftk::IObservable<bool> > observeTextBackground() const;
            DJV_MODELS_API void setTextBackground(bool);

        private:
            FTK_PRIVATE();
        };
    }
}
