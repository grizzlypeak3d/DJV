// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/UI/Export.h>

#include <ftk/UI/IMouseWidget.h>

namespace djv
{
    namespace ui
    {
        //! Audio meter: a bar for each channel, over a scale in decibels.
        //!
        //! A bar rises to a level at once and falls back slowly, so that a
        //! peak can be read. A mark stays at the highest level of the last
        //! second or two, and one at the end of the bar stays lit once the
        //! channel has clipped, until the meter is clicked.
        class DJV_UI_API_TYPE AudioMeter : public ftk::IMouseWidget
        {
            FTK_NON_COPYABLE(AudioMeter);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<IWidget>& parent);

            AudioMeter();

        public:
            DJV_UI_API virtual ~AudioMeter();

            DJV_UI_API static std::shared_ptr<AudioMeter> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Set the level of each channel, as a fraction of full scale;
            //! see tl::Player::observeAudioLevels(). The number of levels
            //! is the number of bars.
            DJV_UI_API void setLevels(const std::vector<float>&);

            //! Get which channels have clipped since the marks were cleared.
            DJV_UI_API const std::vector<bool>& getClipped() const;

            //! Clear the bars and the marks, as for another file.
            DJV_UI_API void reset();

            DJV_UI_API ftk::Size2I getSizeHint() const override;
            DJV_UI_API void tickEvent(bool, bool, const ftk::TickEvent&) override;
            DJV_UI_API void sizeHintEvent(const ftk::SizeHintEvent&) override;
            DJV_UI_API void drawEvent(const ftk::Box2I&, const ftk::DrawEvent&) override;
            DJV_UI_API void mousePressEvent(ftk::MouseClickEvent&) override;

        private:
            FTK_PRIVATE();
        };
    }
}
