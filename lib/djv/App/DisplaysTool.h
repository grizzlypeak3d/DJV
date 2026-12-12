// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/App/IToolWidget.h>

#include <tlRender/Core/HDR.h>

#include <string>

namespace djv
{
    namespace app
    {
        //! The places the picture goes, and the color each is given: the
        //! viewport, with its color from the Color tool, and the secondary
        //! window, with a monitor to fill and a color of its own. An
        //! application with outputs of its own adds them with addSection()
        //! (DJV Studio's Blackmagic output).
        class DJV_APP_API_TYPE DisplaysTool : public IToolWidget
        {
            FTK_NON_COPYABLE(DisplaysTool);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent);

            DisplaysTool();

        public:
            DJV_APP_API virtual ~DisplaysTool();

            DJV_APP_API static std::shared_ptr<DisplaysTool> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            //! Add a section after the built in ones: a title, what it
            //! shows, and a check box in its header that turns it on, beside
            //! the title.
            DJV_APP_API void addSection(
                const std::string& title,
                const std::shared_ptr<IWidget>&,
                const std::shared_ptr<IWidget>& checkWidget = nullptr);

            //! What a window showing a picture with this transfer is told of
            //! HDR, for the Resolved rows (models::ColorChain::hdr): "HDR
            //! (PQ)" for a PQ picture where the renderer can show it, and
            //! nothing otherwise.
            DJV_APP_API static std::string getHDRLabel(tl::HDR_EOTF);

        private:
            void _chainUpdate();
            void _secondaryHDRUpdate();
            void _monitorsUpdate();

            FTK_PRIVATE();
        };
    }
}
