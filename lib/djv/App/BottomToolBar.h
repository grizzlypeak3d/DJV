// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/Models/Export.h>

#include <tlRender/Timeline/Player.h>

#include <ftk/UI/IContainer.h>

namespace djv
{
    namespace app
    {
        class App;
        class AudioActions;
        class FrameActions;
        class ReviewActions;
        class PlaybackActions;

        //! Bottom tool bar.
        class DJV_APP_API_TYPE BottomToolBar : public ftk::IContainer
        {
            FTK_NON_COPYABLE(BottomToolBar);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<PlaybackActions>&,
                const std::shared_ptr<FrameActions>&,
                const std::shared_ptr<ReviewActions>&,
                const std::shared_ptr<AudioActions>&,
                const std::shared_ptr<IWidget>& parent);

            BottomToolBar();

        public:
            DJV_APP_API ~BottomToolBar();

            DJV_APP_API static std::shared_ptr<BottomToolBar> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<PlaybackActions>&,
                const std::shared_ptr<FrameActions>&,
                const std::shared_ptr<ReviewActions>&,
                const std::shared_ptr<AudioActions>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Focus the current frame widget.
            DJV_APP_API void focusCurrentFrame();

            //! Set what is told when a run of exports has stopped; see
            //! ExportIndicator.
            DJV_APP_API void setExportFinishedCallback(const std::function<void(const std::string&)>&);

            DJV_APP_API void setGeometry(const ftk::Box2I&) override;
            DJV_APP_API void sizeHintEvent(const ftk::SizeHintEvent&) override;

        private:
            OTIO_NS::RationalTime _mediaDuration(const OTIO_NS::TimeRange&) const;
            void _durationUpdate();
            void _playerUpdate(const std::shared_ptr<tl::Player>&);
            void _showSpeedPopup();
            void _showAudioPopup();

            FTK_PRIVATE();
        };
    }
}
