// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/App/IToolWidget.h>
#include <djv/Models/Export.h>

namespace djv
{
    namespace app
    {
        //! Color picker tool.
        class DJV_APP_API_TYPE ColorPickerTool : public IToolWidget
        {
            FTK_NON_COPYABLE(ColorPickerTool);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent);

            ColorPickerTool();

        public:
            DJV_APP_API virtual ~ColorPickerTool();

            DJV_APP_API static std::shared_ptr<ColorPickerTool> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

            DJV_APP_API void tickEvent(bool, bool, const ftk::TickEvent&) override;

        private:
            void _colorUpdate();
            void _luminanceUpdate();

            FTK_PRIVATE();
        };
    }
}
