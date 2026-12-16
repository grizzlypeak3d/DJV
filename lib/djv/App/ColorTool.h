// SPDX-License-Identifier: BSD-3-Clause
// Copyright Contributors to the DJV project.

#pragma once

#include <djv/App/Export.h>
#include <djv/App/IToolWidget.h>
#include <djv/Models/Export.h>

#include <tlRender/Timeline/Video.h>

namespace djv
{
    namespace app
    {
        //! Color tool. Each section says what it does to the picture in its
        //! title, in the order of the picture's path.
        class DJV_APP_API_TYPE ColorTool : public IToolWidget
        {
            FTK_NON_COPYABLE(ColorTool);

        protected:
            void _init(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent);

            ColorTool();

        public:
            DJV_APP_API virtual ~ColorTool();

            DJV_APP_API static std::shared_ptr<ColorTool> create(
                const std::shared_ptr<ftk::Context>&,
                const std::shared_ptr<App>&,
                const std::shared_ptr<MainWindow>&,
                const std::shared_ptr<IWidget>& parent = nullptr);

        private:
            std::shared_ptr<ftk::Bellows> _addSection(
                const std::string& name,
                const std::shared_ptr<ftk::IWidget>&,
                const std::shared_ptr<ftk::IWidget>& parent);
            void _setValue(const std::string& name, const std::string&);
            void _mediaUpdate(const std::vector<tl::VideoFrame>&);
            void _chainUpdate();

            FTK_PRIVATE();
        };
    }
}
